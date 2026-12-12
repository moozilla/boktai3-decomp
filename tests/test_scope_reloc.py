"""Target placement must not resolve private data references of other functions."""
import struct
import unittest
from unittest.mock import patch

from tools.scope import fast


class PlaceTests(unittest.TestCase):
    def place(self, *relocs, own=("target",)):
        # .text consists of three functions, four bytes each. A section
        # reference is deliberately impossible to place in this object.
        code = b"\0" * 12
        obj = code + b"".join(struct.pack("<II", off, idx << 8 | typ)
                              for off, idx, typ in relocs)
        secs = [{"name": "", "type": 0}, {"name": ".text", "type": 1, "off": 0, "size": len(code)},
                {"name": ".rodata", "type": 1},
                {"name": ".rel.text", "type": 9, "info": 1, "off": len(code), "size": len(obj) - len(code)}]
        syms = [("before", 1, 1, 2), ("target", 5, 1, 2), ("after", 9, 1, 2),
                ("", 0, 2, 3), ("table", 0, 0, 0), ("", 0, 1, 3)]
        with patch.object(fast, "elf_sections", return_value=secs), \
                patch.object(fast, "elf_symbols", return_value=syms):
            code, _, _, missing = fast.place(obj, own, {"table": (0x2001234,)}, 0x8000004)
            return code, missing

    def test_ignores_neighbours_but_places_current_literal(self):
        code, missing = self.place((0, 3, 2), (4, 4, 2), (8, 3, 2))
        self.assertEqual(missing, [])
        self.assertEqual(code, struct.pack("<I", 0x2001234))

    def test_unnamed_data_in_target_still_fails(self):
        self.assertEqual(self.place((4, 3, 2))[1], ["section 2 at .text+0x4"])

    def test_named_group_includes_relocations_in_second_function(self):
        code, missing = self.place((4, 5, 2), (8, 4, 2), own=("target", "after"))
        self.assertEqual(missing, [])
        self.assertEqual(code, struct.pack("<II", 0x8000000, 0x2001234))

    def test_crossing_relocations_fail_closed(self):
        for off in (2, 6):
            self.assertIn("crosses function boundary", self.place((off, 4, 10))[1][0])
        self.assertEqual(self.place((2, 3, 102), (6, 5, 103))[1], [])

    def test_unknown_relocation_in_target_still_fails(self):
        self.assertEqual(self.place((0, 4, 77), (4, 4, 77))[1], ["reloc type 77"])
