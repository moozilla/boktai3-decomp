"""tools/source_files.py on a small synthetic ROM layout."""
import unittest

from source_files import (Item, LineCall, Unit, build_model, call_lines, extra_padding, findings,
                          line_findings, set_owned, twin_families)

RO = 0x0824E000  # .rodata
DA = 0x08606000  # .data


def model(units, items, owned=()):
    """UNITS: {path: [function address...]}; ITEMS: Item list."""
    funcs = [(f"F_{a:X}", a) for fs in units.values() for a in fs]
    m = build_model([Unit(p, sorted(fs)) for p, fs in units.items()], funcs, items)
    index = {u.path: u.index for u in m.units}
    set_owned(m, [(s, e, index[p]) for s, e, p in owned])
    return m


def kinds(m):
    return [(f.kind, m.name(f.lo), m.name(f.hi), f.count) for f in findings(m)]


class SourceFilesTests(unittest.TestCase):
    def test_shared_literal_is_one_file(self):
        m = model({"src/a.c": [0x100], "src/b.c": [0x110], "src/c.c": [0x120]},
                  [Item(RO, "name", {0x100, 0x120}, "x.c")])
        self.assertEqual(kinds(m), [("one file", "F_100", "F_120", 0)])

    def test_copy_inside_one_unit_is_a_split(self):
        # "a.c" names functions 0x100 and 0x120 of one unit; an eneexin.h copy, then "b.c"
        # names 0x130 of the same unit: a file starts at 0x110..0x130, after 0x120.
        m = model({"src/ab.c": [0x100, 0x110, 0x120, 0x130, 0x140]},
                  [Item(RO, "name", {0x100, 0x120}, "a.c"),
                   Item(RO + 8, "copy", set(), "../system/eneexin.h"),
                   Item(RO + 0x1C, "name", {0x130}, "b.c")])
        found = [k for k in kinds(m) if k[0] != "one file (one unit)"]
        self.assertEqual(found, [("split", "F_120", "F_130", 1)])

    def test_name_change_without_copies_is_one_start(self):
        m = model({"src/a.c": [0x100], "src/b.c": [0x110]},
                  [Item(RO, "name", {0x100}, "a.c"), Item(RO + 4, "name", {0x110}, "b.c")])
        self.assertEqual(kinds(m), [("bound", "F_100", "F_110", 1)])

    def test_more_starts_than_functions_is_a_conflict(self):
        m = model({"src/a.c": [0x100], "src/b.c": [0x110]},
                  [Item(RO, "name", {0x100}, "a.c"),
                   Item(RO + 4, "copy", set(), "eneexin.h"),
                   Item(RO + 0x10, "copy", set(), "eneexin.h"),
                   Item(RO + 0x1C, "name", {0x110}, "b.c")])
        self.assertEqual([k[0] for k in kinds(m)], ["conflict"])

    def test_table_bounds_use_any_reader(self):
        # A table may be read from another file, so the start lies after its first reader.
        m = model({"src/a.c": [0x100, 0x110], "src/b.c": [0x120]},
                  [Item(RO, "ref", {0x100, 0x110}),
                   Item(RO + 8, "copy", set(), "eneexin.h"),
                   Item(RO + 0x14, "ref", {0x120})])
        self.assertEqual(kinds(m), [("bound", "F_100", "F_120", 1)])

    def test_order_inversion_and_owner_order(self):
        m = model({"src/a.c": [0x100], "src/b.c": [0x110]},
                  [Item(DA, "ref", {0x110}), Item(DA + 4, "ref", {0x100})],
                  owned=[(DA, DA + 4, "src/b.c"), (DA + 4, DA + 8, "src/a.c")])
        self.assertEqual(kinds(m), [("order", "F_100", "F_110", 0),
                                    ("owner order", "F_100", "F_110", 0)])

    def test_library_readers_are_left_out(self):
        m = model({"src/lib/m.c": [0x100], "src/b.c": [0x110]},
                  [Item(DA, "ref", {0x110}), Item(DA + 4, "ref", {0x100})])
        self.assertEqual(kinds(m), [])


def thumb_rom(code_at, halfwords, extra=()):
    """A ROM image up to .rodata's end with HALFWORDS at CODE_AT and (addr, bytes) EXTRA."""
    rom = bytearray(0x00250674)
    for k, h in enumerate(halfwords):
        at = code_at - 0x08000000 + 2 * k
        rom[at:at + 2] = h.to_bytes(2, "little")
    for addr, data in extra:
        rom[addr - 0x08000000:addr - 0x08000000 + len(data)] = data
    return bytes(rom)


def bl(at, target):
    off = (target - at - 4) >> 1
    return [0xF000 | (off >> 11) & 0x7FF, 0xF800 | off & 0x7FF]


class LineTests(unittest.TestCase):
    def test_call_lines_reads_name_and_line(self):
        # ldr r1, =name; movs r2, #0x92; lsls r2, r2, #1; bl G; bx lr; pool: the name string
        f = 0x08000100
        code = [0x4903, 0x2292, 0x0052] + bl(f + 6, 0x08000200) + [0x4770, 0, 0]
        rom = thumb_rom(f, code, [(f + 16, RO.to_bytes(4, "little")), (RO, b"boku.c\0\0")])
        calls = call_lines(rom, [("F", f), ("G", 0x08000200)], 0x08000210)
        self.assertEqual([(c.func, c.name, c.line) for c in calls], [(f, "boku.c", 0x124)])

    def test_branch_forgets_constants(self):
        f = 0x08000100
        code = [0x4903, 0x2292, 0xE000, 0x46C0] + bl(f + 8, 0x08000200) + [0x4770, 0]
        rom = thumb_rom(f, code, [(f + 16, RO.to_bytes(4, "little")), (RO, b"boku.c\0\0")])
        self.assertEqual(call_lines(rom, [("F", f), ("G", 0x08000200)], 0x08000210), [])

    def lines_model(self, units, calls):
        m = model(units, [])
        m.lines = calls
        return m

    def test_budget_split_inside_one_unit(self):
        # a.c lines 100 and 300 are 1600 bytes apart (8 bytes per line); with the margin a
        # line is at most 16 bytes. b.c line 50 at 0x2000 starts at or after 0x2000 - 49 * 16.
        units = {"src/a.c": [0x100, 0x800], "src/b.c": [0x1000, 0x1C00, 0x1D00, 0x1F00]}
        calls = [LineCall(0x100, 0x110, "a.c", 100), LineCall(0x800, 0x110 + 1600, "a.c", 300),
                 LineCall(0x1F00, 0x2000, "b.c", 50)]
        m = self.lines_model(units, calls)
        found = [(f.kind, m.name(f.lo), m.name(f.hi)) for f in line_findings(m, [])]
        self.assertIn(("line budget split", "F_1D00", "F_1F00"), found)
        self.assertIn(("line budget bound", "F_100", "F_100"), found)

    def test_falling_lines_are_reported(self):
        m = self.lines_model({"src/a.c": [0x100, 0x200]},
                             [LineCall(0x100, 0x110, "a.c", 300), LineCall(0x200, 0x210, "a.c", 20)])
        self.assertEqual([f.kind for f in line_findings(m, [])], ["line order"])


class OtherEvidenceTests(unittest.TestCase):
    def test_twins_compare_call_targets(self):
        a, b, c = 0x08000100, 0x08000120, 0x08000140

        def body(at, target):
            return [0xB500] + bl(at + 2, target) + [0xBD00, 0x2001, 0x4770]
        rom = thumb_rom(a, body(a, 0x08000300) + [0] * 10 + body(b, 0x08000300) + [0] * 10
                        + body(c, 0x08000304))
        self.assertEqual(twin_families(rom, [("A", a), ("B", b), ("C", c)], 0x08000160), [[a, b]])

    def test_padding_beyond_alignment(self):
        rom = thumb_rom(0x08000100, [0x4770, 0, 0, 0, 0x4770, 0, 0x4770])
        self.assertEqual(extra_padding(rom, [0x08000108, 0x0800010C]), [(0x08000108, 6)])


if __name__ == "__main__":
    unittest.main()
