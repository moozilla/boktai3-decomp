"""tools/check.py removes its build/check/run-* scratch folder on exit; --keep leaves it.

Needs a built tree (build/boktai3.elf and baserom.gba); skipped otherwise."""
import glob
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
UNIT = "src/system/clock/sun_clock.c"


@unittest.skipUnless(os.path.exists(os.path.join(ROOT, "build", "boktai3.elf"))
                     and os.path.exists(os.path.join(ROOT, "baserom.gba")), "needs a built tree")
class CheckCleanup(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory(dir=os.path.join(ROOT, "build"))
        self.addCleanup(scratch.cleanup)
        self.scratch = scratch.name

    def runs(self):
        return set(glob.glob(os.path.join(self.scratch, "run-*")))

    def check(self, src, *flags):
        return subprocess.run([sys.executable, os.path.join(ROOT, "tools", "check.py"), src, *flags],
                              cwd=ROOT, capture_output=True, text=True,
                              env={**os.environ, "BOKTAI3_CHECK_DIR": self.scratch})

    def test_scratch_folder_removed_on_match(self):
        r = self.check(UNIT)
        self.assertIn("MATCH", r.stdout)
        self.assertEqual(self.runs(), set())
        self.assertNotIn("artifacts:", r.stdout)

    def test_scratch_folder_removed_on_mismatch_and_failure(self):
        with tempfile.TemporaryDirectory(dir=os.path.join(ROOT, "build")) as d:
            bad = os.path.join(d, "bad.c")
            src = (Path(ROOT) / UNIT).read_text()
            mutated = src.replace("hourA > 23", "hourA > 22", 1)
            self.assertNotEqual(mutated, src, "the mutation site moved; pick another constant in " + UNIT)
            Path(bad).write_text(mutated)
            r = self.check(bad)
            self.assertIn("MISMATCH", r.stdout)
            broken = os.path.join(d, "broken.c")
            Path(broken).write_text(src + "\nthis is not C\n")
            r = self.check(broken)
            self.assertNotEqual(r.returncode, 0)
        self.assertEqual(self.runs(), set())

    def test_draft_uses_original_unit_tables_and_catches_a_data_only_change(self):
        src = "src/effects/bat_flock.c"
        original = (Path(ROOT) / src).read_text()
        scratch = Path(self.scratch) / "unrelated-name.c"
        scratch.write_text(original)
        same = self.check(src, "--draft", str(scratch), "--match-only")
        self.assertEqual(same.returncode, 0, same.stdout + same.stderr)
        self.assertIn(".data: MATCH", same.stdout)
        # Change a callback while retaining the size and address of the array.
        changed = original.replace("BatFlockBat_Launch,", "BatFlockBat_Wander,", 1)
        self.assertNotEqual(changed, original)
        scratch.write_text(changed)
        bad = self.check(src, "--draft", str(scratch), "--match-only")
        self.assertEqual(bad.returncode, 1, bad.stderr)
        self.assertIn(": MATCH (", bad.stdout)
        self.assertIn(".data: MISMATCH", bad.stdout)
        summary = self.check(src, "--draft", str(scratch), "--json")
        self.assertEqual(summary.returncode, 1, summary.stderr)
        report = json.loads(summary.stdout)
        self.assertEqual(report["different_byte_count"], 0)
        self.assertFalse(report["owned_data_match"])
        self.assertEqual(report["status"], "mismatch")
        self.assertEqual(original, (Path(ROOT) / src).read_text())
        self.assertEqual(scratch.read_text(), changed)
        self.assertEqual(self.runs(), set())

    def test_draft_cannot_drop_the_function_list_or_record_in_the_owner(self):
        scratch = Path(self.scratch) / "incomplete.c"
        scratch.write_text("void Unrelated(void) {}")
        r = self.check(UNIT, "--draft", str(scratch))
        self.assertIn("function list", r.stderr)
        self.assertNotEqual(r.returncode, 0)
        r = self.check(UNIT, "--draft", str(scratch), "--nonmatching", "--record")
        self.assertIn("--draft", r.stderr)
        self.assertNotEqual(r.returncode, 0)
        self.assertEqual(self.runs(), set())

    def test_keep_leaves_the_folder(self):
        r = self.check(UNIT, "--keep")
        (run,) = self.runs()
        self.assertTrue(os.path.exists(os.path.join(run, "comparison.json")))
        self.assertIn("artifacts: " + os.path.relpath(run, ROOT), r.stdout)


if __name__ == "__main__":
    unittest.main()
