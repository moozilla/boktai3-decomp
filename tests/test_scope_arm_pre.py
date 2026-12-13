"""ARM PRE analysis works from stock dumps and two direct register owners."""
from pathlib import Path
from unittest.mock import patch
import unittest

from tools.matchsearch.evaluator import _load_scope
from tools.scope import arm_pre as ap, armdump

GCSE = """Expression hash table (319 buckets, 2 entries)
Index 0 (hash value 1)
  (ashift:SI (reg/v:SI 251)
    (const_int 2))
Index 1 (hash value 208)
  (mem/s:SI (plus:SI (reg/v:SI 32)
    (const_int 60)) 2)
PRE: redundant insn 92 (expression 0) in bb 8, reaching reg is 82
PRE: redundant insn 96 (expression 1) in bb 8, reaching reg is 93
PRE/HOIST: end of bb 7, insn 140, copying expression 0 to reg 82
PRE: bb 7, insn 141, copying expression 1 in insn 75 to reg 93
PRE GCSE of F, pass 1: 100 bytes needed, 2 substs, 2 insns created
"""

GREG = """Register 82, refs = 4, live_length = 29, size = 1
Register 93, refs = 4, live_length = 29, size = 1
;; 82 conflicts: 32 82 93 2 3
;; 93 conflicts: 32 82 93 3 4
;; Register dispositions:
82 in 6  86 in 4  93 in 10
;; Hard regs used:  0 1 6 10
"""

DELTA = [(0xA88, 141, "ldr sl, [r0, #0x3c]", "ldr r6, [r0, #0x3c]"),
         (0xA8C, 140, "lsl r6, r3, #2", "lsl sl, r3, #2"),
         (0xB08, 94, "ldr r3, [r1, r6]", "ldr r3, [r1, sl]"),
         (0xB10, 98, "orr r3, r3, sl", "orr r3, r3, r6")]


class ArmOrder(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.scope, _ = _load_scope(Path(__file__).resolve().parents[1])
        cls.sections = {"addressof": "(insn 7 6 8 (use (reg:SI 30)))\n" * 639, "gcse": GCSE, "greg": GREG}
        cls.t = ap.table(cls.scope, cls.sections)

    def owners(self, delta=DELTA, greg=GREG, gcse=GCSE):
        return ap.reverse_pair(delta, ap.insertions(gcse), ap.allocation(greg), self.t["reaching"])

    def test_read_table_and_order(self):
        self.assertEqual(self.t["N"], 639)
        self.assertEqual(self.t["T"], 319)
        self.assertEqual(self.t["entries"][1], (208, "(mem/s:SI (plus:SI (reg/v:SI 32) (const_int 60)) 2)"))
        self.assertEqual(ap.allocation(GREG)[0][82], (4, 29, 2758))
        self.assertEqual(self.owners(), ((0, 82), (1, 93)))
        self.assertEqual(ap.exchange(self.t, self.owners()), {82: 1, 93: 0})

    def test_nearest_boundary_and_tied_bucket(self):
        self.assertEqual(ap.nearest(self.scope, 639, 319, {0: 14037, 1: 13925}), (321, 640, 643))
        self.assertEqual(ap.nearest(self.scope, 641, 321, {0: 14037, 1: 13925}), (319, 636, 639))
        self.assertIsNone(ap.nearest(self.scope, 639, 319, {0: 1, 1: 1}))
        self.assertIsNone(ap.nearest(self.scope, 639, 319, {0: 1}))
        # At T=11 both hit bucket 1. The lower index wins the first visit.
        self.assertEqual(ap.nearest(self.scope, 21, 11, {2: 12, 7: 1}), (13, 24, 27))

    def test_missing_ambiguous_or_wrong_table(self):
        for key, value in (("gcse", GCSE * 2), ("gcse", GCSE.replace("319", "321")),
                           ("gcse", GCSE.replace("Index 0", "Index 2")), ("addressof", ""), ("greg", "")):
            with self.subTest(key=key), self.assertRaises(SystemExit):
                ap.table(self.scope, dict(self.sections, **{key: value}))

    def test_require_two_distinct_tied_conflicting_owners(self):
        self.assertIsNone(self.owners(DELTA[1:]))
        self.assertIsNone(self.owners(greg=GREG.replace("93 in 10", "93 in 6")))
        self.assertIsNone(self.owners(greg=GREG.replace("length = 29", "length = 30", 1)))
        self.assertIsNone(self.owners(greg=GREG.replace("82 conflicts: 32 82 93", "82 conflicts: 32 82")))
        self.assertIsNone(self.owners(gcse=GCSE.replace("to reg 93", "to reg 94")))

    def test_unrelated_word_or_unknown_uid_disqualifies(self):
        for row in [(0, 1, "add r6, r3, #2", "add sl, r3, #3"),
                    (0, None, "add r6, r3, #2", "add sl, r3, #2"),
                    (0, 2, ".word r6", ".word sl")]:
            with self.subTest(row=row):
                self.assertIsNone(self.owners(DELTA + [row]))

    def test_stale_compiler_and_bad_hash_rejected(self):
        wrong = dict(self.sections, gcse=GCSE + "ARM_PRE_HASH 0 1 92\nARM_PRE_HASH 1 42 96\n")
        for response, explanation in [((wrong, "different"), "disagrees"), ((wrong, "same"), "bucket")]:
            with patch.object(armdump, "diagnostic_compiler", return_value=Path(__file__)), \
                    patch.object(armdump, "compile_sections", return_value=response), \
                    self.assertRaisesRegex(SystemExit, explanation):
                ap.replay(self.scope, "f.c", "F", "", "same", self.t, self.owners())

    def test_mark_uid_in_one_function_only(self):
        insn = "\tldr r6, [r0]\t@ 22\t*movsi_insn/3\t[length = 4]\n"
        asm = "A:\n" + insn + "F:\n" + insn + "\t.size F,.-F\nB:\n" + insn
        marked, markers = armdump.mark_asm(asm, "F")
        self.assertEqual(markers, {".scope_arm_0": 22})
        self.assertEqual(marked.replace(".scope_arm_0:\n", ""), asm)
        self.assertIn("F:\n.scope_arm_0:\n", marked)
        with self.assertRaises(SystemExit):
            armdump.mark_asm(asm, "OTHER")


if __name__ == "__main__":
    unittest.main()
