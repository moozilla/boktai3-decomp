"""Evidence boundaries for the game-first Atlas (no ROM required)."""
import io
import json
import sys
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch
from urllib.parse import quote

ROOT = Path(__file__).resolve().parents[2]
for directory in (ROOT / 'tools', ROOT / 'tools' / 'assets', ROOT / 'tools' / 'studio'):
    sys.path.insert(0, str(directory))
import concepts
import serve


def entity(eid, kind, title, **kwargs):
    return dict(id=eid, key=eid.split(':', 1)[1], kind=kind, title=title, **kwargs)


def fixture():
    entries = [
        entity('monster:1', 'monster', 'Ghoul', actors=['actor:AAAA']),
        entity('actor:AAAA', 'actor', 'Ghoul family', subsystem='Ghoul', sprites=['1234'], small=['ABCD'],
               areas={'1': [10]}, code=['Ghoul_Update']),
        entity('sprite:1234', 'sprite', 'Ghoul sprite'),
        entity('spr:ABCD', 'package', 'Ghoul shadow'),
        entity('area:1', 'area', 'Prison · Ground floor', location='Prison', scenes=['scene:10'], order=1),
        entity('scene:10', 'scene', 'First encounter', area='area:1', songs=['song:2'], doors=[{'scene': 11}],
               cutscenes=['cut:3'], shot=True, checkpoints=[{'file': '0001.state', 'scene': 10, 'story': 4}]),
        entity('scene:11', 'scene', 'Exit', area='area:1', shot=False),
        entity('song:2', 'song', 'Prison music'),
        entity('cut:3', 'cut', 'The encounter', scene='scene:10'),
        entity('unit:Ghoul', 'unit', 'Ghoul', funcs=['Ghoul_Update'], objects=['actor:AAAA']),
        entity('unit:Solar', 'unit', 'Cartridge solar sensor', funcs=['Solar_Read'], objects=[]),
        entity('item:item/01', 'item', 'Solar fruit', found=['scene:10']),
        entity('char:1', 'char', 'Django', actors=[], areas={'1': [10]}, files=['file:A']),
        entity('file:A', 'file', 'Prison script'),
    ]
    return {'entities': {e['id']: e for e in entries}, 'funcs': {
        'Ghoul_Update': {'name': 'Ghoul_Update', 'addr': '08001000', 'size': 32, 'unit': 'Monsters/Ghoul'},
        'Solar_Read': {'name': 'Solar_Read', 'addr': '08002000', 'size': 16, 'unit': 'Hardware/Solar'},
    }}


class ConceptTests(unittest.TestCase):
    def setUp(self):
        self.graph = concepts.build(fixture())

    def test_enemy_inherits_art_placement_story_audio_and_code(self):
        d = concepts.dossier('monster:1', self.graph)
        targets = {r['entity']['id'] for r in d['relations']}
        self.assertTrue({'actor:AAAA', 'sprite:1234', 'spr:ABCD', 'scene:10', 'unit:Ghoul'} <= targets)
        self.assertEqual([f['name'] for f in d['code']], ['Ghoul_Update'])
        self.assertEqual(d['facts']['rooms'], 1)
        self.assertEqual(d['captures'][0]['id'], 'scene:10')
        self.assertEqual(len(d['checkpoints']), 1)
        placement = next(r for r in d['relations'] if r['entity']['id'] == 'scene:10')
        self.assertIn('script placement', placement['evidence'])

    def test_place_collects_room_contents_without_following_door_into_other_room(self):
        d = concepts.dossier('place:Prison', self.graph)
        targets = {r['entity']['id'] for r in d['relations']}
        self.assertTrue({'scene:10', 'song:2', 'item:item/01', 'actor:AAAA'} <= targets)
        self.assertEqual([f['name'] for f in d['code']], ['Ghoul_Update'])
        self.assertNotIn('scene:11', {c['id'] for c in d['captures']})

    def test_incoming_relations_keep_direction_and_source(self):
        d = concepts.dossier('scene:10', self.graph)
        relation = next(r for r in d['relations'] if r['entity']['id'] == 'item:item/01')
        self.assertTrue(relation['incoming'])
        self.assertEqual((relation['from'], relation['to']), ('item:item/01', 'scene:10'))
        self.assertEqual(relation['evidence'], 'atlas.found')

    def test_systems_are_explicit_editorial_selections(self):
        d = concepts.dossier('system:sun', self.graph)
        self.assertIn('Editorial', d['entity']['selection'])
        self.assertIn('unit:Solar', d['entity']['members'])
        self.assertEqual([f['name'] for f in d['code']], ['Solar_Read'])
        self.assertEqual(d['facts']['rooms'], 0)

    def test_character_dialogue_placements_and_unknown_id(self):
        d = concepts.dossier('char:1', self.graph)
        self.assertEqual(d['facts']['rooms'], 1)
        self.assertIn('file:A', [r['entity']['id'] for r in d['relations']])
        self.assertIsNone(concepts.dossier('actor:MISSING', self.graph))
        self.assertEqual(len(concepts.catalog(self.graph)['groups']), 6)


class SourceEvidenceTests(unittest.TestCase):
    def test_switch_assignments_and_comments_strings(self):
        source = '''void Update(Actor *a) {
    // switch (fake) { case 99: }
    const char *s = "{ case 98: }";
    switch (a->state) {
    case IDLE: if (ready) a->state = WALK; break;
    case WALK: a->state = 2; break;
    default: other->state = IDLE; break;
    }
}'''
        switch, = concepts.state_switches(source)
        self.assertEqual(switch['expression'], 'a->state')
        self.assertEqual([s['label'] for s in switch['states']], ['IDLE', 'WALK', 'default'])
        self.assertEqual([s['assignments'] for s in switch['states']], [['WALK'], ['2'], []])
        self.assertEqual(switch['states'][0]['line'], 5)

    def test_nested_switch_does_not_steal_outer_case_or_line(self):
        source = '''switch (state) {
case 0:
    switch (other) {
    case 8: other = 9; break;
    }
    state = 1;
    break;
case 1: state = 0; break;
}'''
        outer, inner = concepts.state_switches(source)
        self.assertEqual([s['label'] for s in outer['states']], ['0', '1'])
        self.assertEqual(outer['states'][1]['line'], 8)
        self.assertEqual(inner['states'][0]['assignments'], ['9'])

    def test_complex_expressions_report_labels_without_inventing_transitions(self):
        switch, = concepts.state_switches('switch ((a->state & 3)) { case 0: a->state = 1; }')
        self.assertEqual(switch['states'][0]['assignments'], [])
        self.assertEqual(concepts.state_switches('switch (state) broken;'), [])
        self.assertEqual(concepts.state_switches('switch (state) { case 0:'), [])

    def test_writes_to_other_fields_or_comparisons_are_not_transitions(self):
        switch, = concepts.state_switches('switch (s) { case 0: if (s == 1) x.s = 2; p->s = 3; ps = 4; s = 0xA; }')
        self.assertEqual(switch['states'][0]['assignments'], ['0xA'])


class RouteTests(unittest.TestCase):
    """Exercise the production handler without binding a localhost socket."""
    def request(self, path):
        handler = object.__new__(serve.Handler)
        handler.path = path
        handler.headers = {}
        handler.wfile = io.BytesIO()
        handler.server = SimpleNamespace()
        headers = {}
        handler.send_response = lambda status: headers.update(status=status)
        handler.send_header = lambda key, value: headers.update({key: value})
        handler.end_headers = lambda: None
        handler.get()
        return headers, handler.wfile.getvalue()

    def test_html_and_static_assets(self):
        for path in ('/', '/index.html', '/atlas', '/static/concepts.js', '/static/concepts.css', '/catalog'):
            headers, body = self.request(path)
            self.assertEqual(headers['status'], 200, path)
            self.assertTrue(body, path)
        self.assertIn(b'concepts.js', self.request('/')[1])

    def test_json_routes_unknown_and_encoded_item_id(self):
        graph = concepts.build(fixture())
        with patch.object(concepts, 'load', lambda: graph):
            headers, body = self.request('/api/concepts')
            self.assertEqual(headers['status'], 200)
            self.assertIn('groups', json.loads(body))
            headers, body = self.request('/api/concept/' + quote('item:item/01', safe=''))
            self.assertEqual(json.loads(body)['entity']['title'], 'Solar fruit')
            self.assertEqual(self.request('/api/concept/no-such-id')[0]['status'], 404)
        with patch.object(concepts, 'implementation', lambda eid: {'nodes': [], 'id': eid}):
            headers, body = self.request('/api/concept-code/system%3Asun')
            self.assertEqual(json.loads(body)['id'], 'system:sun')


if __name__ == '__main__':
    unittest.main()
