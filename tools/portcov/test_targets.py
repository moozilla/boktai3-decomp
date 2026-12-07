"""Checks for the play work list (targets.py): nearest agreed caller, gate naming and buckets."""
from collections import namedtuple
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import targets

Function = namedtuple('Function', 'name category unit')


class FakeGraph:
    def __init__(self, edges, data_refs=(), names=None):
        self.edges = edges
        self.data_refs = dict(data_refs)
        self.names = names or {}
        self.code_end = 0x0824DAFC

    def is_excluded(self, location):
        return False


class FakeTables:
    def __init__(self, labels):
        self.labels = labels            # {location: name}
        self.starts = sorted(labels)

    def name(self, location):
        return self.labels.get(location, f'{location:08X}')


FUNCTIONS = {
    1: Function('Agreed_Update', 'Monsters', 'Ghoul'),
    2: Function('Ghoul_Middle', 'Monsters', 'Ghoul'),
    3: Function('Ghoul_Rare', 'Monsters', 'Ghoul'),
    4: Function('Ghoul_Create', 'Monsters', 'Ghoul'),
    5: Function('Menu_Rare', 'Menus, HUD and dialogue', 'Pause menu'),
    6: Function('Player_Rare', 'Player', 'Player cues'),
    7: Function('Effect_State', 'Effects and presentation', 'Particles'),
    8: Function('Boss_Create', 'Bosses', 'Boss'),
    9: Function('Boss_Attack', 'Bosses', 'Boss'),
    10: Function('Unplaced_Create', 'Scene actors and NPCs', 'Unplaced'),
}


def context(**extra):
    return targets.Context(
        FUNCTIONS, registry={4: 'AAAA', 8: 'BBBB', 10: 'CCCC'},
        keys={'AAAA': {'scenes': [100, 101], 'procs': [7]}, 'BBBB': {'scenes': [200], 'procs': [8]},
              'CCCC': {'scenes': [], 'procs': []}},
        stories={100: 20, 200: 90}, cutscene_procs={8: 5}, scene_area={101: 1, 300: 2}, **extra)


class NearestAgreed(unittest.TestCase):
    def test_shortest_reverse_path(self):
        redges = targets.reverse_edges({1: {2: 'call'}, 2: {3: 'load'}, 4: {3: 'call'}})
        caller, path, first = targets.nearest_agreed(redges, {1}, 3)
        self.assertEqual((caller, path, first), (1, [1, 2, 3], 'call'))

    def test_none_when_nothing_agreed_above(self):
        redges = targets.reverse_edges({4: {3: 'call'}})
        self.assertEqual(targets.nearest_agreed(redges, {1}, 3), (None, [3], None))

    def test_data_root(self):
        graph = FakeGraph({7: {3: 'call'}}, data_refs={7: {0x08600000}})
        root, child = targets._data_root(graph, targets.reverse_edges(graph.edges), 3)
        self.assertEqual((root, child[7]), (7, 3))


class Gates(unittest.TestCase):
    def test_registry_callback_on_chain(self):
        gate = context().gate(3, 'code-reachable', [1, 4, 3], 'call')
        self.assertEqual((gate['kind'], gate['key'], gate['story']), ('enemy kind', 'AAAA', 20))

    def test_agreed_caller_key_is_not_the_gate(self):
        # The agreed caller's own key already ran; the same-unit rule still names the family.
        gate = context().gate(3, 'code-reachable', [4, 3], 'call')
        self.assertIn('same unit', gate['value'])
        self.assertTrue(gate['inferred'])
        # A same-unit key that no scene places says nothing about the function: not a dead candidate.
        self.assertEqual(targets.bucket(dict(gate, scenes=[], story=None), 73), targets.UNKNOWN)

    def test_cutscene_when_every_spawning_proc_is_a_cutscene(self):
        gate = context().gate(9, 'code-reachable', [1, 8, 9], 'call')
        self.assertEqual(gate['kind'], 'cutscene')
        self.assertEqual(targets.bucket(gate, 73), 'beyond story 73')

    def test_cutscene_command_handler(self):
        cues = {6: targets.Cue('player', 25, [], []), 3: targets.Cue('player', 7, [12], [200])}
        gate = context(cues=cues).gate(3, 'code-reachable', [1, 3], 'call')
        self.assertEqual((gate['kind'], gate['story']), ('cutscene', 90))
        self.assertEqual(targets.bucket(gate, 73), 'beyond story 73')
        unsent = context(cues=cues).gate(6, 'code-reachable', [1, 6], 'call')
        self.assertEqual(targets.bucket(unsent, 73), targets.NO_SCENE)

    def test_known_table_row(self):
        ctx = context(tables=FakeTables({0x08610B74: 'gUnk_08610B70[1]'}))
        gate = ctx.gate(6, 'data-selected', [6], None, data_words=[0x08610B74])
        self.assertEqual(gate['value'], 'gUnk_08610B70[1] (player motion sequence, Player +0x457, row 1)')

    def test_menu(self):
        gate = context().gate(5, 'code-reachable', [1, 5], 'call')
        self.assertEqual(gate, {'kind': 'menu or panel', 'value': 'Pause menu'})

    def test_branch_and_unknown_bucket(self):
        gate = context().gate(6, 'code-reachable', [1, 6], 'load')
        self.assertEqual(gate['kind'], 'branch in agreed caller')
        self.assertEqual(targets.bucket(gate, 73), 'unknown')

    def test_table_row(self):
        ctx = context(tables=FakeTables({0x08600000: 'gUnk_08600000[2]'}))
        gate = ctx.gate(7, 'data-selected', [7], None, data_words=[0x08600000])
        self.assertEqual(gate, {'kind': 'table row', 'value': 'gUnk_08600000[2]'})

    def test_registry_row(self):
        ctx = context(tables=FakeTables({0x08603300: 'registry key CCCC'}))
        gate = ctx.gate(10, 'data-selected', [10], None, data_words=[0x08603300])
        self.assertEqual(gate['key'], 'CCCC')
        self.assertEqual(targets.bucket(gate, 73), 'no scene places it')


class Buckets(unittest.TestCase):
    def test_story_and_visits(self):
        gate = {'kind': 'enemy kind', 'key': 'AAAA', 'scenes': [100], 'story': 20}
        self.assertEqual(targets.bucket(gate, 73), 'gate scenes by story 73, run not in them')
        self.assertEqual(targets.bucket(gate, 73, {100}), targets.VISITED)
        self.assertEqual(targets.bucket(dict(gate, story=None), 73), targets.NO_STORY)

    def test_area_fallback(self):
        self.assertEqual(targets.key_story([101], {100: 20}, {100: 1, 101: 1}, {1: 20}), (20, 'area'))
        self.assertEqual(targets.key_story([300], {}, {300: 2}, {}), (None, None))

    def test_scene_story_takes_the_earliest_setter(self):
        beats = [{'value': 30, 'setters': [{'scene': 5}]}, {'value': 10, 'setters': [{'scene': 5}, {'scene': None}]}]
        self.assertEqual(targets.scene_story(beats), {5: 10})


class Analyze(unittest.TestCase):
    def test_rows(self):
        graph = FakeGraph({1: {2: 'call'}, 2: {3: 'call'}, 7: {6: 'call'}}, data_refs={7: {0x08600000}},
                          names={a: f.name for a, f in FUNCTIONS.items()})
        tables = FakeTables({0x08600000: 'gUnk_08600000[0]'})
        ctx = context(tables=tables, loaders={0x08600000: {1}})
        result = {3: ('code-reachable', ''), 6: ('data-selected', ''), 9: ('unreachable: static', '')}
        rows = dict(targets.analyze(result, graph, {1}, ctx))
        self.assertEqual(set(rows), {3, 6})
        self.assertEqual((rows[3]['caller'], rows[3]['depth']), ('Agreed_Update', 2))
        self.assertEqual(rows[6]['gate'], 'table row')
        self.assertEqual((rows[6]['caller'], rows[6]['depth']), ('Agreed_Update', 2))
        self.assertIn('loaded by agreed Agreed_Update', rows[6]['value'])


if __name__ == '__main__':
    unittest.main()
