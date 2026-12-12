"""Only propose a split for a verified reciprocal, global fallback store."""
from dataclasses import replace
from types import SimpleNamespace
import unittest

from tools.scope import field_split
from tools.scope.inverse import Allocation


class FieldSplit(unittest.TestCase):
    def setUp(self):
        self.addr = Allocation(32, 5, 3, 9, 3333, calls=1)
        self.base = Allocation(26, 4, 12, 40, 9000, calls=5)
        self.draft = SimpleNamespace(
            info={"shape": 0}, seen={32: {4}, 26: {5}},
            refs={32: [(11, 1, "set"), (12, 1, "use"), (23, 1, "use")]},
            points={6: {2: 11, 4: 12, 6: 13}, 7: {2: 21, 4: 22, 6: 23}},
            rtl={
                11: "(set (reg:SI 32) (plus:SI (reg/v:SI 26) (const_int 48)))",
                12: "(set (mem/s:HI (reg:SI 32) 0) (subreg:HI (reg/v:SI 22) 0))",
                13: "(set (pc) (if_then_else (leu (cc0) (const_int 0)) (label_ref 20) (pc)))",
                21: '(set (reg:SI 0 r0) (call (mem:SI (symbol_ref:SI ("fallback")) 0) (const_int 0)))',
                22: "(set (reg:SI 42) (reg:SI 0 r0))",
                23: "(set (mem/s:HI (reg:SI 32) 0) (subreg:HI (reg:SI 42) 0))",
            })
        self.local = {32: ("G", 3, 4285, 3, 7, 0, 4),
                      26: ("G", 1, 8780, 12, 41, 5, 5),
                      76: ("L", 7, 3333, 2, 8, 2, 4)}
        self.order = {76: ("G", 2, 5000, 2, 4, 1, 4)}

    def test_only_direct_overwrite_after_call(self):
        self.assertEqual(field_split.candidate(self.draft, self.addr, self.base),
                         dict(offset=48, first=12, call=21, last=23))
        for uid, bad in ((11, "26"), (12, "HI"), (13, "if_then_else"), (21, "call"),
                         (22, "r0"), (23, "42"), (23, "32"), (23, "HI")):
            old = self.draft.rtl[uid]
            self.draft.rtl[uid] = old.replace(bad, "bad")
            self.assertIsNone(field_split.candidate(self.draft, self.addr, self.base))
            self.draft.rtl[uid] = old
        self.draft.points[7][5] = 212
        self.assertIsNone(field_split.candidate(self.draft, self.addr, self.base))

    def test_reject_ambiguous_demand_and_mixed_weights(self):
        for change in (dict(block=1), dict(calls=2), dict(refs=4)):
            self.assertIsNone(field_split.candidate(self.draft, replace(self.addr, **change), self.base))
        self.draft.seen[26].add(3)
        self.assertIsNone(field_split.candidate(self.draft, self.addr, self.base))
        self.draft.seen[26].remove(3)
        self.draft.refs[32][1] = (12, 2, "use")
        self.assertIsNone(field_split.candidate(self.draft, self.addr, self.base))

    def alloc_records(self, wd, func, *, global_order=False):
        return self.order if global_order else self.local

    def test_confirm_one_local_call_range_and_both_registers(self):
        good = "W example 32 76"

        def replay(lines):
            return field_split.confirm(self, ".", "example", lines, self.addr, self.base)

        self.assertEqual(replay([good])["slots"], (2, 8))
        for lines in ([], ["W other 32 76"], ["W example 31 76"], [good, good], ["W example 32 26"]):
            self.assertIsNone(replay(lines))
        for records, p, i in ((self.local, 32, 5), (self.local, 32, 6), (self.local, 26, 6),
                              (self.local, 76, 5), (self.order, 76, 5), (self.order, 76, 6)):
            old = records[p]
            records[p] = old[:i] + (7,) + old[i + 1:]
            self.assertIsNone(replay([good]))
            records[p] = old
