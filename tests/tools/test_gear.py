"""Exercise real table users, including the transformation minigame in the stock ROM."""
from itertools import product
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from assets import gear

BASE = Path(os.environ.get("BOKTAI3_ROM", ROOT / "baserom.gba"))
EMU = ROOT / "tools/emu/harness"
PROBE = Path(__file__).parent / "fixtures/gear_probe.c"
COMPILERS = ("clang", "arm-none-eabi-ld", "arm-none-eabi-objcopy")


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

    @unittest.skipUnless(os.access(EMU, os.X_OK) and all(shutil.which(x) for x in COMPILERS),
                         "needs mGBA, clang with ARM support and ARM binutils")
    def test_transform_in_game(self):
        # No save, no extra code on the normal game path. Point the startup's
        # AgbMain literal at a tiny isolated test program in each private copy.
        with tempfile.TemporaryDirectory(dir=ROOT / "build") as td:
            dest = Path(td)
            subprocess.run(["clang", "-target", "armv4t-none-eabi", "-mcpu=arm7tdmi", "-mthumb",
                            "-ffreestanding", "-Os", "-c", PROBE.resolve(), "-o", "probe.o"],
                           cwd=dest, check=True, timeout=20)
            subprocess.run(["arm-none-eabi-ld", "-Ttext=0x08E88144", "--entry=Run",
                            "probe.o", "-o", "probe.elf"], cwd=dest, check=True, timeout=20)
            subprocess.run(["arm-none-eabi-objcopy", "-O", "binary", "-j", ".text", "probe.elf", "probe.bin"],
                           cwd=dest, check=True, timeout=20)
            driver = (dest / "probe.bin").read_bytes()
            test = dest / "test.txt"
            size = 49*48*3*2*16 + 4
            test.write_text(f"trace off\nrtc 1735732800\nwait 120\ndump result 02002000:{size:X}\n")
            env = {**os.environ, "BOKTAI3_NO_COVERAGE": "1", "BOKTAI3_EXEC_ONLY": "1"}
            env.pop("BOKTAI3_SAV", None)
            for source in (gear.describe()["source"], self.edited()):
                image = bytearray(gear.rebuild(source)[0])
                self.assertEqual(struct.unpack_from("<I", image, 0x344)[0], 0x0800145D)
                struct.pack_into("<I", image, 0x344, 0x08E88145)
                image[0xE88144:0xE88144+len(driver)] = driver
                rom = dest / "test.gba"
                rom.write_bytes(image)
                subprocess.run([EMU, rom, test, dest], cwd=dest, check=True, env=env,
                               capture_output=True, timeout=30)
                results = (dest / "result.bin").read_bytes()
                self.assertEqual(results[-4:], struct.pack("<I", 0x12345678))
                cases = product(range(49), range(48), range(3), (1000, 0))
                for i, args in enumerate(cases):
                    r = gear.evaluate(*args, source=source)
                    a, b = (0, 0) if r["clearModifiers"] else (1, 2)
                    expected = struct.pack("<BBHIIBBH", r["kind"], 0, args[-1], a, b,
                                           r["grade"], r["combo"], 0)
                    self.assertEqual(results[16*i:16*i+16], expected, args)
