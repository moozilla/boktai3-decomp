"""`scope.py try` rows name their variant first.

Regression: try sorts rows best first. A worker cut the output to 60 columns, which kept the mark
and the counts but dropped the variant path at the end of the line. It read the MATCH row (the
fourth variant) as the first variant it had passed and landed a mismatching draft."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import scope  # noqa: E402


class TryRowTest(unittest.TestCase):
    def test_variant_named_before_counts(self):
        row = scope.try_row("MATCH", "MATCH VanargandProjectile_OnContact",
                            "../../tmp/scratch/oc4.c", "lines 16-26 (+6 -3)")
        self.assertIn("oc4.c", row[:30])
        self.assertTrue(row.endswith("../../tmp/scratch/oc4.c"))

    def test_sorted_rows_stay_identifiable_when_cut(self):
        rows = [scope.try_row("MATCH", "MATCH F", "/x/oc4.c", "line 3 (+1 -1)"),
                scope.try_row("worse", "1 ROM / 1 draft, shape 2", "/x/oc1.c", "line 2 (+1 -1)")]
        cut = [r[:30] for r in rows]
        self.assertIn("oc4.c", cut[0])
        self.assertIn("oc1.c", cut[1])

    def test_knob_row(self):
        row = scope.try_row("better", "2 ROM / 2 draft, shape 1", "AGBCC_PRI=x:+1", "knob")
        self.assertIn("AGBCC_PRI=x:+1", row)
        self.assertNotIn("[", row)


if __name__ == "__main__":
    unittest.main()
