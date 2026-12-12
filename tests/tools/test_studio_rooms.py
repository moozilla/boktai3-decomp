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


if __name__ == "__main__":
    unittest.main()
