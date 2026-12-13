import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))

import done  # noqa: E402


class DoneTest(unittest.TestCase):
    def test_data_check_uses_byte_counts_outside_scripts(self):
        scene = dict(kind='scenes', size=12_000_000, identified=11_999_999, matched=11_999_998)
        script = dict(kind='scripts', size=1_000, identified=0, matched=1_000)
        self.assertEqual(done.data_check([script])[0], 'OPEN')
        self.assertEqual(done.data_check([script, scene])[0], 'OPEN')
        scene['matched'] += 1
        self.assertEqual(done.data_check([script, scene])[0], 'PASS')
        self.assertIn('11,999,999 bytes', done.data_check([script, scene])[2])

    def test_parse_linter(self):
        text = ('src/a.c:3: error [volatile] extern int *volatile g;\n'
                'src/a.c:9: warning [const-local] u32 zero = 0;\n'
                'error    volatile                2\n'
                'warning  literal-param       2,876\n'
                'steering debt: 4,940 constant uses\n')
        lint = done.parse_linter(text)
        self.assertEqual(lint['errors'], {'volatile': 2})
        self.assertEqual(lint['warnings'], {'literal-param': 2876})
        self.assertEqual(lint['debt'], 4940)
        self.assertEqual(lint['sites'], [('src/a.c', 3, 'volatile'), ('src/a.c', 9, 'const-local')])

    def test_progress_tables(self):
        lint = done.lint_from_progress((ROOT / 'PROGRESS.md').read_text())
        self.assertIn('literal-param', lint['warnings'])
        self.assertNotIn('goto', lint['errors'])
        self.assertIsNotNone(lint['debt'])

    def test_gcl_requires_verified_source_and_full_naming(self):
        complete = dict(kind='scripts', size=628830, matched=560840, decompiled=0, linked=67986,
                        preserved=0, unknown=4, procedures=5616, named=5616, main='matched')
        def states(**changes):
            return [status for status, *_ in done.script_checks([{**complete, **changes}])]
        self.assertEqual(states(), ['PASS', 'PASS', 'OPEN', 'PASS', 'MANUAL'])
        self.assertEqual(states(main=None)[0], 'OPEN')
        self.assertEqual(states(linked=67985)[1], 'OPEN')
        # Even a single unnamed byte fails, despite appearing as 100% at two decimal places.
        self.assertEqual(states(matched=560839, decompiled=1, named=5615)[3], 'OPEN')

    def test_enclosing_function(self):
        lines = ['static inline u32 Helper(u32 x)', '{', '    u32 zero = 0;', '}', '',
                 'void Foo_Bar(struct A *a)', '{', '    if (a) {', '        a->x = 1;', '    }', '}']
        self.assertEqual(done.enclosing_function(lines, 3), 'Helper')
        self.assertEqual(done.enclosing_function(lines, 9), 'Foo_Bar')

    def test_port_partition(self):
        p = done.port_figures(done.read_tsv(ROOT / 'coverage' / 'ledger.tsv'),
                              done.read_tsv(ROOT / 'coverage' / 'frontier.tsv'))
        self.assertEqual(sum(p['counts'].values()), p['total'])
        self.assertNotIn('unclassified', p['counts'])

    def test_controls_are_not_differences(self):
        text = ('969 replays. ROM evidence: 1 different, 759 match.\n\n'
                '- `auto/t77-implicit-intro-control` first differs at tick 1632\n')
        self.assertEqual(done.replays_differing(text), (1, 1))


if __name__ == '__main__':
    unittest.main()
