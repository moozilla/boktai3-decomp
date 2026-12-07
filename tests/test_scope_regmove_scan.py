"""why on a regmove tie: replay fixup_match_1's forward scan and name what reached or stopped it."""
import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "tools", "scope"))
import regmovescan  # noqa: E402

AND = ("insn", 87, "(set (reg/v:SI 43) (and:SI (reg/v:SI 32) (reg/v:SI 39)))  ; REG_DEAD (reg/v:SI 39)", 27)
MUL = ("insn", 89, "(set (reg:SI 52) (mult:SI (reg/v:SI 43) (reg/v:SI 23)))  ; REG_DEAD (reg/v:SI 43)", 28)
OTHER = ("insn", 88, "(set (reg:SI 60) (const_int 4))", 27)


def at(u):
    return f"insn {u}"


class RegmoveScan(unittest.TestCase):
    def test_tie_reaches_the_death(self):
        r = regmovescan.scan([AND, OTHER, MUL], 87, 39, 43)
        self.assertEqual((r["outcome"], r["at"], r["between"]), ("tie", 89, [(88, 27)]))
        self.assertIn("reached the output's death at insn 89", regmovescan.describe(r, str, at))

    def test_loop_end_note_stops_the_scan(self):
        note = ("note", 88, "NOTE_INSN_LOOP_END", 27)
        r = regmovescan.scan([AND, note, MUL], 87, 39, 43)
        self.assertEqual((r["outcome"], r["at"]), ("stopped", 88))
        text = regmovescan.describe(r, str, at)
        self.assertIn("loop end note", text)
        self.assertIn("no tie", text)
        # loop CONT/VTOP notes do not stop it
        cont = ("note", 88, "NOTE_INSN_LOOP_CONT", 27)
        self.assertEqual(regmovescan.scan([AND, cont, MUL], 87, 39, 43)["outcome"], "tie")

    def test_label_jump_call_set_and_live_use_stop_it(self):
        cases = {
            ("label", 88, "L88", 27): "code label",
            ("jump_insn", 88, "(set (pc) (label_ref 90))", 27): "jump",
            ("call_insn", 88, "(call (mem:SI (symbol_ref:SI (\"G\"))) (const_int 0))", 27): "call",
            ("insn", 88, "(set (reg/v:SI 39) (const_int 1))", 27): "sets the input",
            ("insn", 88, "(set (reg:SI 61) (reg/v:SI 43))", 27): "reads the output",
        }
        for item, why in cases.items():
            r = regmovescan.scan([AND, item, MUL], 87, 39, 43)
            self.assertEqual(r["outcome"], "stopped", why)
            self.assertIn(why, r["reason"])

    def test_input_that_lives_on_is_not_tied(self):
        live = ("insn", 87, "(set (reg/v:SI 43) (and:SI (reg/v:SI 32) (reg/v:SI 39)))", 27)
        self.assertEqual(regmovescan.scan([live, MUL], 87, 39, 43)["outcome"], "no-death")

    def test_operands(self):
        self.assertEqual(regmovescan.operands(AND[2]), (43, [32, 39]))


if __name__ == "__main__":
    unittest.main()
