"""Turn a screen into native tiles, then read it through the existing asset tools."""
from pathlib import Path
import os
import unittest

from tools.gclsubset import backdrops, project
from tools.gclsubset.test_sprites import resources
from tools.live_translation.tilemap import TileMap


BASE = Path(os.environ.get("BOKTAI3_ROM", project.ROOT / "baserom.gba"))


def panel(**kwargs):
    rows = ["1......."] * 8 + ["........"] * 152
    data = dict(name="stripe", id=0x7CD3, colors=["#212345"] * 15 + ["#faceda"],
                rows=[s + s[::-1] + "." * 224 for s in rows],
                banks=["01" + "0" * 28] + ["0" * 30] * 19)
    data.update(kwargs)
    return data


class Backdrops(unittest.TestCase):
    def test_reflection_and_palette(self):
        data, palette, report = backdrops._encode(panel())
        self.assertEqual(len(palette), 532)
        self.assertEqual(report["tiles"], 2)
        self.assertEqual(report["blocks"], 2)
        image = TileMap(data).render(0)
        self.assertEqual(image.size, (256, 256))
        for y in range(8):
            self.assertEqual(image.getpixel((0, y)), 1)
            self.assertEqual(image.getpixel((15, y)), 17)
            self.assertEqual(image.getpixel((8, y)), 16)
        self.assertEqual(image.getpixel((240, 160)), 0)
        self.assertEqual(palette[54:56], (31 | 25 << 5 | 27 << 10).to_bytes(2, "little"))

    def test_pack_rgb555(self):
        inks = [f"#{i*8:02x}8080" for i in range(30)]
        row = [inks[x // 8] for x in range(240)]
        grid = [row.copy() for _ in range(160)]
        grid[0][0] = None
        grid[0][1] = "#078484"  # Same hardware color as the first entry.
        panel = backdrops.from_pixels(0x7cd6, "evening", grid)
        self.assertEqual(panel, backdrops.from_pixels(0x7cd6, "evening", grid))
        self.assertEqual(len(panel["colors"]), 30)
        data, _, _ = backdrops._encode(panel)
        image = TileMap(data).render(0)
        self.assertEqual(image.getpixel((0, 0)) % 16, 0)
        for x in range(1, 240):
            bank, index = divmod(image.getpixel((x, 0)), 16)
            self.assertGreater(index, 0)
            self.assertEqual(panel["colors"][15*bank + index-1], row[x].upper())
        for i in range(16):
            grid[i // 8][i % 8] = inks[i]
        with self.assertRaisesRegex(ValueError, "tile 0, 0"):
            backdrops.from_pixels(23, "crowded", grid)

    def test_bounds(self):
        for bad in (dict(rows=["."] * 160), dict(id=False), dict(id=0), dict(id=65536),
                    dict(colors=["#212345"]), dict(colors=["#333333"] * 196),
                    dict(colors=["#FFFFFF"] * 15 + ["x"]), dict(banks=["D"*30]*20)):
            with self.subTest(field=next(iter(bad))), self.assertRaises(ValueError):
                backdrops._encode(panel(**bad))

    @unittest.skipUnless(BASE.is_file(), "needs the U33J cartridge")
    def test_pair_and_index(self):
        rom = project._bank().rom
        other = panel(name="second", id=0x7CD4)
        image, report = backdrops.rebuild([panel(), other])
        self.assertEqual(len(image), len(rom))
        self.assertLess(report["freeUsed"], 32768)
        for kind, prefix in ((backdrops.COLORS, b"\x01\0"), (backdrops.MAPS, b"MP")):
            table = resources(image, kind)
            self.assertEqual(table, sorted(table))
            old = resources(rom, kind)
            self.assertEqual([pair for pair in table if pair[0] not in (0x7CD3, 0x7CD4)], old)
            for key in (0x7CD3, 0x7CD4):
                i = dict(table)[key] - project.ROM
                self.assertEqual(image[i:i+2], prefix)
        for rows in ([panel(), panel()], [panel(id=0xA597)], [panel(id=0xF7ED)], []):
            with self.assertRaises(ValueError):
                backdrops.rebuild(rows)
        with self.assertRaisesRegex(ValueError, "space"):
            backdrops.rebuild([panel()], free_start=project.LIMIT - 4)
        with self.assertRaises(ValueError):
            backdrops.rebuild([panel()], rom=image, free_start=project.FREE + report["freeUsed"])


if __name__ == "__main__":
    unittest.main()
