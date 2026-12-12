"""Inliner substitution must reach the right PRE owner and produce the full target."""
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
from unittest.mock import Mock
import unittest

from tools.matchsearch.evaluator import _load_scope
from tools.scope import pre_fold as fold


def materialized(n, offset=500):
    return [(n, "insn", f"(set (reg:SI 34) (const_int {offset}))"),
            (n + 1, "insn", "(set (reg:SI 35) (plus:SI (reg/v:SI 23) (reg:SI 34)))")]


def inline(n, offset=500):
    return [(n, "insn", f"(set (reg:SI 36) (plus:SI (reg/v:SI 23) (const_int {offset})))")]


def sample():
    return [{"rom": "mov r8, r1", "rom_addr": "008", "tag": "-"},
            {"draft": "adds r2, r1, r2", "tag": "+", "uid": 2},
            {"rom": "mov r8, r2", "rom_addr": "010", "tag": "="},
            {"rom": "mov r1, r8", "rom_addr": "020", "tag": "="},
            {"rom": "ldr r0, [r1]", "rom_addr": "022", "tag": "~"},
            {"rom": "mov r8, r3", "rom_addr": "034", "tag": "-"}]


DUPLICATES = """void restore(struct Thing *t)
{
    if (t->condition) {
        t->flags = t->saved.flags;
        t->ticks = 0;
        handle(t);
    } else {
        t->flags = t->saved.flags;
        t->ticks = 0;
    }
}
"""

ACCESS = """struct Things { u32 flags; };
static inline u8 has(u32 mask, u32 *flags) {
    if (*flags & mask) return 1;
    return 0;
}
static inline u8 checks(struct Things *object, u32 mask) {
    if (object->flags & mask) return 1;
    return 0;
}
void work(struct Things *t) {}
"""


class FoldAddresses(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.scope, _ = _load_scope(Path(__file__).resolve().parents[1])

    def test_must_be_same_large_displacement_at_least_twice(self):
        value, add = materialized(1)
        same = inline(8)
        self.assertEqual(fold.addresses([value, add] + same), {
            (23, 500): [fold.Address(2, 35, 34), fold.Address(8, 36, None)]})
        for rows in (same * 2, [value, add], [value, add] + inline(8, 501),
                     [value, (5, "call_insn", "call"), add] + same,
                     materialized(1, 255) + inline(8, 255)):
            self.assertFalse(fold.addresses(rows))

    def test_missing_join_copy_is_distinct_from_the_epilogue(self):
        rows = sample()
        self.assertEqual(fold.joins(rows), {"r8": ["008"]})
        self.assertFalse(fold.joins(rows[1:]))
        self.assertFalse(fold.joins(rows[:4]))
        rows[3]["tag"] = "-"
        self.assertEqual(fold.joins(rows[:4]), {"r8": ["008", "020"]})

    def test_one_choice_only_and_no_guess_when_rebuilt_counts_tie(self):
        groups = fold.addresses(materialized(1) + inline(8) + materialized(10, 600) + inline(15, 600))
        rows = sample()
        self.assertEqual(fold.choose(groups, rows, {})[0], (23, 500))
        self.assertEqual(fold.choose(groups, [], {(23, 600)})[0], (23, 600))
        rows.append(dict(uid=15, tag="+"))
        self.assertIsNone(fold.choose(groups, rows, {}))
        rows.append(dict(uid=11, tag="+"))
        self.assertEqual(fold.choose(groups, rows, {})[0], (23, 600))

    def test_caller_location_for_actual_parameter_not_inlined_body(self):
        rtl = ('(note 1 2 3 ("a.c") 17)\n(note/i 3 1 4 ("b.h") 4)\n'
               '(insn 4 x)\n(insn/i 5 y)\n(note 6 5 7 ("c.h") 7)\n(insn 7 z)')
        self.assertEqual(fold.caller_sites(rtl, "a.c"), {4: 17})

    def test_only_a_typed_parameter_and_a_common_store_sequence(self):
        src, ranges, parameter = fold.extract(DUPLICATES, "restore", [4, 8])
        self.assertEqual(parameter, "struct Thing *t")
        self.assertEqual(ranges, [(4, 5), (8, 9)])
        self.assertEqual(src.count("ScopeSharedStores(t);"), 2)
        self.assertEqual(src.count("t->ticks = 0;"), 1)
        self.assertEqual(src.count("handle(t);"), 1)
        for args in ([4], [4, 4], [5, 8], [4, 19], [6, 8]):
            self.assertIsNone(fold.extract(DUPLICATES, "restore", args))
        for replacement in ("t->saved.next()", "t->saved.flags++", "local", "p->other"):
            self.assertIsNone(fold.extract(DUPLICATES.replace("t->saved.flags", replacement), "restore", [4, 8]))
        self.assertIsNone(fold.extract(DUPLICATES.replace("struct Thing", "void"), "restore", [4, 8]))
        self.assertIsNone(fold.extract(DUPLICATES.replace("condition) {", "condition)"), "restore", [4, 8]))

    def test_pointer_operation_must_match_unique_body_type_and_arguments(self):
        call = "if (has(8, &t->flags))"
        self.assertEqual(fold.typed_calls(ACCESS, "work", [call], [1]),
                         [(1, "has(8, &t->flags)", "checks(t, 8)")])
        for bad in (ACCESS.replace("u32 flags;", "u16 flags;"),
                    ACCESS.replace("object->flags &", "object->flags |"),
                    ACCESS.replace("object, u32", "object, u16"),
                    ACCESS.replace("struct Things *t", "struct Other *t"),
                    ACCESS + ACCESS[ACCESS.index("static inline u8 checks"):ACCESS.index("void work")]):
            self.assertIsNone(fold.typed_calls(bad, "work", [call], [1]))
        self.assertIsNone(fold.typed_calls(ACCESS, "work", [call.replace("8", "n++")], [1]))

    def test_matching_replay_still_requires_exact_change_and_owner(self):
        with TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "a.c").write_text("x();")
            (root / "u.i.rtl").write_text("")
            def diagnostic(src, func, env, wd, *args, **kwargs):
                (Path(wd) / "names.txt").write_text(record)
                (Path(wd) / "u.i.rtl").write_text("")
                return "", 0, ""

            table = {"entries": {1: (0, "(plus:SI (reg/v:SI 23) (const_int 500))")}, "reaching": {99: 1}}
            scope = SimpleNamespace(
                ROOT=root, dump_func=lambda *a: "a", rom_name=lambda *a: "a",
                inventory=lambda: (None, {"a": 0}, {"a": 4}), rom_bytes=lambda: b"good",
                off=lambda a: a, insn_list=lambda *a: materialized(1) + inline(8),
                pre_table=lambda *a: table, hard_of=lambda *a: {99: hard},
                rname=self.scope.rname, pre_plus_const=self.scope.pre_plus_const,
                fast_compile=Mock(return_value=(b"good", 0, None)),
                _diagnostic_product=diagnostic, preprocess=lambda *a: "", source_group=lambda *a: (),
                source_statement=lambda *a: ("1", "x();"))
            def result():
                return fold.diagnose(scope, "a.c", "a", directory, sample())

            record, hard = "FOLD_ADD a 23 500 35\n", 8
            self.assertEqual(result()["pseudo"], 99)
            self.assertEqual(scope.fast_compile.call_count, 2)
            hard = 7
            self.assertIsNone(result())
            record, hard = "FOLD_ADD a 23 500 36\n", 8
            self.assertIsNone(result())
            record = "FOLD_ADD a 23 500 35\n"
            scope.fast_compile.side_effect = [(b"good", 0, None), (b"changed", 0, None)]
            self.assertIsNone(result())
