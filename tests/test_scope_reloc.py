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


class OwnedDataTests(unittest.TestCase):
    """Small synthetic ARM objects with explicit section symbols and addends."""

    def fixture(self, *, label="", target=1, stored=b"example\0", expected=None, links=(),
                symbol=0, addend=0, reltype=9, sections=None, data=b""):
        code = struct.pack("<I", addend)
        rel = struct.pack("<II", 0, target << 8 | 2)
        root = b"".join(struct.pack("<II", pos, i << 8 | kind) for pos, i, kind in links)
        obj = code + rel + stored + root + data
        secs = [{"name": "", "type": 0},
                {"name": ".text", "type": 1, "off": 0, "size": 4},
                {"name": ".rodata", "type": 1, "off": 12, "size": len(stored)},
                {"name": ".rel.text", "type": 9, "info": 1, "off": 4, "size": 8},
                {"name": ".rel.rodata", "type": reltype, "info": 2,
                 "off": 12 + len(stored), "size": len(root)},
                {"name": ".data", "type": 1, "off": len(obj) - len(data), "size": len(data)}]
        if not root:
            secs[4]["type"] = 0
        syms = [("target", 1, 1, 2), (label, symbol, 2, 3), ("symbol", 0, 0, 0),
                ("", 0, 5, 3), ("unknown", 0, 0, 0)]
        refs = {"symbol": (0x02001234,)}
        if sections is None:
            sections = {".rodata": (0x08240000, stored if expected is None else expected)}
        with patch.object(fast, "elf_sections", return_value=secs), \
                patch.object(fast, "elf_symbols", return_value=syms):
            self.used = set()
            b, _, _, missing = fast.place(obj, ("target",), refs, 0x08001000, sections, used=self.used)
        return struct.unpack("<I", b)[0], missing

    def test_string_pool_and_padding(self):
        for n in range(4):
            self.assertEqual(self.fixture(addend=2, expected=b"example\0" + bytes(n)), (0x08240002, []))
        for bad in (b"Example\0", b"example", b"example\0\x01", b"example\0" + bytes(4)):
            self.assertIn("owned .rodata differs from ROM or is incomplete", self.fixture(expected=bad)[1])
        self.assertIn("section 2", self.fixture(sections={})[1][0])
        self.assertEqual(self.fixture(target=2, expected=b"mismatch"), (0x02001234, []))
        self.assertEqual(self.used, set())

    def test_named_object_shadows_old_elf_address(self):
        self.assertEqual(self.fixture(label="symbol", symbol=2, addend=3), (0x08240005, []))
        self.assertEqual(self.fixture(sections={".rodata": (0x08242000, b"example\0")}),
                         (0x08242000, []))

    def test_arm_absolute_words_in_owned_table(self):
        raw = struct.pack("<III", 4, 2, 0)
        expected = struct.pack("<III", 0x02001238, 0x08240002, 0x08001001)
        links = [(0, 2, 2), (4, 1, 2), (8, 0, 2)]
        self.assertEqual(self.fixture(stored=raw, expected=expected, links=links), (0x08240000, []))
        self.assertTrue(self.fixture(stored=raw, expected=raw, links=links)[1])
        for bad in ([(0, 4, 2)], [(0, 1, 42)], [(10, 1, 2)]):
            self.assertTrue(self.fixture(stored=raw, links=bad)[1])
        self.assertTrue(self.fixture(stored=raw, links=links, reltype=4)[1])

    def test_verify_reachable_sections_only(self):
        spans = {".rodata": (0x08240000, struct.pack("<I", 0x08600000)),
                 ".data": (0x08600000, b"data")}
        kw = dict(sections=spans, stored=bytes(4), links=[(0, 3, 2)])
        self.assertEqual(self.fixture(**kw, data=b"data"), (0x08240000, []))
        self.assertEqual(self.used, {".rodata", ".data"})
        self.assertIn("owned .data differs from ROM or is incomplete", self.fixture(**kw, data=b"edit")[1])


class SectionOwnerTests(unittest.TestCase):
    def test_copy_requires_unique_owner_and_current_table(self):
        from pathlib import Path
        import tempfile

        from tools.matchsearch.evaluator import _load_scope
        scope, _ = _load_scope(Path(__file__).resolve().parents[1])
        rom = b"0123456789"
        with tempfile.TemporaryDirectory() as root, \
                patch.object(scope, "ROOT", root), patch.object(scope.check, "ROOT", root):
            table = Path(root, "symbols", "c_rodata.csv")
            table.parent.mkdir()
            table.write_text("start,end,unit\n08000002,08000006,src/first/Target.c\n")
            self.assertEqual(scope.owned_sections("build/draft.c", "Target", rom),
                             {".rodata": (0x08000002, b"2345")})
            self.assertEqual(scope.owned_sections("src/other/Target.c", "Target", rom), {})
            table.write_text(table.read_text() + "08000006,0800000A,src/other/Target.c\n")
            self.assertEqual(scope.owned_sections("build/draft.c", "Target", rom), {})
            self.assertEqual(scope.owned_sections("src/other/Target.c", "Target", rom),
                             {".rodata": (0x08000006, b"6789")})
            table.unlink()
            self.assertEqual(scope.owned_sections("src/first/Target.c", "Target", rom), {})
