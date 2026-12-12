"""Pass comparisons on stock agbcc_arm, without a ROM or compiler."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools" / "scope"))
import armdump  # noqa: E402


def section(reg):
    return f";; Function F\n(insn 7 6 8 (set (reg:SI 40) (reg:SI {reg})) -1 (nil) (nil))\n"


class TestArmDump(unittest.TestCase):
    def test_hard_regs_survive_renumbering(self):
        before = {"sched": section(27), "sched2": section(25)}
        after = {"sched": section(33), "sched2": section(26)}
        report = armdump.diff(before, after, armdump.PASSES)
        self.assertIn("differs: sched2", report[0])
        self.assertIn("sched2 1", report[1])

    def test_missing_stage_is_not_equality(self):
        with self.assertRaisesRegex(SystemExit, "sched2"):
            armdump.diff({"greg": section(0)}, {"greg": section(0), "sched2": section(0)}, armdump.PASSES)

    def test_no_thumb_overrides(self):
        armdump.require_plain({})
        with self.assertRaisesRegex(SystemExit, "stock"):
            armdump.require_plain({"AGBCC_PRI": "98:1"})


if __name__ == "__main__":
    unittest.main()
