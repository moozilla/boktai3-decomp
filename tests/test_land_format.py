"""Land formats only the lines it changed, not the whole unit."""

import os
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools", "scope"))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import land  # noqa: E402

FMT = os.path.join(ROOT, "build", "venv", "bin", "clang-format")
if not os.path.exists(FMT):
    FMT = shutil.which("clang-format")

# a neighbor laid out by hand (clang-format would join its call and move its brace)
NEIGHBOR = "void g(int a,\n       int b)\n{\n    h(a,\n      b);\n}\n"
BEFORE = NEIGHBOR + 'INCLUDE_ASM("asm/nonmatching", f);\n'
LANDED = NEIGHBOR + "void f(int x){\nif(x) h(x,x);\n}\n"


class LandFormat(unittest.TestCase):
    def test_ranges_cover_only_the_changed_lines(self):
        self.assertEqual(land.changed_line_ranges(BEFORE, LANDED), [(7, 9)])
        self.assertIsNone(land.changed_line_ranges(None, LANDED))
        self.assertEqual(land.changed_line_ranges(LANDED, LANDED), [])

    def test_command(self):
        self.assertIsNone(land.format_command("cf", "u.c", []))
        self.assertEqual(land.format_command("cf", "u.c", None), ["cf", "-i", "u.c"])
        self.assertEqual(land.format_command("cf", "u.c", [(7, 9), (12, 12)]),
                         ["cf", "-i", "--lines=7:9", "--lines=12:12", "u.c"])

    @unittest.skipUnless(FMT, "clang-format not installed")
    def test_neighbor_keeps_its_layout(self):
        with tempfile.TemporaryDirectory(dir=os.path.join(ROOT, "build") if os.path.isdir(
                os.path.join(ROOT, "build")) else None) as d:
            shutil.copy(os.path.join(ROOT, ".clang-format"), d) if os.path.exists(
                os.path.join(ROOT, ".clang-format")) else None
            path = os.path.join(d, "unit.c")
            open(path, "w").write(LANDED)
            cmd = land.format_command(FMT, path, land.changed_line_ranges(BEFORE, LANDED))
            subprocess.run(cmd, check=True, cwd=d)
            out = open(path).read()
            self.assertTrue(out.startswith(NEIGHBOR), out)
            self.assertNotEqual(out[len(NEIGHBOR):], LANDED[len(NEIGHBOR):])  # the landed function was formatted


if __name__ == "__main__":
    unittest.main()
