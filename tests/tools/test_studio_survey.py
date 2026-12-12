"""Play from a real battery and from a room that needs a caller."""
import gzip
import json
import os
from pathlib import Path
import shutil
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools/studio")]
from play import ROM, TYPES, WASM
from play.survey import TEMPLATE, trial, verify

READY = all(p.is_file() for p in (ROM, TYPES, WASM, ROOT / "tests/saves" / TEMPLATE)) and shutil.which("node")
EMULATOR = any(os.access(p, os.X_OK) for p in filter(None, (
    os.getenv("BOKTAI3_HARNESS"), ROOT / "build/emu/harness", ROOT / "tools/emu/harness")))


class SurveyTests(unittest.TestCase):
    def test_a_poll_failure_counts_even_with_agreeing_pixels(self):
        row = dict(check=dict(first={"tick": 0}, pixels=0))
        self.assertEqual(verify(row), "different")
        row["check"].update(first=None, pixels=1)
        self.assertEqual(verify(row), "different")
        row["check"].update(pixels=0)
        self.assertEqual(verify(row), "agree")
        self.assertEqual(verify({}), "")
        self.assertEqual(verify({"check": {"error": "stopped"}}), "error")

    @unittest.skipUnless(READY, "build the game port and types")
    def test_checkpoint_records_functions_at_each_side_of_arrival(self):
        with tempfile.TemporaryDirectory() as d:
            r = trial(Path(d), TEMPLATE, None, None)
            self.assertIsNotNone(r["scene"])
            self.assertEqual(verify(r), "")
            calls = json.loads(gzip.decompress((Path(d) / (TEMPLATE + ".calls.gz")).read_bytes()))
            for phase, lo, hi in (("load", r["entranceFrame"], r["start"]["frame"]),
                                  ("play", r["start"]["frame"], r["end"]["frame"])):
                hits = calls[phase]
                self.assertTrue(hits)
                self.assertEqual(len(hits), len({a for a, t in hits}))
                self.assertTrue(all(a % 2 == 0 and lo <= t < hi for a, t in hits))

    @unittest.skipUnless(READY and EMULATOR, "requires game port and mGBA harness")
    def test_menu_returns_without_an_invalid_jump(self):
        with tempfile.TemporaryDirectory() as d:
            r = trial(Path(d), TEMPLATE, 1777, 50, rom=True)
            self.assertEqual((r["status"], r["caller"], r["start"]["scene"]), ("caller", 2202, 2202))
            self.assertEqual(r["end"]["scene"], 2201)
            self.assertEqual(verify(r), "agree")
            self.assertGreater(r["check"]["polls"], 0)


if __name__ == "__main__":
    unittest.main()
