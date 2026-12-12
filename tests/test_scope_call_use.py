"""An invisible call boundary needs a strict crossing and two verified ranges."""
from dataclasses import replace
from types import SimpleNamespace
import unittest

from tools.scope import call_use
from tools.scope.inverse import Allocation, priority


CALL = '(set (reg:SI 0 r0) (call (mem:SI (symbol_ref:SI ("Draw")) 0) (const_int 0)))'
JUMP = """(jump_insn/i 10 9 11 (set (pc)
        (if_then_else (le (cc0) (const_int 0))
            (label_ref 15)
            (pc))) -1 (nil) (nil))
(insn/i 11 10 12 (set (reg:SI 0 r0) (reg:SI 27)))
(call_insn/i 12 11 90 """ + CALL + """)
(note 13 12 90 ("game.c") 9)
(insn 90 13 15 (use (const_int 0)) -1 (nil) (nil))
(code_label/i 15 90 16 10 "")
"""
CSE = JUMP[JUMP.index("(call_insn"):JUMP.index("(code_label")]


class CallUse(unittest.TestCase):
    def setUp(self):
        self.a = Allocation(36, 5, 7, 58, 2413, block=1, start=36)
        self.b = Allocation(24, 4, 6, 48, 2500, block=1, start=4)
        self.draft = SimpleNamespace(
            info={"shape": 0}, seen={36: {4}, 24: {5}},
            rtl={12: CALL, 17: "(set (reg:SI 26) (reg:SI 22))"}, points={1: {12: 12, 14: 17}})

    def predictions(self, a=None, b=None):
        return list(call_use.predictions(self.draft, a or self.a, b or self.b, priority))

    def test_unique_direct_calls(self):
        self.assertEqual(call_use.unique_calls({1: CALL}), {"Draw": 1})
        self.assertFalse(call_use.unique_calls({1: CALL, 2: CALL}))
        self.assertFalse(call_use.unique_calls({1: '(call (mem:SI (reg:SI 99) 0) (const_int 0))'}))

    def test_insertion_only_with_strict_reciprocal_crossing(self):
        self.assertEqual(self.predictions(), [("Draw", 12, "+", 58, 50)])
        self.assertFalse(self.predictions(replace(self.a, priority=2400, block=2)))
        self.assertFalse(self.predictions(replace(self.a, priority=2400)))
        self.assertFalse(self.predictions(replace(self.a, start=4)))
        self.draft.seen[36].add(5)
        self.assertFalse(self.predictions())

    def test_remove_only_a_surviving_use(self):
        self.draft.rtl[90] = "(use (const_int 0))"
        self.draft.points[1] = {12: 12, 14: 90, 16: 17}
        self.assertFalse(self.predictions())
        self.draft.seen = {36: {5}, 24: {4}}
        a = replace(self.b, hard=5, priority=2400, live=50)
        b = replace(self.a, hard=4)
        self.assertEqual(self.predictions(a, b), [("Draw", 12, "-", 48, 58)])
        self.draft.rtl[90] = "(use (reg:SI 24))"
        self.assertFalse(self.predictions(a, b))

    def test_reference_requires_fallen_branch_and_retained_adjacent_use(self):
        self.assertEqual(list(call_use.skipped_calls(JUMP, CSE)),
                         [(12, {"jump": 10, "use": 90, "label": 15})])
        self.assertFalse(list(call_use.skipped_calls(JUMP, JUMP)))
        for before in (JUMP.replace("label_ref 15", "label_ref 20"), JUMP.replace("use", "clobber"),
                       JUMP.replace("(note 13", "(barrier 18 12 13)\n(note 13")):
            self.assertFalse(list(call_use.skipped_calls(before, CSE)))
        for after in (CSE.replace("use", "clobber"), CSE.replace("insn 90", "insn 99"),
                      CSE.replace("(note 13", "(insn 18 12 13 (set (pc) (pc)))\n(note 13")):
            self.assertFalse(list(call_use.skipped_calls(JUMP, after)))

    def test_no_verdict_without_marker_swap_and_both_counts(self):
        expected = [(36, 7, 58, 4), (24, 6, 50, 5)]
        records = {36: ("L", 1, 2413, 38, 96, 7, 4), 24: ("L", 1, 2400, 4, 54, 6, 5)}
        marker = "CU +Entry:Draw"
        self.assertTrue(call_use.confirm([marker], "+Entry:Draw", records, expected))
        for lines in ([], [marker, marker], ["CU -Entry:Draw"], ["CU +Other:Draw"]):
            self.assertFalse(call_use.confirm(lines, "+Entry:Draw", records, expected))
        for p in records:
            for index in (3, 4, 5, 6):
                old = records[p]
                wrong = {**records, p: old[:index] + (99,) + old[index + 1:]}
                self.assertFalse(call_use.confirm([marker], "+Entry:Draw", wrong, expected))
