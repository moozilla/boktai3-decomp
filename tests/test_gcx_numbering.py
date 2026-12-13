"""`gcx.py dis` headers print the call id (`proc_N`), not the table slot.

Script_GetProcedure (0821ACDC) reads slot id - 1, so the body a call
`proc_2` runs sits in slot 1. A synthetic image (no ROM) checks that the
header names it `proc 2 (slot 1, ...)` and that selecting by id or by
`--slot` reaches the same body.
"""
import os
import struct
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools", "assets"))
import gcx  # noqa: E402


def synthetic_rom():
    """A ROM whose gcx image holds two procedures: slot 0 (flag 1) calls proc_9,
    slot 1 (call id 2, flag 3) calls proc_5."""
    blocks = bytes([0x03, 0x72, 0x09, 0x00, 0x03, 0x72, 0x05, 0x00])
    body = struct.pack("<I", len(blocks)) + blocks
    table = struct.pack("<3I", 1 << 24, 4 | 3 << 24, 0xFFFFFFFF)
    sections = struct.pack("<4I", 16, 16, 16, 16)
    image = struct.pack("<I", 0x1234) + table + sections + body
    o = gcx.IMAGE - gcx.ROM_BASE
    rom = bytearray(o) + image + bytes(64)
    return bytes(rom)


class GcxNumberingTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.img = gcx.Image(synthetic_rom())

    def test_header_is_call_id(self):
        lines = gcx.dis_lines(self.img, names=False)
        self.assertIn("proc 2 (slot 1, flag 3):", lines)
        i = lines.index("proc 2 (slot 1, flag 3):")
        self.assertEqual(lines[i + 1].strip(), "proc_5")
        self.assertEqual(lines[0], "proc 1 (slot 0, flag 1):")
        self.assertEqual(lines[1].strip(), "proc_9")

    def test_select_by_id(self):
        lines = gcx.dis_lines(self.img, [2], names=False)
        self.assertEqual([t.strip() for t in lines], ["proc 2 (slot 1, flag 3):", "proc_5"])

    def test_out_of_range_ids_skipped(self):
        self.assertEqual(gcx.dis_lines(self.img, [0, 3], names=False), [])

    def test_zero_directory_words(self):
        # Slot zero is a real definition. The next zero aliases it, and a
        # nonzero entry can point at an intentionally empty procedure.
        rom = bytearray(synthetic_rom())
        o = gcx.IMAGE - gcx.ROM_BASE
        rom[o + 4:o + 12] = struct.pack("<3I", 0, 0, 4)
        img = gcx.Image(rom)
        rom[img.body + 4:img.body + 6] = bytes([0x81, 0])
        self.assertEqual(img.proc_address(0), img.body)
        self.assertIsNone(img.proc_address(1))
        self.assertEqual(gcx.dis_lines(img, names=False), [
            "proc 1 (slot 0, flag 0):", "    proc_9", "proc 3 (slot 2, flag 0):"])

    def test_api_takes_slot(self):
        self.assertEqual(gcx.disassemble(self.img, 1), [(0, "proc_5")])


if __name__ == "__main__":
    unittest.main()
