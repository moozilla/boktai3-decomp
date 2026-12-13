"""Proof obligations for the missing loop stride diagnostic."""
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from tools.scope import loop_stride as stride


def trace(size=45):
    return ("loopopt fn=F\n"
            "match fn=F insn=70 regno=44 into=10 savings=1 lifetime=1\n"
            "move fn=F insn=10 regno=32 threshold=5 savings=2 lifetime=2 "
            f"insn_count={size} moved_once=0 already_moved=0 forces=0 match=0 loop=6\n")


def pair(uid, reg, index=25):
    return [(uid, "insn", f"(set (reg:SI {reg}) (const_int 88))"),
            (uid + 1, "insn", f"(set (reg:SI 91) (mult:SI (reg/v:SI {index}) (reg:SI {reg})))")]


class MissingStride(unittest.TestCase):
    def setUp(self):
        self.lines = ["struct Unit *u = &scene->cast.units[i];", "scene->cast.units[i].age = tick;",
                      "u->state = idle;", "}"]
        self.before = dict(stride.movement(trace(), "F", 10), moved=False, decl=1, lines=[2], roots=[])
        self.steps = [dict(rom="adds r1, #0x58", draft="movs r0, #88"),
                      dict(rom="adds r2, r2, #88", draft="muls r1, r0, r1")]

    def test_require_excess_steps_constant_and_extra_multiply(self):
        self.assertEqual(stride.target_step(self.steps), 88)
        competing = [{k: op.replace("0x58", "87").replace("88", "87") for k, op in row.items()}
                     for row in self.steps]
        for rows in (self.steps + competing, self.steps + [dict(rom="muls r0, r0, r0")],
                     self.steps + [dict(draft="adds r0, #88")],
                     [dict(self.steps[0], draft="movs r0, #87"), self.steps[1]]):
            self.assertIsNone(stride.target_step(rows))

    def test_first_pass_only_and_no_duplicate_candidates(self):
        data = trace().replace("fn=F", "fn=G") + trace() + trace(12)
        self.assertEqual(stride.movement(data, "F", 10)["count"], 45)
        for old, new in [("lifetime=1", "lifetime=2"), ("savings=2", "savings=1"),
                         ("moved_once=0", "moved_once=1"), ("match=0", "match=1"),
                         ("threshold=5", "threshold=-2"), (" loop=6", "")]:
            self.assertIsNone(stride.movement(trace().replace(old, new), "F", 10))
        nested = trace() + trace().splitlines()[-1].replace("loop=6", "loop=9")
        self.assertIsNone(stride.movement(nested, "F", 10))

    def test_minimum_copies_including_tie(self):
        self.assertEqual(stride.proposal(self.lines, self.before), [(3, "u->state", "scene->cast.units[i].state")])
        for bad in (dict(count=20), dict(count=46), dict(roots=[90]), dict(lines=[]), dict(moved=True)):
            self.assertIsNone(stride.proposal(self.lines, dict(self.before, **bad)))
        self.assertIsNone(stride.proposal(self.lines[:-1] + ["u->extra = 0;", "}"], self.before))

    def test_decline_mutations_wrong_index_and_nested_member(self):
        for bad in ("i++;", "u = v;", "i >>= 2;", "++i;", "arg(&scene);", "arg(&i);", "#if X"):
            self.assertIsNone(stride.proposal(self.lines[:2] + [bad] + self.lines[2:], self.before))
        for n, replacement in [(1, "scene->cast.units[j].age = tick;"), (2, "u->team.rank = 1;"),
                               (0, "struct Unit *u = &scene->cast.units[i++];")]:
            lines = self.lines.copy()
            lines[n] = replacement
            self.assertIsNone(stride.proposal(lines, self.before))

    def test_need_actual_index_and_loop_decision(self):
        with TemporaryDirectory() as wd:
            Path(wd, "stderr.txt").write_text(trace())
            dump = Path(wd, "u.i.loop")
            line = "Insn 10: regno 32 (life 2), move-insn savings 2 not desirable\n"
            dump.write_text(line)
            loc = {u: ("a.c", 1 if u < 70 else 2) for u in [10, 11, 70, 71]}
            pairs = pair(10, 32) + pair(70, 44)
            scope = SimpleNamespace(uid_locations=lambda _: loc, dump_func=lambda d, f: f,
                                    insn_list=lambda d, stage: pairs if stage == "cse" else [])

            def evidence():
                return stride.evidence(scope, "a.c", "F", wd, self.lines, 88)

            self.assertEqual(evidence(), self.before)
            dump.write_text(line.replace("not desirable", "moved to 81"))
            self.assertIsNone(evidence())
            dump.write_text(line)
            pairs[:] = pair(10, 32) + pair(70, 44, index=33)
            self.assertIsNone(evidence())
            pairs[:] = pair(10, 32) + pair(70, 44)
            loc[71] = "other.h", 2
            self.assertIsNone(evidence())

    def test_even_exact_bytes_need_a_new_root_and_the_predicted_source_lines(self):
        edits = stride.proposal(self.lines, self.before)
        plan = dict(before=self.before, edits=edits, stride=88)
        scope = Mock()
        scope._diagnostic_product.return_value = "cpp", 0, ""
        source = "\n".join(self.lines)
        after = dict(self.before, moved=True, roots=[95], lines=[2, 3])
        with TemporaryDirectory() as wd, patch.object(stride, "exact_edit", return_value=("b.c", "", b"AB")):
            for mismatch in (dict(roots=[]), dict(moved=False), dict(lines=[2, 4]), dict(decl=8)):
                with patch.object(stride, "evidence", return_value=dict(after, **mismatch)):
                    self.assertIsNone(stride.verify(scope, "a.c", "F", wd, source, plan))
        scope.fast_score.assert_not_called()
