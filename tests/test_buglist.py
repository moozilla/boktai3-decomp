import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))

import buglist  # noqa: E402


class BugListTest(unittest.TestCase):
    functions = {'TetherRing_IsTetherNearby': '08051B70', 'memcpy': '0824DA48'}

    def test_catalog_names_exist(self):
        functions = buglist.load_functions(ROOT / 'symbols' / 'functions.csv')
        self.assertEqual(buglist.check((ROOT / 'docs' / 'BUGS.md').read_text(), functions), [])

    def test_good_references(self):
        text = ('### U1. `TetherRing_IsTetherNearby` (08051B70): x\n'
                '| U1 | `TetherRing_IsTetherNearby` and `memcpy` | 08051B70 | y |\n'
                'see `memcpy` (0824DA48) and `gSTWIStatus`\n')
        self.assertEqual(buglist.check(text, self.functions), [])

    def test_renamed_function(self):
        problems = buglist.check('`TetherRing_IsNearby` (08051B70)\n', self.functions)
        self.assertEqual(len(problems), 2)

    def test_wrong_address(self):
        problems = buglist.check('| U1 | `TetherRing_IsTetherNearby` | 08051B72 | y |\n',
                                 self.functions)
        self.assertEqual(problems, ['1: `TetherRing_IsTetherNearby` is at 08051B70, not 08051B72'])


if __name__ == '__main__':
    unittest.main()
