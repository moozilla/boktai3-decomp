"""scope.py shapes: the rewrite catalog around one statement (tools/scope/shapes.py)."""
import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "tools", "scope"))
import shapes  # noqa: E402

SRC = """void F(u16 *buf, u32 factor)
{
    u32 i;
    u32 color;
    u32 blue;
    u32 r, b, x;
    for (i = 0; i < 16; i++) {
        color = buf[i];
        blue = 0x7C00;
        blue &= color;
        b = (blue * factor) & 0x1F0000;
        x = 3;
        buf[i] = b >> 16;
        gY = 4;
    }
}
"""


def names(line, src=SRC):
    return {n: t for n, t, _ in shapes.rewrites(src, "F", line)}


class Catalog(unittest.TestCase):
    def test_swap_compound_and_join(self):
        v = names(10)
        self.assertIn("blue = color & blue;", v["swap"])
        self.assertIn("blue = blue & color;", v["compound"])
        self.assertIn("blue = 0x7C00 & color;", v["join"])
        self.assertNotIn("blue = 0x7C00;", v["join"])

    def test_split_and_temp(self):
        v = names(11)
        self.assertIn("b = blue * factor;\n        b &= 0x1F0000;", v["split"])
        self.assertIn("u32 t = blue * factor;", v["temp"])
        self.assertIn("b = t & 0x1F0000;", v["temp"])
        self.assertIn("b = 0x1F0000 & (blue * factor);", v["swap"])

    def test_loop_forms(self):
        v = names(8)
        self.assertIn("i = 0;\n    while (i < 16) {", v["while"])
        self.assertIn("i++;\n    }", v["while"])
        self.assertIn("i = 0;\n    do {", v["do"])  # i = 0 < 16: no guard
        self.assertIn("} while (i < 16);", v["do"])

    def test_declaration_scope_from_a_list(self):
        v = names(11)
        self.assertIn("u32 r, x;", v["inner"])
        self.assertIn("for (i = 0; i < 16; i++) {\n        u32 b;", v["inner"])
        self.assertIn("    u32 r, x;\n    u16 b;", v["type u16"])

    def test_moves_respect_dependences_and_memory(self):
        v = names(12)  # x = 3: independent of b's statement above, not of the store below? both fine
        self.assertIn("x = 3;\n        b = (blue * factor) & 0x1F0000;", v["up"])
        self.assertIn("down", v)
        self.assertNotIn("up", names(14))  # gY = 4 is a store to memory, as is buf[i] = ...
        self.assertNotIn("down", names(9))  # blue = 0x7C00 then blue &= color: dependent

    def test_separate_and_inline(self):
        src = SRC.replace("        x = 3;\n", "        x = color + 1;\n        gZ = x;\n")
        v = names(12, src)
        self.assertIn("gZ = color + 1;", v["inline"])
        self.assertIn("x2 = color + 1;\n        gZ = x2;", v["separate"])

    def test_branches_moves_the_tail_into_each_arm(self):
        src = """void F(struct S *self, struct E *e)
{
    u32 d;
    if (self->flags & 256)
        d = self->direction;
    else {
        d = Atan(self->x);
    }
    e->direction = d;
}
"""
        v = {n: t for n, t, _ in shapes.rewrites(src, "F", 9)}
        self.assertIn("    if (self->flags & 256) {\n        d = self->direction;\n        e->direction = d;\n    }",
                      v["branches"])
        self.assertIn("        d = Atan(self->x);\n        e->direction = d;\n    }\n}", v["branches"])
        self.assertIn("e->direction = self->direction;", v["branches="])
        self.assertIn("e->direction = Atan(self->x);", v["branches="])
        self.assertNotIn("d = self->direction;", v["branches="])
        # an arm that returns does not reach the tail; an if without else has no arms to move it into
        ret = src.replace("        d = Atan(self->x);\n", "        return;\n")
        v = {n: t for n, t, _ in shapes.rewrites(ret, "F", 9)}
        self.assertIn("        return;\n    }\n}", v["branches"])
        self.assertIn("        e->direction = self->direction;\n    else {\n        return;", v["branches="])
        no_else = "void F(int *p, int a)\n{\n    if (a)\n        a = 2;\n    *p = a;\n}\n"
        self.assertNotIn("branches", {n for n, _, _ in shapes.rewrites(no_else, "F", 5)})

    def test_separate_does_not_take_a_store_through_x_for_its_next_assignment(self):
        src = """void F(int n)
{
    u16 *cell;
    cell = G(3);
    while (n > 0) {
        *cell = n;
        cell++;
        n--;
    }
}
"""
        self.assertNotIn("separate", {n for n, _, _ in shapes.rewrites(src, "F", 4)})
        # a value that flows past its block to a conditional reassignment is not separable
        cond = """int F(int m)
{
    int day;
    {
        day = 0;
    }
    if (m < 3)
        day = 1;
    return day;
}
"""
        self.assertNotIn("separate", {n for n, _, _ in shapes.rewrites(cond, "F", 5)})

    def test_else_writes_the_tail_in_both_arms_of_an_if_without_else(self):
        src = """int F(int d, int o, int m)
{
    int i;
    for (i = 0; i <= 3; i++) {
        if (d != o) {
            if (G(d) >= 0)
                return d;
        }
        d = (d + 1) & m;
    }
    return -1;
}
"""
        v = {n: t for n, t, _ in shapes.rewrites(src, "F", 9)}
        self.assertIn("        if (d != o) {\n            if (G(d) >= 0)\n                return d;\n"
                      "            d = (d + 1) & m;\n        } else {\n            d = (d + 1) & m;\n        }\n    }",
                      v["else"])
        self.assertIn("        if (d == o) {\n            d = (d + 1) & m;\n        } else {\n            if (G(d)",
                      v["else!"])
        self.assertEqual(shapes.negate("a < b"), "a >= b")
        self.assertEqual(shapes.negate("p->n"), "!(p->n)")
        self.assertEqual(shapes.negate("x"), "!x")

    def test_postinc_folds_and_splits_the_index_increment(self):
        src = """void F(u8 *a, u8 *b, int n)
{
    int i = 0;
    while (i < n) {
        b[n] = a[i];
        Call(n);
        i++;
    }
}
"""
        v = {n: t for n, t, _ in shapes.rewrites(src, "F", 5)}
        self.assertIn("        b[n] = a[i++];\n        Call(n);\n    }", v["postinc"])
        v = {n: t for n, t, _ in shapes.rewrites(v["postinc"], "F", 5)}
        self.assertIn("        b[n] = a[i];\n        i++;\n        Call(n);", v["postinc"])
        # a statement between that reads i blocks the fold
        blocked = src.replace("Call(n);", "Call(i);")
        self.assertNotIn("postinc", {n for n, _, _ in shapes.rewrites(blocked, "F", 5)})

    def test_not_a_statement(self):
        self.assertEqual(shapes.rewrites(SRC, "F", 7), [])  # the for header
        self.assertEqual(shapes.rewrites(SRC, "F", 4), [])  # a declaration


if __name__ == "__main__":
    unittest.main()
