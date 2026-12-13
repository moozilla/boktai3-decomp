"""A high-register SET can vanish after its reload took a scratch register."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from tools.matchsearch.evaluator import _load_scope


NAMES = """G Draw 151 0 1 146 1 10 =base+128
R Draw 31 912 0 71 a.c -
X Draw 31 912 start=2 pass=1 rotate=1 0:A 1:A 2:A 4:L23
R Draw 32 862 1 72 a.c -
X Draw 32 862 start=0 pass=1 rotate=1 0:A 1:A 2:L25 4:L23
I Draw 100 80 2 89 inherit
"""
GREG = """;; Function Draw

(insn 100 0 912 (set (reg:SI 4 r4) (reg:SI 0 r0)))
(note 912 100 862 "" NOTE_INSN_DELETED)
(insn 862 912 0 (set (reg:SI 12 ip) (reg:SI 1 r1)))
"""
LREG = """;; Function Draw

(insn 912 100 862 (set (reg:SI 151)
        (mem/u:SI (symbol_ref/u:SI ("*.LC5")) 0)) 1 (nil) (nil))
"""
LOOP = """;; Function Draw

Loop from 389 to 571: 78 real insns.
Insn 519: regno 151 (life 3), move-insn savings 2  moved to 912
"""


class DeletedReload(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.scope, _ = _load_scope(Path(__file__).resolve().parents[1])

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.wd = Path(tmp.name)
        for file, text in (("names.txt", NAMES), ("u.i.greg", GREG), ("u.i.lreg", LREG), ("u.i.loop", LOOP)):
            (self.wd / file).write_text(text)

    def test_explain_reaches_hoist_and_bounds_inherited_choices(self):
        s = self.scope
        self.assertEqual(s.reload_order(self.wd, "Draw"), [100, 912, 862])
        shift, _, detail = s.explain_spill(self.wd, "Draw", 32, 0, 1, str, str)
        self.assertEqual(shift, 1)
        msg = "\n".join(detail)
        self.assertIn("choice #31 took r0 for insn 912, p151 (=base+128) in r10", msg)
        self.assertIn("AGBCC_NOMOVE=519", msg)
        self.assertNotIn("inherited since", msg)

    def test_absence_or_reuse_in_another_function_is_not_evidence(self):
        s = self.scope

        def get():
            return s.deleted_reload_sets(self.wd, "Draw")

        self.assertIn(31, get())
        (self.wd / "u.i.loop").write_text(LOOP.replace("151", "152"))
        self.assertIsNone(get()[31][1])
        (self.wd / "u.i.loop").write_text(LOOP.replace("Draw", "Other"))
        self.assertIsNone(get()[31][1])
        (self.wd / "u.i.greg").write_text(GREG.replace("NOTE_INSN_DELETED", "NOTE_INSN_LOOP_END")
                                          + GREG.replace("Draw", "Other"))
        self.assertFalse(get())
        (self.wd / "u.i.greg").unlink()
        self.assertFalse(get())

    def test_low_register_or_absent_choice_does_not_qualify(self):
        path = self.wd / "names.txt"
        for modified in (NAMES.replace(" 10 =", " 2 ="), NAMES.replace("R Draw 31", "I Draw 31")):
            path.write_text(modified)
            self.assertFalse(self.scope.deleted_reload_sets(self.wd, "Draw"))

    def test_motion_control_is_isolated_and_respects_budget_and_overrides(self):
        s = self.scope
        rows = '[{"tag":"~","uid":862,"rom":"mov ip, r0","draft":"mov ip, r1"}]'
        (self.wd / "diff.json").write_text(rows)
        info = dict(wd=str(self.wd), obj_name="Draw", counts="1 ROM / 1 draft")
        for budget, knobs, expect in ((2, {}, True), (1, {}, False), (2, {"AGBCC_MOVE": "300"}, False)):
            output = StringIO()
            with patch.object(s, "score", side_effect=[(1, info), (0, {"counts": "MATCH"}),
                                                        (0, {"counts": "MATCH"})]) as score, \
                    patch.object(s, "rotation_hints"), patch.object(s, "spill_list_gap"), \
                    patch.dict(s.os.environ, {"SCOPE_SPILL_MAX": str(budget)}), redirect_stdout(output):
                self.assertEqual(s.cmd_spill("a.c", "Draw", knobs), 0)
            self.assertEqual(score.call_count, 3 if expect else 2)
            self.assertEqual(score.call_args_list[1].args[2], {**knobs, "AGBCC_SPILL": "32:1"})
            if expect:
                self.assertEqual(score.call_args_list[2].args[2], {"AGBCC_NOMOVE": "519"})
                self.assertIn("AGBCC_NOMOVE=519 gives MATCH", output.getvalue())

    def test_exact_full_score_after_a_mismatch_ignores_stale_diff(self):
        s = self.scope
        info = dict(wd=str(self.wd), obj_name="Draw")
        for name in ("diff.json", "diff.txt"):
            (self.wd / name).write_text("stale")
        output = StringIO()
        with patch.object(s, "compile_draft", return_value=(b"x", 0x08000000, info)), \
                patch.object(s, "inventory", return_value=(None, None, {"Draw": 1})), \
                patch.object(s, "rom_name", return_value="Draw"), \
                patch.object(s, "load_rom", return_value=b"x"), redirect_stdout(output):
            self.assertEqual(s.cmd_spill("a.c", "Draw", {}), 0)
        self.assertIn("MATCH", output.getvalue())
        self.assertIn("AGBCC_NOMOVE=519", output.getvalue())
        self.assertFalse((self.wd / "diff.json").exists())
        self.assertFalse((self.wd / "diff.txt").exists())


if __name__ == "__main__":
    unittest.main()
