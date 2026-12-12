"""Replay evidence for rotated global allocations and source-level loop weights."""
import contextlib
from dataclasses import replace
import io
from types import SimpleNamespace
import unittest

from tools.scope import inverse as inv, priority_chain as pc


def graph(group):
    all_ids = {v.pseudo for v in group}
    return {p: (all_ids - {p}, set()) for p in all_ids}


class Rotation(unittest.TestCase):
    def setUp(self):
        self.a = inv.Allocation(141, 6, 8, 38, 6315, rank=180)
        self.b = inv.Allocation(22, 7, 56, 491, 5702, rank=191)
        self.c = inv.Allocation(142, 5, 5, 28, 3571, rank=233)
        self.group = [self.a, self.b, self.c]
        self.values = {v.pseudo: v for v in self.group}
        self.seen = {141: {5: [1]}, 22: {6: [2]}, 142: {7: [3]}}
        self.conflicts = graph(self.group)
        self.refs = [(261, 1, "set"), (319, 2, "use"), (349, 3, "use"), (413, 2, "use")]

    def rotations(self):
        return list(pc.rotations(self.values, self.seen, self.conflicts))

    def test_nonmonotone_hard_order_and_an_independent_owner(self):
        self.values[987] = inv.Allocation(987, 6, 11, 182, 1813, rank=257)
        self.seen[987] = {5: [4]}
        self.conflicts[987] = ({22}, set())
        self.conflicts[22][0].add(987)
        self.assertEqual(self.rotations(), [self.group])
        self.assertEqual(list(pc.crossings(self.group)),
                         [(None, -613), (1, -614), (None, -2744), (2, -2745)])

    def test_promotion_order_does_not_assume_contiguous_priorities(self):
        self.seen = {141: {7: [1]}, 22: {5: [2]}, 142: {6: [3]}}
        self.assertEqual(self.rotations(), [self.group[::-1]])
        self.assertEqual(list(pc.crossings(self.group[::-1])),
                         [(None, 2131), (1, 2132), (None, 2744), (2, 2745)])

    def test_equal_and_adjacent_thresholds_use_only_distinct_changes(self):
        first = [self.a, self.b, replace(self.c, priority=self.b.priority)]
        self.assertEqual(list(pc.crossings(first)), [(None, -613), (2, -614)])
        first[-1] = replace(self.c, priority=self.b.priority - 1)
        self.assertEqual(list(pc.crossings(first)), [(None, -613), (1, -614), (2, -615)])

    def test_requires_global_single_demands_complete_cycle_and_full_conflicts(self):
        self.seen[22][7] = [4]
        self.assertFalse(self.rotations())
        del self.seen[22][7]
        self.values[22] = replace(self.b, block=3)
        self.assertFalse(self.rotations())
        self.values[22] = self.b
        self.conflicts[22][0].remove(142)
        self.conflicts[142][0].remove(22)
        self.assertFalse(self.rotations())
        self.conflicts = graph(self.group)
        del self.seen[142]
        self.assertFalse(self.rotations())
        self.seen[22] = {6: [4]}
        self.seen[141] = {7: [5]}
        self.assertFalse(self.rotations())

    def test_multiple_plausible_owners_for_next_slot(self):
        self.values[30] = replace(self.b, pseudo=30, rank=199)
        self.seen[30] = {6: [4]}
        self.conflicts = graph(self.values.values())
        self.assertFalse(self.rotations())

    def test_replay_requires_applied_delta_unchanged_counts_and_explicit_hard_regs(self):
        records = {v.pseudo: ("G", v.rank, v.priority, v.refs, v.live, 0, v.hard) for v in self.group}
        self.assertIsNone(pc.order_after(self.group, records, -2745))
        records[141] = ("G", 240, 3570, 8, 38, 0, 5)
        records[22] = ("G", 180, 5702, 56, 491, 0, 6)
        records[142] = ("G", 191, 3571, 5, 28, 0, 7)
        self.assertEqual(pc.order_after(self.group, records, -2745), [(22, 6), (142, 7), (141, 5)])
        records[141] = ("G", 240, 3570, 8, 37, 0, 5)
        self.assertIsNone(pc.order_after(self.group, records, -2745))
        del records[141]
        self.assertIsNone(pc.order_after(self.group, records, -2745))

    def test_matching_bytes_without_confirmed_rank_and_assignment_do_not_explain_cycle(self):
        scope = SimpleNamespace(rname=str)
        draft = SimpleNamespace(source="draft.c", wd=".", label=str, values=self.values,
                                seen=self.seen, refs={})

        def diagnose(mismatch, order):
            def replay(*args, **kwargs):
                return dict(verdict="test", mismatch=mismatch, order=order)

            with contextlib.redirect_stdout(io.StringIO()):
                return pc.diagnose(scope, draft, "f", self.conflicts, [], replay, inv.priority)

        target = [(22, 6), (142, 7), (141, 5)]
        self.assertFalse(diagnose(1, target))
        self.assertFalse(diagnose(0, target[::-1]))
        self.assertFalse(diagnose(0, [(22, 6), (142, 5), (141, 7)]))
        self.assertEqual(diagnose(0, target), {(22, 141), (22, 142), (141, 142)})

    def test_project_only_known_weights_crossing_last_competitor(self):
        self.assertEqual(pc.unweighted(self.a, self.c, self.refs, inv.priority), 2105)
        self.assertIsNone(pc.unweighted(self.a, self.c, self.refs[:-1], inv.priority))
        self.assertIsNone(pc.unweighted(self.a, replace(self.c, priority=2105), self.refs, inv.priority))
        self.assertIsNone(pc.unweighted(replace(self.a, priority=6316), self.c, self.refs, inv.priority))

    def test_replacements_require_single_store_and_account_for_all_loop_depth(self):
        body = ["  STORE(out, x, x);", "  ZERO(out, zero);"]
        x = "do { (out)->x = (x); } while (0);"
        y = "do { do { out->y = zero; } while (0); } while (0);"
        expanded = {1: [x], 2: [y]}
        edits, cpp = pc.replacements(body, expanded, {1: 2, 2: 3})
        self.assertEqual(edits, [(1, body[0].strip(), "out->x = x;"), (2, body[1].strip(), "out->y = zero;")])
        self.assertEqual(cpp[1], (2, y, "out->y = zero;"))
        self.assertIsNone(pc.replacements(body, expanded, {1: 3}))
        self.assertIsNone(pc.replacements(body, expanded, {2: 2}))
        expanded[1].append(x)
        self.assertIsNone(pc.replacements(body, expanded, {1: 2}))
        self.assertIsNone(pc.replacements(["if (ok) ZERO(out, zero);"], {1: [y]}, {1: 3}))

    def test_no_general_macro_evaluation(self):
        for text in ("obj->x = choose();", "obj->x = y; obj->z = z;", "++obj->x;",
                     "obj->x = 1;", "if (cond) obj->x = x;", "obj->x = x + y;"):
            self.assertIsNone(pc.assignment(f"do {{ {text} }} while(0);", 2))
