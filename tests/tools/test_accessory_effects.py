"""Exercise the cartridge's accessory builder. No inventory or battle mocks."""
import os
from pathlib import Path
import random
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from assets import accessory_effects as effects, gear
import cart_probe

BASE = Path(os.environ.get("BOKTAI3_ROM", ROOT / "baserom.gba"))
RESULT = struct.Struct("<III6B3hII")


def decode(data):
    assert data[-4:] == bytes.fromhex("78563412"), "accessory test did not finish"
    for x in RESULT.iter_unpack(data[:-4]):
        yield dict(flags=[i for i in range(96) if x[i//32] & (1 << (i % 32))],
                   defenses=list(x[3:9]), stats=list(x[9:12]), collision=x[12], palette=x[13])


@unittest.skipUnless(BASE.is_file(), "needs local U33J ROM")
class AccessoryTests(unittest.TestCase):
    def test_effects(self):
        # Restore a real dormant operation in the second position, leaving
        # the first and all other records alone.
        edits = {"accessories": {"9": {"effects": [dict(kind=60, amount=2), dict(kind=86, amount=0)]}}}
        changed, _ = gear.apply(edits)
        expected = bytearray(BASE.read_bytes())
        expected[0xE61013] = 86
        self.assertEqual(changed, expected)
        catalog = effects.catalog(gear.describe()["source"]["accessories"])
        self.assertEqual(next(item["stock"] for item in catalog if item["kind"] == 86), [])
        for invalid in (47, 48, 69, 70, 85, 87, 88, 89, -1, 90, 300, None, True):
            edits["accessories"]["9"]["effects"][1]["kind"] = invalid
            with self.assertRaises(ValueError):
                gear.edited(edits)

    def test_full_set(self):
        source = gear.describe()["source"]["accessories"]
        fang = effects.outfit([9, None, None, None], source)
        self.assertEqual(fang["flags"], [16])
        full = effects.outfit([9, 25, 36, 46], source)
        self.assertEqual(full["flags"], [15, 41, 44, 47])
        self.assertEqual(full["defenses"], [4, 4, 8, 8, 8, 8])
        for ids in ([25, 9, 36, 46], [False, None, None, None], [0, 1], [0, 11, 27, 48]):
            with self.assertRaises(ValueError):
                effects.outfit(ids, source)

    @cart_probe.needs_probe
    def test_cartridge(self):
        # 0..89 in each position, with different amounts, then all 48 stock
        # entries. Each image also exercises 48 simultaneous outfits.
        bodies, expected = [], []
        rng = random.Random(86)
        stock = gear.describe()["source"]["accessories"]
        for start, second in ((0, False), (48, False), (0, True), (48, True), (None, None)):
            image = bytearray(BASE.read_bytes())
            address, stride, count = gear.TABLES["accessories"]
            source = gear.describe()["source"]["accessories"]
            if start is not None:
                for j in range(count):
                    k = (start+j) % 90
                    a, b = (0, k) if second else (k, 0)
                    off = address-0x08000000+j*stride
                    image[off+1:off+5] = bytes([a, 2, b, 3])
                    source[j]["effects"] = [dict(kind=a, amount=2), dict(kind=b, amount=3)]
            outfits = [list(ids) for ids in effects.SETS] + [[None]*4]
            while len(outfits) < 48:
                outfits.append([rng.choice([r["id"] for r in stock if r["slot"] == i]+[None])
                                for i in range(4)])
            image[0xE8A000:0xE8A0C0] = bytes(255 if n is None else n for ids in outfits for n in ids)
            expected.append([effects.calculate([r]) for r in source] +
                            [effects.outfit(ids, source) for ids in outfits])
            bodies.append(image)
        results = cart_probe.run("gear_flags.c", bodies, 96*RESULT.size+4)
        for i, data in enumerate(results):
            for j, actual in enumerate(decode(data)):
                with self.subTest(image=i, slot=j):
                    self.assertEqual(actual, {k: expected[i][j][k] for k in actual})


if __name__ == "__main__":
    unittest.main()
