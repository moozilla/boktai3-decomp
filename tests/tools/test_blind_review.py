"""Tests for the ROM-free blind review tool (tools/review/blind.py)."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools' / 'review'))
import blind

SOURCE = """#include "global.h"

/* a comment with a brace { */
static inline u32 Helper(u32 x)
{
    return x + 1;
}

u32
First(u32 a)
{
    if (a) {
        return Helper(a); // }
    }
    return '}';
}

void Second(void) { const char *s = "{"; }

STATE_COMMAND_RESTART(Third, 14)
"""


class SpanTests(unittest.TestCase):
    def test_spans_skip_static_and_follow_braces(self):
        spans = blind.function_spans(SOURCE)
        self.assertEqual(spans, [('First', 9, 16), ('Second', 18, 18), ('Third', 20, 20)])


class ChunkTests(unittest.TestCase):
    def rows(self, spec):
        return [{'path': f'src/{d}/f{i}.c', 'function': f'{d}{i}', 'hash': 'h'}
                for d, n in spec for i in range(n)]

    def test_directories_stay_together_and_large_ones_split(self):
        chunks = blind.make_chunks(self.rows([('a', 3), ('b', 4), ('c', 11)]), 8)
        self.assertEqual([len(c) for c in chunks], [8, 10])
        self.assertEqual({r['path'].split('/')[1] for r in chunks[1]}, {'c'})
        self.assertEqual(sum(map(len, chunks)), 18)

    def test_pending_skips_current_rows(self):
        live = [{'path': 'p', 'function': 'f', 'hash': '1'},
                {'path': 'p', 'function': 'g', 'hash': '2'},
                {'path': 'p', 'function': 'h', 'hash': '3'}]
        table = {('p', 'f'): {'hash': '1'}, ('p', 'g'): {'hash': 'old'}}
        self.assertEqual([r['function'] for r in blind.pending(live, table)], ['g', 'h'])


class MergeTests(unittest.TestCase):
    chunk = [{'path': 'p', 'function': 'f', 'hash': 'h1', 'commit': 'c'},
             {'path': 'p', 'function': 'g', 'hash': 'h2', 'commit': 'c'}]

    def test_merge_replaces_rows_and_reports_missing(self):
        table = {('p', 'f'): {'verdict': 'contrived', 'hash': 'old'}}
        review = blind.parse_review('p\tf\tnatural\t-\t\n')
        problems = blind.merge(table, review, self.chunk)
        self.assertEqual(table[('p', 'f')]['verdict'], 'natural')
        self.assertEqual(table[('p', 'f')]['hash'], 'h1')
        self.assertEqual(problems, ['missing p:g'])

    def test_unknown_verdict_or_tag_is_rejected(self):
        with self.assertRaises(blind.MergeError):
            blind.parse_review('p\tf\tfine\t\t\n')
        with self.assertRaises(blind.MergeError):
            blind.parse_review('p\tf\tminor\tweird-tag\tx\n')
        rows = blind.parse_review('p\tf\tminor\tnaming, magic-numbers\t`x = 4;` is bare\n')
        self.assertEqual(rows[0]['tags'], 'naming,magic-numbers')

    def test_report_counts_by_category_with_change(self):
        new = {('src/a/x.c', 'f'): {'verdict': 'natural'}, ('src/b/y.c', 'g'): {'verdict': 'minor'}}
        old = {('src/a/x.c', 'f'): {'verdict': 'minor'}}
        text = blind.report(new, old)
        self.assertIn('| **tree** | 2 | 1 (+1) | 1 | 0 | 50.0% |', text)
        self.assertIn('| a | 1 | 1 (+1) | 0 (-1) | 0 | 100.0% |', text)


class SelfGradeTests(unittest.TestCase):
    def test_agreement_matches_moved_paths_by_unique_name(self):
        table = {('src/a/new.c', 'f'): {'verdict': 'contrived'},
                 ('src/a/x.c', 'g'): {'verdict': 'natural'}}
        grades = {('src/a/old.c', 'f'): {'verdict_after': 'minor'},
                  ('src/a/x.c', 'g'): {'verdict_after': 'natural'},
                  ('src/a/x.c', 'h'): {'verdict_after': 'natural'}}
        agree, pairs, unmatched = blind.agreement(table, grades)
        self.assertEqual(agree['minor']['contrived'], 1)
        self.assertEqual(agree['natural']['natural'], 1)
        self.assertEqual((len(pairs), unmatched), (2, 1))


if __name__ == '__main__':
    unittest.main()
