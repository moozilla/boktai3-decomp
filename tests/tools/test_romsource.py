"""Exercise fixed-layout data sources and the stock OBJ upload."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import romsource as source
from assets import common_tiles

BASE = Path(os.environ.get("BOKTAI3_ROM", ROOT / "baserom.gba"))
EMU = ROOT / "tools/emu/harness"


@unittest.skipUnless(BASE.is_file(), "needs local U33J ROM")
class RomSourceTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(dir=ROOT / "build")
        self.addCleanup(self.tmp.cleanup)
        self.work = Path(self.tmp.name)
        self.root = self.work / "src"
        self.rom = BASE.read_bytes()

    def test_all(self):
        source.extract(self.root)
        self.assertEqual(source.rebuild(self.root), (self.rom, []))
        with self.assertRaises(ValueError):
            source.extract(self.root)
        with self.assertRaises(ValueError):
            source.extract(ROOT / "src")

    def common(self):
        selected = [u for u in source.SOURCES if u.name == "common"]
        source.extract(self.root, selected)
        return self.root / "common"

    def test_frames(self):
        folder = self.common()
        meta = folder / "common.json"
        entries = json.loads(meta.read_text())
        self.assertEqual([(r["tileBase"], r["frames"]) for r in entries], [(0, 59), (236, 77), (313, 19)])
        entries[1]["paletteBank"] = 954
        meta.write_text(json.dumps(entries))
        image, changed = source.rebuild(self.root)
        self.assertEqual(changed, ["common"])
        self.assertEqual(image[0xA2AF9C+26:0xA2AF9C+28], (954).to_bytes(2, "little"))
        with self.assertRaises(ValueError):
            source.rebuild(self.root, image)
        entries[1]["paletteBank"] = 955
        meta.write_text(json.dumps(entries))
        with self.assertRaises(ValueError):
            source.rebuild(self.root)
        raw = self.rom[0xA2AF9C:0xA2D944]
        for offset in [0, 4, 6, 8, 12, 14, 15, 16, len(raw)-1]:
            bad = bytearray(raw)
            bad[offset] ^= 1
            with self.assertRaises(ValueError):
                common_tiles.decode(bad)

    def test_unused_cells(self):
        path = self.common() / "1C1C.png"
        with Image.open(path) as png:
            png.putpixel((63, 79), 3)
            png.save(path)
        with self.assertRaisesRegex(ValueError, "unused cells"):
            source.rebuild(self.root)

    @unittest.skipUnless(os.access(EMU, os.X_OK), "needs mGBA harness")
    def test_upload(self):
        # Change one nibble of the first chain tile. Header, other sheets and
        # the tile's adjacent pixel must stay intact all the way into VRAM.
        path = self.common() / "1C1C.png"
        with Image.open(path) as png:
            png.putpixel((0, 0), png.getpixel((0, 0)) ^ 15)
            png.save(path)
        image, _ = source.rebuild(self.root)
        expected = bytearray(self.rom)
        expected[0xA2AFC0 + 236*32] ^= 15
        self.assertEqual(image, bytes(expected))
        rom = self.work / "test.gba"
        rom.write_bytes(image)
        test = self.work / "test.txt"
        test.write_text("trace off\nrtc 1735732800\nwait 120\ndump tiles 06010000:2980\n")
        env = {**os.environ, "BOKTAI3_NO_COVERAGE": "1", "BOKTAI3_EXEC_ONLY": "1"}
        env.pop("BOKTAI3_SAV", None)
        subprocess.run([EMU, rom, test, self.work], cwd=self.work, env=env, capture_output=True, check=True, timeout=30)
        self.assertEqual((self.work / "tiles.bin").read_bytes(), expected[0xA2AFC0:0xA2D940])
