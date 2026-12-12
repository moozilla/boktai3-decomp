"""Preserve the untouched UI parts and verify the actual composited English lettering."""
import os
from pathlib import Path
import unittest

from tools.assets import sprites
from tools.trans import bike_labels


class Type(unittest.TestCase):
    def test_raster(self):
        for font, rows, bits in ((bike_labels._FONT, 7, 5), (bike_labels._SMALL, 5, 3)):
            for glyph in font.values():
                self.assertEqual(len(glyph), rows)
                self.assertTrue(all(int(row, 32) < 1 << bits for row in glyph))
        with self.assertRaisesRegex(ValueError, "exceeds"):
            bike_labels._raster("RESULTS", 32, height=16)


ROM = Path(os.environ.get("BOKTAI3_ROM", Path(__file__).resolve().parents[2] / "baserom.gba"))


@unittest.skipUnless(ROM.is_file(), "needs baserom.gba")
class Graphics(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = ROM.read_bytes()
        cls.offset, cls.before = bike_labels._bank(cls.source)
        cls.image, cls.report = bike_labels.build(cls.source)
        cls.after = sprites.package(cls.image, 0x1289)

    def test_local(self):
        end = self.offset + len(self.before.data)
        self.assertEqual(self.source[:self.offset], self.image[:self.offset])
        self.assertEqual(self.source[end:], self.image[end:])
        self.assertEqual(list(self.before.frames()), list(self.after.frames()))
        self.assertEqual(self.before.offs, self.after.offs)
        self.assertEqual(self.before.ntiles, self.after.ntiles)
        with self.assertRaisesRegex(ValueError, "already edited"):
            bike_labels.build(self.image)

    def test_unedited_parts(self):
        edits = bike_labels._patterns(self.before)
        frames = list(self.before.frames())
        touched = set()
        for i, frame in enumerate(frames):
            for j, (before, after) in enumerate(zip(self.before.parts(frame), self.after.parts(frame))):
                self.assertEqual(before["palette"], after["palette"])
                self.assertEqual(before["x"], after["x"])
                self.assertEqual(before["w"], after["w"])
                self.assertLessEqual(after["y"]+after["h"], before["y"]+before["h"])
                if (i, j) in edits:
                    touched.add(i)
                else:
                    self.assertEqual(before, after)
                    self.assertEqual(bike_labels._original_rows(self.before, before),
                                     bike_labels._original_rows(self.after, after))
        self.assertEqual(sorted(touched), self.report["frames"])
        self.assertEqual(len(touched), 35)

    def test_results(self):
        # Read new OAM coordinates and tile runs, rather than assuming a
        # particular allocation. Dynamic digits start at x=208 on these rows.
        frames = list(self.after.frames())
        for i, x0, y0, w, caption in [
            (52, 88, 0, 64, "RESULTS"), (57, 104, 80, 96, "TIME BONUS"),
            (58, 104, 104, 96, "DODGE BONUS"), (59, 104, 136, 96, "TOTAL POINTS"),
        ]:
            bitmap = [bytearray(w) for _ in range(16)]
            for part in self.after.parts(frames[i]):
                left = part["x"] - x0
                self.assertGreaterEqual(left, 0)
                self.assertLessEqual(left + part["w"], w)
                self.assertEqual(part["y"], y0)
                for row, pixels in zip(bitmap, bike_labels._original_rows(self.after, part)):
                    row[left:left+part["w"]] = pixels
            self.assertEqual(bitmap, bike_labels._raster(caption, w, height=16,
                                                   align="center" if i == 52 else "left"))
