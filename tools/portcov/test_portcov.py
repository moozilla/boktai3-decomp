"""Small, deterministic checks for the ledger and frontier."""
import base64
import csv
import os
from pathlib import Path
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import frontier
import rebuild
from import_movies import key_runs

sys.path.insert(0, str(Path('port/core').resolve()))
import block_coverage
from recipe import stage_commands
from port.build_game import add_hooks
from tools.assets import saves


class LedgerTests(unittest.TestCase):
    def test_unit_digests_ignore_the_checkout_path(self):
        # Ledgers 11 and 13 reused 10 of ~1,040 replays: the IR header names the prepared source
        # by its absolute path, so every unit's data digest (and the reuse module key) differed
        # between worktrees. The path must not count; code and data still must.
        from port.build_game import ir_digests
        body = 'target triple = "wasm32"\n@g = global i32 1\ndefine void @f() {\n  ret void\n}\n'

        def unit(root):
            return (f"; ModuleID = '{root}/build/port/game/prepared/src/a.c'\n"
                    f'source_filename = "{root}/build/port/game/prepared/src/a.c"\n' + body)
        self.assertEqual(ir_digests(unit('/one/checkout')), ir_digests(unit('/another/checkout')))
        self.assertNotEqual(ir_digests(unit('/x'))[1], ir_digests(unit('/x').replace('i32 1', 'i32 2'))[1])
        self.assertNotEqual(ir_digests(unit('/x'))[0], ir_digests(unit('/x').replace('ret void', 'unreachable'))[0])
        # Only the header lines are skipped: the same text inside a function still counts.
        inside = body.replace('  ret void', "  ; ModuleID = 'x'\n  ret void")
        self.assertNotEqual(ir_digests(body)[0], ir_digests(inside)[0])

    def test_port_build_order_ignores_the_hash_seed(self):
        # Set iteration order follows PYTHONHASHSEED; the build numbered static functions and
        # appended replaced-function declarations in that order, so two builds of the same
        # sources differed in the wasm and in the unit digests the reuse key reads.
        import subprocess
        probe = ('import sys; sys.path.insert(0, "port/core"); import abi\n'
                 'text = "define internal void @b() {\\n  ret void\\n}\\n'
                 'define internal void @a() {\\n  ret void\\n}\\n'
                 '@t = global [2 x ptr] [ptr @b, ptr @a]\\n" + "".join(\n'
                 '    f"define internal void @s{i}() {{\\n  ret void\\n}}\\n@p{i} = global ptr @s{i}\\n" for i in range(12))\n'
                 'synthetic = {}\n'
                 'abi.rewrite_module(text, {}, {}, 0, True, synthetic)\n'
                 'print(sorted(synthetic.items(), key=lambda kv: kv[1]))\n')
        outputs = {subprocess.run([sys.executable, '-c', probe], capture_output=True, text=True, check=True,
                                  env={**os.environ, 'PYTHONHASHSEED': str(seed)}).stdout for seed in range(6)}
        self.assertEqual(len(outputs), 1)
        source = Path('port/build_game.py').read_text()
        self.assertRegex(source, r'for fn in sorted\((\w+\.)?replaced\.get\(name, \(\)\)\):')

    def test_reuse_needs_the_same_module_and_entered_code(self):
        from port.build_game import ir_digests
        self.assertEqual(ir_digests('@g = global i32 1\ndefine void @f() {\n  ret void\n}\n')[1],
                         ir_digests('@g = global i32 1\ndefine void @f() {\n  unreachable\n}\n')[1])

        def manifest(a='a1', b='b1', host='h1', data='d1'):
            return {'module': 'm', 'entries': [{'trace': 10, 'source': 'src/a.c'}, {'trace': 20, 'source': 'src/b.c'}],
                    'units': {'src/a.c': [a, data], 'src/b.c': [b, 'd2'], 'port/host.c': [host, 'd3']}}
        blocks = {'ranges': [[10, 0, 3], [20, 3, 2]]}
        moved = {'ranges': [[20, 0, 2], [10, 2, 3]]}
        hits = base64.b64encode((0b101).to_bytes(1, 'little')).decode()
        data = {'status': 'pass', 'firstTicks': [[10, 4]], 'blockHits': hits, 'rom': {'status': 'match'}}
        stray = base64.b64encode((0b101 | 0b10 << 3).to_bytes(1, 'little')).decode()
        with tempfile.TemporaryDirectory() as folder, patch.object(rebuild, 'WORK', Path(folder)):
            rebuild.Reuse(manifest(), blocks).store('stray', {**data, 'blockHits': stray})
            self.assertFalse(rebuild.Reuse(manifest(), blocks).path('stray').exists())
            rebuild.Reuse(manifest(), blocks).store('k', data)
            cache = Path(folder) / 'cache.json.gz'
            self.assertIsNone(rebuild.Reuse(manifest(a='a2'), blocks).find('k', cache))
            self.assertIsNone(rebuild.Reuse(manifest(host='h2'), blocks).find('k', cache))
            self.assertIsNone(rebuild.Reuse(manifest(data='d9'), blocks).find('k', cache))
            found, hit = rebuild.Reuse(manifest(b='b2'), moved).find('k', cache)
            self.assertTrue(hit and cache.exists())
            self.assertEqual(found['firstTicks'], [[10, 4]])
            # Only the entered function's blocks were kept, at their new numbers.
            self.assertEqual(int.from_bytes(base64.b64decode(found['blockHits']), 'little'), 0b101 << 2)

    def test_dark_loans_derivation_regenerates_both_copies(self):
        template = saves.read_sav(saves.TEMPLATE)
        original = {name: bytearray(saves.current(template)[name]) for name in saves.REGIONS}
        struct.pack_into('<h', original['vars'], 0x3c, 110)
        struct.pack_into('<I', original['game'], 0x5a4, 4217)
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / 'source.sav'
            target = Path(folder) / 'derived.sav'
            saves.write_sav(original, source, header=template['header'])
            base = source.read_bytes()
            saves.derive_save('dark-loans-overdue', source, target)
            self.assertEqual(source.read_bytes(), base)
            derived = saves.read_sav(target)
        self.assertEqual(derived['header'], template['header'])
        self.assertEqual(derived['copies']['A'], derived['copies']['B'])
        self.assertTrue(derived['copies']['A']['ok'])
        current = saves.current(derived)
        self.assertEqual(saves.fields(current)['entrance'], 7)
        self.assertEqual(struct.unpack_from('<3H', current['vars'], 0xbc), (4, 1, 1))
        self.assertEqual(struct.unpack_from('<I', current['game'], 0x50c), (35000,))

    def test_strict_union_and_shortest_witness(self):
        trace = [{'trace': k, 'rom': k, 'original': True} for k in (1, 2, 3)]
        trace.append({'trace': 100, 'rom': 2, 'original': False})
        long = {'status': 'pass', 'kind': 'play', 'polls': 4, 'firstTicks': [[1, 2], [2, 4], [100, 0]],
                'battery': 'bank',
                'rom': {'status': 'match', 'projection': rebuild.PROJECTION, 'through': 3, 'entries': [1, 2],
                        'reviewed': ['outcome:Room entered']},
                'blockHits': base64.b64encode(b'\x03').decode()}
        short = {'status': 'pass', 'kind': 'staged-on-both', 'polls': 2, 'firstTicks': [[1, 0], [3, 0]],
                 'battery': 'bank',
                 'rom': {'status': 'match', 'projection': rebuild.PROJECTION, 'through': 1, 'entries': [1, 3],
                         'reviewed': ['stageWitness']}}
        unverified = {**short, 'status': 'fault'}
        cases = {'long': long, 'short': short, 'unverified': unverified}
        report = rebuild.calculate({1, 2, 3}, cases, {'ranges': [[1, 0, 5], [2, 5, 3]]}, trace)
        entered, agreed, blocks, replacements, evidence = report
        self.assertEqual(dict(entered), {1: ['long', 'short', 'unverified'], 2: ['long'], 3: ['short', 'unverified']})
        # The ordinary witness wins over a shorter staged one.
        self.assertEqual(agreed, {1: 'long@3', 3: 'short@1'})
        self.assertEqual(evidence['ordinary'], {1})
        self.assertEqual(evidence['staged'], {1, 3})
        self.assertEqual(dict(blocks), {1: [2, 5], 2: [0, 3]})
        self.assertEqual(dict(replacements), {100: ['long']})
        repeated = rebuild.calculate({1, 2, 3}, {**cases, 'zz-duplicate': short}, None, trace)
        self.assertEqual(repeated[0].keys(), entered.keys())
        self.assertEqual(repeated[1], agreed)
        self.assertEqual(rebuild.calculate({1, 2, 3}, {'unverified': unverified}, None, trace)[1], {})

    def test_linked_play_is_its_own_class(self):
        # DECISIONS row 21: a cablePeer recipe credits only the functions its pass names, in the
        # linked class, never in ordinary or staged play, and nothing while unjudged.
        trace = [{'trace': k, 'rom': k, 'original': True} for k in (1, 2, 3)]
        functions = {k: SimpleNamespace(name=f'Fn_{k}') for k in (1, 2, 3)}
        rom = {'status': 'match', 'projection': rebuild.PROJECTION, 'through': 3, 'entries': [1, 2, 3],
               'reviewed': ['outcome:bike-lobby-v1']}
        data = {'status': 'pass', 'kind': 'staged-on-both', 'polls': 4, 'battery': 'bank',
                'firstTicks': [[1, 0], [2, 1], [3, 1]], 'rom': rom}
        recipe = {'id': 'auto/link', 'recipe': 'tools/portcov/recipes/link.json', 'link': rebuild.LINK_PEER}
        unjudged = rebuild.link_credit(recipe, data, {})
        self.assertEqual(unjudged['kind'], rebuild.LINK_PEER)
        self.assertEqual(rebuild.uncredited(unjudged), 'linked play awaiting its row-21 review')
        _, agreed, *_, evidence = rebuild.calculate(functions, {'auto/link': unjudged}, None, trace)
        self.assertEqual((agreed, evidence['linked'], evidence['projection']), ({}, {}, set()))
        passed = rebuild.link_credit(recipe, data, {'link': ['pass', 'row 21', {'linkCredited': ['Fn_2']}]})
        ordinary = {**data, 'kind': 'play', 'rom': {**rom, 'entries': [3]}, 'firstTicks': [[3, 0]]}
        _, agreed, *_, evidence = rebuild.calculate(functions, {'auto/link': passed, 'o': ordinary}, None, trace)
        self.assertEqual(agreed, {3: 'o@3'})
        self.assertEqual(evidence['linked'], {2: 'auto/link@3'})
        self.assertEqual(rebuild.linked_only(evidence, {1, 2, 3}), {2})
        self.assertEqual(rebuild.link_credit({'id': 'auto/plain'}, data, {}), data)

    def test_distance_block_reads_one_console_reachable_both_ways(self):
        # Ledger 21: a link recipe that enters a peer-class function without agreement moves it out
        # of "needs a peer" and into the first reading's denominator; the second keeps it set aside.
        fn = lambda name, category='Menus': SimpleNamespace(name=name, unit='u', category=category, progress=True)
        functions = {1: fn('Menu_Open'), 2: fn('Menu_Close'), 3: fn('Dead_Code'), 4: fn('Serial_Send', 'Link and wireless'),
                     5: fn('Serial_Receive', 'Link and wireless'), 6: fn('Menu_Wait')}
        with tempfile.TemporaryDirectory() as tmp:
            frontier = Path(tmp) / 'frontier.tsv'
            frontier.write_text('address\tclass\n00000003\tnever called\n00000005\tneeds a peer or hardware\n'
                                '00000006\tneeds real play\n')
            entered = {1: ['o'], 2: ['o'], 4: ['auto/link']}
            evidence = {'ordinary': {1, 2}, 'staged': set(), 'linked': {}}
            lines = '\n'.join(rebuild.distance_block(functions, entered, evidence, frontier))
        # 2 agreed; reachable 5; first: 5 - 1 (5, not entered) = 4; second: 5 - 2 (4 and 5) = 3.
        self.assertIn('| Set aside: needs a peer, not entered (tools/done.py) | 50.00% (2 / 4) |', lines)
        self.assertIn('| Set aside: every unagreed function of the peer class, entered or not | 66.67% (2 / 3) |', lines)
        self.assertIn('no function loses credit', lines)

    def test_reviewed_outcome_and_battery_are_required(self):
        trace = [{'trace': 1, 'rom': 1, 'original': True}]
        rom = {'status': 'match', 'projection': rebuild.PROJECTION, 'through': 1, 'entries': [1]}
        plain = {'status': 'pass', 'kind': 'play', 'polls': 2, 'firstTicks': [[1, 0]], 'battery': 'bank', 'rom': rom}
        reviewed = {**plain, 'rom': {**rom, 'reviewed': ['expectedOutcome']}}
        implicit = {**reviewed, 'battery': 'implicit'}
        failed = {**plain, 'conformance': {'observer': 'tether-ring', 'status': 'failed'}}
        passed = {**plain, 'conformance': {'observer': 'tether-ring', 'status': 'pass'}}
        for case, credited in ((plain, False), (reviewed, True), (implicit, False), (failed, False), (passed, True)):
            _, agreed, *_, evidence = rebuild.calculate({1}, {'case': case}, None, trace)
            self.assertEqual(bool(agreed), credited, case)
            self.assertEqual(evidence['projection'], {1})
        self.assertEqual(rebuild.uncredited(plain), 'no reviewed outcome')
        self.assertEqual(rebuild.uncredited(implicit), 'implicit battery')
        self.assertEqual(rebuild.battery_class(None), 'implicit')
        self.assertEqual(rebuild.battery_class({'checkpoint': '0025', 'solarBaseline': 230, 'sha256': ''}), 'edited')

    def test_fail_judgment_lapses_to_needs_rereview(self):
        judged = '{"keyRuns": [[0, 9]], "expectedOutcome": [{"tick": 1, "scene": 2}]}'
        outcome = '{"keyRuns": [[0, 9]], "expectedOutcome": [{"tick": 1, "scene": 3}]}'
        verdict = ['fail', 'Save loaded only.']
        self.assertEqual(rebuild.judgment_state(verdict, 'aaa', 'aaa', None, judged), ('fail', 'Save loaded only.'))
        self.assertEqual(rebuild.judgment_state(['pass', 'ok'], 'aaa', 'bbb', judged, outcome)[0], 'needs re-review')
        state, reason = rebuild.judgment_state(verdict, 'aaa', 'bbb', judged, outcome)
        self.assertEqual(state, 'needs re-review')
        # An unreadable judged blob cannot be checked, so it needs re-review too.
        self.assertEqual(rebuild.judgment_state(verdict, 'aaa', 'bbb', None, outcome)[0], 'needs re-review')
        # A needs-re-review recipe earns no credit; the summary lists what it holds back.
        trace = [{'trace': 1, 'rom': 1, 'original': True}]
        rom = {'status': 'match', 'projection': rebuild.PROJECTION, 'through': 1, 'entries': [1],
               'reviewed': ['expectedOutcome']}
        case = {'status': 'pass', 'kind': 'play', 'polls': 2, 'firstTicks': [[1, 0]], 'battery': 'bank',
                'rom': rom, 'review': reason}
        _, agreed, *_ = rebuild.calculate({1: SimpleNamespace(name='Fn_One')}, {'case': case}, None, trace)
        self.assertEqual(agreed, {})
        self.assertTrue(rebuild.uncredited(case).startswith('needs re-review'))
        block = '\n'.join(rebuild.review_block({1: SimpleNamespace(name='Fn_One')}, {'case': case}, agreed, trace,
                                               [('fail', 'gone-recipe')]))
        self.assertIn('1 recipes need re-review', block)
        self.assertIn('`Fn_One`', block)
        self.assertIn('`gone-recipe` (fail)', block)

    def test_replay_key_includes_files_modules_read(self):
        support = Path('tools/testbench/support.mjs')
        reads = rebuild.module_reads([support])
        self.assertIn(Path('tools/testbench/catalog.json'), reads)
        self.assertIn(Path('data/items.csv'), reads)

    def test_summary_names_what_no_schedule_covers(self):
        trace = [{'trace': 1, 'rom': 1, 'original': True}, {'trace': 2, 'rom': 0x08243C10, 'original': True}]
        rom = {'status': 'match', 'projection': rebuild.PROJECTION, 'through': 1, 'entries': [1, 0x08243C10],
               'reviewed': ['expectedOutcome']}
        case = {'status': 'pass', 'kind': 'play', 'polls': 2, 'firstTicks': [[1, 0], [2, 0]], 'battery': 'bank', 'rom': rom}
        functions = {1: SimpleNamespace(name='Fn_One'), 0x08243C10: SimpleNamespace(name='Solar_InitTimer')}
        _, agreed, *_ = rebuild.calculate(functions, {'auto/bare': case}, None, trace)
        block = '\n'.join(rebuild.schedule_block(functions, {'auto/bare': case}, agreed, trace, set()))
        self.assertIn('given the ROM\'s interrupt timing', block)
        self.assertIn('1 credited movie replays carry no schedule', block)
        self.assertIn('2 functions are agreed only through them: `Fn_One`, `Solar_InitTimer`', block)
        self.assertIn('`Solar_InitTimer` (witness: auto/bare@1, unscheduled)', block)

    def test_fail_judgment_carries_over_a_timing_only_change(self):
        judged = ('{"keyRuns": [[0, 9]], "expectedOutcome": [{"tick": 1}],'
                  ' "solarIrqs": {"syncs": "AQ=="}, "vblanks": {"waits": [2]}}')
        timed = ('{"keyRuns": [[0, 9]],\n "expectedOutcome": [{"tick": 1}],\n'
                 ' "solarIrqs": {"syncs": "AA=="}, "vblanks": {"waits": [3]}}')
        self.assertEqual(rebuild.judgment_state(['fail', 'why'], 'aaa', 'bbb', judged, timed), ('fail', 'why'))
        # Timing plus anything else is not timing only.
        mixed = timed.replace('[0, 9]', '[0, 8]')
        self.assertEqual(rebuild.judgment_state(['fail', 'why'], 'aaa', 'bbb', judged, mixed)[0], 'needs re-review')
        self.assertEqual(rebuild.orphaned_judgments({'kept'}, {'_blobs': {}, 'kept': ['fail', ''], 'gone': ['pass', '']}),
                         [('pass', 'gone')])

    def test_failed_recipe_copied_under_a_new_name_still_fails(self):
        import judged
        failed = b'{"keyRuns": [[0, 9]], "expectedOutcome": [{"tick": 1}]}'
        retired = b'{"keyRuns": [[0, 4]], "expectedOutcome": [{"tick": 2}]}'
        register = {'judged': {'bad': {'verdict': 'fail', 'reason': 'Save loaded only.', 'blob': judged.blob_id(failed),
                                       'content': judged.content_id(failed)}},
                    'retired': {'old': {'verdict': 'fail', 'reason': 'Room loaded.', 'blob': judged.blob_id(retired),
                                        'content': judged.content_id(retired), 'retiredBecause': 'deleted'}}}
        verdicts = {'_blobs': {'bad': judged.blob_id(failed)}, 'bad': ['fail', 'Save loaded only.']}
        copies = {
            'exact': failed,
            'reordered': b'{"expectedOutcome": [{"tick": 1}],\n  "keyRuns": [[0, 9]]}',
            'timed': b'{"keyRuns": [[0, 9]], "expectedOutcome": [{"tick": 1}], "solarIrqs": {"syncs": "AA=="}}',
            'restored': retired,
        }
        with tempfile.TemporaryDirectory() as folder:
            for name, data in copies.items():
                path = Path(folder) / f'{name}.json'
                path.write_bytes(data)
                state = rebuild.judgment({'recipe': str(path)}, verdicts, register)
                self.assertEqual(state and state[0], 'fail', name)
                self.assertIn('same content as judged-fail', state[1])
            # Renamed AND edited is a new recipe: no judgment (stated as the remaining gap).
            path = Path(folder) / 'edited.json'
            path.write_bytes(failed.replace(b'[0, 9]', b'[0, 8]'))
            self.assertIsNone(rebuild.judgment({'recipe': str(path)}, verdicts, register))
            # Its own name keeps the ordinary rule.
            path = Path(folder) / 'bad.json'
            path.write_bytes(failed)
            self.assertEqual(rebuild.judgment({'recipe': str(path)}, verdicts, register), ('fail', 'Save loaded only.'))

    def test_pass_holds_only_for_its_blob(self):
        bare = '{"keyRuns": [[0, 9]], "expectedOutcome": [{"tick": 1, "hp": 5}]}'
        judged_text = bare[:-1] + ', "solarIrqs": {"syncs": "AQ=="}, "vblanks": {"waits": [2]}}'
        timed = bare[:-1] + ', "solarIrqs": {"syncs": "AA=="}, "vblanks": {"waits": [3]}}'
        edited = judged_text.replace('"hp": 5', '"hp": 4')
        nested = judged_text.replace('"hp": 5', '"hp": 5, "solarIrqs": 1')
        for verdict in (['pass', 'ok'], ['weak', 'ok']):
            self.assertIsNone(rebuild.judgment_state(verdict, 'aaa', 'aaa', None, judged_text))
            self.assertIsNone(rebuild.judgment_state(verdict, 'aaa', 'bbb', judged_text, timed))
            for changed in (edited, nested):
                state, reason = rebuild.judgment_state(verdict, 'aaa', 'bbb', judged_text, changed)
                self.assertEqual(state, 'needs re-review')
                self.assertIn(f'judged `{verdict[0]}`', reason)
            # An unreadable judged blob, or a pass with no blob at all, cannot be checked.
            self.assertEqual(rebuild.judgment_state(verdict, 'aaa', 'bbb', None, timed)[0], 'needs re-review')
            self.assertEqual(rebuild.judgment_state(verdict, None, 'bbb', None, timed)[0], 'needs re-review')
        # A recipe nobody judged keeps the ordinary rule.
        self.assertIsNone(rebuild.judgment_state(None, None, 'bbb', None, edited))
        # Planted: a passed recipe edited after review, through judgment() on a file.
        import judged
        passed = judged_text.encode()
        verdicts = {'_blobs': {'good': judged.blob_id(passed)}, 'good': ['pass', 'HP drops.']}
        register = {'judged': {}, 'retired': {}}
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'good.json'
            path.write_bytes(passed)
            self.assertIsNone(rebuild.judgment({'recipe': str(path)}, verdicts, register))
            path.write_bytes(edited.encode())
            self.assertEqual(rebuild.judgment({'recipe': str(path)}, verdicts, register)[0], 'needs re-review')
            other = Path(folder) / 'unjudged.json'
            other.write_bytes(edited.encode())
            self.assertIsNone(rebuild.judgment({'recipe': str(other)}, verdicts, register))

    def test_adding_or_removing_a_timing_field_is_not_timing_only(self):
        # Deleting `solarIrqs` or `vblanks` turns off the ROM-schedule comparison and
        # adding one turns it on: either needs re-review, never a kept verdict.
        bare = '{"keyRuns": [[0, 9]], "expectedOutcome": [{"tick": 1, "hp": 5}]}'
        both = bare[:-1] + ', "solarIrqs": {"syncs": "AA=="}, "vblanks": {"waits": [3]}}'
        solar_only = bare[:-1] + ', "solarIrqs": {"syncs": "AA=="}}'
        for judged_text, current in ((both, solar_only), (both, bare), (bare, both), (solar_only, both)):
            self.assertFalse(rebuild.timing_only_change(judged_text, current))
            for verdict in (['pass', 'ok'], ['weak', 'ok']):
                self.assertEqual(rebuild.judgment_state(verdict, 'aaa', 'bbb', judged_text, current)[0],
                                 'needs re-review')

    def test_every_failed_blob_stays_in_the_register(self):
        import judged
        first = b'{"keyRuns": [[0, 9]], "expectedOutcome": [{"tick": 1}]}'
        second = b'{"keyRuns": [[0, 9]], "expectedOutcome": [{"tick": 1}, {"tick": 2, "hp": 3}]}'
        fixed = b'{"keyRuns": [[0, 9]], "expectedOutcome": [{"tick": 1}, {"tick": 2, "hp": 4}]}'
        entry = lambda verdict, reason, data: {'verdict': verdict, 'reason': reason, 'blob': judged.blob_id(data),
                                              'content': judged.content_id(data)}
        # The earlier register shape (no history) still loads and records.
        register = {'judged': {'rec': entry('fail', 'first read', first)}, 'retired': {}}
        self.assertEqual(judged.content_failure('copy', first, register)[0], 'rec')
        judged.record(register, 'rec', entry('fail', 'second read', second))
        judged.record(register, 'rec', entry('pass', 'now shown', fixed))
        judged.record(register, 'rec', entry('pass', 'now shown', fixed))  # idempotent
        history = register['judged']['rec']['history']
        self.assertEqual([past['reason'] for past in history], ['first read', 'second read'])
        verdicts = {'_blobs': {'rec': judged.blob_id(fixed)}, 'rec': ['pass', 'now shown']}
        with tempfile.TemporaryDirectory() as folder:
            for name in ('rec', 'renamed'):
                path = Path(folder) / f'{name}.json'
                # Planted: an earlier failed version restored, as is or with new timing.
                for data in (first, second, second[:-1] + b', "vblanks": {"waits": [1]}}'):
                    path.write_bytes(data)
                    state = rebuild.judgment({'recipe': str(path)}, verdicts, register)
                    self.assertEqual(state and state[0], 'fail', (name, data))
                    self.assertIn('same content as judged-fail `rec`', state[1])
                path.write_bytes(fixed)
                self.assertIsNone(rebuild.judgment({'recipe': str(path)}, verdicts, register))
        # Retiring keeps the history; a history entry without a blob is an error.
        register['retired']['rec'] = {**register['judged'].pop('rec'), 'retiredBecause': 'deleted'}
        self.assertEqual(judged.content_failure('rec', first, register)[0], 'rec')
        register['retired']['rec']['history'].append({'blob': None, 'content': 'x', 'reason': 'r'})
        self.assertTrue(any('no blob' in e for e in judged.register_errors({'_blobs': {}}, register, set())))

    def test_rejudged_content_supersedes_its_own_earlier_fail_only(self):
        import judged
        data = b'{"input": [1]}'
        blob, content = judged.blob_id(data), judged.content_id(data)
        past = {'blob': blob, 'content': content, 'reason': 'not shown'}
        register = {'judged': {'rec': {'verdict': 'pass', 'blob': blob, 'content': content,
                                       'reason': 'r', 'history': [past]}}, 'retired': {}}
        self.assertIsNone(judged.content_failure('rec', data, register))
        self.assertEqual(judged.content_failure('copy', data, register)[0], 'rec')
        register['judged']['rec'].update(blob='0' * 40, content='other')
        self.assertEqual(judged.content_failure('rec', data, register)[0], 'rec')

    def test_committed_register_keeps_todays_earlier_fails(self):
        import judged
        register = rebuild.read_json(judged.REGISTER)
        for stem in ('reachability-coffin-bike-sidewinder', 'reachability-coffin-bike-spread',
                     'reachability-coffin-bike-mine', 'reachability-coffin-bike-fairy-tail'):
            self.assertGreaterEqual(len(judged.past_fails(register['judged'][stem])), 2, stem)
        for stem in ('lane9-clock-doll-monday', 'lane9-clock-doll-sunday', 'lane9-link-unlock-input',
                     'lane9-stop-return', 'reachability-screamer-defeat'):
            self.assertTrue(judged.past_fails(register['judged'][stem]), stem)

    def test_not_shown_withholds_only_the_listed_functions(self):
        import judged
        trace = [{'trace': 1, 'rom': 1, 'original': True}, {'trace': 2, 'rom': 2, 'original': True}]
        rom = {'status': 'match', 'projection': rebuild.PROJECTION, 'through': 1, 'entries': [1, 2],
               'reviewed': ['expectedOutcome']}
        case = {'status': 'pass', 'kind': 'play', 'polls': 2, 'firstTicks': [[1, 0], [2, 0]], 'battery': 'bank',
                'rom': rom, 'notShown': ['Fn_Two']}
        functions = {1: SimpleNamespace(name='Fn_One'), 2: SimpleNamespace(name='Fn_Two')}
        _, agreed, *_ = rebuild.calculate(functions, {'case': case}, None, trace)
        self.assertIn(1, agreed)
        self.assertNotIn(2, agreed)
        # Another recipe may still credit a name this one withholds.
        other = {**case, 'notShown': []}
        _, agreed, *_ = rebuild.calculate(functions, {'case': case, 'other': other}, None, trace)
        self.assertIn(2, agreed)
        # The list is read from the verdict, recorded, and checked against known functions.
        verdict = ['pass', 'r', {'notShown': ['Fn_Two']}]
        self.assertEqual(judged.not_shown(verdict), ['Fn_Two'])
        self.assertEqual(judged.not_shown(['pass', 'r']), [])
        register = {'judged': {'s': {'verdict': 'pass', 'reason': 'r', 'blob': 'aaa', 'content': 'c',
                                     'notShown': ['Fn_Two']}}, 'retired': {}}
        reading = {'_blobs': {'s': 'aaa'}, 's': verdict}
        known = {'Fn_One', 'Fn_Two'}
        self.assertEqual(judged.register_errors(reading, register, {'s'}, known), [])
        unknown = {**reading, 's': ['pass', 'r', {'notShown': ['Fn_Nope']}]}
        self.assertTrue(any('unknown' in e for e in judged.register_errors(unknown, register, {'s'}, known)))
        # An unrecorded edit of the list, or a list on a non-pass verdict, is an error.
        edited = {**reading, 's': ['pass', 'r', {'notShown': ['Fn_One']}]}
        self.assertTrue(any('notShown' in e for e in judged.register_errors(edited, register, {'s'}, known)))
        failed = {**reading, 's': ['fail', 'r', {'notShown': ['Fn_Two']}]}
        self.assertTrue(any('only a pass' in e for e in judged.register_errors(failed, register, {'s'}, known)))

    def _two_function_case(self):
        trace = [{'trace': 1, 'rom': 1, 'original': True}, {'trace': 2, 'rom': 2, 'original': True}]
        rom = {'status': 'match', 'projection': rebuild.PROJECTION, 'through': 1, 'entries': [1, 2],
               'reviewed': ['stageWitness']}
        data = {'status': 'pass', 'kind': 'staged-on-both', 'polls': 2, 'firstTicks': [[1, 0], [2, 0]],
                'battery': 'bank', 'rom': rom}
        functions = {1: SimpleNamespace(name='Fn_One'), 2: SimpleNamespace(name='Fn_Two')}
        return trace, data, functions

    def test_staged_scenario_honors_its_verdict(self):
        trace, data, functions = self._two_function_case()
        scenario = {'id': 'staged/ABCD', 'kind': 'scenario', 'module': 'tools/testbench/smoke.mjs'}
        verdicts = {'staged/ABCD': ['pass', 'measured', {'notShown': ['Fn_Two']}]}
        judged_data = rebuild.apply_judgment(scenario, data, verdicts, {'judged': {}, 'retired': {}})
        self.assertEqual(judged_data['notShown'], ['Fn_Two'])
        _, agreed, *_ = rebuild.calculate(functions, {'staged/ABCD': judged_data}, None, trace)
        self.assertEqual(set(agreed), {1})
        # Another scenario's verdict does not apply; a fail or pending one withholds everything.
        self.assertIs(rebuild.apply_judgment({**scenario, 'id': 'staged/EF01'}, data, verdicts), data)
        failed = rebuild.apply_judgment(scenario, data, {'staged/ABCD': ['fail', 'no']})
        self.assertEqual(failed['reading'], 'no')
        pending = rebuild.apply_judgment(scenario, data, {'staged/ABCD': ['pending', 'new']})
        self.assertIn('awaiting', pending['review'])
        for case in (failed, pending):
            self.assertEqual(rebuild.calculate(functions, {'s': case}, None, trace)[1], {})
        # The register accepts a verdict keyed by a scenario ID (no blob).
        import judged
        register = {'judged': {'staged/ABCD': {'verdict': 'pass', 'reason': 'measured', 'blob': None,
                                               'content': None, 'notShown': ['Fn_Two']}}, 'retired': {}}
        reading = {'_blobs': {}, **verdicts}
        self.assertEqual(judged.register_errors(reading, register, {'staged/ABCD'}, {'Fn_One', 'Fn_Two'}), [])

    def test_weak_withholds_what_it_names_or_all_its_credit(self):
        import judged
        trace, data, functions = self._two_function_case()
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'r.json'
            path.write_text('{"keyRuns": [[0, 9]]}')
            blob = judged.blob_id(path.read_bytes())
            recipe = {'id': 'auto/r', 'recipe': str(path)}
            register = {'judged': {}, 'retired': {}}
            named = {'_blobs': {'r': blob}, 'r': ['weak', 'w', {'notShown': ['Fn_Two']}]}
            withheld = rebuild.apply_judgment(recipe, data, named, register)
            self.assertEqual(withheld['notShown'], ['Fn_Two'])
            _, agreed, *_ = rebuild.calculate(functions, {'auto/r': withheld}, None, trace)
            self.assertEqual(set(agreed), {1})
            bare = rebuild.apply_judgment(recipe, data, {'_blobs': {'r': blob}, 'r': ['weak', 'w']}, register)
            self.assertEqual(bare['weak'], 'w')
            self.assertIn('weak', rebuild.uncredited(bare))
            self.assertEqual(rebuild.calculate(functions, {'auto/r': bare}, None, trace)[1], {})
            # Credit another recipe gives is untouched: only the weak recipe's own credit goes.
            _, agreed, *_ = rebuild.calculate(functions, {'auto/r': bare, 'other': data}, None, trace)
            self.assertEqual(agreed, {1: 'other@1', 2: 'other@1'})
            # A pass keeps everything but its names.
            passed = rebuild.apply_judgment(recipe, data, {'_blobs': {'r': blob}, 'r': ['pass', 'p']}, register)
            self.assertIs(passed, data)
        # The register lets a weak verdict carry a list and rejects an unknown verdict.
        entry = {'verdict': 'weak', 'reason': 'w', 'blob': 'aaa', 'content': 'c', 'notShown': ['Fn_Two']}
        reading = {'_blobs': {'s': 'aaa'}, 's': ['weak', 'w', {'notShown': ['Fn_Two']}]}
        self.assertEqual(judged.register_errors(reading, {'judged': {'s': entry}, 'retired': {}}, {'s'}), [])
        odd = {'_blobs': {'s': 'aaa'}, 's': ['maybe', 'w']}
        self.assertTrue(any('unknown verdict' in e for e in judged.register_errors(
            odd, {'judged': {'s': {**entry, 'verdict': 'maybe', 'notShown': []}}, 'retired': {}}, {'s'})))

    def test_stall_flags_count_credit_resting_only_on_them(self):
        trace, data, functions = self._two_function_case()
        measurements = {'a': data, 'b': {**data, 'notShown': ['Fn_One']}}
        _, agreed, *_ = rebuild.calculate(functions, measurements, None, trace)
        # Fn_Two is credited by both; flagged in one only, it keeps credit. Fn_One only by `a`.
        flags = {'a': {'Fn_One', 'Fn_Two'}}
        self.assertEqual(rebuild.stall_credited(functions, measurements, agreed, trace, flags), {1})
        self.assertEqual(rebuild.stall_credited(functions, measurements, agreed, trace, {}), set())
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'flags.tsv'
            path.write_text('recipe\tfunction\tverdict\tkind\tchanged\na\tFn_One\tstall\t\tstop\n')
            self.assertEqual(rebuild.stall_flags(path), {'a': {'Fn_One'}})

    def test_not_shown_lapses_with_an_edited_recipe(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'r.json'
            path.write_text('{"keyRuns": [[0, 9]]}')
            import judged
            blob = judged.blob_id(path.read_bytes())
            verdicts = {'_blobs': {'r': blob}, 'r': ['pass', 'ok', {'notShown': ['Fn_Two']}]}
            register = {'judged': {}, 'retired': {}}
            recipe = {'recipe': str(path)}
            with patch.object(rebuild, 'read_json', return_value=register):
                self.assertEqual(rebuild.not_shown(recipe, verdicts), ['Fn_Two'])
                path.write_text('{"keyRuns": [[0, 10]]}')
                self.assertEqual(rebuild.judgment(recipe, verdicts, register)[0], 'needs re-review')
                self.assertEqual(rebuild.not_shown(recipe, verdicts), [])

    def test_deleted_or_unrecorded_judgment_is_an_error(self):
        import judged
        register = {'judged': {'bad': {'verdict': 'fail', 'reason': 'r', 'blob': 'aaa', 'content': 'c'},
                               'good': {'verdict': 'pass', 'reason': 'r', 'blob': None, 'content': None}},
                    'retired': {'old': {'verdict': 'fail', 'blob': 'bbb', 'content': 'd', 'retiredBecause': 'deleted'}}}
        reading = {'_blobs': {'bad': 'aaa'}, 'bad': ['fail', 'r'], 'good': ['pass', 'r']}
        self.assertEqual(judged.register_errors(reading, register, {'bad', 'good'}), [])
        # The entry deleted from outcome_audit_c.json.
        gone = {k: v for k, v in reading.items() if k != 'bad'}
        self.assertTrue(any('`bad`' in e and 'gone' in e for e in judged.register_errors(gone, register, {'bad', 'good'})))
        # The verdict flipped, or the judged blob edited, without a record.
        flipped = {**reading, 'bad': ['pass', 'r']}
        self.assertTrue(judged.register_errors(flipped, register, {'bad', 'good'}))
        reblobbed = {**reading, '_blobs': {'bad': 'ccc'}}
        self.assertTrue(judged.register_errors(reblobbed, register, {'bad', 'good'}))
        # The recipe deleted while its judgment stays.
        self.assertTrue(any('no longer exists' in e for e in judged.register_errors(reading, register, {'good'})))
        # A retired judgment reappearing, or a new one never recorded.
        self.assertTrue(judged.register_errors({**reading, 'old': ['fail', 'r']}, register, {'bad', 'good'}))
        self.assertTrue(judged.register_errors({**reading, 'new': ['weak', 'r']}, register, {'bad', 'good'}))

    def test_committed_judgments_match_the_register(self):
        import judged
        reading, register = rebuild.read_json(judged.READING), rebuild.read_json(judged.REGISTER)
        self.assertEqual(judged.register_errors(reading, register, judged.recipe_stems()), [])
        self.assertEqual(len([s for s, e in register['retired'].items() if s.startswith('bank')]), 14)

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

    def test_build_key_tracks_selected_tools_instead_of_search_path(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            tool = root / 'compiler'
            tool.write_text('tool revision one')
            tool.chmod(0o755)
            with patch.dict(os.environ, {'PATH': folder}):
                key = rebuild.build_input_key([], ['compiler'])
            with patch.dict(os.environ, {'PATH': f'{root / "extra"}{os.pathsep}{folder}'}):
                self.assertEqual(rebuild.build_input_key([], ['compiler']), key)
                tool.write_text('tool revision two')
                self.assertNotEqual(rebuild.build_input_key([], ['compiler']), key)

    def test_identical_movies_share_a_replay(self):
        one = {'id': 'auto/one', 'kind': 'movie', 'save': None, 'movie': {'keyRuns': [[0, 3]]}}
        duplicate = {**one, 'id': 'auto/two', 'label': 'duplicate'}
        changed = {**one, 'movie': {'keyRuns': [[1, 3]]}}
        self.assertEqual(rebuild.cache_path(one, [], 'runtime'), rebuild.cache_path(duplicate, [], 'runtime'))
        self.assertNotEqual(rebuild.cache_path(one, [], 'runtime'), rebuild.cache_path(changed, [], 'runtime'))

    def test_replay_key_ignores_checkout_dependent_bytes(self):
        with tempfile.TemporaryDirectory() as folder:
            types = Path(folder) / 'types.json'
            types.write_text('{"stamp": "v1-mtimes-a", "types": {"struct A": 1}}')
            key = rebuild.stable_digest(types, rebuild.TYPES_UNSTABLE)
            types.write_text('{"types": {"struct A": 1}, "stamp": "v1-mtimes-b"}')
            self.assertEqual(rebuild.stable_digest(types, rebuild.TYPES_UNSTABLE), key)
            types.write_text('{"stamp": "v1-mtimes-b", "types": {"struct A": 2}}')
            self.assertNotEqual(rebuild.stable_digest(types, rebuild.TYPES_UNSTABLE), key)

    def test_replay_key_follows_the_import_graph(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / 'lib').mkdir()
            (root / 'entry.mjs').write_text(
                "import fs from 'node:fs';\nimport { a } from './lib/a.mjs';\n"
                "export { b } from \"./lib/b.mjs\";\nimport './side.mjs';\n"
                "const later = await import('./lib/late.mjs');\nimport x from 'some-package';\n")
            (root / 'lib' / 'a.mjs').write_text("import {\n  c,\n} from '../c.mjs';\nexport const a = c;\n")
            for name in ('lib/b.mjs', 'side.mjs', 'lib/late.mjs', 'c.mjs'):
                (root / name).write_text('export const b = 1, c = 2;\n')
            (root / 'unused.mjs').write_text('')
            found = rebuild.module_closure([root / 'entry.mjs'])
            self.assertEqual({p.relative_to(root).as_posix() for p in found},
                             {'entry.mjs', 'lib/a.mjs', 'lib/b.mjs', 'side.mjs', 'lib/late.mjs', 'c.mjs'})
            # A module that names a missing file is an error, not a silent gap.
            (root / 'c.mjs').write_text("import { gone } from './gone.mjs';\n")
            with self.assertRaises(ValueError):
                rebuild.module_closure([root / 'entry.mjs'])
        # The checkout's replay key: the schedule builders and the testbench modules
        # run.mjs loads are in it (notes/audit_2026-12-07.md); scene_observers.mjs is
        # keyed by layout instead.
        here = os.getcwd()
        os.chdir(Path(__file__).resolve().parents[2])
        try:
            keyed = {p.as_posix() for p in rebuild.replay_dependencies(Path('w'), Path('f'))}
            controls = {p.as_posix() for p in rebuild.control_scripts()}
        finally:
            os.chdir(here)
        for path in ('tools/portcov/solar_log.mjs', 'tools/portcov/vblank_log.mjs', 'tools/testbench/runner.mjs',
                     'tools/testbench/menus.mjs', 'tools/testbench/support.mjs', 'port/agent/session.mjs'):
            self.assertIn(path, keyed)
        self.assertIn('tools/portcov/solar_log.mjs', controls)
        self.assertNotIn('tools/portcov/scene_observers.mjs', keyed | controls)

    def test_replay_key_is_the_same_in_another_directory(self):
        # Two checkouts of the same files, with node installed in two different places: the
        # replay key is the same (a copied cache hits), and it moves when content moves.
        def key_in(folder, node_bytes=b'node v19'):
            root = Path(folder)
            (root / 'checkout' / 'scripts').mkdir(parents=True)
            (root / 'checkout' / 'scripts' / 'entry.mjs').write_text("import { x } from './lib.mjs';\n")
            (root / 'checkout' / 'scripts' / 'lib.mjs').write_text('export const x = 1;\n')
            (root / 'checkout' / 'game.wasm').write_bytes(b'\0asm')
            (root / 'node' / 'bin').mkdir(parents=True)
            (root / 'node' / 'bin' / 'node').write_bytes(node_bytes)
            here = os.getcwd()
            os.chdir(root / 'checkout')
            try:
                files = [Path('game.wasm'), *rebuild.module_closure([Path('scripts/entry.mjs')])]
                runtime = rebuild.content_hash(files, rebuild.outside_digests([(root / 'node' / 'bin' / 'node').resolve()]))
                recipe = {'kind': 'movie', 'save': None, 'movie': {'keyRuns': [[0, 3]]}}
                return rebuild.cache_path(recipe, [], runtime).name, files
            finally:
                os.chdir(here)
        with tempfile.TemporaryDirectory() as one, tempfile.TemporaryDirectory() as two, \
                tempfile.TemporaryDirectory() as three:
            first, files = key_in(one)
            self.assertTrue(all(not p.is_absolute() for p in files))
            self.assertEqual(key_in(two)[0], first)
            self.assertNotEqual(key_in(three, b'node v20')[0], first)
        # The checkout's own key files are all named relative to it.
        here = os.getcwd()
        os.chdir(Path(__file__).resolve().parents[2])
        try:
            self.assertTrue(all(not p.is_absolute() for p in rebuild.replay_dependencies(Path('w'), Path('f'))))
        finally:
            os.chdir(here)

    def test_replay_key_has_the_mgba_library_content_not_its_folder(self):
        with tempfile.TemporaryDirectory() as one, tempfile.TemporaryDirectory() as two:
            first, second = Path(one) / 'libmgba.0.11.dylib', Path(two) / 'libmgba.0.11.dylib'
            first.write_bytes(b'mgba build')
            second.write_bytes(b'mgba build')
            self.assertEqual(rebuild.outside_digests([first]), rebuild.outside_digests([second]))
            second.write_bytes(b'mgba rebuilt')
            self.assertNotEqual(rebuild.outside_digests([first]), rebuild.outside_digests([second]))

    def test_replay_key_follows_only_the_observer_layouts_it_names(self):
        head = 'export const GAME_STATE = 1;\nconst story = { name: "story", offset: 60 };\n'
        def source(extra='', story_offset=60, tail=''):
            return (head.replace('60', str(story_offset)) + 'export const sceneObservers = {\n'
                    "  'a-v1': [story],\n" + extra + '};\n' + tail)
        one = {'kind': 'movie', 'save': None, 'movie': {'keyRuns': [[0, 3]], 'outcome': {'observer': 'a-v1'}}}
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'scene_observers.mjs'
            def key(text):
                path.write_text(text)
                return rebuild.cache_path(one, [], 'runtime', rebuild.observer_layouts(path))
            base = key(source())
            self.assertIsNotNone(rebuild.observer_layouts(path)[1])
            # Another recipe's new observer leaves this replay's key alone.
            self.assertEqual(key(source("  'b-v1': [{ name: 'x', offset: 1 }],\n")), base)
            # Its own layout, a constant that layout uses, or code outside the table move it.
            self.assertNotEqual(key(source(story_offset=61)), base)
            self.assertNotEqual(key(source(tail='export const INPUT = 2;\n')), base)
            # A table that cannot be split keys on the whole file.
            self.assertNotEqual(key(source().replace('};\n', '}\n')), base)

    def test_erased_eeprom_is_reproducible_and_checks_its_digest(self):
        digest = '7d2c7ac4888bfd75cd5f56e8d61f69595121183afc81556c876732fd3782c62f'
        erased = {'erased': True, 'sha256': digest}
        with tempfile.TemporaryDirectory() as folder, patch.object(rebuild, 'WORK', Path(folder)):
            battery = rebuild.save_for(erased, {})
            self.assertEqual(battery.read_bytes(), b'\xff' * 8192)
            self.assertEqual(rebuild.save_for(erased, {}), battery)
            with self.assertRaisesRegex(ValueError, 'committed digest'):
                rebuild.save_for({**erased, 'sha256': '0' * 64}, {})
            with self.assertRaisesRegex(ValueError, 'erased EEPROM battery'):
                rebuild.save_for({**erased, 'checkpoint': '0000'}, {})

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
        # An expected projection outcome checks the closing poll, which the cut moves.
        expected = {**recipe, 'movie': {**recipe['movie'], 'expectedOutcome': [{'tick': 2, 'story': 1}]}}
        self.assertNotIn('expectedOutcome', rebuild.movie_prefix(expected, 3)['movie'])

    def test_stage_commands_use_the_documented_order_and_shape(self):
        call = {'afterTick': 3, 'op': 'callproc', 'procedure': 1}
        self.assertEqual(stage_commands({}), [])
        self.assertEqual(stage_commands({'commands': [call, {**call, 'procedure': 2}]}),
                         [call, {**call, 'procedure': 2}])
        with self.assertRaisesRegex(ValueError, 'nondecreasing'):
            stage_commands({'commands': [call, {**call, 'afterTick': 2}]})
        with self.assertRaisesRegex(ValueError, 'procedure ID'):
            stage_commands({'commands': [{**call, 'procedure': 0}]})

    def test_runblock_commands_stay_in_the_stage_region_without_overlap(self):
        block = {'afterTick': 3, 'op': 'runblock', 'address': 0x0203BC00, 'bytes': '0a0b0c0d'}
        later = {**block, 'afterTick': 4, 'address': 0x0203BC04}
        call = {'afterTick': 5, 'op': 'callproc', 'procedure': 1}
        self.assertEqual(stage_commands({'commands': [block, later, call]}), [block, later, call])
        self.assertEqual(stage_commands({'commands': [{**block, 'address': 0x0203C3FC}]}),
                         [{**block, 'address': 0x0203C3FC}])
        for bad, message in [({**block, 'address': 0x0203BC02}, '4-aligned'),
                             ({**block, 'address': 0x0203BBFC}, '4-aligned'),
                             ({**block, 'address': 0x0203C3FC, 'bytes': '00' * 5}, 'must end inside'),
                             ({**block, 'bytes': '0A0B'}, 'lowercase hex'),
                             ({**block, 'bytes': 'abc'}, 'lowercase hex'),
                             ({**block, 'bytes': ''}, 'lowercase hex'),
                             ({**block, 'procedure': 1}, 'no procedure or args')]:
            with self.assertRaisesRegex(ValueError, message):
                stage_commands({'commands': [bad]})
        with self.assertRaisesRegex(ValueError, 'overlap'):
            stage_commands({'commands': [block, {**later, 'address': 0x0203BC00}]})
        with self.assertRaisesRegex(ValueError, 'nondecreasing'):
            stage_commands({'commands': [later, block]})

    def test_scalar_staging_needs_a_different_command_omitted_outcome(self):
        call = {'afterTick': 3, 'op': 'callproc', 'procedure': 875, 'args': [-1, 4]}
        expected = {'closeTick': 4, 'before': {'scene': 2698, 'story': 2},
                    'after': {'scene': 2698, 'story': 4}, 'without': {'scene': 2698, 'story': 2}}
        movie = {'commands': [call], 'stageWitness': expected}
        self.assertEqual(stage_commands(movie), [call])
        with self.assertRaisesRegex(ValueError, 'needs a stageWitness'):
            stage_commands({'commands': [call]})
        with self.assertRaisesRegex(ValueError, 'scalar values'):
            stage_commands({**movie, 'commands': [{**call, 'args': [True]}]})
        with self.assertRaisesRegex(ValueError, 'must follow'):
            stage_commands({**movie, 'stageWitness': {**expected, 'closeTick': 3}})
        with self.assertRaisesRegex(ValueError, 'and differ'):
            stage_commands({**movie, 'stageWitness': {**expected, 'without': expected['after']}})

    def test_scene_body_witness_uses_one_identity_for_stage_and_control(self):
        stage = {'afterTick': 3, 'op': 'callproc', 'procedure': 1628, 'args': [49027, 1408, 1024, 64, 860, 1148]}
        absent = {'scene': 2803, 'sceneBody': [49027, 4, None]}
        placed = {'scene': 2803, 'sceneBody': [49027, 4, [1408, 256, 1024]]}
        witness = {'closeTick': 4, 'before': absent, 'after': placed, 'without': absent}
        self.assertEqual(stage_commands({'commands': [stage], 'stageWitness': witness}), [stage])
        wrong = {**witness, 'without': {'scene': 2803, 'sceneBody': [49027, 3, None]}}
        with self.assertRaisesRegex(ValueError, 'same id and mode'):
            stage_commands({'commands': [stage], 'stageWitness': wrong})


class FrontierTests(unittest.TestCase):
    def test_candidate_table_stops_at_the_next_data_object(self):
        # Ledger 18: the two-entry Ivy array at 08606434 was walked on through the Sword's
        # (0860643C) into sAxeActionHandlers (08606444), so frontier.tsv gave Axe_UpdatePursuit
        # the evidence "table 08606434". The walk now ends at the next data label.
        with tempfile.TemporaryDirectory() as folder:
            data = Path(folder) / 'data.s'
            data.write_text('@ c_rodata 08606434 0860643C src/monsters/ivy/ivy_child.c\ngUnk_08606434:\n'
                            '\t.4byte Ivy_OnUpdateIdle\n\t.4byte Ivy_UpdateActions\n@ c_rodata end\n'
                            'gUnk_0860643C:\n\t.4byte Sword_UpdateInactiveComponent\n'
                            'sAxeActionHandlers_08606444:\n\t.4byte SceneActorControl_UpdatePausePhase\n')
            starts = frontier.data_starts(data)
        self.assertEqual(starts, [0x08606434, 0x0860643C, 0x08606444])
        pointers = set(range(0x08606434, 0x08606458, 4))
        self.assertEqual(list(frontier.table_slots(0x08606434, pointers, starts)), [0x08606434, 0x08606438])
        self.assertEqual(list(frontier.table_slots(0x08606444, pointers, starts)),
                         list(range(0x08606444, 0x08606458, 4)))
        # Unbounded by labels, the old walk: to the first gap.
        self.assertEqual(list(frontier.table_slots(0x08606434, pointers, [])), list(range(0x08606434, 0x08606458, 4)))
        self.assertEqual(list(frontier.table_slots(0x08606400, pointers, starts)), [])

    def test_creator_witness_requires_strict_entry(self):
        functions = {address: rebuild.Function(name, 'Actors', 'Example', True, True)
                     for address, name in [(1, 'Actor_Create'), (2, 'Actor_Update'),
                                           (3, 'Actor_CreateOther'), (4, 'Actor_DestroyOther')]}
        catalog = {'entries': [
            {'key': '0001', 'name': 'First actor', 'address': '1', 'role': 'spawn',
             'scenes': [], 'procedures': [10]},
            {'key': '0003', 'name': 'Second actor', 'address': '3', 'role': 'spawn',
             'scenes': [], 'procedures': [20]},
        ]}
        edges = {1: {2: (0, 'call')}, 3: {4: (0, 'call')}}
        stages = SimpleNamespace(build=lambda: [])
        with tempfile.TemporaryDirectory() as folder, patch.dict(sys.modules, {'stages': stages}), \
                patch.object(frontier, 'graph', return_value=(edges, set())), \
                patch.object(frontier, 'dead_functions', return_value=set()), \
                patch.object(frontier, 'read_json', return_value=catalog), \
                patch.object(frontier, 'rows', return_value=[]):
            out = Path(folder)
            frontier.write_frontier(out, functions, {}, {1: ['play'], 3: ['only-port']},
                                    {1: 'play@10'}, {}, [], {1, 2, 3, 4})
            with (out / 'frontier.tsv').open() as source:
                rows = {r['function']: r for r in csv.DictReader(source, delimiter='\t')}
            self.assertEqual(rows['Actor_Update']['creator_witness'], 'play@10')
            self.assertEqual(rows['Actor_DestroyOther']['creator_witness'], '')
            self.assertIn('`play` entered `Actor_Create` on both engines with agreement through poll 10.',
                          (out / 'FRONTIER.md').read_text())

    def test_proven_dead_port_entry_is_never_called(self):
        functions = {address: rebuild.Function(name, 'Effects', 'Pool', True, True)
                     for address, name in [(1, 'Pool_Create'), (2, 'Pool_Update'), (3, 'Live_Update')]}
        stages = SimpleNamespace(build=lambda: [])
        with tempfile.TemporaryDirectory() as folder, patch.dict(sys.modules, {'stages': stages}), \
                patch.object(frontier, 'graph', return_value=({1: {2: (0, 'call')}}, set())), \
                patch.object(frontier, 'dead_functions', return_value={1, 2}), \
                patch.object(frontier, 'read_json', return_value={'entries': []}), \
                patch.object(frontier, 'rows', return_value=[]):
            out = Path(folder)
            frontier.write_frontier(out, functions, {}, {1: ['port'], 2: ['port'], 3: ['port']},
                                    {}, {}, [], {1, 2, 3})
            with (out / 'frontier.tsv').open() as source:
                rows = {r['function']: r['class'] for r in csv.DictReader(source, delimiter='\t')}
            self.assertEqual(rows, {'Pool_Create': 'never called', 'Pool_Update': 'never called'})
            self.assertIn('| Effects | Pool | 1 |', (out / 'FRONTIER.md').read_text())

    def test_message_groups_wait_for_the_start_variable(self):
        # DECISIONS row 22 (ledger 19): a data check that walks the cutscene starts, directly or
        # through a helper of dead_code.py, has the open r700[0x2b0] hole; its group is a candidate.
        import ast
        import inspect
        import dead_code
        tree = ast.parse(inspect.getsource(dead_code))
        calls = {node.name: {n.func.id for n in ast.walk(node) if isinstance(n, ast.Call)
                             and isinstance(n.func, ast.Name)}
                 for node in tree.body if isinstance(node, ast.FunctionDef)}

        def reaches_hole(name, seen=()):
            return name in dead_code.START_VARIABLE_HOLE or any(
                reaches_hole(c, seen + (name,)) for c in calls.get(name, ()) if c not in seen)
        holed = {g for g, (_, _, _, *rest) in {**dead_code.GROUPS, **dead_code.CANDIDATES}.items()
                 if len(rest) > 1 and reaches_hole(dead_code.CHECKS[rest[1]].__name__)}
        self.assertEqual(holed - set(dead_code.CANDIDATES), set())
        self.assertTrue({'warp circle lift', 'player cues 41 and 42', 'screen commands 2 and 4',
                         'player cue aim hold', 'nidhoggr duel unselected handlers'} <= holed)

    def test_nidhoggr_behavior_check_fails_on_a_seven_or_an_unknown_value(self):
        # ledger 22: group 'nidhoggr behavior 7' holds while every Nidhoggr_SetBehavior call passes a
        # constant other than 7 and only SetBehavior stores the behavior byte.
        import dead_code
        head = ('\tthumb_func_start Nidhoggr_SetBehavior\nNidhoggr_SetBehavior: @ 0x08196000\n\tldr r2, _08196008 @ =0x00007249\n'
                '\tadds r2, r0, r2\n\tstrb r1, [r2]\n\tbx lr\n')
        call = '\tthumb_func_start Caller{n}\nCaller{n}: @ 0x0819610{n}\n\tpush {{lr}}\n\tmovs r1, #{v}\n\tbl Nidhoggr_SetBehavior\n\tpop {{pc}}\n'
        rom = bytes(0x800000)                              # the registry walk reads fixed ROM offsets
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'code.s'
            path.write_text(head + call.format(n=1, v=3) + call.format(n=2, v=18))
            self.assertEqual(dead_code._nidhoggr_behavior_7(rom, path), [])
            path.write_text(head + call.format(n=1, v=3) + call.format(n=2, v=7))
            self.assertTrue(any('Caller2' in f for f in dead_code._nidhoggr_behavior_7(rom, path)))
            # A value the tracker cannot bound fails too.
            path.write_text(head + '\tthumb_func_start Caller3\nCaller3: @ 0x08196200\n\tpush {lr}\n\tldrb r1, [r0]\n'
                            '\tbl Nidhoggr_SetBehavior\n\tpop {pc}\n')
            self.assertTrue(any('Caller3' in f for f in dead_code._nidhoggr_behavior_7(rom, path)))

    def test_dead_code_group_fails_on_an_outside_reference(self):
        import dead_code
        functions = {address: rebuild.Function(name, 'Effects', 'Pool', True, True) for address, name in
                     [(0x08000000, 'A_Create'), (0x08000010, 'A_Update'), (0x08000020, 'Live')]}
        rom = bytearray(0x40)
        struct.pack_into('<I', rom, 0x0C, 0x08000011)      # A_Update in A_Create's literal pool
        groups = {'g': (('A_Create', 'A_Update'), (), '')}
        names = {f.name: a for a, f in functions.items()}
        with patch.object(dead_code, 'GROUPS', groups):
            [(_, dead, failures)] = dead_code.check(functions, names, {0x08000000: ['\tbl A_Update']}, bytes(rom))
            self.assertEqual((dead, failures), ({0x08000000, 0x08000010}, []))
            struct.pack_into('<I', rom, 0x2C, 0x08000011)  # a second pointer, in Live's body
            [(_, _, failures)] = dead_code.check(functions, names, {0x08000020: ['\tbl A_Create']}, bytes(rom))
            self.assertEqual(len(failures), 2)
            with self.assertRaises(SystemExit):
                dead_code.proven(functions, names, {}, bytes(rom), resources=([], [], []))

    def test_dead_code_guarded_caller_needs_the_reviewed_count(self):
        import dead_code
        functions = {address: rebuild.Function(name, 'Clock', 'Clock', True, True) for address, name in
                     [(0x08000000, 'Wait'), (0x08000010, 'Retry'), (0x08000020, 'Live')]}
        rom = bytes(0x40)
        groups = {'g': (('Wait',), (), '', {'Retry': 1})}
        names = {f.name: a for a, f in functions.items()}
        with patch.object(dead_code, 'GROUPS', groups):
            [(_, dead, failures)] = dead_code.check(functions, names, {0x08000010: ['\tbl Wait']}, rom)
            self.assertEqual((dead, failures), ({0x08000000}, []))
            [(_, _, failures)] = dead_code.check(functions, names, {0x08000010: ['\tbl Wait', '\tbl Wait']}, rom)
            self.assertEqual(len(failures), 1)
            [(_, _, failures)] = dead_code.check(
                functions, names, {0x08000010: ['\tbl Wait'], 0x08000020: ['\tbl Wait']}, rom)
            self.assertEqual(len(failures), 1)

    def test_agreement_gap_ranking_uses_distinct_port_entries(self):
        def function(name, category, unit):
            return rebuild.Function(name, category, unit, True, True)
        functions = {
            1: function('A', 'Menu', 'Shared'),
            2: function('B', 'Menu', 'Shared'),
            3: function('C', 'Actor', 'Shared'),
            4: function('D', 'Menu', 'Shared'),
            5: function('E', 'Menu', 'Shared'),
        }
        entered = {1: ['movie', 'scenario'], 2: ['scenario'], 3: ['movie', 'movie', 'earlier'], 4: ['movie']}
        self.assertEqual(frontier.agreement_gaps(functions, entered, {4: 'movie@10'}), [
            ('Menu', 'Shared', 2, 'scenario', 2),
            ('Actor', 'Shared', 1, 'earlier', 1),
        ])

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

    def test_original_and_replacement_at_same_debugger_address_have_distinct_ids(self):
        address = 0x08248930
        addresses = {'Original': address | 1, 'AliasShim': address | 1}
        owner = {'Original': 'src/lib.c', 'AliasShim': 'port/shim.c'}
        original_units, trace = {address: 'src/lib.c'}, {}
        for name, unit in reversed(list(owner.items())):
            ir = f'define void @{name}() {{\n  ret void\n}}\n'
            out = add_hooks(ir, addresses, owner, unit, original_units, trace, False)
            self.assertIn('port_hook_enter_replacement' if name == 'AliasShim' else 'port_hook_enter(i32', out)
        self.assertEqual({entry['rom'] for entry in trace.values()}, {address})
        self.assertEqual(trace[address]['symbol'], 'Original')
        self.assertTrue(trace[address]['original'])
        self.assertFalse(trace[0x083F0000]['original'])


if __name__ == '__main__':
    unittest.main()
