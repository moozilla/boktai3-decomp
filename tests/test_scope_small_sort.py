"""`scope.py` explains local-alloc's hand sort of exactly three quantities (fact 38)."""
from pathlib import Path
import tempfile
import unittest

from tools.matchsearch.evaluator import _load_scope

# PlayerCue_UpdateFacingPose's then-branch with `p->facing = (8 - p->dir) >> 1;`: dir, the
# 8 / difference / shift chain and the facing address, in qty-number order.
BLOCK4 = """L sub_08241714 3 40 0 17500 4 12 7 0 0 value
L sub_08241714 4 53 0 5000 2 6 2 0 0 -
L sub_08241714 4 56 1 15000 4 12 6 0 1 -
L sub_08241714 4 59 2 10000 10 12 2 0 0 -
"""


class SmallSort(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.scope, _ = _load_scope(Path(__file__).resolve().parents[1])

    def test_three_qtys_compare_qty_numbers(self):
        # qty 1 beats qty 0 and qty 2 does not beat qty 1: the two swaps of 0 and 1 cancel
        used, real = self.scope.small_sort_order([5000, 15000, 10000])
        self.assertEqual(used, [0, 1, 2])
        self.assertEqual(real, [1, 2, 0])

    def test_rising_priorities_reverse(self):
        used, real = self.scope.small_sort_order([1, 2, 3])
        self.assertEqual(used, [2, 1, 0])
        self.assertEqual(real, [2, 1, 0])

    def test_rising_three_both_adjacent_ties_promote_first(self):
        qtys = {0: (99, 3000, "game", 0), 1: (102, 10000, "-", 0), 2: (103, 13333, "-", 0)}
        self.assertEqual(self.scope.small_sort_ties(qtys), ((99, 7000), (103, -3333)))
        self.assertEqual(self.scope.small_sort_order([10000, 10000, 13333])[0], [0, 2, 1])
        self.assertEqual(self.scope.small_sort_order([3000, 10000, 10000])[0], [0, 1, 2])
        self.assertEqual(self.scope.small_sort_order([9999, 10000, 13333])[0], [2, 1, 0])
        self.assertEqual(self.scope.small_sort_order([3000, 10000, 10001])[0], [2, 1, 0])
        qtys[2] = (103, 13333, "-", 1)
        self.assertFalse(self.scope.small_sort_ties(qtys))  # a physical suggestion goes first

    def test_rising_note_includes_both_thresholds(self):
        with tempfile.TemporaryDirectory() as wd:
            Path(wd, "names.txt").write_text(BLOCK4.replace("56 1 15000", "56 1 7000"))
            note = self.scope.small_sort_note(wd, "sub_08241714", 4)
            self.assertIn("AGBCC_PRI=53:+2000 or AGBCC_PRI=59:-3000", note)

    def test_two_and_four_qtys_sort_by_priority(self):
        self.assertEqual(self.scope.small_sort_order([1, 2])[0], [1, 0])
        self.assertEqual(self.scope.small_sort_order([1, 4, 3, 2])[0], [1, 2, 3, 0])

    def test_note_names_the_order(self):
        with tempfile.TemporaryDirectory() as wd:
            Path(wd, "names.txt").write_text(BLOCK4)
            note = self.scope.small_sort_note(wd, "sub_08241714", 4)
            self.assertIn("exactly three local quantities", note)
            self.assertIn("allocated as 53 (priority 5000), 56 (priority 15000), 59", note)
            self.assertIsNone(self.scope.small_sort_note(wd, "sub_08241714", 3))


if __name__ == "__main__":
    unittest.main()
