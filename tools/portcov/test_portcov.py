"""Small, deterministic checks for the ledger and frontier."""
import base64
from pathlib import Path
import sys
import tempfile
import unittest

import frontier
import rebuild
from import_movies import key_runs

sys.path.insert(0, str(Path('port/core').resolve()))
import block_coverage


class LedgerTests(unittest.TestCase):
    def test_union_and_per_recipe_cutoff(self):
        entries = {
            'matching': {'firstTicks': [[1, 2], [2, 3], [4, 0]], 'rom': {'through': 2},
                         'blockHits': base64.b64encode(b'\x03').decode()},
            'staged': {'firstTicks': [[1, 0], [3, 0]], 'rom': {'status': 'unreproducible'},
                       'blockHits': base64.b64encode(b'\x06').decode()},
        }
        entered, agreed, blocks = rebuild.calculate({1, 2, 3}, entries, {'ranges': [[1, 0, 5], [2, 5, 3]]})
        self.assertEqual(dict(entered), {1: ['matching', 'staged'], 2: ['matching'], 3: ['staged']})
        self.assertEqual(dict(agreed), {1: ['matching@2']})
        self.assertEqual(dict(blocks), {1: [3, 5], 2: [0, 3]})

    def test_content_hash_changes_per_recipe(self):
        with tempfile.TemporaryDirectory() as folder:
            one, two = (Path(folder) / name for name in ('one', 'two'))
            one.write_text('left')
            two.write_text('right')
            original = rebuild.content_hash([one], 'runtime')
            other = rebuild.content_hash([two], 'runtime')
            one.write_text('up')
            self.assertNotEqual(original, rebuild.content_hash([one], 'runtime'))
            self.assertEqual(other, rebuild.content_hash([two], 'runtime'))
            self.assertNotEqual(other, rebuild.content_hash([two], 'runtime changed'))

    def test_archive_run_encoding(self):
        self.assertEqual(key_runs([0, 0, 3, 0, 0, 0]), [[0, 2], [3, 1], [0, 3]])
        self.assertEqual(key_runs([]), [])

    def test_movie_prefix_keeps_the_inputs_through_the_requested_poll(self):
        recipe = {
            'id': 'auto/fixture',
            'save': 'fixture.sav',
            'movie': {'keyRuns': [[0, 4], [1, 5]], 'skipPollFrames': [0, 2, 5],
                      'solar': [[0, 12], [4, 32], [7, 50]]},
        }
        prefix = rebuild.movie_prefix(recipe, 3)  # observed frames 1, 3, 4 and 6
        self.assertEqual(prefix, {
            'id': 'auto/fixture/through-3',
            'save': 'fixture.sav',
            'movie': {'keyRuns': [[0, 4], [1, 3]], 'skipPollFrames': [0, 2, 5],
                      'solar': [[0, 12], [4, 32]]},
        })
        self.assertEqual(recipe['movie']['keyRuns'], [[0, 4], [1, 5]])
        with self.assertRaisesRegex(ValueError, 'ends before tick 6'):
            rebuild.movie_prefix(recipe, 6)


class FrontierTests(unittest.TestCase):
    def test_nearest_reached_caller_and_edge_preference(self):
        edges = {1: {3: (2, 'callback')}, 2: {3: (0, 'call')}, 3: {4: (0, 'call')}, 4: {3: (0, 'call')}}
        distances, parents = frontier.nearest_paths(edges, {1, 2})
        self.assertEqual(distances[4], (2, 0, 2))
        self.assertEqual(parents[3], (2, 'call'))
        self.assertNotIn(5, distances)

    def test_routes_obey_door_direction(self):
        routes = frontier.nearest_scenes({10: {20}, 20: {30}, 30: {40}, 50: {30}}, {30})
        self.assertEqual(routes, {10: (10, 20, 30), 20: (20, 30), 30: (30,), 50: (50, 30)})


class BlockTests(unittest.TestCase):
    def test_sites_after_phis_and_once_per_block(self):
        ir = """define i32 @example(i32 %x) {
entry:
  br label %merge
merge:
  %r = phi i32 [ %x, %entry ]
  ret i32 %r
}
define i32 @helper() {
  ret i32 0
}
"""
        out, ranges, end = block_coverage.instrument(ir, {'example': 0x08001001}, {'example': 'unit'}, 'unit', 6)
        self.assertEqual(ranges, [(0x08001000, 6, 2)])
        self.assertEqual(end, 8)
        self.assertIn('entry:\n  store i8 1', out)
        self.assertIn('%r = phi i32 [ %x, %entry ]\n  store i8 1', out)
        self.assertEqual(out.count('store i8 1'), 2)


if __name__ == '__main__':
    unittest.main()
