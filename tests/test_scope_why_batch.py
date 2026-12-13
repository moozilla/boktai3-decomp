"""One CSE trace must give the same evidence as independent why invocations."""
from pathlib import Path
import tempfile
import unittest

from tools.matchsearch.evaluator import _load_scope


class BatchTrace(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.scope, _ = _load_scope(Path(__file__).resolve().parents[1])

    def test_preserve_passes_paths_and_repeated_visits(self):
        def visit(uid):
            return (f"cse_why insn {uid} set 0 (block cuid 4..7)\n"
                    "  src          cost     0  (reg:SI 41)\n"
                    "  class        cost     0  entered at insn     2  canon    35  (reg:SI 35)\n"
                    "  (equal cost order: src_folded, src, src_eqv, src_related, then class)\n")
        def trace(first, second):
            return ("cse pass 1 f\n" + first + second +
                    "path pass=1 from=20 to=39 cuid=4..7 branches=1: 26\n"
                    "eqv uid=33 reg=44\n" + second + first +
                    "cse pass 2 f\n" + second + first)
        batch = trace(visit(7), visit(70))
        self.assertEqual(self.scope.select_why_trace(batch, 7), trace(visit(7), ""))
        self.assertEqual(self.scope.select_why_trace(batch, 70), trace("", visit(70)))
        self.assertEqual(self.scope.select_why_trace(batch, 71), trace("", ""))

    def test_count_direct_and_inline_macro_callers_once_per_file(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            (root / "src").mkdir()
            (root / "include").mkdir()
            (root / "include/test.h").write_text(
                "#define SCALE(n) \\\n  do { n *= 2; } while (0)\n"
                "static inline void scale(int n) { SCALE(n); }\n")
            (root / "src/a.c").write_text("scale(n); SCALE(n); scale(n);")
            (root / "src/b.c").write_text("scale(n);")
            (root / "src/c.c").write_text("NOT_SCALE(n); notscale(n);")
            self.assertEqual(self.scope.shared_statement_macros(root=root),
                             [("SCALE", "include/test.h", 2, "n *= 2;")])
