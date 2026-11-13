import contextlib
import io
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import header_units


class HeaderConsumers(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)
        self.root = Path(self.directory.name).resolve()
        (self.root / 'src').mkdir()
        (self.root / 'include').mkdir()

    def write(self, name, text=''):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def test_transitive_cycles_and_multiple_headers(self):
        self.write('include/a.h', '#include "b.h"\n')
        self.write('include/b.h', '#include "a.h"\n')
        self.write('include/c.h')
        self.write('src/z.c', '#include "a.h"\n')
        self.write('src/a.c', '#include "c.h"\n#include "b.h"\n')
        self.write('src/unrelated.c')
        self.assertEqual(header_units.consumers(self.root, ['include/b.h', 'include/c.h']),
                         [Path('src/a.c'), Path('src/z.c')])

    def test_quote_search_order_and_angle_includes(self):
        self.write('include/common.h')
        self.write('common.h')
        self.write('src/private/common.h')
        self.write('src/private/local.c', '#include "common.h"\n')
        self.write('src/root.c', '#include "common.h"\n')
        self.write('src/angle.c', '#include <common.h>\n')
        self.assertEqual(header_units.consumers(self.root, ['include/common.h']), [Path('src/angle.c')])
        self.assertEqual(header_units.consumers(self.root, ['common.h']), [Path('src/root.c')])
        self.assertEqual(header_units.consumers(self.root, ['src/private/common.h']), [Path('src/private/local.c')])

    def test_comments_continuations_and_conditional_branches(self):
        self.write('include/live.h')
        self.write('src/unit.c', '/*\n#include "absent.h"\n*/\n#if 0\n# include /* comment */ \\\n "live.h" // note\n#endif\n')
        self.assertEqual(header_units.consumers(self.root, ['include/live.h']), [Path('src/unit.c')])

    def test_private_header_relative_paths(self):
        self.write('include/target.h')
        self.write('src/private/bridge.h', '#include "../../include/target.h"\n')
        self.write('src/unit.c', '#include "private/bridge.h"\n')
        self.assertEqual(header_units.consumers(self.root, ['include/target.h']), [Path('src/unit.c')])

    def test_unresolved_and_macro_includes_are_rejected(self):
        self.write('include/target.h')
        self.write('src/unit.c', '#include "absent.h"\n')
        with self.assertRaises(FileNotFoundError):
            header_units.consumers(self.root, ['include/target.h'])
        self.write('src/unit.c', '#include HEADER_NAME\n')
        with self.assertRaisesRegex(ValueError, 'unsupported include'):
            header_units.consumers(self.root, ['include/target.h'])
        with self.assertRaises(FileNotFoundError):
            header_units.consumers(self.root, ['include/missing.h'])

    def test_checks_propagate_failure_and_use_only_per_unit_checker(self):
        results = [subprocess.CompletedProcess([], 0, 'MATCH\n', ''),
                   subprocess.CompletedProcess([], 1, '', 'MISMATCH\n')]
        out, err = io.StringIO(), io.StringIO()
        with patch.object(header_units.subprocess, 'run', side_effect=results) as run:
            with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                code = header_units.check_units(self.root, [Path('src/a.c'), Path('src/b.c')], 1)
        self.assertEqual(code, 1)
        self.assertIn('1/2 units MATCH', err.getvalue())
        self.assertIn('failed: src/b.c', err.getvalue())
        self.assertEqual([call.args[0][1:] for call in run.call_args_list],
                         [['tools/check.py', 'src/a.c', '--quiet'], ['tools/check.py', 'src/b.c', '--quiet']])


if __name__ == '__main__':
    unittest.main()
