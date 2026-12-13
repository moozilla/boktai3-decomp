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


class Conditions(unittest.TestCase):
    def test_story_bounds_flag_and_unknown_conditions(self):
        from play.guards import plan
        values = bytearray(1024)
        values[0x14e] = 0xe2
        values[0x6e] = 0x82
        entry = dict(id=3, guards=["({ proc_1200 } == 1)", "(r708[0x14e.2]:t4 == 1)",
                                   "(((progress >= 93) && (r708[0x6f]:t2 >= 2)))"])
        proposed, info = plan(values, entry)
        self.assertEqual(len(info["changes"]), 4)
        self.assertEqual((proposed[0x6e], proposed[0x14e], proposed[0x3c], proposed[0x6f]),
                         (0x8a, 0xe6, 93, 2))
        self.assertEqual(plan(proposed, entry)[1], dict(changes=[], unresolved=[]))
        for guard in ("(r700[0x29]:t2)", "(progress < 70)", "({ command 0x814c i: 13 })", "(r708[0x400]:t2 == 1)"):
            kept, result = plan(values, dict(id=3, guards=[*entry["guards"], guard]))
            self.assertEqual(result["changes"], [])
            self.assertTrue(result["unresolved"])
            self.assertEqual(kept, values)
        self.assertEqual(values[0x6e], 0x82)

    @unittest.skipUnless(ROM.is_file() and (ROOT / "tests/saves" / TEMPLATE).is_file(), "needs local game")
    def test_conditional_door_can_be_tried_with_or_without_its_area_element(self):
        from assets import saves
        from play.staging import prepare, prerequisites
        from play.scripts import stage
        path = ROOT / "tests/saves" / TEMPLATE
        original = path.read_bytes()
        hint = prerequisites(TEMPLATE, 5717, 9)
        self.assertEqual(len(hint["changes"]), 1)
        change = hint["changes"][0]
        self.assertEqual((change["storage"], change["before"], change["after"]), ("r708:0x1bc:t2", 0, 4))
        for assist in (True, False):
            data, meta = prepare(TEMPLATE, 5717, 9, assist)
            self.assertEqual(meta["changes" if assist else "suggested"], [change])
            result = stage(dict(save=TEMPLATE, scene=5717, entrance=9, assist=assist))
            self.assertEqual(result["setup"]["assist"], assist)
            with tempfile.TemporaryDirectory() as d:
                trial_path = Path(d) / "trial.sav"
                trial_path.write_bytes(data)
                for current in saves.read_sav(trial_path)["copies"].values():
                    self.assertTrue(current["ok"])
                    self.assertEqual(current["vars"][0x1bc], 4 if assist else 0)
                    self.assertEqual(saves.fields(current)["entrance"], 9)
        self.assertEqual(original, path.read_bytes())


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
    def test_assisted_entrance_has_a_player_and_matches_the_cartridge(self):
        with tempfile.TemporaryDirectory() as d:
            r = trial(Path(d), TEMPLATE, 5717, 9, rom=True)
            self.assertEqual((r["status"], r["start"]["scene"], verify(r)), ("moved", 5717, "agree"))
            self.assertEqual(r["setup"]["changes"][0]["after"], 4)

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
