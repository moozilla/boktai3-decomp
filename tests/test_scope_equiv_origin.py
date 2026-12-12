"""ROM-side evidence for a constant whose Thumb uses no longer align."""
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest

from tools.scope import equiv_origin as eo, inverse, layout_probe


class ConstantOrigin(unittest.TestCase):
    def setUp(self):
        self.scope = SimpleNamespace(
            live_lengths=lambda wd, stage: {"flow": {23: 149}, "lreg": {34: 42}}[stage],
            equiv_constants=lambda wd: [(23, 63, 0x203B400, "table")],
            equiv_sets=lambda wd, p: 1,
            reg_nums=lambda line: {"mov sb, r5": [9, 5], "mov sl, r5": [10, 5]}[line],
        )
        self.draft = SimpleNamespace(
            wd="",
            rows=[{"rom": "adds r6, r5, #0"}, {"uid": 63, "draft": "mov sb, r5"}],
            values={23: inverse.Allocation(23, 9, 11, 298, 1107, rank=86, calls=5),
                    61: inverse.Allocation(61, 6, 11, 290, 1137, rank=85, calls=5),
                    34: inverse.Allocation(34, 6, 3, 34, 882, block=0, start=12)},
            seen={},
        )
        self.conflicts = {23: ({61}, {6})}

    def choices(self):
        return list(eo.predict(self.scope, self.draft, self.conflicts, inverse.priority))

    def test_use_post_equivalence_life_for_local_density(self):
        a, b, uid, _, span, pri, blocked = self.choices()[0]
        self.assertEqual((a.pseudo, b.pseudo, uid, span, pri, blocked), (23, 61, 63, 149, 2214, True))
        self.scope.live_lengths = lambda wd, stage: {23: 149, 34: 34}
        self.assertFalse(self.choices())

    def test_wrong_copy_or_contradictory_dest(self):
        self.draft.rows[0]["rom"] = "adds r6, r4, #0"
        self.assertFalse(self.choices())
        self.draft.rows[0]["rom"] = "adds r6, r5, #0"
        self.draft.seen[23] = {7: [11]}
        self.assertFalse(self.choices())

    def test_reload_needs_matching_literal_and_temporary(self):
        load = {"rom": "ldr r6, =0x203B400", "draft": "ldr r5, =0x203B400"}
        self.draft.rows[0] = load
        self.assertTrue(self.choices())
        for spelling in ("ldr r4, =0x203B400", "ldr r5, =0x203B402", "movs r5, #0"):
            load["draft"] = spelling
            self.assertFalse(self.choices())

    def test_two_low_destinations_need_an_aligned_use(self):
        rows = [{"rom": "ldr r5, =0x203B400", "draft": "ldr r6, =0x203B400"}]
        self.assertEqual(eo.destination(self.scope, rows, 63, 0x203B400, 6, {5: [39]}), 5)
        self.assertIsNone(eo.destination(self.scope, rows, 63, 0x203B400, 6, {}))
        self.assertIsNone(eo.destination(self.scope, rows, 63, 0x203B400, 6, {4: [39]}))

    def test_conflict_and_single_doubling_required(self):
        self.conflicts = {}
        self.assertFalse(self.choices())
        self.conflicts = {23: ({61}, set())}
        self.assertTrue(self.choices())
        self.scope.equiv_sets = lambda wd, p: 2
        self.assertFalse(self.choices())

    def test_replay_checks_actual_placement_and_all_stats(self):
        a = self.draft.values[23]
        record = ("G", 83, 2214, 11, 149, 5, 6)
        self.assertTrue(eo.confirmed(record, a, 6, 149, 2214))
        for index in (0, 2, 3, 4, 5, 6):
            other = record[:index] + (-1,) + record[index + 1:]
            self.assertFalse(eo.confirmed(other, a, 6, 149, 2214))


class RepeatedLoads(unittest.TestCase):
    def setUp(self):
        self.scope = SimpleNamespace(
            live_lengths=lambda wd, stage: {43: 114},
            equiv_constants=lambda wd: [(43, 66, 0x203B400, "table")],
            equiv_sets=lambda wd, p: 1,
            register_words=lambda rtl: [(43, 0)] if "reg:SI 43)" in rtl else [],
        )
        self.draft = SimpleNamespace(
            wd="",
            rows=[{"rom": "ldr r7, =0x203B400"},
                  {"draft": "ldr r1, =0x203B400"},
                  {"uid": 80, "draft": "adds r0, r0, r1", "rom": "adds r0, r0, r7"},
                  {"draft": "ldr r2, =0x203B400"},
                  {"uid": 129, "draft": "adds r0, r0, r2", "rom": "adds r0, r0, r7"}],
            rtl={u: "(plus:SI (reg:SI 53) (reg:SI 43))" for u in (80, 129)},
            unplaced={43: inverse.Allocation(43, -1, 7, 228, 614, rank=50, calls=5)},
            values={22: inverse.Allocation(22, 7, 7, 140, 1000, rank=49, calls=5)},
        )
        self.conflicts = {43: ({22}, {0, 1, 2, 3, 4, 5, 6})}

    def choices(self):
        return list(eo.predict_spills(self.scope, self.draft, self.conflicts, inverse.priority))

    def test_temporary_can_change_but_every_use_must_agree(self):
        ((a, b, _, _, span, high, blocked), witnesses), = self.choices()
        self.assertEqual((a.pseudo, b.hard, span, high, blocked), (43, 7, 114, 1228, False))
        self.assertEqual(witnesses, [80, 129])
        self.draft.rows[-1]["rom"] = "adds r0, r0, r6"
        self.assertFalse(self.choices())

    def test_no_guess_from_spelling_or_only_one_load(self):
        self.draft.rtl[129] = "(plus:SI (reg:SI 53) (reg:SI 44))"
        self.assertFalse(self.choices())
        del self.draft.rows[-2:]
        self.assertFalse(self.choices())

    def test_reject_wrong_temporary_or_second_rom_definition(self):
        self.draft.rows[1]["draft"] = "ldr r3, =0x203B400"
        self.assertFalse(self.choices())
        self.draft.rows[1]["draft"] = "ldr r1, =0x203B400"
        self.draft.rows.append({"rom": "ldr r7, =0x203B400"})
        self.assertFalse(self.choices())

    def test_no_prediction_with_local_conflict_or_insufficient_priority(self):
        self.conflicts[43][1].add(7)
        self.assertFalse(self.choices())
        self.conflicts[43][1].remove(7)
        self.draft.values[22] = inverse.Allocation(22, 7, 7, 100, 1400, rank=49, calls=5)
        self.assertFalse(self.choices())


class TypedLayout(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        header = self.root / "include/engine/ewram_layout.h"
        header.parent.mkdir(parents=True)
        header.touch()
        self.original = self.root / "source.c"
        self.line = "    const u16 *table = gRandomTable;\n"
        self.original.write_text(self.line)
        self.address = 0x0203B400
        self.draft = SimpleNamespace(wd=self.root, source=str(self.original))
        self.scope = SimpleNamespace(
            ROOT=self.root,
            equiv_constants=lambda wd, early=False: [(43, 66, self.address, 'symbol_ref:SI ("gRandomTable")')],
            source_statement=lambda wd, src, uid: (None, ""),
            elf_syms=lambda: {"gRandomTable": (self.address, "OBJECT")},
            live_lengths=lambda wd, stage: {43: 114 if stage == "flow" else 228},
            fast_compile=self.compile_draft,
            inventory=lambda: (None, None, {"Test": 4}),
            rom_name=lambda src, func: func,
            rom_bytes=lambda: b"goal",
            off=lambda addr: 0,
        )

    def compile_draft(self, path, func, env, plain):
        self.assertTrue(plain)
        self.assertFalse(env)
        text = Path(path).read_text()
        if "return (unsigned long)" in text:
            return b"load" + self.address.to_bytes(4, "little"), 8, [(4, 8)]
        return (b"goal" if "EWRAM_TABLES->randomTable" in text else b"miss"), 8, []

    def check(self):
        return layout_probe.diagnose(self.scope, self.draft, "Test")

    def test_check_typed_initializer_without_editing_source(self):
        result = self.check()
        self.assertEqual(result["source_check"], "MATCH")
        self.assertFalse(result["literal_exact"])
        self.assertEqual(result["lengths"], [(43, 66, 114, 228)])
        self.assertEqual(self.original.read_text(), self.line)
        self.assertEqual({p.name for p in self.root.iterdir()}, {"include", "source.c"})

    def test_reject_duplicate_offset_or_indirect_expression(self):
        for text in (self.line * 2, "table = gRandomTable + 1;", "x.table = gRandomTable;",
                     "table = get(gRandomTable);", "#define table gRandomTable"):
            self.original.write_text(text)
            self.assertIsNone(self.check(), text)

    def test_only_a_supported_array_with_an_equivalence(self):
        self.scope.equiv_constants = lambda wd, early=False: []
        self.assertIsNone(self.check())
        entry = "struct ResourceRegistryEntry *p = gResourceRegistryEntries;"
        self.assertEqual(layout_probe.assignment(entry, {"gResourceRegistryEntries"})[2],
                         "EWRAM_TABLES->resources")
        self.assertIsNone(layout_probe.assignment(entry + "\n" + self.line, set(layout_probe.VIEWS)))

    def test_repeated_names_need_one_exact_declaration_line(self):
        source = self.line + "    do_something();\n" + self.line
        self.original.write_text(source)
        self.scope.source_statement = lambda wd, src, uid: ("3 (inlined.h)", self.line)
        self.assertIsNone(self.check())
        self.scope.source_statement = lambda wd, src, uid: ("2", "do_something();")
        self.assertIsNone(self.check())
        self.scope.source_statement = lambda wd, src, uid: ("3", self.line)
        self.assertEqual(self.check()["line"], 3)
        self.assertEqual(self.original.read_text(), source)
        self.assertIsNone(layout_probe.assignment(source, {"gRandomTable"}, {"gRandomTable": {1, 3}}))

    def test_early_note_can_disappear_after_an_increment(self):
        records = self.scope.equiv_constants
        self.scope.equiv_constants = lambda wd, early=False: records(wd) if early else []
        self.assertEqual(self.check()["early_only"], [43])
        self.scope.live_lengths = lambda wd, stage: {43: 114}
        self.assertIsNone(self.check())

    def test_reject_a_different_address_or_instruction_bytes_mistaken_for_data(self):
        for code in [(b"load" + (self.address + 4).to_bytes(4, "little"), 8, [(4, 8)]),
                     (b"load" + self.address.to_bytes(4, "little"), 8, []),
                     (b"load" + self.address.to_bytes(4, "little"), 8, None), None]:
            self.scope.fast_compile = lambda *args, **kw: code
            self.assertIsNone(self.check())

    def test_no_proposal_if_adding_the_header_changes_the_control(self):
        def compile_code(path, *args, **kwargs):
            if Path(path).read_text() == layout_probe.HEADER + self.line:
                return b"goal", 8, []
            return self.compile_draft(path, *args, **kwargs)
        self.scope.fast_compile = compile_code
        self.assertIsNone(self.check())

    def test_needs_an_exact_whole_function_and_a_measured_doubling(self):
        self.scope.rom_bytes = lambda: b"goad"
        self.assertIsNone(self.check())
        self.scope.rom_bytes = lambda: b"goal"
        self.scope.live_lengths = lambda wd, stage: {43: 114}
        self.assertIsNone(self.check())


if __name__ == "__main__":
    unittest.main()
