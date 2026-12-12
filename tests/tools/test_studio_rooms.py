"""Round trips through the same room and compile requests the live editor makes."""
from pathlib import Path
import shutil
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools/studio")]
from play import rooms, scripts


@unittest.skipUnless((ROOT / "baserom.gba").exists() and shutil.which("node"), "requires local game and Node")
class RoomTests(unittest.TestCase):
    def test_continuations_are_script_destinations_without_door_placements(self):
        from gclsubset import rooms as gcl
        from play.staging import CONTINUATIONS, select
        for scene, (source, stage, entrance, label) in CONTINUATIONS.items():
            with self.subTest(scene=scene):
                self.assertEqual(select(scene, entrance),
                                 dict(id=entrance, via="continue", guards=[], source=source, stage=stage, label=label))
                self.assertTrue(any(e["kind"] == "arrival" and e["id"] == source and e["scene"] == scene
                                    and e["entrance"] == entrance for e in gcl.stage(stage)["arrivals"]))
                self.assertNotIn(entrance, [r["entrance"] for r in rooms.routes(gcl.scene(scene))])

    def test_events_adjust_only_the_trial_and_keep_both_copies_valid(self):
        import tempfile
        from assets import saves
        from play.staging import prepare, select
        template = ROOT / "tests/saves/ShinBok2.sav"
        before = template.read_bytes()
        prior = saves.current(saves.read_sav(template))
        for scene, source in ((1001, 872), (6360, 6354)):
            with self.subTest(scene=scene), tempfile.TemporaryDirectory() as d:
                self.assertEqual(select(scene)["via"], "event")
                self.assertIn(scripts.source(scene)["name"], scripts.source(source)["source"])
                data, setup = prepare(template.name, scene, "event")
                self.assertEqual(setup["source"], source)
                control, raw = prepare(template.name, scene, "event", assist=False)
                self.assertEqual(raw["suggested"], setup["changes"])
                self.assertTrue(setup["changes"])
                self.assertNotEqual(control, data)
                self.assertEqual(data, prepare(template.name, scene, None)[0])
                temp = Path(d) / "event.sav"
                temp.write_bytes(data)
                for copy in saves.read_sav(temp)["copies"].values():
                    self.assertTrue(copy["ok"])
                    actual = saves.fields(copy)
                    if scene == 1001:
                        self.assertEqual((actual["scene"], actual["entrance"]), (4217, 7))
                        self.assertEqual(copy["vars"][0x99], 2)
                        self.assertEqual(int.from_bytes(copy["game"][0x50c:0x510], "little"), 35000)
                        self.assertEqual(copy["game2"], prior["game2"])
                    else:
                        self.assertEqual(actual["scene"], scene)
                        self.assertEqual(copy["vars"][0x70:0x72], prior["vars"][0x70:0x72])
        self.assertEqual(template.read_bytes(), before)
        for args in [(1001, 0), (6360, 7), (2824, "event"), (5279, "59"), (4006, "event")]:
            with self.assertRaises(ValueError):
                select(*args)

    def test_unclaim_only_the_reward_for_the_last_course(self):
        from play.staging import _event_plan
        regions = dict(vars=bytearray(0x400), game2=bytearray([255] * 0xe0))
        for course, bit in enumerate((1, 3, 6, 4, 5, 2, 1, 7, 8, 10, 9)):
            regions["vars"][0x2b9] = course
            proposed, _ = _event_plan(6360, regions)
            self.assertEqual(proposed["vars"], regions["vars"])
            expected = bytearray(regions["game2"])
            rank = 0x800 + 2 * course - 0x778
            expected[rank:rank + 2] = bytes(2)
            parts = 0x7b8 + 4 if course == 6 else 0x7f8
            expected[parts - 0x778 + bit // 8] ^= 1 << (bit % 8)
            self.assertEqual(proposed["game2"], expected)
            self.assertEqual(_event_plan(6360, proposed)[1]["changes"], [])
        regions["vars"][0x2b9] = 11
        with self.assertRaises(ValueError):
            _event_plan(6360, regions)

    def test_trace_placement_and_callback_references_separately(self):
        from gclsubset import rooms as gcl
        pair = rooms.references(dict(id=6161))
        self.assertEqual(pair, {room: dict(mapped=True, path=[room, 6161]) for room in (6160, 6165)})
        loan = rooms.references(dict(id=1001))
        self.assertEqual(loan[1001], dict(mapped=True, path=[1001]))
        self.assertEqual(loan[4217], dict(mapped=False, path=[4217, 872, 1001]))
        self.assertEqual(rooms.references(dict(id=2830))[2824],
                         dict(mapped=False, path=[2824, 2826, 2830]))
        self.assertNotIn(4217, gcl.reference_paths(1001, {872: "proc 872 { return(0); }"}))
        self.assertIn(4217, rooms.references(dict(id=1001)))
        with self.assertRaises(ValueError):
            rooms.references(dict(id=False))

    def test_repeat_edit_requires_the_relocated_address(self):
        from gclsubset import project
        r = rooms.load(dict(scene=2698))
        site = next(s for s in r["sites"] if s["label"] == "Solar Fruit")
        req = dict(scene=2698, id=site["id"], address=site["address"], values=dict(x=512, z=2048))
        revised = rooms.revise(req)
        script = scripts.compile_one(site["id"], revised["source"], project.FREE)
        req["edits"] = [dict(id=site["id"], address=script["address"], size=script["size"], source=revised["source"])]
        moved = next(s for s in rooms.load(req)["sites"] if s["id"] == site["id"] and s["line"] == site["line"])
        self.assertEqual(moved["position"]["z"], 2176)
        self.assertNotEqual(moved["address"], site["address"])
        with self.assertRaisesRegex(ValueError, "no longer"):
            rooms.revise(req)
        req.update(address=moved["address"], values=dict(x=768))
        further = rooms.revise(req)
        self.assertEqual(further["before"], dict(x=512))
        req["edits"][0]["size"] += 1
        with self.assertRaisesRegex(ValueError, "block size"):
            rooms.load(req)

    def test_door_redirects_all_three_fields_and_respects_live_edits(self):
        from gclsubset import project
        room = rooms.load(dict(scene=2799))
        door = next(s for s in room["sites"] if s.get("redirectable") and s["args"]["scene"] == 2794)
        dest = dict(scene=6165, entrance=47)
        req = dict(scene=2799, id=door["id"], address=door["address"], destination=dest)
        r = rooms.revise(req)
        self.assertEqual(r["before"], dict(scene=2794, entrance=8, stage=22))
        self.assertEqual(r["after"], dict(**dest, stage=512))
        self.assertIn(dict(stage=512, key="st06_16", entrance=47), rooms.load(dest)["routes"])
        self.assertTrue(r["route"]["placements"])
        with self.assertRaisesRegex(ValueError, "stock arrival"):
            rooms.revise(dict(req, destination=dict(dest, stage=22)))
        with self.assertRaisesRegex(ValueError, "together"):
            rooms.revise(dict(req, values=dict(entrance=8)))
        with self.assertRaisesRegex(ValueError, "together"):
            rooms.revise(dict(req, destination=dict(dest, entrance=True)))
        script = scripts.compile_one(door["id"], r["source"], project.FREE)
        req["edits"] = [dict(id=door["id"], address=script["address"], size=script["size"], source=r["source"])]
        moved = next(s for s in rooms.load(req)["sites"] if s["id"] == door["id"] and s["line"] == door["line"])
        self.assertEqual(moved["args"]["box"], door["args"]["box"])
        self.assertEqual(moved["args"]["scene"], 6165)
        self.assertEqual(rooms.revise(dict(req, address=moved["address"], destination=r["before"]))["after"],
                         r["before"])

    def test_walk_from_an_atlas_item_to_the_callbacks_that_can_open_its_door(self):
        from play.links import lookup
        key = lookup(dict(query=dict(kind="item", category="item", item=45)))
        self.assertEqual(key["atlas"], "item/2D")
        door = next(r for r in key["results"] if r["id"] == 3158 and r["role"] == "unlock")
        line = lookup(dict(query=dict(kind="script", id=door["id"], line=door["line"])))
        lock = next(r for r in line["results"] if r["role"] == "lock")
        query = dict(kind="field", field=lock["field"], index=lock["index"])
        writes = lookup(dict(query=query))
        self.assertTrue({3158, 3173, 3174} <= {r["id"] for r in writes["results"] if r["role"] == "write"})
        self.assertTrue(writes["dynamicTotal"])
        dynamic = lookup(dict(query=dict(query, dynamic=True)))
        self.assertIn(1186, {r["id"] for r in dynamic["results"]})
        with self.assertRaisesRegex(ValueError, "start index"):
            lookup(dict(query=dict(query, first=-1)))

    def test_room_state_and_patrol_edits(self):
        registry = dict(tracking=True, records=[dict(scene=4006, name=0x331e, ticks=2)])
        r = rooms.load(dict(scene=4006, registry=registry))
        site = next(s for s in r["sites"] if s["args"].get("name") == 0x331e and s["args"]["point"] == 0)
        self.assertEqual(site["record"]["ticks"], 2)
        self.assertEqual(len(site["nameConflicts"]), 1)
        req = dict(scene=4006, registry=registry, id=site["id"], address=site["address"])
        self.assertIn("blocked", " ".join(rooms.revise(dict(req, values=dict(level_offset=4)))["warnings"]))
        changed = rooms.revise(dict(req, values=dict(name=0x331f, point=2, level_offset=4)))
        self.assertNotIn("blocked", " ".join(changed["warnings"]))
        self.assertIn("previous ID", " ".join(changed["warnings"]))
        for values in [dict(point=200), dict(name=True), dict(name=0), dict(path=-1), dict(other=4)]:
            with self.subTest(values=values), self.assertRaises(ValueError):
                rooms.revise(dict(req, values=values))

    def test_shared_placement_can_be_previewed_but_requires_consent_to_apply(self):
        r = rooms.load(dict(scene=6165))
        site = next(s for s in r["sites"] if s["id"] == 6161 and "x" in s["editable"])
        req = dict(scene=6165, id=6161, address=site["address"], values=dict(x=site["args"]["x"] + 128))
        preview = rooms.revise(dict(req, preview=True))
        self.assertTrue(preview["shared"])
        self.assertIn(6160, preview["owners"])
        with self.assertRaisesRegex(ValueError, "shared"):
            rooms.revise(req)
        self.assertEqual(rooms.revise(dict(req, allowShared=True)), preview)

    def test_directory_lists_the_rooms_and_includes_conditional_sites(self):
        index = rooms.directory()
        rooms_by_id = {r["id"]: r for r in index["scenes"]}
        self.assertEqual(len(index["scenes"]), len(rooms_by_id))
        self.assertIn("Solar Fruit", rooms_by_id[2698]["objects"]["item"])
        self.assertEqual(rooms_by_id[4006]["objects"]["enemy"].count("Dog · 331E"), 2)


    def test_room_trial_is_a_fresh_battery_with_consistent_copies(self):
        import tempfile
        from assets import saves
        from play.staging import staging_save
        template = ROOT / "tests/saves/ShinBok2.sav"
        original = template.read_bytes()
        prior = saves.current(saves.read_sav(template))
        trial = staging_save(template.name, 4006, 7)
        self.assertEqual(len(trial), 8192)
        self.assertNotEqual(trial, original)
        with tempfile.TemporaryDirectory() as d:
            temp = Path(d) / "trial.sav"
            temp.write_bytes(trial)
            loaded = saves.read_sav(temp)
        for copy in loaded["copies"].values():
            self.assertTrue(copy["ok"])
            self.assertEqual(saves.fields(copy), dict(saves.fields(prior), scene=4006, entrance=7))
            self.assertTrue(copy["vars"][0x6e] & 2)
        self.assertEqual(template.read_bytes(), original)
        for bad in [("../ShinBok2.sav", 4006, 7), (template.name, 1, 7),
                    (template.name, 4006, -1), (template.name, 4006, True)]:
            with self.assertRaises(ValueError):
                staging_save(*bad)

    def test_menus_start_in_the_original_callers_with_return_procedures(self):
        from assets import saves
        from play.staging import CALLERS, select, staging_save
        import tempfile
        shop = f"ref({scripts.source(2207)['name']})"
        save = f"ref({scripts.source(2210)['name']})"
        callbacks = {1775: shop, 1777: shop, 1797: f"{shop}, {shop}, {save}"}
        self.assertEqual(CALLERS.keys(), callbacks.keys())
        with tempfile.TemporaryDirectory() as d:
            temp = Path(d) / "trial.sav"
            for scene, caller in CALLERS.items():
                with self.subTest(scene=scene):
                    self.assertIn(f"@{scene}({callbacks[scene]});", scripts.source(caller)["source"])
                    self.assertEqual(select(scene)["caller"], caller)
                    temp.write_bytes(staging_save("ShinBok2.sav", scene, None))
                    data = saves.fields(saves.current(saves.read_sav(temp)))
                    self.assertEqual(data["scene"], caller)
                    self.assertEqual(data["entrance"], select(scene)["id"])

    def test_group_compilation_agrees_with_individual_blocks_and_rejects_conflicts(self):
        from gclsubset import project, wanted
        settings = wanted.describe()["source"]
        settings["chance"] = 100
        settings["rewards"]["hound"] = [dict(category=2, item=42)]
        src = wanted.edits(settings)
        changes = [dict(id=i, source=src[i]) for i in reversed(sorted(src))]
        batch = scripts.compile_many(changes)
        free = project.FREE
        for step, original in zip(batch, changes, strict=True):
            ref = scripts.compile_one(original["id"], original["source"], free)
            self.assertEqual(step, dict(ref, source=original["source"]))
            free = (free + step["size"] + 3) & ~3
        with self.assertRaises(ValueError):
            scripts.compile_many(changes + changes[:1])
        with self.assertRaises(ValueError):
            scripts.compile_many(changes, project.LIMIT - 4)

    def test_survey_previews_reject_directories_and_extra_suffixes(self):
        from play.arrivals import preview
        for name in ["../1-2.png", "1-2.json", "1-2.png/../1-2.png", "1-2.png.txt", "bad"]:
            self.assertIsNone(preview(name))


if __name__ == "__main__":
    unittest.main()
