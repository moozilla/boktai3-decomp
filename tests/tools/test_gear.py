"""Exercise real table users, including the transformation minigame in the stock ROM."""
from itertools import product
import os
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from assets import gear
import cart_probe

BASE = Path(os.environ.get("BOKTAI3_ROM", ROOT / "baserom.gba"))


@unittest.skipUnless(BASE.is_file(), "needs local U33J ROM")
class GearTests(unittest.TestCase):
    def test_aliases(self):
        base = BASE.read_bytes()
        info = gear.describe()
        self.assertEqual(gear.rebuild(info["source"]), (base, {"ranges": []}))
        cursor = gear.START
        for span in info["spans"]:
            self.assertEqual(span["start"], cursor)
            cursor += span["stride"] * span["count"]
            self.assertEqual(span["end"], cursor)
        self.assertEqual(cursor, gear.END)
        addr, size, count = gear.TABLES["swords"]
        self.assertEqual(count, 49)
        self.assertEqual(addr+47*size, 0x08E60F0C)  # alternate HUD
        self.assertEqual(addr+48*size+28, 0x08E60F48)  # special index zero

    def test_row_edits(self):
        s = gear.describe()["source"]
        s["items"][0]["effectA"] = 50
        image, report = gear.rebuild(s)
        self.assertEqual(len(report["ranges"]), 1)
        self.assertEqual(report["ranges"][0]["start"], 0x08E61280)
        self.assertEqual(struct.unpack_from("<H", image, 0xE61286)[0], 50)
        with self.assertRaisesRegex(ValueError, "collision"):
            gear.rebuild(s, image)
        s = gear.describe()["source"]
        s["swords"][0]["baseValue"] += 1
        s["combos"][23]["phases"][0]["delay"] = 8
        s["specials"][0]["cost"] = 5
        s["accessories"][14]["forgeRank"] = 40
        updated, report = gear.rebuild(s, image)
        self.assertEqual(len(report["ranges"]), 4)
        self.assertEqual(updated[0xE61286], 50)
        s["items"][0]["effectA"] = 50
        self.assertEqual(gear._read(updated[0xE5FA6C:0xE615F0]), s)

    def test_reject(self):
        for table, key, value in [("specials", "id", 0), ("accessories", "slot", 4),
                                  ("items", "action", 11), ("swords", "combos", [0, 59, 0]),
                                  ("items", "agingLimit", 1024), ("items", "effectA", True),
                                  ("swords", "upgrades", [49]*5), ("combos", "phases", []),
                                  ("items", "unknown", 0)]:
            with self.subTest(table=table, key=key), self.assertRaises(ValueError):
                s = gear.describe()["source"]
                s[table][0][key] = value
                gear.rebuild(s)
        s = gear.describe()["source"]
        s["swords"][48]["broken"] = 1
        with self.assertRaisesRegex(ValueError, "overlap"):
            gear.rebuild(s)

    @staticmethod
    def edited():
        s = gear.describe()["source"]
        # Let Circlet forge Gradius into the first eligible candidate.
        s["accessories"][0]["element"] = 2
        s["swords"][0]["combos"][1] = 3
        s["swords"][0]["broken"] = 4
        return s

    def test_decisions(self):
        s = gear.describe()["source"]
        self.assertEqual(gear.evaluate(29, 32, 2, 0, source=s)["kind"], 37)
        self.assertEqual(gear.evaluate(29, 32, 2, 1000, source=s)["kind"], 29)
        self.assertEqual(gear.evaluate(2, 8, source=s)["branch"], "lowRank")
        self.assertEqual(gear.evaluate(0, 8, combo=15, source=s)["combo"], 15)
        self.assertEqual(gear.evaluate(0, 0, source=s)["grade"], 1)
        self.assertEqual(gear.evaluate(0, 0, source=self.edited())["kind"], 4)
        self.assertEqual(gear.evaluate(0, 0, condition=0, source=self.edited())["kind"], 4)
        with self.assertRaises(ValueError):
            gear.evaluate(-1, 0, source=s)

    @cart_probe.needs_probe
    def test_transform_in_game(self):
        size = 49*48*3*2*16 + 4
        sources = (gear.describe()["source"], self.edited())
        images = (gear.rebuild(source)[0] for source in sources)
        for source, results in zip(sources, cart_probe.run("gear_probe.c", images, size)):
            self.assertEqual(results[-4:], struct.pack("<I", 0x12345678))
            cases = product(range(49), range(48), range(3), (1000, 0))
            for i, args in enumerate(cases):
                r = gear.evaluate(*args, source=source)
                a, b = (0, 0) if r["clearModifiers"] else (1, 2)
                expected = struct.pack("<BBHIIBBH", r["kind"], 0, args[-1], a, b,
                                       r["grade"], r["combo"], 0)
                self.assertEqual(results[16*i:16*i+16], expected, args)

    def test_score(self):
        for a, b, total, condition in [(0, 0, 0, 250), (3, 3, 765, 500),
                                       (5, 3, 969, 750), (3, 5, 1071, 1000)]:
            self.assertEqual(gear.score((a, 1), (b, 1)), dict(score=total, condition=condition))
        with self.assertRaises(ValueError):
            gear.score((0, 0), (5, 1))
        self.assertEqual(gear.modifier_roll(60, True)["copies"], 1024)
        self.assertEqual(gear.modifier_roll(10)["copies"], 54)

    @cart_probe.needs_probe
    def test_result_in_game(self):
        source = gear.describe()["source"]
        size = 49*48*2*24 + 4
        results, = cart_probe.run("gear_result.c", [BASE.read_bytes()], size)
        self.assertEqual(results[-4:], struct.pack("<I", 0x12345678))
        for i, (s, a, w) in enumerate(product(range(49), range(48), (False, True))):
            r = gear.finish(s, a, 1, 0 if i & 4 else 1000, source=source,
                            tracking=(i & 31, 7), presses=((i >> 5) & 15, 3),
                            modifiers=(1, 2), wide=w, cursor=i & 1023)
            expected = struct.pack("<BBHIIBBHBBhI", r["kind"], 0, r["condition"], *r["modifiers"],
                                   r["grade"], r["combo"], 0, r["outcome"], r["gradeRaised"],
                                   r["rankChange"], r["cursor"])
            self.assertEqual(results[24*i:24*i+24], expected, (s, a, w))

    @cart_probe.needs_probe
    def test_menu_filters_in_game(self):
        edited = gear.describe()["source"]
        edited["accessories"][8]["forgeRank"] = 10
        edited["swords"][47]["broken"] = 42
        sources = [gear.describe()["source"], edited]
        results = cart_probe.run("gear_materials.c", (gear.rebuild(s)[0] for s in sources), 68)
        for data, source in zip(results, sources):
            expected = []
            for start in range(0, 34, 11):
                game = bytearray(b"\xff"*0x2C0)
                for i in range(16):
                    game[0x1C0+16*i] = start+i
                    if start+i < 48:
                        struct.pack_into("<h", game, 0x160+i*2, start+i)
                for equipped in (False, True):
                    if equipped:
                        struct.pack_into("<8h", game, 0x68, *range(0, 16, 2))
                        struct.pack_into("<4h", game, 0x58, *range(0, 12, 3))
                    slots = gear.material_slots(game, source=source)
                    for name in ("swords", "accessories"):
                        expected.append(sum(1 << s["slot"] for s in slots[name]))
            self.assertEqual(struct.unpack("<17I", data), (*expected, 0x12345678))

    def test_project(self):
        changes = {"swords": {"0": {"upgrades": [37, 3, 4, None, None]}},
                   "accessories": {"11": {"forgeRank": 255, "element": 0}}}
        original = gear.describe()["source"]
        self.assertEqual(gear.evaluate(0, 11, source=original)["grade"], 1)
        self.assertEqual(gear.evaluate(0, 11, source=gear.edited(changes))["kind"], 37)
        image, r = gear.apply(changes)
        self.assertEqual(len(r["ranges"]), 2)
        self.assertEqual(gear.apply({}, image), (image, {"ranges": []}))
        with self.assertRaisesRegex(ValueError, "collision"):
            gear.apply({"swords": {"0": {"baseValue": 400}}}, image)
        result, r = gear.apply({"specials": {"1": {"cost": 255}}}, image)
        self.assertEqual(result[0xE60F4E], 255)
        self.assertEqual(result[0xE60944], 37)
        for bad in ({"swords": {"00": {}}}, {"items": {"0": {"id": 0}}}, {"other": {}},
                    {"swords": {0: {}}}, {"specials": {"0": {}}}, {"accessories": {"11": {"slot": 5}}}):
            with self.assertRaises(ValueError):
                gear.apply(bad)
