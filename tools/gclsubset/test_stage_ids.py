"""Recovered U33J stage names, shared destinations and direct route evidence."""
import os
from pathlib import Path
import shutil
import unittest

from tools.gclsubset import project as p, rooms, stage_ids


BASE = Path(os.environ.get("BOKTAI3_ROM", p.ROOT / "baserom.gba"))


@unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
class StageIds(unittest.TestCase):
    def test_identity(self):
        self.assertEqual(rooms.stage("st01_43")["id"], 72)
        self.assertEqual(rooms.stage("st02_27")["scenes"], [3522])
        self.assertEqual(rooms.stage("st02_53")["scenes"], [3675])
        self.assertEqual(rooms.stage("st04_08")["scenes"], [4404])
        self.assertEqual(rooms.stage(16)["text"], 259)
        self.assertEqual(rooms.scene(2759)["stageKeys"], ["st00_09"])
        self.assertEqual(p.describe(2760)["stageOwner"], 2759)
        self.assertEqual(p.describe(2760)["stageRole"], "entrances_and_doors")
        self.assertEqual(p.describe(5227)["stageRole"], "conditional_room")
        self.assertIn("ref(st00_09)", p.describe(2767)["source"])
        self.assertIn("st00_09_terrain", p.describe(2759)["source"])
        self.assertIn("HP 80BB", p.describe(2758)["evidence"])
        for key in (None, False, "absent", 571, -1):
            with self.assertRaisesRegex(ValueError, "expected a stage"):
                rooms.stage(key)

    def test_aliases(self):
        self.assertEqual([s["id"] for s in rooms.stages(2814)], [25, 26])
        self.assertEqual([s["id"] for s in rooms.stages(6195)], list(range(521, 526)))
        entry = rooms.stage(512)
        self.assertEqual(entry["key"], "st06_16")
        self.assertEqual(entry["scenes"], [6160, 6165])
        self.assertEqual(p.describe(6161)["stageOwners"], [6160, 6165])
        self.assertTrue(p.describe(6165)["stageShared"])
        self.assertEqual([(r["id"], r["entrance"]) for r in entry["arrivals"]
                          if r["scene"] == 6165], [(6162, 47)])
        entry["scenes"].clear()
        self.assertEqual(len(rooms.stage(512)["scenes"]), 2)
        town = rooms.stage(533)
        self.assertNotIn(1775, town["scenes"])
        self.assertIn(1775, town["forwardScenes"])
        self.assertEqual(p.describe(1775)["stageRole"], "forwarded")

    def test_registered_events(self):
        self.assertEqual(p.describe(2692)["name"], "st00_16_entrance_57_finish")
        self.assertEqual(p.describe(2764)["name"], "st00_09_switch_0_press")
        self.assertEqual(p.describe(3174)["name"], "st01_33_on_pickup")
        self.assertEqual(p.describe(2809)["name"], "clear_prison_guardian")
        self.assertEqual(p.describe(2809)["stageRole"], "defeat_event_clear")
        self.assertEqual(p.describe(3093)["name"], "st01_21_items")  # also has a key door
        self.assertNotIn("eventSites", p.describe(3159))  # 1155 ignores the proc
        rows, _, _ = rooms._stock()
        bank = p._bank()
        users = {}
        for parent, row in rows.items():
            for child in row["links"]:
                if child != parent:
                    users.setdefault(child, set()).add(parent)
        events = {pid: r for pid, r in bank.records.items() if "eventSites" in r}
        self.assertGreater(len(events), 400)
        for child, record in events.items():
            self.assertFalse(record["stageShared"])
            self.assertEqual({q["id"] for q in record["eventSites"]}, users[child])
            for site in record["eventSites"]:
                # Independently parse every site's newly symbolic source.
                row = rows[site["id"]]
                call, = (c for c in row["calls"] if c["offset"] == site["offset"])
                self.assertEqual(call["target"], site["helper"])
                labels = bank.symbols["procs"][call["target"]]["args"]
                i, = (slot for slot, label in labels.items() if label == site["argument"])
                self.assertEqual(call["args"][i-1][:2], ["ref", child])
                self.assertEqual(record["stageRole"], site["role"])
                self.assertEqual(record["stageKeys"], [site["key"]])

    def test_routes_recovered_before_and_after_source_print(self):
        bank = p._bank()
        original = {(r["id"], r["offset"]): r for d in bank.stage_index.values() for r in d["arrivals"]}
        self.assertEqual(len(original), 1315)
        rows, roots, _ = rooms._stock()
        for edge in stage_ids.routes(rows, bank.symbols["procs"]):
            evidence = original.pop((edge["id"], edge["offset"]))
            self.assertLessEqual(edge.items(), evidence.items())
            self.assertEqual(evidence["address"], bank.records[edge["id"]]["address"]+edge["offset"])
        self.assertFalse(original)
        self.assertEqual(sum(bank.records[i].get("stageRole") == "room" for i in roots), 471)
        self.assertEqual(sum(r.get("stageRole") == "conditional_room" for r in bank.records.values()), 6)

    def test_route(self):
        self.assertEqual(rooms.route(6165, 47)["stage"], 512)
        with self.assertRaisesRegex(ValueError, "several stages"):
            rooms.route(6195, 102)
        shared = rooms.route(6195, 102, stage_id="battle_drive_st03")
        self.assertEqual(shared["stage"], 523)
        self.assertEqual(len(shared["placements"]), 2)
        self.assertTrue(all(row["guards"] for row in shared["placements"]))
        with self.assertRaisesRegex(ValueError, "no direct"):
            rooms.route(6165, 57)
        with self.assertRaisesRegex(ValueError, "no direct"):
            rooms.route(6165, 47, stage_id=511)
        with self.assertRaisesRegex(ValueError, "no direct"):
            rooms.route(2203, 50)  # wrapper, no direct player placement

    def test_retarget(self):
        site = next(s for s in rooms.scene(2799)["sites"]
                    if s["kind"] == "door" and s["args"]["scene"] == 2794)
        self.assertEqual(site["destination"]["key"], "st00_15")
        source = p.describe(2800)["source"].replace("ref(st00_15)", "ref( 2794 )")
        base = p.FREE+128
        addr = base+site["offset"]
        a = rooms.retarget(2800, addr, 6165, 47, source, base=base)
        self.assertEqual(a["source"], source.replace("2794 )", "enter_vanargand_battle )")
                         .replace("entrance: 8, stage: 22", "entrance: 47, stage: 512"))
        self.assertEqual(a["destination"]["key"], "st06_16")
        b = rooms.retarget(2800, addr, 2759, 7, a["source"], base=base)
        self.assertEqual((b["args"]["scene"], b["args"]["stage"]), (2759, 16))
        self.assertEqual(b["args"]["box"], site["args"]["box"])
        with self.assertRaisesRegex(ValueError, "direct literal"):
            rooms.retarget(2800, addr, 6165, 47, source.replace("stage: 22", "stage: $current_stage"), base=base)
        with self.assertRaisesRegex(ValueError, "direct literal"):
            rooms.retarget(2800, base+2, 2759, 7, source, base=base)

    def test_named_puzzle_sites(self):
        site = next(s for s in rooms.scene(3452)["sites"] if s["kind"] == "hit_switch")
        self.assertEqual(site["args"]["name"], 53800)
        self.assertEqual(site["center"], dict(x=2944, z=3456))
        self.assertNotIn("on_complete", site["editable"])
        self.assertIn("-completion(tag: 0, on_complete: arg.on_complete)", p.describe(1090)["source"])
        lift = next(s for s in rooms.scene(3073)["sites"] if s["target"] == 1115)
        self.assertEqual(lift["kind"], "lift")
        self.assertEqual((lift["args"]["path"], lift["args"]["lower"], lift["args"]["upper"]), (0, 2, 5))
        self.assertIn("arg.arrival_height", p.describe(1116)["source"])
        self.assertIn("-heights(lower:", p.describe(1114)["source"])
        self.assertIn("arg.on_leave", p.describe(4942)["source"])
