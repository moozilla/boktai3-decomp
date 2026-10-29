"""Regression coverage for actual, rather than predicted, loop motion."""
import unittest

from tools.scope.scope import parse_loop_motion


class LoopMotionTests(unittest.TestCase):
    def test_forced_move_and_repeated_loop_visits(self):
        records = parse_loop_motion("""
;; Function target
Loop from 107 to 900: 316 real insns.
Insn 690: regno 298 (life 2), cond forces 689 not safe
Loop from 107 to 900: 265 real insns.
Insn 690: regno 298 (life 2), cond forces 689 savings 2  moved to 1177
Insn 692: regno 300 (life 1), cond forces 690 savings 1  moved to 1178
;; Function neighbor
Loop from 107 to 900: 12 real insns.
Insn 690: regno 298 (life 2), savings 2  moved to 1000
""", {"target"})
        self.assertEqual([(r["loop"], r["visit"], r["uid"], r["moved_to"])
                          for r in records], [(107, 1, 690, 1177), (107, 1, 692, 1178)])
        self.assertEqual(records[0]["reason"], "cond forces 689 savings 2")

    def test_only_actual_moves_are_reported(self):
        records = parse_loop_motion("""
;; Function target
Loop from 229 to 980: 227 real insns.
Insn 239: regno 98 (life 258), move-insn savings 1  moved to 1128
Insn 300: regno 130 (life 5), move-insn savings 5 not desirable
Insn 527: regno 219 (life 6), done move-insn matches 239
""", {"target", "target_alias"})
        self.assertEqual(len(records), 1)
        self.assertEqual((records[0]["uid"], records[0]["reg"], records[0]["lifetime"]),
                         (239, 98, 258))


if __name__ == "__main__":
    unittest.main()
