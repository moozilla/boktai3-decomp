"""scope.py try: one batch with a matching and a non-matching variant gives each its own verdict, and a
batch on a unit of several functions never scores a function nobody named.

The bug this guards: `scope.py UNIT.c try V...` with no FUNC on a matched unit of several functions
fell back to the unit's last definition when the last-scoped function was elsewhere, so every variant
of a StatusScreen_FadeAndExit batch was scored as NumericOverlay_ClearActive and printed MATCH."""
from pathlib import Path
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
UNIT = "src/ui/status_screen/status_screen_fade.c"
FUNC = "StatusScreen_FadeAndExit"
# a valid rewrite of one channel that does not match (a cached color instead of the field: 15/15)
MATCHING_LINE = "int g = ((*entry & 0x3E0) * factor) & 0xF800;"
CHANGED_LINE = "u16 color = *entry; int g = ((color & 0x3E0) * factor) & 0xF800;"


def ready():
    return (ROOT / "baserom.gba").exists() and (ROOT / "build" / "scope" / "agbcc" / "gcc" / "agbcc").exists()


@unittest.skipUnless(ready(), "needs the ROM and scope's agbcc (tools/scope/build_agbcc.sh)")
class TryBatch(unittest.TestCase):
    def setUp(self):
        self.run_name = f"test-try-{os.getpid()}"
        self.work = ROOT / "build" / "scope" / self.run_name
        self.work.mkdir(parents=True, exist_ok=True)
        self.tmp = Path(tempfile.mkdtemp(dir=self.work))
        text = (ROOT / UNIT).read_text()
        self.assertIn(MATCHING_LINE, text)
        self.same = self.tmp / "same.c"
        self.same.write_text(text)
        self.changed = self.tmp / "changed.c"
        self.changed.write_text(text.replace(MATCHING_LINE, CHANGED_LINE))

    def tearDown(self):
        shutil.rmtree(self.work, ignore_errors=True)

    def scope(self, *args):
        env = dict(os.environ, SCOPE_SERVER="0", SCOPE_RUN=self.run_name)
        r = subprocess.run([sys.executable, str(ROOT / "tools" / "scope" / "scope.py"), *args],
                           cwd=ROOT, env=env, capture_output=True, text=True, timeout=600)
        return r.returncode, r.stdout + r.stderr

    def rows(self, out):
        """{variant file name: verdict and counts}"""
        return {Path(m[3]).name: m[1] + " " + m[2] for m in re.finditer(r"^  (\S+)\s+(.*?)\s+(\S+\.c)\b", out, re.M)}

    def test_matching_and_nonmatching_in_one_batch(self):
        code, out = self.scope(UNIT, "try", str(self.same), str(self.changed), FUNC)
        rows = self.rows(out)
        self.assertIn(f"{FUNC}: base {UNIT}: MATCH", out)
        self.assertTrue(rows["same.c"].startswith("MATCH"), out)
        self.assertIn(FUNC, rows["same.c"], "a MATCH row names the function it scored")
        self.assertNotIn("MATCH", rows["changed.c"], out)
        self.assertRegex(rows["changed.c"], r"\d+ ROM / \d+ draft")
        # the same two variants, the other order: verdicts follow the file, not the position
        code, out = self.scope(UNIT, "try", str(self.changed), str(self.same), FUNC)
        rows2 = self.rows(out)
        self.assertTrue(rows2["same.c"].startswith("MATCH"), out)
        self.assertNotIn("MATCH", rows2["changed.c"], out)

    def test_no_function_named_on_a_unit_of_several_refuses(self):
        (self.work / "LAST").write_text("SpriteTrail_CreateFixedEffect")  # scoped last in another unit
        code, out = self.scope(UNIT, "try", str(self.same), str(self.changed))
        self.assertNotEqual(code, 0)
        self.assertIn("name the one to score", out)
        self.assertNotIn("MATCH", out)

    def test_no_function_named_uses_the_one_scoped_last(self):
        (self.work / "LAST").write_text(FUNC)
        code, out = self.scope(UNIT, "try", str(self.changed))
        self.assertIn(f"{FUNC}: base", out)
        self.assertNotIn("MATCH", self.rows(out)["changed.c"])


if __name__ == "__main__":
    unittest.main()
