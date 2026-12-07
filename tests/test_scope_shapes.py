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

    def test_not_a_statement(self):
        self.assertEqual(shapes.rewrites(SRC, "F", 7), [])  # the for header
        self.assertEqual(shapes.rewrites(SRC, "F", 4), [])  # a declaration


if __name__ == "__main__":
    unittest.main()
