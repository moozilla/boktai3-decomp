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


@unittest.skipUnless(BASE.is_file(), "needs local U33J ROM")
class RecipeProjects(unittest.TestCase):
    def setUp(self):
        from tools.studio import smith
        self.smith = smith
        self.offer = dict(action="plan", sword=0, accessory=11, broken=False, target=37, guarantee=True)

    def test_change(self):
        result = self.smith.request(self.offer)
        edits = result["edits"]
        self.assertEqual(edits["accessories"]["11"], {"element": 0, "forgeRank": 255})
        self.assertEqual(edits["swords"]["0"], {"upgrades": [2, 37, 3, 4, None]})
        self.assertEqual(len(result["ranges"]), 2)
        expected = self.smith.request(dict(action="inspect", edits=edits))
        self.assertEqual(expected["impact"], result["affected"])
        self.assertEqual(expected["index"], result["index"])
        self.assertEqual(expected["affected"], [])
        self.assertTrue(any(r["a"] == 11 and r["s"] != 0 and r["roll"] for r in result["affected"]))
        self.assertTrue(any(r["s"] == 0 and r["a"] != 11 for r in result["affected"]))
        trial = self.smith.request(dict(action="trial", edits=edits, sword=0, accessory=11,
                                        broken=False, grade=0, wide=False, back="/atlas#item:sword/00"))
        self.assertEqual(trial["gear"], edits)
        self.assertEqual(trial["save"], "0000.sav")
        self.assertEqual(trial["stepsFrom"], "power-on")
        self.assertEqual(sum(s["frames"] for s in trial["steps"]), 5914)
        self.assertTrue(all(s["frames"] > 0 for s in trial["steps"]))
        self.assertEqual(trial["scripts"][0]["id"], 2201)
        self.assertIn("gs.byte[0x1cd] = 23;", trial["scripts"][0]["source"])
        self.assertIn("@2128();", trial["scripts"][0]["source"])
        self.assertEqual(self.smith.request(dict(self.offer, edits=edits))["delta"], {})

    def test_broken_route(self):
        result = self.smith.request(dict(self.offer, sword=0, accessory=32, broken=True, guarantee=False))
        self.assertEqual(result["edits"], {"swords": {"0": {"broken": 37}}})
        self.assertTrue(all(r["broken"] and r["s"] == 0 for r in result["impact"]))
        self.assertTrue(result["impact"])
        # An existing upgrade path needs no change.
        original = self.smith.request(dict(self.offer, sword=29, accessory=32, broken=True, guarantee=False))
        self.assertEqual(original["edits"], {})
        self.assertEqual(original["impact"], [])

    def test_boundaries(self):
        for arg in [dict(sword=47), dict(target=0), dict(sword=[]), dict(accessory=8),
                    dict(broken=0), dict(target=3, guarantee=True), dict(target=-1),
                    dict(action="trial", grade=0, wide=False, back="//example.invalid"),
                    dict(edits={"items": {"0": {"baseValue": 50}}}),
                    dict(edits={"accessories": {"11": {"forgeRank": 0}}})]:
            with self.subTest(arg=arg), self.assertRaises(ValueError):
                self.smith.request(dict(self.offer, **arg))
