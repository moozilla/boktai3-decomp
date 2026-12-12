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
