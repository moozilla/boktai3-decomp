"""sprites.py anims: one row per requested animation, frames in key order, missing ones empty."""
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools' / 'assets'))

try:
    from PIL import Image
except ImportError:  # the system python has no Pillow; build/venv does
    Image = None

if Image is not None:
    import sprites


class FakePackage:
    """Three frames of different sizes; animation 0 shows frames 2, 0; animation 1 frame 1."""

    def frames(self):
        return [(4, 4), (6, 3), (8, 10)]

    def animations(self):
        return [{'keys': [(2, 3), (0, 5)]}, {'keys': [(1, 7)]}]

    def render(self, frame, pal):
        return Image.new('RGBA', frame, (255, 0, 0, 255))


@unittest.skipIf(Image is None, 'needs Pillow (build/venv)')
class AnimStripTests(unittest.TestCase):
    def test_one_row_per_animation_sized_by_largest_frame(self):
        im = sprites.anim_strips(FakePackage(), None, [0, 1], scale=1)
        cell_w, cell_h = 8 + 4, 10 + 14  # widest and tallest frame plus margins
        self.assertEqual(im.size, (40 + 2 * cell_w, 2 * cell_h))
        # animation 0's first key frame (frame 2, 8x10) is drawn first in row 0
        self.assertEqual(im.getpixel((40, 12)), (255, 0, 0, 255))
        # row 1 has a single 6x3 frame, the second column stays background
        self.assertEqual(im.getpixel((40 + cell_w, cell_h + 12))[:3], (40, 40, 60))

    def test_unknown_animation_gives_an_empty_row(self):
        im = sprites.anim_strips(FakePackage(), None, [5], scale=2)
        self.assertEqual(im.size, ((40 + 8 + 4) * 2, (8 + 14) * 2))  # minimum cell


if __name__ == '__main__':
    unittest.main()
