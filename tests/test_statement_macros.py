"""A do { ... } while (0) macro without a family (3 users in 2 files) counts as a barrier; a family is ordinary C."""
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "scope"))

import statement_macros as sm  # noqa: E402
import land  # noqa: E402

ONCE = """#define BUMP(c) \\
    do { \\
        (*(c))++; \\
    } while (0)
void f(u8 *c) { BUMP(c); }
"""
SHARED_DEF = """#define DELTAS(a, b) \\
    do { \\
        a = b; \\
    } while (0)
"""


class StatementMacros(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        for sub in ("src/fn", "include", "src/lib"):
            (self.root / sub).mkdir(parents=True)
        (self.root / "src/fn/once.c").write_text(ONCE)
        (self.root / "include/deltas.h").write_text(SHARED_DEF)
        (self.root / "src/fn/a.c").write_text('#include "deltas.h"\nvoid a(void) { DELTAS(x, y); }\n')
        (self.root / "src/fn/b.c").write_text('#include "deltas.h"\nvoid b(void) { DELTAS(x, y); }\n')
        (self.root / "src/fn/c.c").write_text('#include "deltas.h"\nvoid c(void) { DELTAS(x, y); }\n')
        (self.root / "src/lib/lib.c").write_text("#define COPY(d, s) do { d = s; } while (0)\n"
                                                 "void l(void) { COPY(x, y); }\n")

    def tearDown(self):
        self.tmp.cleanup()

    def test_single_use_names(self):
        names = sm.single_use_names(self.root)
        self.assertIn("BUMP", names)
        self.assertNotIn("DELTAS", names)  # three functions in three files
        self.assertNotIn("COPY", names)  # library code is the original authors'

    def test_warm_counts_follow_an_added_edited_and_removed_call(self):
        path = self.root / "src/fn/extra.c"
        self.assertIn("BUMP", sm.single_use_names(self.root))
        path.write_text("void t(void) { BUMP(x); }")
        self.assertIn("BUMP", sm.single_use_names(self.root))  # two users: no family yet
        path.write_text("void t(void) { BUMP(x); }\nvoid u(void) { BUMP(x); }")
        self.assertNotIn("BUMP", sm.single_use_names(self.root))
        path.write_text("void t(void) { CALL(x); }")
        self.assertIn("BUMP", sm.single_use_names(self.root))
        path.unlink()
        self.assertIn("BUMP", sm.single_use_names(self.root))

    def test_disk_counts_reload_and_follow_same_size_edits(self):
        build = self.root / "build"
        build.mkdir()
        path = self.root / "src/fn/extra.c"
        path.write_text("void t(void) { CALL(x); }")
        self.assertIn("BUMP", sm.single_use_names(self.root))
        with patch.object(sm, "_file_counts", side_effect=AssertionError("unexpected rescan")):
            self.assertIn("BUMP", sm.single_use_names(self.root))

        path.write_text("void t(void) { BUMP(x); }\nvoid u(void) { BUMP(x); }")
        self.assertNotIn("BUMP", sm.single_use_names(self.root))
        path.unlink()
        self.assertIn("BUMP", sm.single_use_names(self.root))

    def test_disk_file_cache_scans_only_changed_sources(self):
        (self.root / "build").mkdir()
        path = self.root / "src/fn/a.c"
        self.assertIn("BUMP", sm.single_use_names(self.root))
        self.assertNotIn("DELTAS", sm.single_use_names(self.root))
        path.write_text(path.read_text().replace("DELTAS", "BUMP") + "void a2(void) { BUMP(x); }\n")
        sm._scan_file.cache_clear()
        with patch.object(sm, "_scan_file", wraps=sm._scan_file) as scan:
            names = sm.single_use_names(self.root)
        self.assertNotIn("BUMP", names)
        self.assertIn("DELTAS", names)
        self.assertEqual([Path(call.args[0]) for call in scan.call_args_list], [path.resolve()])

    def test_corrupt_disk_counts_are_rebuilt(self):
        build = self.root / "build"
        build.mkdir()
        cache = build / "statement-macros.json"
        cache.write_text("{")
        self.assertIn("BUMP", sm.single_use_names(self.root))
        with patch.object(sm, "_file_counts", side_effect=AssertionError("unexpected rescan")):
            self.assertIn("BUMP", sm.single_use_names(self.root))

    def test_draft_replacing_its_own_file(self):
        path = self.root / "src/fn/once.c"
        self.assertEqual(sm.single_use_in(ONCE, exclude=path, root=self.root), ["BUMP"])
        self.assertEqual(sm.single_use_in('void c(void) { DELTAS(x, y); }\n', root=self.root), [])

    def test_disk_counts_subtract_the_replaced_file_only(self):
        (self.root / "build").mkdir()
        duplicate = self.root / "src/fn/a.c"
        duplicate.write_text(SHARED_DEF + "void a(void) { DELTAS(x, y); }")
        (self.root / "src/fn/b.c").unlink()
        self.assertIn("DELTAS", sm.single_use_names(self.root))

        with patch.object(sm, "_file_counts", side_effect=AssertionError("unexpected rescan")):
            self.assertEqual(sm.single_use_in("void a(void) { DELTAS(x, y); }", duplicate, self.root),
                             ["DELTAS"])
            once = self.root / "src/fn/once.c"
            self.assertEqual(sm.single_use_in("void a(void) { BUMP(x); }", once, self.root), [])

    def test_disk_counts_exclude_symlinks_to_the_replaced_file(self):
        (self.root / "build").mkdir()
        path = self.root / "src/fn/once.c"
        (self.root / "src/fn/alias.c").symlink_to(path)
        (self.root / "src/fn/alias2.c").symlink_to(path)
        self.assertNotIn("BUMP", sm.single_use_names(self.root))
        with patch.object(sm, "_file_counts", side_effect=AssertionError("unexpected rescan")):
            self.assertEqual(sm.single_use_in(ONCE, path, self.root), ["BUMP"])
        path.unlink()
        self.assertEqual(sm.single_use_in(ONCE, path, self.root), ["BUMP"])

    def test_only_do_while_macros_are_statement_macros(self):
        defs, _ = sm.scan("#define SQ(x) ((x) * (x))\n#define LOOP() do { } while (0)\n")
        self.assertEqual(defs, {"LOOP"})

    def test_the_family_rule_needs_three_users_in_two_files(self):
        once = self.root / "src/fn/once.c"
        # three users, all in one file: no family
        three = ONCE + "void g(u8 *c) { BUMP(c); }\nvoid h(u8 *c) { BUMP(c); }\n"
        self.assertEqual(sm.single_use_in(three, root=self.root, exclude=once), ["BUMP"])
        once.write_text(three)
        self.assertIn("BUMP", sm.single_use_names(self.root))
        # two users in two files: no family
        once.write_text(ONCE)
        other = self.root / "src/fn/other.c"
        other.write_text("void g(u8 *c) { BUMP(c); }\n")
        self.assertIn("BUMP", sm.single_use_names(self.root))
        self.assertEqual(sm.family("BUMP", sm.corpus(self.root)[1]), (2, 2))
        # three users in two files: a family, at every site
        other.write_text("void g(u8 *c) { BUMP(c); }\nvoid h(u8 *c) { BUMP(c); }\n")
        self.assertNotIn("BUMP", sm.single_use_names(self.root))
        self.assertEqual(sm.single_use_in(ONCE, root=self.root, exclude=once), [])
        # the counts are computed, not read from a comment
        other.write_text("// concession-ok(single-use-macro): shared\nvoid g(u8 *c) { BUMP(c); }\n")
        self.assertIn("BUMP", sm.single_use_names(self.root))

    def test_header_inline_users_count_once_for_the_header(self):
        # a macro used by one static inline in a header is one user in one file, however many
        # units include the header
        (self.root / "include/rand.h").write_text(
            "#define ADV(i) do { (i) = ((i) + 1) & 1023; } while (0)\n"
            "static inline int Next(void) { ADV(gIndex); return gTable[gIndex]; }\n")
        for name in "xyz":
            (self.root / f"src/fn/{name}.c").write_text(f'#include "rand.h"\nvoid {name}(void) {{ Next(); }}\n')
        self.assertIn("ADV", sm.single_use_names(self.root))

    def test_a_one_statement_wrapper_counts_by_function(self):
        # three calls in the one function that needs the loop do not make it shared
        text = ("#define PICK(o, c, m) do { (o) = (c) & (m); } while (0)\n"
                "void f(int c) { int r, g, b;\n    PICK(r, c, 1); PICK(g, c, 2);\n"
                "    if (c) { PICK(b, c, '{'); } }\n")
        defs, uses = sm.scan(text)
        self.assertEqual((uses["PICK"], uses[sm.FUNCTIONS + "PICK"], uses[sm.SIMPLE + "PICK"]), (3, 1, 1))
        self.assertEqual(sm.scan(text + "void g(int c) { int r; PICK(r, c, 1); }\n")[1][sm.FUNCTIONS + "PICK"], 2)
        # a use inside another macro's definition counts on its own
        nested = "#define OUTER(o, c) do { PICK(o, c, 1); } while (0)\n"
        self.assertEqual(sm.scan(text + nested)[1][sm.FUNCTIONS + "PICK"], 2)
        (self.root / "src/fn/pick.c").write_text(text)
        self.assertIn("PICK", sm.single_use_names(self.root))
        self.assertEqual(sm.single_use_in(text, exclude=self.root / "src/fn/pick.c", root=self.root), ["PICK"])
        # several statements or control flow: still one user
        multi = text.replace("(o) = (c) & (m);", "(o) = (c); (o) &= (m);")
        (self.root / "src/fn/pick.c").write_text(multi)
        self.assertIn("PICK", sm.single_use_names(self.root))  # the family rule counts users
        self.assertNotIn(sm.SIMPLE + "PICK", sm.scan(text.replace("(o) = (c) & (m);", "if (c) (o) = (m);"))[1])

    def test_progress_marks_its_users(self):
        import progress
        with patch.object(progress, "ROOT", self.root):
            self.assertIn("single-use-macro", progress.hint_kinds("void f(void) { BUMP(x); }"))


class RepoMacros(unittest.TestCase):
    def test_land_flags_a_new_single_use_wrapper(self):
        draft = ("#define ZZ_TEST_WRAP(c) \\\n    do { \\\n        (*(c))++; \\\n    } while (0)\n"
                 "void zz(u8 *c) { ZZ_TEST_WRAP(c); }\n")
        text, pins, bars = land.concessions(draft)
        self.assertEqual((pins, bars), (0, 1))
        self.assertIn(land.MARKER, text)

    def test_evaluator_counts_it(self):
        from tools.matchsearch import evaluator
        got = evaluator._single_use_macros("#define ZZ_W(c) do { (c)++; } while (0)\nvoid z(int c) { ZZ_W(c); }\n",
                                           ROOT / "src/fn/zz_none.c", ROOT)
        self.assertEqual(got, ["ZZ_W"])


if __name__ == "__main__":
    unittest.main()
