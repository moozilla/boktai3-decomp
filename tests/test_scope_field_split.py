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

    def test_copy_boundary_from_jump_order_and_cse(self):
        edge = dict(first=12, call=21, last=23)
        jump = [(12, "insn", self.draft.rtl[12]),
                (73, "insn", "(set (reg/v:SI 27) (reg:SI 32))"),
                (21, "call_insn", self.draft.rtl[21]),
                (23, "insn", self.draft.rtl[23].replace("(reg:SI 32)", "(reg/v:SI 27)"))]
        text = "inverse canon example 1 73 27 32 32 34 40 44 0 44 23"

        def event(*lines):
            return field_split.lost_copy(lines, "example", jump, edge, self.addr)

        self.assertEqual(event(text), dict(new=27, old=32, uid=73, old_last=34, first=40,
                                           last=44, end=44, before_call=True))
        self.assertEqual(event(text, text.replace(" 0 44", " 23 44")), event(text))
        self.assertIsNone(event(text, text.replace(" 0 44", " 23 45")))
        for old, new in ((" example ", " other "), (" 1 ", " 2 "), (" 73 ", " 91 "),
                         (" 27 ", " 22 "), (" 32 32 ", " 32 27 "), (" 34 ", " 44 "),
                         (" 0 ", " 41 "), (" 44 23", " 43 23"), (" 23", " 92")):
            self.assertIsNone(event(text.replace(old, new)))
        jump[1], jump[2] = jump[2], jump[1]
        self.assertFalse(event(text)["before_call"])
        jump[-1] = (23, "insn", self.draft.rtl[23])
        self.assertIsNone(event(text))

    def test_actual_passes_required(self):
        event = dict(uid=73, new=27, old=32, last=44, end=44)
        first = "CSE_EXTEND example 1 73 27 32 44 44"
        second = "CSE_EXTEND example 2 73 27 32 35 35"

        def stages(mask, *lines):
            return field_split.extended(lines, "example", event, mask)

        self.assertEqual(stages(3, first, first, second),
                         [dict(stage=1, last=44, end=44), dict(stage=2, last=35, end=35)])
        self.assertEqual(stages(2, first.replace("example", "other")), [])
        for mask, line in ((2, first), (1, second), (3, first.replace("73", "74")),
                           (3, second.replace("27", "29")), (1, first.replace("44", "43")),
                           (2, second.replace("35 35", "36 35")), (3, first + " junk")):
            self.assertIsNone(stages(mask, line))

    def second_pass(self, mutate=None):
        edge = dict(first=12, call=21, last=23)
        before = [(12, "insn", self.draft.rtl[12]),
                  (73, "insn", "(set (reg/v:SI 27) (reg:SI 32))"),
                  (21, "call_insn", self.draft.rtl[21]),
                  (23, "insn", self.draft.rtl[23].replace("(reg:SI 32)", "(reg/v:SI 27)"))]
        loop = before.copy()
        after = before[:-1] + [(23, "insn", self.draft.rtl[23])]
        lines = ["inverse canon example 1 73 27 32 32 62 32 70 0 71 23",
                 "inverse canon example 1 73 27 32 27 62 32 70 52 71 23",
                 "inverse canon example 2 73 27 32 32 33 33 36 0 37 23",
                 "inverse canon example 2 73 27 32 32 33 33 36 26 37 23"]
        if mutate:
            mutate(lines, before, loop, after)
        return field_split.second_loss(lines, "example", before, loop, after, edge, self.addr)

    def test_last_cse_path_preserved_copy_until_second_pass(self):
        trace = self.second_pass()
        self.assertEqual([r.head for r in trace], [32, 27, 32, 32])
        self.assertEqual([r.stage for r in trace], [1, 1, 2, 2])
        self.assertLess(trace[1].first, trace[1].start)
        for change in (
                lambda l, b, m, a: l.pop(1),  # no first-pass win
                lambda l, b, m, a: l.reverse(),
                lambda l, b, m, a: l.append(l[-1].replace(" 73 ", " 74 ")),
                lambda l, b, m, a: l.append(l[-1].replace(" 37 ", " 38 ")),
                lambda l, b, m, a: l.append(l[-1].replace(" 26 37", " 34 37")),
                lambda l, b, m, a: b.pop(1),
                lambda l, b, m, a: m.__setitem__(-1, a[-1]),  # lost before CSE2
                lambda l, b, m, a: m.insert(0, m[0]),
                lambda l, b, m, a: a.__setitem__(-1, b[-1]),
                lambda l, b, m, a: a.__setitem__(slice(1, 3), a[2:0:-1])):
            self.assertIsNone(self.second_pass(change))

    def test_plain_copy_needs_a_unique_matching_trace(self):
        trace = self.second_pass()
        shifted = [r._replace(uid=60, last_uid=9, start=r.start + 1) for r in trace]

        def lookup(rows):
            lines = ["inverse canon example " + " ".join(map(str, row)) for row in rows]
            return field_split.plain_copy(lines, "example", trace)

        self.assertEqual(lookup(trace), 73)
        self.assertEqual(lookup(shifted), 60)
        self.assertIsNone(lookup(shifted[:-1]))
        for field, bad in (("head", 27), ("uid", 73), ("last_uid", 23), ("first", 34),
                           ("end", 38), ("start", 26), ("old_last", 34)):
            self.assertIsNone(lookup(shifted[:-1] + [shifted[-1]._replace(**{field: bad})]))

    def test_second_pass_confirmation_checks_positions(self):
        event = dict(uid=60, new=27, old=32, stage=2, last=36, end=37)
        good = "CSE_EXTEND example 2 60 27 32 36 37"
        self.assertEqual(field_split.extended([good], "example", event, 2),
                         [dict(stage=2, last=36, end=37)])
        for changed in (good.replace(" 36", " 35"), good.replace(" 37", " 38"),
                        good.replace(" 60", " 73"), good.replace(" 2 ", " 1 ")):
            self.assertIsNone(field_split.extended([changed], "example", event, 2))

    def first_paths(self, mutate=None):
        edge = dict(first=12, call=21, last=23)
        store = self.draft.rtl[23].replace("(reg:SI 32)", "(reg/v:SI 27)")
        jump = [(12, "insn", self.draft.rtl[12]),
                (73, "insn", "(set (reg/v:SI 27) (plus:SI (reg/v:SI 26) (const_int 48)))"),
                (21, "call_insn", self.draft.rtl[21]),
                (23, "insn", store),
                (41, "insn", store.replace("42", "55"))]
        cse = [jump[0], jump[2], (23, "insn", self.draft.rtl[23])]
        lines = ["inverse canon example 1 73 27 32 27 41 45 75 0 51 41",
                 "inverse canon example 1 73 27 32 32 41 45 75 23 76 41"]
        if mutate:
            mutate(lines, jump, cse)
        return field_split.first_reversal(lines, "example", jump, cse, edge, self.addr)

    def test_later_path_covers_whole_name_and_reverses_choice(self):
        trace = self.first_paths()
        self.assertEqual([r.head for r in trace], [27, 32])
        self.assertEqual([r.end for r in trace], [51, 76])
        self.assertEqual(trace[1].last_uid, 41)
        plain = ["inverse canon example 1 64 27 32 27 41 45 75 1 51 35",
                 "inverse canon example 1 64 27 32 32 41 45 75 24 76 35"]
        self.assertEqual(field_split.plain_copy(plain, "example", trace), 64)
        self.assertIsNone(field_split.plain_copy(plain[::-1], "example", trace))

    def test_reversal_needs_same_copy_a_lost_endpoint_and_a_changed_store(self):
        for change in (
                lambda l, j, c: l.pop(),
                lambda l, j, c: l.pop(0),
                lambda l, j, c: l.reverse(),
                lambda l, j, c: l.append(l[0]),
                lambda l, j, c: l.append(l[-1].replace(" 76 ", " 77 ")),
                lambda l, j, c: l.__setitem__(1, l[1].replace(" 45 ", " 46 ")),
                lambda l, j, c: l.__setitem__(0, l[0].replace(" 0 51", " 47 80")),
                lambda l, j, c: l.__setitem__(0, l[0].replace(" 73 ", " 81 ")),
                lambda l, j, c: l.__setitem__(1, l[1].replace(" 1 ", " 2 ")),
                lambda l, j, c: l.__setitem__(1, l[1].replace(" 76 41", " 76 23")),
                lambda l, j, c: j.pop(1),
                lambda l, j, c: j.__setitem__(slice(1, 3), j[2:0:-1]),
                lambda l, j, c: j.__setitem__(-1, (41, "insn", self.draft.rtl[23])),
                lambda l, j, c: c.pop(1),
                lambda l, j, c: c.append(j[-1]),
                lambda l, j, c: c.__setitem__(-1, j[-2]),
                lambda l, j, c: c.append(c[0])):
            with self.subTest(change=change):
                self.assertIsNone(self.first_paths(change))
