"""Physical PRE order, inline effect equivalence and witnessed renumbering."""
from itertools import permutations, product
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest

from tools.scope import inline_effects as ie, pre_shift as ps


class StackShift(unittest.TestCase):
    @staticmethod
    def scope():
        return SimpleNamespace(pre_raw_hash=lambda r, off: 13772 + r + off, pre_plus_const=lambda t: t)

    def setUp(self):
        self.table = {"T": 825,
                      "entries": {62: (814, (22, 220)), 644: (823, (2186, 540))},
                      "reaching": {2807: 62, 2809: 644}}
        self.slots = {160: (2807, 4, 1, -1), 164: (2809, 4, 2, -1)}
        self.pair = {160: 164, 164: 160}

    def fields(self):
        return ps.fields(self.scope(), self.slots, self.pair, self.table)

    def test_ordered_draft_and_all_moved_slots_must_be_modeled(self):
        self.assertEqual(self.fields(), [(2186, 540, 644, 823, 160, 164),
                                         (22, 220, 62, 814, 164, 160)])
        self.pair = {164: 160}
        self.assertIsNone(self.fields())
        self.pair = {160: 160, 164: 164}
        self.assertIsNone(self.fields())
        self.pair = {160: 164, 164: 160}
        for bad in ((2809, 8, 2, -1), (2809, 4, 2, 1), (99, 4, 2, -1), (2809, 4, -1, -1)):
            self.slots[164] = bad
            self.assertIsNone(self.fields())
        self.slots[164] = (2809, 4, 2, -1)
        self.table["entries"][644] = (822, (2186, 540))
        self.assertIsNone(self.fields())

    def test_interval_math_agrees_with_all_small_modular_orders(self):
        # Include wrap, equal buckets, index tie-breaks, both signs and changes
        # in either of two base groups. The unchanged order is ineligible.
        t = 5
        for indices in permutations(range(3)):
            for buckets in product(range(t), repeat=3):
                addresses = list(zip((30, 50, 50), (1, 2, 3), indices, buckets, indices, indices))
                if ps.ordered(addresses, t, 50, 0):
                    continue
                got = {(first, d) for first, lo, hi in ps.intervals(addresses, t, {30})
                       for d in range(lo, hi + 1)}
                expected = {(50, d) for d in range(1 - t, t) if ps.ordered(addresses, t, 50, d)}
                self.assertEqual(got, expected)

    def test_do_not_renumber_parameters_or_collide_with_earlier_pseudos(self):
        addresses = [(31, 10, 9, 14, 4, 8), (30, 20, 7, 12, 8, 4)]
        ranges = list(ps.intervals(addresses, 17, {30}))
        self.assertTrue(ranges)
        self.assertTrue(all(lo > 0 for _, lo, _ in ranges))
        self.assertEqual(list(ps.intervals(addresses, 17, {31})), [])

    def test_one_cost_supported_edit_precedes_a_numerically_closer_shift(self):
        ranges = [(1514, -19, -10), (2182, -19, -10), (2186, 3, 4)]
        candidate = {"edits": [1, 2], "delta": -12}
        self.assertEqual(ps.select(ranges, [candidate]), (1514, -19, -10, -12, candidate))
        self.assertEqual(ps.select(ranges, []), (2186, 3, 4, 3, None))

    def test_changed_source_must_reproduce_delta_indices_and_buckets(self):
        before = self.fields()
        self.table["entries"][644] = (811, (2174, 540))
        self.assertTrue(ps.shifted(self.scope(), before, self.table, 2186, -12))
        for mismatch in ((812, (2174, 540)), (811, (2175, 539)), (811, (2175, 540))):
            self.table["entries"][644] = mismatch
            self.assertFalse(ps.shifted(self.scope(), before, self.table, 2186, -12))
        self.table["entries"][644] = (811, (2174, 540))
        del self.table["reaching"][2809]
        self.assertFalse(ps.shifted(self.scope(), before, self.table, 2186, -12))

    def test_matched_bytes_alone_are_not_a_hash_witness(self):
        with tempfile.TemporaryDirectory() as folder:
            scope = self.scope()
            def compile_trial(src, func, env, plain):
                self.assertTrue(plain)
                Path(env["AGBCC_DUMPPRI"]).write_text(marker)
                return b"abc", 0, None

            scope.fast_compile = compile_trial
            for marker in ("", "H wrong 1514 -12 825 2186 540 811\n", "H f 1514 -12 825 2186 540 823\n",
                           "X fH f 1514 -12 825 2186 540 811\n", "H f 1514 -12 825 22 220 802\n"):
                self.assertIsNone(ps.replay(scope, folder, "a.c", "f", "f", 1514, -12, 825))
            marker = "H f 1514 -12 825 2186 540 811\n"
            self.assertEqual(ps.replay(scope, folder, "a.c", "f", "f", 1514, -12, 825), b"abc")


PRE = """
static inline void Select(void *o, u8 state, u8 phase) {
    struct Owner *actor = o;
    actor->base.state = state;
    actor->base.phase = phase;
}
static inline void Enter(void *o, u32 phase) {
    struct Owner *actor = o;
    Select(actor, 0, phase);
    actor->base.timer = 0;
}
static inline void Set(struct Owner *actor, u32 state, u32 phase) {
    actor->base.state = state;
    actor->base.phase = phase;
    actor->base.timer = 0;
}
static inline void Wrapper(struct Owner *actor) {
    Enter(actor, 0xC);
}
"""
TRACE = """inverse saved Enter 24 83 4 include/state.h
inverse saved Set 25 74 9 include/state.h
inverse inline Inactive Enter 80 100 1 a file.c
inverse inline Wrapper Enter 80 100 1 a file.c
inverse inline Target Wrapper 110 200 2 a file.c
inverse inline Target Wrapper 210 300 3 a file.c
inverse inline Target Wrapper 310 400 4 a file.c
"""


class InlineEffects(unittest.TestCase):
    def setUp(self):
        self.maxima, self.sites = ie.trace(TRACE, "Target", "a file.c")
        self.source = ["    Enter(actor, 0xC);"]
        self.known = ie.setters(PRE)

    def test_delegated_setter_inlined_three_times(self):
        self.assertEqual(self.sites, {("Wrapper", "Enter"): (3, [1]),
                                     ("Target", "Wrapper"): (1, [2, 3, 4])})
        plan, = ie.candidates(PRE, self.source, self.maxima, self.sites)
        self.assertEqual(plan["delta"], -27)
        self.assertEqual(plan["edits"], [(1, "Enter(actor, 0xC);", "Set(actor, 0, 0xC);")])

    def test_same_data_different_order_or_owner_is_ineligible(self):
        stores = self.known["Enter"].instantiate(["12"])
        setter = self.known["Set"]
        self.assertEqual(setter.arguments_for("struct Owner", stores), ["0", "12"])
        self.assertIsNone(setter.arguments_for("struct Other", stores))
        self.assertIsNone(setter.arguments_for("struct Owner", stores[::-1]))
        stores[-1] = (stores[-1][0], "1")
        self.assertIsNone(setter.arguments_for("struct Owner", stores))

    def test_skip_dynamic_inputs_incompatible_caller_or_unknown_context(self):
        for source in ("Enter(actor, 256);", "Enter(actor, 12 + 1);", "Enter(actor, f());",
                       "Enter(object, 12);", "if (ok) Enter(actor, 12);", "Enter(actor, 1); // comment"):
            self.assertFalse(list(ie.candidates(PRE, [source], self.maxima, self.sites)))
        changed = PRE.replace("Wrapper(struct Owner", "Wrapper(struct Other")
        self.assertFalse(list(ie.candidates(changed, self.source, self.maxima, self.sites)))
        self.assertFalse(list(ie.candidates(PRE, self.source, self.maxima,
                                            {("Wrapper", "Enter"): (1, [1, 1])})))

    def test_exclude_computation_aliasing_control_flow_and_unknown_calls(self):
        for body in ("actor->x = actor->y;", "actor->x = 1 + 1;", "if (a) actor->x = 1;",
                     "foo(actor);", "actor->x = 1; actor->x = 2;",
                     "struct Other *a = actor; a->x = 2;", "actor->x = 1; actor->y = unknown;"):
            self.assertIsNone(ie.setter("Foo", "struct Owner *actor", body, self.known))
