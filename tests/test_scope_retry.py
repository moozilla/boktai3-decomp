"""Changing which value is retried can fix an isolated pair of high moves."""
import contextlib
import io
from pathlib import Path
from types import SimpleNamespace
import unittest

from tools.matchsearch.evaluator import _load_scope
from tools.scope import equiv_origin, inverse


class Retry(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.scope, _ = _load_scope(Path(__file__).resolve().parents[1])

    def setUp(self):
        # Hresvelgr_UpdateBoundaryBarrage minus the zero. Only the mask's
        # final hard register disagrees with the ROM. Both the draft and
        # the matching source already use sl elsewhere for constant 752.
        low = set(range(16)) - {8, 9, 10}
        first = dict(retrying=0, used1=set(range(16)) - {5}, sofar=low, first=5, final=5)
        last = dict(retrying=1, used1=set(range(16)) - {10, 12}, sofar=set(range(16)),
                    someone={2}, first=10, final=10, passno=0)
        self.attempts = [first, dict(retrying=1, first=-1, final=-1), last]
        self.rows = [dict(uid=487, draft="mov sl, r5"), dict(rom_addr="here", rom="mov ip, r5")]
        self.s = SimpleNamespace(
            find_reg_view=lambda wd, func: {238: self.attempts},
            hard_of=lambda wd: {238: 10},
            alloc_records=lambda wd, func: {238: ("G", 124, 789, 3, 38, 0, 5)},
            register_widths=lambda seq: {238: 1},
            insn_list=lambda wd, stage: [],
            register_words=self.scope.register_words,
            reg_nums=self.scope.reg_nums,
            commuted_register_operands=self.scope.commuted_register_operands,
            equiv_constants=lambda wd: [(233, 480, 0x203B400, "table")],
            live_lengths=lambda wd, stage: {233: 26},
            equiv_sets=lambda wd, p: 1,
        )
        self.draft = SimpleNamespace(
            wd="", rows=self.rows, owners={}, rtl={487: "(set (reg:SI 238) (const_int 1023))"},
            values={233: inverse.Allocation(233, 9, 3, 52, 576, rank=128)},
        )
        self.conflicts = {233: ({238}, set())}

    def predictions(self):
        return list(equiv_origin.predict_retry(self.s, self.draft, self.conflicts, inverse.priority,
                                               inverse.displaced(self.s, self.draft, "f")))

    def test_replay_must_exchange_retry_and_reproduce_priority_and_both_homes(self):
        (option, (b, want), got, uids), = self.predictions()
        a, _, uid, _, span, priority, _ = option
        self.assertEqual((a.pseudo, b.pseudo, uid, span, priority, got, want, uids),
                         (233, 238, 480, 26, 1153, 10, 12, [487]))
        records = {233: ("G", 122, 1153, 3, 26, 0, 5), 238: ("G", 125, 789, 3, 38, 0, 12)}
        view = {233: [dict(retrying=0, final=5), dict(retrying=1, final=9)],
                238: [dict(retrying=0, first=12, final=12, passno=0)]}
        self.assertTrue(equiv_origin.confirm_retry(view, records, a, b, want))
        for p, field, value in [(238, "retrying", 1), (238, "first", 10), (238, "passno", 1), (233, "final", 8)]:
            changed = dict(view)
            changed[p] = [*view[p][:-1], {**view[p][-1], field: value}]
            self.assertFalse(equiv_origin.confirm_retry(changed, records, a, b, want))
        records[238] = ("G", 125, 810, 3, 37, 0, 12)
        self.assertFalse(equiv_origin.confirm_retry(view, records, a, b, want))

    def test_reject_ambiguous_wide_stale_or_contradictory_evidence(self):
        for field, value in [("register_widths", lambda seq: {238: 2}), ("hard_of", lambda wd: {238: 9}),
                             ("live_lengths", lambda wd, stage: {233: 27}), ("equiv_sets", lambda wd, p: 2)]:
            previous = getattr(self.s, field)
            setattr(self.s, field, value)
            self.assertFalse(self.predictions())
            setattr(self.s, field, previous)
        self.conflicts.clear()
        self.assertFalse(self.predictions())
        self.conflicts[233] = ({238}, set())
        self.rows.extend([dict(uid=487, draft="mov sl, r4", rom_addr="also", rom="mov sl, r4")])
        self.assertFalse(self.predictions())

    def test_different_available_sets_are_required(self):
        self.attempts[0]["sofar"].add(10)
        self.assertFalse(self.predictions())
        self.attempts[0]["sofar"].remove(10)
        self.attempts[-1]["someone"].add(12)
        self.assertFalse(self.predictions())
        self.attempts[-1]["someone"].remove(12)
        self.attempts[0]["used1"].remove(6)
        self.assertFalse(self.predictions())

    def test_why_reports_measured_reuse_only(self):
        with contextlib.redirect_stdout(io.StringIO()) as log:
            self.scope.explain_retry(self.attempts, 10)
        self.assertIn("reusable in pass 0 {sl, ip}", log.getvalue())
        self.assertIn("sl joined regs_used_so_far", log.getvalue())
        self.assertNotIn("must still be live", log.getvalue())
        with contextlib.redirect_stdout(io.StringIO()) as log:
            self.scope.explain_retry(self.attempts, 8)
            self.scope.explain_retry([], 10)
        self.assertEqual(log.getvalue(), "")


if __name__ == "__main__":
    unittest.main()
