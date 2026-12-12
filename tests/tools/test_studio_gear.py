"""Atlas Solar Smith preview matches the same model checked in mGBA."""
import csv
import json
import os
from pathlib import Path
import unittest

from tools.assets import gear
from tools.studio import atlas

ROOT = Path(__file__).resolve().parents[2]
BASE = Path(os.environ.get("BOKTAI3_ROM", ROOT / "baserom.gba"))


class WorkshopLinks(unittest.TestCase):
    def test_links(self):
        rows = {"actor:E881": {"kind": "actor"}, "actor:F024": {"kind": "actor"},
                "file:bikes": {"kind": "file", "procs": [6271, 6292, 6324]},
                "scene:6274": {"kind": "scene", "key": "6274"},
                "scene:2128": {"kind": "scene", "key": "2128"}}
        atlas.link_workshops(rows)
        self.assertEqual(rows["actor:E881"]["bike"], [])
        self.assertEqual(rows["file:bikes"]["bike"], [2193, 2203, 2218])
        self.assertEqual(rows["scene:6274"]["bike"], [2195])
        self.assertTrue(rows["actor:F024"]["smith"])
        self.assertTrue(rows["scene:2128"]["smith"])


@unittest.skipUnless(BASE.is_file(), "needs local U33J ROM")
class SmithPreview(unittest.TestCase):
    def test_index(self):
        index = json.loads(json.dumps(atlas.gear_index({930: "A"}, {930: "B"})))
        self.assertEqual(index["modifiers"]["15"], {"text": 930, "label": "B"})
        src = gear.describe()["source"]
        with (ROOT / "data" / "items.csv").open(encoding="utf8") as f:
            keys = {(row["category"], int(row["id"], 16)) for row in csv.DictReader(f)}
        for kind, table in (("item", "items"), ("sword", "swords"), ("accessory", "accessories")):
            for i, row in enumerate(index[table]):
                self.assertEqual(row["id"], i)
                self.assertIn((kind, i), keys)
        for s, choices in enumerate(index["matrix"]):
            for a, states in enumerate(choices):
                for b, key in enumerate(states):
                    recipe = index["recipes"][key]
                    for grade, result in enumerate(recipe["grades"]):
                        r = gear.evaluate(s, a, grade, 0 if b else 1000, source=src)
                        self.assertEqual(result, [r["kind"], r["grade"], r["combo"]])
                        self.assertEqual(recipe["reason"], r["reason"])
                        self.assertEqual(recipe["branch"], r["branch"])
                        self.assertEqual(recipe["slot"], r["slot"])
                        self.assertEqual(recipe["clear"], r["clearModifiers"])
        self.assertEqual(index["lengths"][29], 4)
        self.assertEqual(index["scores"][1][0]["condition"], 1000)
        self.assertEqual(index["rolls"]["50"][1]["copies"], 494)
        self.assertEqual(len(index["materials"]["swords"]), 47)
        self.assertEqual(len(index["materials"]["accessories"]), 36)
