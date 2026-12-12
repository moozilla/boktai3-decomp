"""An optional GCL correction with a cartridge-level change budget."""
import os
from pathlib import Path
import shutil
import unittest

from tools.gclsubset import fixed, photos, project

BASE = Path(os.environ.get("BOKTAI3_ROM", project.ROOT / "baserom.gba"))


@unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
class KidPhotos(unittest.TestCase):
    def test_byte_and_ips(self):
        start = 0xdf8665
        stock = project._bank().rom
        self.assertEqual(stock[start], 0xb5)
        modified, _ = project.rebuild(photos.edits())
        self.assertEqual(modified, stock[:start] + bytes([0xb2]) + stock[start+1:])
        self.assertEqual(photos.ips(), b"PATCH" + start.to_bytes(3, "big") + b"\x00\x01\xb2EOF")
        with self.assertRaises(ValueError):
            fixed.ips({2019: "proc 2019 { return(0); }"})
        with self.assertRaises(ValueError):
            fixed.ips({2019: photos.edits()[2019].replace(" {", " locals 1 {", 1)})

    def test_trial_without_mixing_setup_into_fix(self):
        for mask in (0, 1, 3, (1 << 27)-1):
            stock = photos.trial(mask)
            corrected = photos.trial(mask, fixed=True)
            self.assertEqual(stock["steps"], corrected["steps"])
            self.assertEqual(stock["stepsFrom"], "power-on")
            self.assertEqual(sum(s["frames"] for s in stock["steps"]), 2266)
            self.assertEqual(stock["scripts"], corrected["scripts"][:1])
            self.assertIn(f"gs.int[0x728] = {mask};", stock["scripts"][0]["source"])
            expected = {r["id"]: r["source"] for r in corrected["scripts"]}
            self.assertEqual(set(expected), {2019, 2692})
            self.assertEqual(expected[2019], photos.edits()[2019])
            image, report = project.rebuild(expected, layout="redirect")
            self.assertTrue(report["freeUsed"])
            self.assertEqual(image[0xdf8665], 0xb5)  # redirect keeps the original procedure intact
        for bad in (True, -1, 1 << 27):
            with self.assertRaises(ValueError):
                photos.trial(bad)
