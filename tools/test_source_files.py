"""tools/source_files.py on a small synthetic ROM layout."""
import unittest

from source_files import Item, Unit, build_model, findings, set_owned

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


if __name__ == "__main__":
    unittest.main()
