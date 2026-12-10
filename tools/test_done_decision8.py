"""Tests for done.py's reviewed decision-8 subtraction from the frozen literal-param count."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import done  # noqa: E402

SOURCE = {
    "src/a.c": [
        "void A_Set(struct T *p)",
        "{",
        "    WordFlags_Set(2, &p->flags);",
        "    WordFlags_Set(2, &p->flags);",
        "}",
        "void B_Other(struct T *p)",
        "{",
        "    WordFlags_Set(2, &p->flags);",
        "    Thing(4);",
        "}",
    ],
}

LINT = "\n".join([
    "src/a.c:3: warning [literal-param] WordFlags_Set(2, &p->flags);  (WordFlags_Set argument mask)",
    "src/a.c:4: warning [literal-param] WordFlags_Set(2, &p->flags);  (WordFlags_Set argument mask)",
    "src/a.c:8: warning [literal-param] WordFlags_Set(2, &p->flags);  (WordFlags_Set argument mask)",
    "src/a.c:9: warning [literal-param] Thing(4);  (Thing argument x)",
    "warning  literal-param           4",
    "steering debt: 4 constant uses",
])


def row(function, helper="WordFlags_Set", mask="2"):
    return {"file": "src/a.c", "function": function, "helper": helper, "mask": mask}


class Decision8Test(unittest.TestCase):
    def setUp(self):
        self.lint = done.parse_linter(LINT)

    def matches(self, rows):
        return done.decision8_matches(self.lint, rows, read=lambda path: SOURCE[path])

    def test_parse_keeps_site_text(self):
        self.assertEqual(len(self.lint["texts"]), 4)
        self.assertIn("WordFlags_Set(2", self.lint["texts"][0])

    def test_each_row_excuses_one_site(self):
        self.assertEqual(self.matches([row("A_Set")]), 1)
        self.assertEqual(self.matches([row("A_Set"), row("A_Set")]), 2)
        # A third row for A_Set has no third site there: an unlisted or extra row does not count.
        self.assertEqual(self.matches([row("A_Set")] * 3), 2)

    def test_function_helper_and_mask_must_agree(self):
        self.assertEqual(self.matches([row("Missing")]), 0)
        self.assertEqual(self.matches([row("A_Set", mask="1")]), 0)
        self.assertEqual(self.matches([row("A_Set", helper="Flags_MaskedWord")]), 0)
        self.assertEqual(self.matches([row("B_Other", helper="Thing", mask="4")]), 1)

    def test_call_args_handles_nested_parentheses(self):
        self.assertEqual(done.call_args("if (F(g(x), 1))", "F"), [["g(x)", "1"]])


if __name__ == "__main__":
    unittest.main()
