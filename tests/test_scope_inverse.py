"""Reversals in scope inverse must have independent ROM and allocator evidence."""
import contextlib
from dataclasses import replace
import io
from pathlib import Path
from types import SimpleNamespace
import tempfile
import unittest

from tools.matchsearch.evaluator import _load_scope
from tools.scope import inverse as inv


Allocation = inv.Allocation


class Inverse(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.scope, _ = _load_scope(Path(__file__).resolve().parents[1])

    def test_tied_members_formals_and_actual_weights(self):
        lines = """inverse point f 4 8 30
inverse qty f 4 22 37 1
inverse qty f 4 22 22 1
inverse ref f 37 30 2 set
inverse ref f 37 31 3 use
inverse arg f 37 Polar speed 2 53 dir/a file.c
inverse arg f 37 Task owner 0 59 other.h
inverse arg other 37 Polar angle 0 65 caller.c
unrelated diagnostics
"""
        members, points, formals, refs = inv.bindings(lines.splitlines(True), "f")
        self.assertEqual(members, {37: (22, 1), 22: (22, 1)})
        self.assertEqual(formals[37], ["Polar.speed at a file.c:53", "Task.owner at other.h:59"])
        self.assertEqual(points[4], {8: 30})
        self.assertEqual(refs[37], [(30, 2, "set"), (31, 3, "use")])

    def test_half_open_local_ranges_do_not_conflict_at_shared_endpoint(self):
        a = Allocation(32, 0, 7, 58, 2413, block=1, start=2)
        b = Allocation(36, 1, 6, 48, 2500, block=1, start=60)
        self.assertFalse(a.overlaps(b, {}))
        self.assertTrue(a.overlaps(replace(b, start=59), {}))
        self.assertFalse(a.overlaps(replace(b, block=2, start=59), {}))
        # Removing one local insn from a gives 7/56, which only ties.
        self.assertEqual(inv.limits(a, b), {"add_refs": 1, "shorten": 2, "extend_other": 1})

    def test_floor_log2_jump_and_strict_threshold(self):
        a, b = Allocation(32, 5, 3, 9, 3333), Allocation(26, 4, 12, 40, 9000)
        self.assertEqual(inv.limits(a, b), {"add_refs": 2, "shorten": 6, "extend_other": 69})
        self.assertEqual(inv.limits(replace(a, live=8, priority=3750), b)["add_refs"], 1)
        self.assertEqual(inv.limits(replace(a, priority=5000), b), {})

    def test_contradiction_includes_matches_and_excludes_commuted_or_unbound_operands(self):
        def row(uid, rom, draft):
            return dict(uid=uid, rom=rom, draft=draft, rom_addr=str(uid))
        rows = [row(1, "cmp r4, #0", "cmp r4, #0"), row(2, "cmp r0, #0", "cmp r4, #0"),
                row(3, "adds r0, r1, r4", "adds r0, r4, r1"),
                row(4, "adds r5, r0, #0", "adds r4, r0, #0"),
                row(5, "cmp r7, #1", "cmp r4, #0"), row(6, "cmp r3, #0", "cmp r4, #0")]
        rtl = {n: "(reg:SI 123)" for n in (1, 2, 3, 5)}
        rtl[6] = "(set (reg:SI 123) (reg:SI 124))"
        operands = {}
        seen = inv.observations(self.scope, rows, rtl, {123: 4, 124: 4}, {123: 123, 124: 124}, operands)
        self.assertEqual(seen, {123: {4: [1], 0: [2]}})
        self.assertEqual(operands, {("1", 0): 123, ("2", 0): 123})

    def test_reject_non_unique_correspondences_across_programs(self):
        draft = {(1, 0): 1, (1, 1): 2, (5, 0): 1, (7, 0): 3, (8, 0): 4}
        exact = {(1, 0): 5, (1, 1): 9, (5, 0): 6, (7, 0): 6, (8, 0): 8}
        self.assertEqual(inv.correspondence(draft, exact), {2: 9, 4: 8})

    def test_weight_not_lifetime_or_number_of_events_explains_reversal(self):
        a, b = Allocation(32, 5, 3, 9, 3333), Allocation(26, 4, 12, 40, 9000)
        draft = SimpleNamespace(refs={32: [(48, 1, "set"), (63, 1, "use"), (93, 1, "use")]})
        exact = SimpleNamespace(values={27: Allocation(27, 4, 6, 8, 15000),
                                        26: Allocation(26, 5, 13, 40, 9750)},
                                refs={27: [(50, 2, "set"), (54, 2, "use"), (67, 2, "use")]})
        with contextlib.redirect_stdout(io.StringIO()):
            result = inv.explain_change(draft, exact, {32: 27, 26: 26}, a, b)
        self.assertEqual(result["sufficient"], ["refs"])
        self.assertEqual(result["changes"][0]["reason"], "reference weights")

    def test_single_eviction_requires_full_clique_free_register_and_strict_density(self):
        group = [Allocation(22, 4, 16, 169, 3786, rank=63, calls=2),
                 Allocation(119, 5, 4, 35, 2285, rank=71),
                 Allocation(121, 6, 3, 23, 1304, rank=77),
                 Allocation(122, 7, 3, 25, 1200, rank=78)]
        victim = Allocation(27, 12, 3, 116, 258, rank=81)
        values = {v.pseudo: v for v in group + [victim]}
        seen = {22: {5: [4]}, 119: {6: [216]}, 121: {7: [218]}, 122: {4: [219]}}
        clashes = {p: (set(values), {0, 1, 2, 3}) for p in values}

        def candidates(blocked=()):
            return list(inv.reservations(values, seen, clashes, blocked))

        self.assertEqual(candidates(), [(victim, group[-1], 4)])
        self.assertEqual(candidates({4}), [])
        for change in (dict(live=25), dict(calls=1), dict(rank=75), dict(hard=3)):
            values[27] = replace(victim, **change)
            self.assertEqual(candidates(), [])
        values[27] = victim
        clashes[27][0].remove(119)
        self.assertEqual(candidates(), [])
        clashes[27][0].add(119)
        clashes[119][0].remove(121)
        self.assertEqual(candidates(), [])

    def test_repairs_require_equal_length_and_no_collateral_changes(self):
        self.assertEqual(inv.repaired_bytes(b"abcd", b"xbzd", b"xyzd"), [0, 2])
        for after in (b"xbz", b"xbzd!", b"xbzz", b"xbwd", b"abcd"):
            self.assertEqual(inv.repaired_bytes(b"abcd", after, b"xyzd"), [])

    def test_two_partial_improvements_must_cover_different_bytes_and_owners(self):
        def trial(a, b, fixes, remain):
            return dict(kind="priority", contender=a, occupant=b,
                        result=dict(mismatch=remain, fixed=fixes))

        left = trial(41, 23, [0, 1, 3], 1)
        right = trial(150, 149, [7], 3)
        self.assertEqual(inv.complementary([left, right]), (left, right))
        # Counts also add up with an overlap, or two attempts at one owner.
        for invalid in (trial(150, 149, [3], 3), trial(150, 23, [7], 3),
                        trial(150, 149, [7], 4), trial(150, 149, [], 3)):
            self.assertIsNone(inv.complementary([left, invalid]))
        self.assertIsNone(inv.complementary([left, right, dict(kind="copy", result=dict(mismatch=0))]))

    def test_combined_priority_replay_requires_both_swaps_even_for_exact_bytes(self):
        swaps = [(Allocation(41, 7, 9, 99, 2727), Allocation(23, 6, 40, 335, 5970), 3244),
                 (Allocation(150, 1, 2, 2, 10000, 15), Allocation(149, 0, 4, 8, 10000, 15), 1)]
        records = {41: ("G", 4, 5971, 9, 99, 0, 6), 23: ("G", 5, 5970, 40, 335, 0, 7),
                   150: ("L", 15, 10001, 40, 42, 2, 0), 149: ("L", 15, 10000, 38, 46, 4, 1)}

        def compile_trial(src, func, env, plain):
            self.assertTrue(plain)
            Path(env["AGBCC_DUMPPRI"]).touch()
            return b"abcd", 0, []

        scope = SimpleNamespace(fast_compile=compile_trial, inventory=lambda: (None, None, {"f": 4}),
                                rom_name=lambda src, func: func, rom_bytes=lambda: b"abcd", off=int,
                                alloc_records=lambda wd, func: observed)
        with tempfile.TemporaryDirectory() as d:
            args = (scope, "a.c", "f", d, "AGBCC_PRI", "41:+3244,150:+1")
            observed = records
            proof = inv.replay(*args, swaps=swaps)
            self.assertEqual(proof["mismatch"], 0)
            self.assertEqual([s["hard"] for s in proof["swaps"]], [[6, 7], [0, 1]])
            for p, field, value in ((150, 2, 10000), (149, -1, 0), (41, 1, 6), (150, 1, 19)):
                observed = {**records, p: list(records[p])}
                observed[p][field] = value
                observed[p] = tuple(observed[p])
                self.assertNotIn("mismatch", inv.replay(*args, swaps=swaps))

    def test_marker_and_winning_density_without_eviction_do_not_confirm(self):
        def compile_trial(src, func, env, plain):
            self.assertTrue(plain)
            Path(env["AGBCC_DUMPPRI"]).write_text("T f 27 4\nK f 122 4 3 116 3 25 1\n" + extra)
            return b"abcd", 0, []
        scope = SimpleNamespace(fast_compile=compile_trial, inventory=lambda: (None, None, {"f": 4}),
                                rom_name=lambda src, func: func, rom_bytes=lambda: b"abcd", off=int,
                                dump_func=lambda wd, func: func, local_takeovers=self.scope.local_takeovers)
        with tempfile.TemporaryDirectory() as d:
            args = (scope, "a.c", "f", d, "AGBCC_TRYLOCAL", "27:4:f", (27, 122, 4))
            for extra in ("", "E f 122 28 4\n"):
                self.assertNotIn("mismatch", inv.replay(*args))
            extra = "E f 122 27 4\n"
            proof = inv.replay(*args)
            self.assertEqual(proof["mismatch"], 0)
            self.assertEqual(proof["comparison"], (3, 116, 3, 25))

    def test_ram_sums_report_ambiguity_and_stay_in_ewram(self):
        starts = {0x02000714, 0x0203B000, 0x01FF0000, 0x0204B714}
        self.assertEqual(inv.address_pairs(0x0403B714, starts), [(0x02000714, 0x0203B000)])
        self.assertEqual(len(inv.address_pairs(0x0403B714, starts | {0x02000000, 0x0203B714})), 2)

    def test_only_new_physical_copy_feeding_same_destructive_add(self):
        rtl = {15: "(set (reg:SI 27) (plus:SI (reg/v:SI 23) (const_int 212)))"}
        rows = [(187, "insn", "(set (reg:SI 0 r0) (reg/v:SI 6 r6))"),
                (15, "insn", "(set (reg:SI 0 r0) (plus:SI (reg:SI 0 r0) (const_int 212)))")]
        hard = {27: 0, 23: 6}
        self.assertEqual(list(inv.reload_adds(rtl, rows, hard)), [(15, 187, 27, 23, 212)])
        self.assertEqual(list(inv.reload_adds(rtl, rows, {27: 0, 23: 1})), [])
        self.assertEqual(list(inv.reload_adds({**rtl, 187: rows[0][2]}, rows, hard)), [])
        self.assertEqual(list(inv.reload_adds({**rtl, 16: rtl[15]}, rows, hard)), [])
        self.assertEqual(list(inv.reload_adds({15: rtl[15].replace("212", "210")}, rows, hard)), [])

    def test_local_copy_must_extend_only_losing_occupant(self):
        a = Allocation(36, 5, 7, 58, 2413, block=0, start=36)
        b = Allocation(24, 4, 6, 48, 2500, block=0, start=4)
        draft = SimpleNamespace(owners={27: 27, 23: 23, 26: 26, 40: 40, 42: 24},
                                points={0: {6: 15, 14: 23, 46: 56}})
        self.assertEqual(inv.earlier_copy(draft, a, b, 15, 27, 23), (24, 6, 50))
        self.assertEqual(inv.earlier_copy(draft, a, b, 23, 26, 23), (24, 6, 50))
        self.assertIsNone(inv.earlier_copy(draft, a, b, 56, 40, 23))
        self.assertIsNone(inv.earlier_copy(draft, a, b, 15, 42, 23))
        self.assertIsNone(inv.earlier_copy(draft, replace(a, priority=2400), b, 15, 27, 23))

    def test_global_copy_changes_both_refs_and_live_on_own_definition(self):
        a, b = Allocation(122, 7, 3, 25, 1200), Allocation(22, 4, 16, 169, 3786)
        draft = SimpleNamespace(owners={122: 122, 114: 114}, refs={122: [(219, 1, "set")]})
        self.assertEqual(inv.earlier_copy(draft, a, b, 219, 122, 114), (122, 5, 26))
        self.assertIsNone(inv.earlier_copy(draft, a, replace(b, priority=3846), 219, 122, 114))
        self.assertIsNone(inv.earlier_copy(draft, a, b, 220, 122, 114))
        draft.refs[122] = [(219, 2, "set")]
        self.assertIsNone(inv.earlier_copy(draft, a, b, 219, 122, 114))

    def test_copy_replay_requires_insertion_and_actual_span(self):
        marker = "Q f 27 23 212"

        def compile_trial(src, func, env, plain):
            Path(env["AGBCC_DUMPPRI"]).write_text(record + "\nL f 0 24 0 2400 4 54 6 0 5 projection\n")
            return b"abcd", 0, []

        scope = SimpleNamespace(fast_compile=compile_trial, inventory=lambda: (None, None, {"f": 4}),
                                rom_name=lambda src, func: func, rom_bytes=lambda: b"abcd", off=int,
                                alloc_records=self.scope.alloc_records)
        with tempfile.TemporaryDirectory() as d:
            args = (scope, "a.c", "f", d, "AGBCC_TRYCOPY", "27:23:212:f")
            record = "Q other 27 23 212"
            self.assertNotIn("mismatch", inv.replay(*args, copy=(marker, (24, 6, 50))))
            record = marker
            self.assertNotIn("mismatch", inv.replay(*args, copy=(marker, (24, 6, 48))))
            self.assertEqual(inv.replay(*args, copy=(marker, (24, 6, 50)))["mismatch"], 0)

    def test_constant_argument_requires_one_complete_unambiguous_call_setup(self):
        r0 = "(set (reg:SI 0 r0) (reg/v:SI 27))"
        r1 = "(set (reg:SI 1 r1) (reg:SI 31))"
        imm1 = "(set (reg:SI 1 r1) (const_int 16))"
        imm2 = "(set (reg:SI 2 r2) (const_int 0))"
        call = '(set (reg:SI 0 r0) (call (mem:SI (symbol_ref:SI ("Foo")) 0) (const_int 0)))'

        def results(*rows):
            return list(inv.constant_args(dict(enumerate(rows, 15))))

        self.assertEqual(results(r0, imm1, call), [(16, 15, 27, 1, 16)])
        self.assertEqual(results(r0, r1, imm2, call), [(17, 15, 31, 2, 0)])
        self.assertFalse(results(r0, imm1, call, r0, imm1, call))
        self.assertFalse(results(r0, imm2, call))
        self.assertFalse(results(r0, imm1, r1, call))
        self.assertFalse(results(r0, r1, call))
        self.assertFalse(results(r0, imm1))

    def test_argument_copy_counts_at_start_of_setup(self):
        a = Allocation(36, 5, 7, 58, 2413, block=0, start=36)
        b = Allocation(24, 4, 6, 48, 2500, block=0, start=4)
        points = {0: {4: 13, 8: 17, 10: 19, 58: 68, 60: 70, 62: 72}}
        self.assertEqual(inv.earlier_local(points, a, b, 17), (24, 6, 50))
        self.assertIsNone(inv.earlier_local(points, a, b, 13))
        self.assertIsNone(inv.earlier_local(points, a, b, 68))
        self.assertIsNone(inv.earlier_local(points, replace(a, block=None), b, 17))

    def test_three_quantities_adjacent_tie_limits_and_independent_spans(self):
        a = Allocation(99, 1, 3, 10, 3000, block=20, start=2)
        b = Allocation(102, 0, 2, 2, 10000, block=20, start=6)
        c = Allocation(103, 0, 4, 6, 13333, block=20, start=8)
        self.assertEqual(inv.tie_limits(a, 7000), {"refs": 2, "insns": -4})
        self.assertEqual(inv.tie_limits(c, -3333), {"refs": -1, "insns": 1})
        qtys = {0: (99, 3000, "-", 0), 1: (102, 10000, "-", 0), 2: (103, 13333, "-", 0)}
        values = {99: a, 102: b, 103: c}
        seen = {99: {0: [1]}, 102: {1: [2]}, 103: {1: [3]}}
        self.assertTrue(inv.three_way(qtys, values, seen))
        self.assertFalse(inv.three_way(qtys, {**values, 103: replace(c, start=7)}, seen))
        self.assertFalse(inv.three_way(qtys, values, {**seen, 99: {0: [1], 1: [2]}}))
        self.assertFalse(inv.three_way(qtys, {99: a, 102: b}, seen))

    def test_repeated_high_moves_do_not_assign_an_ambiguous_middle_use(self):
        rows = [
            dict(rom_addr="38", rom="mov sb, r1", draft=None),
            dict(rom_addr=None, rom=None, draft="mov r8, r1", uid=1576),
            dict(rom_addr=None, rom=None, draft="add r8, r0", uid=1453),
            dict(rom_addr="358", rom="add sb, r0", draft="add sb, r0", uid=1455),
            dict(rom_addr="35a", rom="add r8, r0", draft=None),
        ]
        paired = list(inv.high_pairs(rows))
        self.assertEqual(paired, [dict(rom_addr="38", rom="mov sb, r1", draft="mov r8, r1", uid=1576)])
        self.assertNotIn("uid", rows[0])  # preserve the baseline diff

    def test_high_moves_require_the_immediate_producer_or_identical_consumer(self):
        rtl = {51: "(set (reg/v:SI 27) (plus:SI (reg/v:SI 24) (const_int 100)))",
               850: "(set (reg:SI 457) (zero_extend:SI (mem:QI (reg/v:SI 28) 0)))"}
        greg = [(51, "insn", "(set (reg:SI 1 r1) (plus:SI (reg:SI 1 r1) (reg/v:SI 6 r6)))"),
                (1576, "insn", "(set (reg/v:SI 8 r8) (reg:SI 1 r1))"),
                (1681, "insn", "(set (reg:SI 1 r1) (reg/v:SI 9 r9))"),
                (850, "insn", "(set (reg:SI 0 r0) (zero_extend:SI (mem:QI (reg:SI 1 r1) 0)))")]
        hard = {27: 8, 28: 9, 457: 0}
        owners = {27: 27, 28: 28}
        moves = inv.high_transfers(self.scope, rtl, greg, hard, owners)
        self.assertEqual(moves, {1576: (8, 27, 51), 1681: (9, 28, 850)})
        self.assertFalse(inv.high_transfers(self.scope, rtl, greg[1:-1], hard, owners))
        self.assertFalse(inv.high_transfers(self.scope, rtl, greg, {27: 9, 28: 8}, owners))
        bad = {**rtl, 850: rtl[850].replace("zero_extend", "sign_extend")}
        self.assertNotIn(1681, inv.high_transfers(self.scope, bad, greg, hard, owners))
        rows = [dict(rom_addr="38", rom="mov sb, r1", draft=None),
                dict(rom_addr=None, rom=None, draft="mov r8, r1", uid=1576),
                dict(rom_addr="210", rom="mov r1, r8", draft=None),
                dict(rom_addr=None, rom=None, draft="mov r1, sb", uid=1681)]
        seen = inv.observations(self.scope, rows, rtl, hard, owners, {}, moves)
        self.assertEqual(seen, {27: {9: [1576]}, 28: {8: [1681]}})
