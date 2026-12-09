import math
import re
import struct
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from datafmt import math_lookup, to_bytes


class MathLookups(unittest.TestCase):
    def test_sine_source_reproduces_original_angle_convention(self):
        start, count = 0x086149C4, 320
        source = (ROOT / "data" / "math" / "sine.csv").read_text()
        values = [int(4096 * math.sin(math.tau * i / 256)) for i in range(count)]
        expected = struct.pack(f"<{count}h", *values)
        items = math_lookup.encode(source, start, start + len(expected))
        self.assertTrue(all(not pointer for _, _, pointer in items))
        self.assertEqual(to_bytes(items), expected)

    def test_atan_table_in_c_reproduces_original_angle_convention(self):
        # Math_Atan2.c owns the table (.rodata 08614C44) since the datafmt block went.
        text = (ROOT / "src" / "engine" / "video" / "anim" / "Math_Atan2.c").read_text()
        body = re.search(r"sAtan2Table\[\]\s*=\s*\{(.*?)\};", text, re.S).group(1)
        values = [int(v, 0) for v in re.findall(r"0x[0-9A-Fa-f]+|\d+", body)]
        count = 257
        self.assertEqual(values[:count], [int(128 * math.atan(i / 256) / math.pi) for i in range(count)])
        self.assertTrue(all(v == 0 for v in values[count:]))

    def test_lun_rates_roundtrip_as_unsigned_words(self):
        start = 0x08605E48
        bank = struct.pack("<8I", 0, 1, 127, 256, 65535, 65536, 0x80000000, 0xFFFFFFFF)
        end = start + len(bank)
        rom = bytes(start - math_lookup.ROM_BASE) + bank
        source = math_lookup.decode(rom, start, end, {})
        self.assertEqual(source.splitlines()[0], "phase,rate")
        self.assertEqual(to_bytes(math_lookup.encode(source, start, end)), bank)

    def test_unsigned_effect_bank_roundtrips_and_rejects_bad_indices(self):
        start = 0x086141BC
        bank = struct.pack("<1024H", *range(65535, 65535 - 1024, -1))
        end = start + len(bank)
        rom = bytes(start - math_lookup.ROM_BASE) + bank
        source = math_lookup.decode(rom, start, end, {})
        self.assertEqual(to_bytes(math_lookup.encode(source, start, end)), bank)
        for invalid in [source.replace("0,65535", "1,65535"), source.replace("0,65535", "0,-1"),
                        source.rsplit("\n", 2)[0]]:
            with self.assertRaises(ValueError):
                math_lookup.encode(invalid, start, end)
