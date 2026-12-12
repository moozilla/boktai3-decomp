"""scope.py dump: one function's section of a pass dump, and the first pass where two drafts differ."""
import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "tools", "scope"))
import passdump  # noqa: E402

A = """;; Function Other

(insn 5 4 6 (set (reg:SI 30) (const_int 1)) -1 (nil)
    (nil))

;; Function F

(note 2 0 3 ("f.c") 10)

(insn 8 2 9 (set (reg/v:SI 40)
        (and:SI (reg/v:SI 41) (reg/v:SI 42))) -1 (nil)
    (expr_list:REG_DEAD (reg/v:SI 41)
        (nil)))

(note 9 8 10 "" NOTE_INSN_LOOP_END)

(code_label 10 9 11 3 "")

(note 11 10 12 ("f.c") 11)

(insn 12 11 13 (set (reg:SI 43)
        (mult:SI (reg/v:SI 40) (reg/v:SI 44))) -1 (nil)
    (expr_list:REG_DEAD (reg/v:SI 40)
        (nil)))
"""


class PassDump(unittest.TestCase):
    def test_section_is_one_function(self):
        sec = passdump.function_section(A, "F")
        self.assertIn("insn 8", sec)
        self.assertNotIn("insn 5", sec)
        self.assertIsNone(passdump.function_section(A, "Missing"))

    def test_items_keep_loop_notes_labels_lines_and_death_notes(self):
        rows = passdump.items(passdump.function_section(A, "F"))
        self.assertEqual([(k, u, ln) for k, u, _, ln in rows],
                         [("insn", 8, 10), ("note", 9, 10), ("label", 10, 10), ("insn", 12, 11)])
        self.assertIn("REG_DEAD (reg/v:SI 41)", rows[0][2])
        self.assertEqual(rows[1][2], "NOTE_INSN_LOOP_END")

    def test_renumbered_pseudos_compare_equal(self):
        shifted = A.replace("SI 4", "SI 5").replace("insn 8 ", "insn 18 ")
        a = {"rtl": passdump.function_section(A, "F")}
        b = {"rtl": passdump.function_section(shifted, "F")}
        self.assertIsNone(passdump.first_divergence(a, b, ["rtl"]))
        self.assertIn("the same RTL", passdump.divergence_report(None, "A", "B")[0])

    def test_nested_notes_and_quoted_parentheses(self):
        value = '(const:SI (plus:SI (symbol_ref:SI ("table)")) (const_int 1)))'
        body = f"(insn 17 16 18 (set (reg:SI 31) {value}) -1 (nil) (expr_list:REG_EQUAL {value} (nil)))"
        self.assertEqual(passdump.pattern(body), f"(set (reg:SI 31) {value})  ; REG_EQUAL {value}")
        changed_note = body[:body.index("REG_EQUAL")] + body[body.index("REG_EQUAL"):].replace("int 1", "int 2")
        self.assertIsNotNone(passdump.first_divergence({"cse": body}, {"cse": changed_note}, ["cse"]))

    def test_flagged_label_reference_renumbers_but_retains_flags(self):
        jump = "(jump_insn 12 11 13 (set (pc) (label_ref/s 1695)) -1 (nil) (nil))"
        a = passdump.canonical(passdump.items(jump))
        self.assertEqual(a, passdump.canonical(passdump.items(jump.replace("1695", "1685"))))
        self.assertNotEqual(a, passdump.canonical(passdump.items(jump.replace("/s", ""))))

    def test_selected_report_does_not_claim_other_passes(self):
        self.assertIn("after greg", passdump.divergence_report(None, "A", "B", selected="greg")[0])
        found = passdump.first_divergence({"greg": A}, {"greg": ""}, ["greg"])
        self.assertIn("selected pass: greg", passdump.divergence_report(found, "A", "B", selected="greg")[0])

    def test_first_differing_pass_and_its_insns(self):
        base = passdump.function_section(A, "F")
        no_note = base.replace('(note 9 8 10 "" NOTE_INSN_LOOP_END)\n', "")
        a = {"rtl": base, "regmove": base}
        b = {"rtl": base, "regmove": no_note}
        found = passdump.first_divergence(a, b, ["rtl", "regmove"])
        self.assertEqual(found[0], "regmove")
        text = "\n".join(passdump.divergence_report(found, "A", "B", passdump.diff_counts(a, b, ["rtl", "regmove"])))
        self.assertIn("first pass that differs: regmove", text)
        self.assertIn("NOTE_INSN_LOOP_END", text)
        self.assertIn("regmove 1", text)


if __name__ == "__main__":
    unittest.main()
