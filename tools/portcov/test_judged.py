"""The committed judgment register agrees with the reviewer's readings, the recipe tree and
symbols/functions.csv (`judged.py --check`). A rename batch that leaves an old name in a
`notShown` list fails here, before a ledger rebuild stops on it."""
import os
from pathlib import Path
import shutil
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import judged


class CommittedRegisterTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which('node'), 'the testbench scenario list needs node')
    def test_committed_register_is_consistent(self):
        cwd = os.getcwd()
        os.chdir(ROOT)
        try:
            self.assertEqual(judged.main(['--check']), 0, 'run python3 tools/portcov/judged.py --check')
        finally:
            os.chdir(cwd)


if __name__ == '__main__':
    unittest.main()
