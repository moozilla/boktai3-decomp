"""A signed formal fed exclusively by narrow direct table loads."""
import unittest

from tools.scope import formal_width

SOURCE = """typedef signed int s32;
typedef unsigned char u8;
extern u8 widths[10];
static inline int Fits(int cap, s32 size) { return cap + size < 40; }
void Plan(int cap, int i) {
    s32 width;
    width = widths[i];
    if (Fits(cap, width) == 0) return;
    width = widths[i+1];
    Fits(cap, width);
}
"""


class FormalWidth(unittest.TestCase):
    def test_replace_only_the_formal(self):
        found, = formal_width.candidates(SOURCE, "Plan", 1, 3)
        self.assertEqual((found.helper, found.formal, found.table, found.calls), ("Fits", "size", "widths", 2))
        self.assertEqual(found.source, SOURCE.replace("s32 size", "u8 size"))

    def test_conditional_or_escaped_value_is_not_direct(self):
        controls = [
            ("widths[i]", "widths[i] + 1"), ("widths[i]", "i ? widths[i] : 0"),
            ("widths[i];", "widths[i]; width++;"), ("Fits(cap, width);", "Fits(cap, cap);"),
            ("Fits(cap, width);", "Fits(cap, width + 1);"), ("cap + size", "cap + ++size"),
            ("cap + size", "cap + sizeof(size)"), ("s32 width;", "s32 width; int widths[2];"),
            ("static inline", "static"), ("extern u8", "extern s32"),
        ]
        for old, new in controls:
            with self.subTest(new=new):
                self.assertFalse(formal_width.candidates(SOURCE.replace(old, new), "Plan", 1, 3))

    def test_all_callers_and_predicted_range_must_agree(self):
        self.assertFalse(formal_width.candidates(SOURCE + "void G(void) { Fits(0, 300); }", "Plan", 1, 3))
        self.assertFalse(formal_width.candidates(SOURCE, "Other", 1, 3))
        self.assertFalse(formal_width.candidates(SOURCE, "Plan", 1, 1))
        self.assertFalse(formal_width.candidates("invalid C", "Plan", 1, 3))


if __name__ == "__main__":
    unittest.main()
