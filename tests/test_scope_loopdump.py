"""scope.py hoist: loop.c's real insn count, thresholds and verdicts per pass, read from the loop dump."""
import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "tools", "scope"))
import loopdump  # noqa: E402

PASS = """

Loop from 63 to 80 is phony.


Loop from 41 to 160: 28 real insns.
Continue at insn 152.
Insn 53: regno 35 (life 1), savings 1 not desirable
Insn 67: regno 46 (life 1), move-insn savings 1 not desirable
Insn 70: regno 47 (life 4), savings 2 moved to 12
Insn 154: possible biv, reg 30, const =1
Reg 30: biv verified
giv of insn 60 not worth while, 20 vs 28.
Can reverse loop
Reversed loop and added reg_nonneg
"""
DUMP = ";; Function F\n" + PASS + PASS + "\n(note 41 40 42 \"\" NOTE_INSN_LOOP_BEG)\n" \
    "(call_insn 50 49 51 (parallel [(call (mem:SI (symbol_ref:SI (\"G\"))) (const_int 0))]) -1 (nil) (nil))\n" \
    "(note 160 159 161 \"\" NOTE_INSN_LOOP_END)\n;; Function H\n\nLoop from 1 to 2: 3 real insns.\n"


class LoopDump(unittest.TestCase):
    def setUp(self):
        self.passes = loopdump.parse(loopdump.function_section(DUMP, "F"))

    def test_two_passes_split_where_the_first_loop_repeats(self):
        self.assertEqual(len(self.passes), 2)
        self.assertEqual([lp["start"] for lp in self.passes[0]], [63, 41])
        self.assertTrue(self.passes[0][0]["phony"])

    def test_counts_verdicts_and_reversal(self):
        lp = self.passes[1][1]
        self.assertEqual(lp["insns"], 28)
        self.assertTrue(lp["call"])
        self.assertEqual([(m["insn"], m["verdict"], m["savings"], m["life"]) for m in lp["movables"]],
                         [(53, "not desirable", 1, 1), (67, "not desirable", 1, 1), (70, "moved", 2, 4)])
        self.assertIn("move-insn", lp["movables"][1]["flags"])
        self.assertEqual(lp["givs"], [dict(insn=60, verdict="kept",
                                           detail="lifetime x threshold x benefit = 20 < 28 insns")])
        self.assertTrue(lp["reversible"] and lp["reversed"])
        self.assertIn("reversed", loopdump.reversal(lp))

    def test_header_names_the_threshold_even_when_nothing_moves(self):
        lp = dict(self.passes[1][1], call=False)
        text = loopdump.header(lp)
        self.assertIn("28 real insns", text)
        self.assertIn("26 x savings x lifetime >= 28", text)
        self.assertIn("lifetime x 30 x benefit >= 28", text)
        self.assertIn("13 x savings", loopdump.header(self.passes[1][1]))

    def test_no_biv_means_no_reversal_question(self):
        lp = dict(self.passes[1][1], notes=[])
        self.assertIn("no counter", loopdump.reversal(lp))


if __name__ == "__main__":
    unittest.main()
