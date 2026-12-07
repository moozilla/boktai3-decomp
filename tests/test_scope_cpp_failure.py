"""scope: a variant the preprocessor rejects reports cpp's error lines, bounded, never the preprocessed
unit (a failed cpp's stdout, which build.sh used to print: 1.6M lines for a big unit), and a hung
preprocessor or compile stops at a time limit."""
from pathlib import Path
import contextlib
import io
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "scope"))
sys.path.insert(0, str(ROOT / "tools"))

import build  # noqa: E402
import scope  # noqa: E402

PY = sys.executable
# a command that floods stdout like a failed cpp, then reports an error and fails
FLOOD = [PY, "-c", "import sys\nfor i in range(200000): print('int x%d;' % i)\n"
         "sys.stderr.write('u.c:16:14: error: too few arguments provided to function-like macro invocation\\n')\n"
         "sys.stderr.write('1 error generated.\\n')\nsys.exit(1)"]


class CppFailure(unittest.TestCase):
    def test_error_lines_only(self):
        with self.assertRaises(SystemExit) as e:
            scope.run_cpp(FLOOD, "u.c")
        msg = str(e.exception.code)
        self.assertLess(len(msg.splitlines()), 20)
        self.assertIn("u.c:16: error: too few arguments", msg)
        self.assertNotIn("int x", msg)

    def test_try_reads_the_line(self):
        # cmd_try picks the first `.c:LINE: ` diagnostic that is not a warning
        msg = scope.cpp_failure("u.c", "u.c:9:3: warning: w\nu.c:16:14: error: bad\n").splitlines()
        err = next(ln for ln in msg if __import__("re").search(r"\.c:\d+: (?!warning)", ln))
        self.assertIn("u.c:16: error: bad", err)

    def test_bounded(self):
        stderr = "".join(f"u.c:{i}:1: error: e{i}\n" for i in range(1, 500))
        msg = scope.cpp_failure("u.c", stderr)
        self.assertEqual(len(msg.splitlines()), 1 + scope.CPP_ERRORS_SHOWN + 1)
        self.assertIn(f"({499 - scope.CPP_ERRORS_SHOWN} more)", msg)

    def test_timeout(self):
        saved = scope.CPP_TIMEOUT
        scope.CPP_TIMEOUT = 0.5
        try:
            with self.assertRaises(SystemExit) as e:
                scope.run_cpp([PY, "-c", "import time; time.sleep(30)"], "u.c")
        finally:
            scope.CPP_TIMEOUT = saved
        self.assertIn("ran past", str(e.exception.code))

    def test_build_sh_does_not_print_a_long_stdout(self):
        err = io.StringIO()
        with contextlib.redirect_stderr(err), self.assertRaises(SystemExit):
            build.sh(FLOOD)
        self.assertLess(len(err.getvalue().splitlines()), 10)
        self.assertIn("200000 lines of stdout not shown", err.getvalue())
        self.assertIn("error: too few arguments", err.getvalue())


if __name__ == "__main__":
    unittest.main()
