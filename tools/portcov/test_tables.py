"""Checks for the data-selected table proofs of dead_code.py: the field-access tracker, player
sequence 16 (the charged burst) and the player-cue 41/42 candidate. Each test plants a violation
and expects the check to fail."""
import csv
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))
import dead_code
import map_payloads

ROM = 0x08000000


def lines(text):
    return [line.strip() for line in text.strip().splitlines()]


class FieldAccessTests(unittest.TestCase):
    def test_a_store_through_a_literal_offset_is_found(self):
        code = {'F': lines("""
            ldr r1, _08000010 @ =0x00000457
            adds r0, r4, r1
            movs r2, #5
            strb r2, [r0]
        """)}
        [(f, _, kind, offset, width, value)] = dead_code.field_accesses(code, 0x457, 0x458)
        self.assertEqual((f, kind, offset, width, value), ('F', 'store', 0x457, 1, frozenset({5})))

    def test_state_is_merged_at_a_label(self):
        # The address is computed on two paths before the join; the value differs by path.
        code = {'F': lines("""
            cmp r4, #0
            beq _08000020
            ldr r1, _08000030 @ =0x00000457
            adds r0, r5, r1
            movs r2, #3
            b _08000024
            _08000020:
            ldr r1, _08000030 @ =0x00000457
            adds r0, r5, r1
            movs r2, #9
            _08000024:
            strb r2, [r0]
        """)}
        [access] = dead_code.field_accesses(code, 0x457, 0x458)
        self.assertEqual(access[5], frozenset({3, 9}))

    def test_a_compare_fixes_the_register_on_the_equal_side(self):
        code = {'F': lines("""
            ldrb r4, [r0]
            cmp r4, #0
            beq _08000010
            b _08000020
            _08000010:
            ldr r1, _08000030 @ =0x00000457
            adds r0, r5, r1
            strb r4, [r0]
            _08000020:
            bx lr
        """)}
        [access] = dead_code.field_accesses(code, 0x457, 0x458)
        self.assertEqual(access[5], frozenset({0}))

    def test_a_loop_label_forgets_everything(self):
        code = {'F': lines("""
            ldr r1, _08000030 @ =0x00000457
            adds r0, r5, r1
            _08000010:
            strb r2, [r0]
            b _08000010
        """)}
        self.assertEqual(dead_code.field_accesses(code, 0x457, 0x458), [])

    def test_calls_escapes_and_returns(self):
        code = {'F': lines("""
            movs r1, #7
            bl Setter
            ldr r1, _08000030 @ =0x00000457
            adds r0, r5, r1
            bl Consume
            bl Source
            adds r1, r0, #0
            bl Setter
        """)}
        out = dead_code.field_accesses(code, 0x457, 0x458, {'Setter'}, returns={'Source': frozenset({2, 3})})
        self.assertEqual([(k, v) for _, _, k, _, _, v in out],
                         [('call', frozenset({7})), ('escape', None), ('call', frozenset({2, 3}))])


SEQUENCE = """\
\tthumb_func_start Movement
Movement: @ 0x08000000
\tldr r1, _08000100 @ =0x08000200
\tldr r2, _08000104 @ =0x00000457
\tadds r0, r4, r2
\tldrb r0, [r0]
\tlsls r0, r0, #2
\tadds r0, r0, r1
\tldr r1, [r0]
\tbl Callback_InvokeActor
\tpop {pc}
_08000100: .4byte 0x08000200
_08000104: .4byte 0x00000457

\tthumb_func_start Caller
Caller: @ 0x08000010
\tadds r0, r4, #0
\tmovs r1, #3
\tmovs r2, #0
\tbl ActorSequence_Begin
\tpop {pc}

\tthumb_func_start Direct
Direct: @ 0x08000020
\tldr r1, _08000108 @ =0x00000457
\tadds r0, r4, r1
\tmovs r2, #4
\tstrb r2, [r0]
\tbx lr
_08000108: .4byte 0x00000457

\tthumb_func_start ActorSequence_Begin
ActorSequence_Begin: @ 0x08000030
\tldr r3, _0800010C @ =0x00000457
\tadds r3, r0, r3
\tstrb r1, [r3]
\tbx lr
_0800010C: .4byte 0x00000457
"""


class SequenceTests(unittest.TestCase):
    def run_check(self, text):
        rom = bytearray(0x300)
        struct.pack_into('<I', rom, 0x100, 0x08000200)       # Movement's literal pool word
        with tempfile.TemporaryDirectory() as folder, \
                patch.object(dead_code, 'SEQUENCE_TABLES', (0x08000200,)), \
                patch.object(dead_code, 'SEQUENCE_SOURCES', ()), \
                patch.object(dead_code, 'SEQUENCE_OTHER_STRUCTS', {}):
            path = Path(folder) / 'code.s'
            path.write_text(text)
            return dead_code._player_sequence_16(bytes(rom), path)

    def test_the_model_passes(self):
        self.assertEqual(self.run_check(SEQUENCE), [])

    def test_a_setter_call_with_sixteen_fails(self):
        self.assertTrue(self.run_check(SEQUENCE.replace('movs r1, #3', 'movs r1, #0x10')))

    def test_a_setter_call_with_an_unknown_value_fails(self):
        self.assertTrue(self.run_check(SEQUENCE.replace('movs r1, #3', 'ldrb r1, [r5]')))

    def test_a_direct_store_of_sixteen_fails(self):
        self.assertTrue(self.run_check(SEQUENCE.replace('movs r2, #4', 'movs r2, #16')))

    def test_a_setter_taken_by_address_fails(self):
        planted = SEQUENCE + '\n\tthumb_func_start Other\nOther: @ 0x08000040\n\tldr r0, _08000110 @ =ActorSequence_Begin\n'
        self.assertTrue(self.run_check(planted))

    def test_a_table_indexed_by_something_else_fails(self):
        self.assertTrue(self.run_check(SEQUENCE.replace('@ =0x00000457\n\tadds r0, r4, r2', '@ =0x00000458\n\tadds r0, r4, r2')))

    def test_the_field_address_handed_to_a_call_fails(self):
        self.assertTrue(self.run_check(SEQUENCE.replace('\tstrb r2, [r0]\n', '\tbl Somewhere\n')))


class CueTests(unittest.TestCase):
    def rom(self, kind=2, command=40):
        table = dead_code.CUTSCENE_TABLE
        rom = bytearray(table - ROM + 0x40)
        base = 0x1000
        struct.pack_into('<I', rom, table - ROM, ROM + base)              # cutscene 0: steps
        struct.pack_into('<II', rom, base, ROM + base + 0x10, 0)          # one step, then the end
        struct.pack_into('<II', rom, base + 0x10, ROM + base + 0x20, 0)   # one message
        struct.pack_into('<HBBHBB', rom, base + 0x20, 0x1234, kind, 0, 0, command, 0)
        return bytes(rom)

    def test_cutscene_walk(self):
        [(address, kind, command)], failures = dead_code.cutscene_messages(self.rom(), dead_code.CUTSCENE_TABLE, 0, 0)
        self.assertEqual((kind, command, failures), (2, 40, []))
        rom = bytearray(self.rom())
        struct.pack_into('<I', rom, 0x1004, 0x1234)        # a step pointer that is not a pointer
        _, failures = dead_code.cutscene_messages(bytes(rom), dead_code.CUTSCENE_TABLE, 0, 0)
        self.assertTrue(failures)

    def run_check(self, rom, blocks, code=''):
        with tempfile.TemporaryDirectory() as folder, \
                patch.object(dead_code, 'script_blocks', return_value=blocks):
            path = Path(folder) / 'code.s'
            path.write_text(code)
            return dead_code._player_cue_motion17(rom, path)

    def script_failures(self, rom, blocks):
        return [f for f in self.run_check(rom, blocks) if 'DDD0' in f or 'cutscene' in f or 'r700' in f]

    def test_script_and_cutscene_parts(self):
        blocks = [('proc slot 1', [(0, 'cmd_B745 0x7348 d: 0 c: 0'), (0, 'cmd_B745 0xddd0 n: 5 k: 2 a: 40')])]
        self.assertEqual(self.script_failures(self.rom(), blocks), [])
        self.assertTrue(self.script_failures(self.rom(command=41), blocks))
        sent = [('proc slot 1', [(0, 'cmd_B745 0x7348 d: 0 c: 0'), (0, 'cmd_B745 0xddd0 n: 5 k: 2 a: 42')])]
        self.assertTrue(self.script_failures(self.rom(), sent))
        variable = [('proc slot 1', [(0, 'cmd_B745 0x7348 d: 0 c: local1')])]
        self.assertTrue(self.script_failures(self.rom(), variable))

    def test_packets_pair_kind_and_command(self):
        """ledger18: a cue command sent only to another kind passes; the pair of one call fails."""
        start = (0, 'cmd_B745 0x7348 d: 0 c: 0')
        apart = [('proc slot 1', [start, (0, 'cmd_B745 0xddd0 n: 5 k: 5 a: 41'),
                                  (0, 'cmd_B745 0xddd0 n: 5 k: 2 a: 40')])]
        self.assertEqual(self.script_failures(self.rom(), apart), [])
        held = [('proc slot 1000', [start, (0, 'cmd_B745 0xddd0 n: 5 k: arg1 a: arg2')]),
                ('proc slot 3', [(0, 'proc_1001 5 41'), (0, 'proc_1001 2 40')])]
        self.assertEqual(self.script_failures(self.rom(), held), [])
        held[1][1][1] = (0, 'proc_1001 2 41')
        self.assertTrue(self.script_failures(self.rom(), held))
        held[1][1][1] = (0, 'proc_1001 local1 41')
        self.assertTrue(self.script_failures(self.rom(), held))

    def test_an_unbounded_write_of_the_start_variable_fails(self):
        blocks = [('proc slot 1', [(0, 'cmd_B745 0x7348 d: 0 c: r700[0x2b0]:t1 p: 1')]),
                  ('proc slot 2', [(0, 'r700[0x2b0]:t1 = 0'), (0, 'r700[0x2b0]:t1 = (local1 + 1)')])]
        self.assertTrue(any('r700' in f for f in self.run_check(self.rom(), blocks)))

    def test_an_unreviewed_sender_fails(self):
        code = ('\tthumb_func_start Rogue\nRogue: @ 0x08000000\n\tbl SceneMessages_Send\n'
                '\tthumb_func_start SceneMessages_Send\nSceneMessages_Send: @ 0x08000010\n\tbl SceneMessages_Enqueue\n')
        failures = self.run_check(self.rom(), [('proc slot 1', [(0, 'cmd_B745 0x7348 d: 0 c: 0')])], code)
        self.assertTrue(any('Rogue' in f for f in failures))


class SlidingDoorMessageTests(unittest.TestCase):
    """ledger11: the sliding door message check fails on a planted message 2-5 or an unknown target."""

    def failures(self, blocks):
        rom = bytes(0x08E8791C - ROM + 0x80)
        with tempfile.TemporaryDirectory() as folder, \
                patch.object(dead_code, 'script_blocks', return_value=blocks):
            path = Path(folder) / 'code.s'
            path.write_text('')
            return [f for f in dead_code._sliding_door_messages(rom, path)
                    if 'mesg' in f or 'controller' in f]

    def test_messages(self):
        door = (0, 'cmd_9906 0x6d69 0x6d69 m: arg1')
        self.assertEqual(self.failures([('proc slot 1', [door, (0, 'cmd_22FF 0x6d69 0x1 local1')])]), [])
        self.assertTrue(self.failures([('proc slot 1', [door, (0, 'cmd_22FF 0x6d69 0x4 local1')])]))
        self.assertTrue(self.failures([('proc slot 1', [door, (0, 'cmd_22FF local2 0x0')])]))
        renamed = (0, 'cmd_9906 0x6d69 0x1234 m: arg1')
        self.assertTrue(self.failures([('proc slot 1', [renamed, (0, 'cmd_22FF 0x1234 0x2')])]))
        self.assertTrue(self.failures([('proc slot 1', [(0, 'cmd_9906 0x6d69 local3')])]))


class AuditTwoTests(unittest.TestCase):
    """notes/audit-reach-2_2026-12-07.md: each fix fails on its planted error."""

    def test_an_exclusion_over_a_table_a_literal_names_is_dropped(self):
        # The 08604B48 shape: a two-entry callback table whose start a code literal pool holds.
        rom = bytearray(0x200)
        struct.pack_into('<I', rom, 0x40, 0x08000100)                  # literal pool: =table
        struct.pack_into('<II', rom, 0x100, 0x08000011, 0x08000021)    # the table
        span = [(0x08000100, 0x08000108, 'planted')]
        self.assertEqual(dead_code.checked_exclusions(bytes(rom), span, facts=set())[0], [])
        struct.pack_into('<I', rom, 0x40, 0x08000104)                  # a word into the middle
        self.assertEqual(dead_code.checked_exclusions(bytes(rom), span, facts=set())[0], [])
        struct.pack_into('<I', rom, 0x40, 0)                           # nothing names it
        self.assertEqual(len(dead_code.checked_exclusions(bytes(rom), span, facts=set())[0]), 1)
        _, failures = dead_code.checked_exclusions(bytes(rom), span, facts={0x08000104})
        self.assertTrue(failures)                                      # a known pointer inside

    @unittest.skipUnless(Path('baserom.gba').exists(), 'needs the ROM')
    def test_the_real_08604B48_exclusion_is_dropped(self):
        rom = Path('baserom.gba').read_bytes()
        kept, _ = dead_code.checked_exclusions(rom, [(0x08604B48, 0x08604B50, 'planted')], facts=set())
        self.assertEqual(kept, [])

    def test_a_decompressed_word_fails_a_group(self):
        from collections import namedtuple
        Function = namedtuple('Function', 'name')
        functions = {0x08000000: Function('Live'), 0x08000010: Function('Member')}
        groups = {'g': (('Member',), (), '')}
        blob = (0x08000100, struct.pack('<I', 0x08000011))
        with patch.object(dead_code, 'GROUPS', groups):
            [(_, _, failures)] = dead_code.check(functions, {}, {}, bytes(0x40))
            self.assertEqual(failures, [])
            [(_, _, failures)] = dead_code.check(functions, {}, {}, bytes(0x40), blobs=[blob])
            self.assertTrue(failures)

    def test_a_staged_entry_into_the_closure_fails(self):
        from collections import namedtuple
        Function = namedtuple('Function', 'name')
        functions = {0x08000010: Function('F')}
        self.assertTrue(dead_code.staged_audit(functions, {0x08000010}, {0x08000010}))
        self.assertEqual(dead_code.staged_audit(functions, set(), {0x08000010}), [])


class TerrainDataTests(unittest.TestCase):
    """wk-dead4: the unpacked terrain copy is followed from the map's four fields; each planted
    use of a terrain word as code (or an escape the tracker cannot follow) is a failure."""

    READER = """
        push {r4, lr}
        ldr r1, _08000100 @ =0x030052F4
        ldr r1, [r1]
        ldr r4, [r1, #0x14]
        ldr r0, [r4, #8]
        {use}
        pop {r4}
        pop {r1}
        bx r1
    """

    def failures(self, use, extra=None):
        code = {'Reader': lines(self.READER.replace('{use}', use)), 'Veneer': ['bx r3'],
                'Terrain_UnpackHPResource': ['bx lr']}
        code.update(extra or {})
        found, _ = dead_code.terrain_data_failures(code, entry=(), reviewed_only={})
        return [(sorted(s), text) for s, text in found]

    def test_a_byte_read_is_clean(self):
        self.assertEqual(self.failures('ldrb r2, [r4, #1]'), [])

    def test_a_nav_word_called_through_a_veneer_fails(self):
        found = self.failures('adds r3, r0, #0\n movs r0, #0\n movs r1, #0\n bl Veneer')
        self.assertEqual([s for s, _ in found], [['nav']])
        self.assertIn('calls a terrain value', found[0][1])
        found = self.failures('bl Veneer')          # r0 still holds the word: an argument
        self.assertIn('passes a terrain value to an indirect call', found[0][1])

    def test_a_nav_word_stored_fails(self):
        [(sections, _)] = self.failures('str r0, [r2, #4]')
        self.assertEqual(sections, ['nav'])

    def test_a_word_assembled_from_halfwords_and_stored_fails(self):
        self.assertTrue(self.failures('ldrh r2, [r4]\n lsls r2, r2, #16\n str r2, [r3]'))

    def test_a_word_passed_to_a_callee_that_calls_it_fails(self):
        callee = {'Callee': lines('push {lr}\n adds r3, r0, #0\n movs r0, #0\n movs r1, #0\n bl Veneer\n pop {r0}\n bx r0')}
        [(sections, text)] = self.failures('bl Callee', callee)
        self.assertEqual((sections, text.split(':')[0]), (['nav'], 'Callee'))

    def test_a_word_spilled_to_the_stack_and_called_fails(self):
        self.assertTrue(self.failures('str r0, [sp, #4]\n ldr r3, [sp, #4]\n bl Veneer'))

    def test_a_word_passed_on_the_stack_and_called_fails(self):
        # The fifth argument: the caller stores it at sp+0, the callee loads it from its frame.
        callee = {'Callee': lines('push {r4, lr}\n ldr r3, [sp, #8]\n movs r0, #0\n bl Veneer\n pop {r4}\n pop {r0}\n bx r0')}
        found = self.failures('str r0, [sp]\n movs r0, #0\n movs r1, #0\n bl Callee', callee)
        self.assertIn('Callee', [text.split(':')[0] for _, text in found])

    def test_a_grid_word_is_its_own_section(self):
        found = self.failures('ldr r0, [r1, #4]\n ldr r0, [r0]\n str r0, [r2]')
        self.assertEqual([s for s, _ in found], [['grid']])

    def test_a_nav_word_in_a_loop_is_followed(self):
        # The word is loaded after the loop head and used before the back edge.
        loop = 'movs r3, #0\n_08000010:\n adds r3, r0, #0\n ldr r0, [r4, #8]\n cmp r2, #1\n bne _08000010\n bl Veneer'
        self.assertTrue(self.failures(loop))

    def test_windows_are_placed_in_their_section(self):
        data = bytearray(b'\0' * 4 + b'HP\0\0' + struct.pack('<4I', 0x14, 0x18, 0x1C, 0x20) + b'\0' * 0x30)
        struct.pack_into('<I', data, 4 + 0x24, 0x08050405)
        entries = [(dead_code.TERRAIN_TYPE, 1, 0x08700000, 0, bytes(data), 0)]
        self.assertEqual(dead_code.terrain_windows(b'', [0x08050405], entries), [(0x08700000, 0x28, 'nav')])

    @unittest.skipUnless(Path('gen/code.s').exists(), 'needs gen/code.s')
    def test_the_nav_section_is_clean_in_the_game(self):
        found, analyzed = dead_code.terrain_data_failures(dead_code._code_functions(Path('gen/code.s')))
        self.assertIn('NavMesh_FindRoute', analyzed)
        self.assertFalse([text for sections, text in found if sections & {'nav', 'all'}])


class CueVariableTests(unittest.TestCase):
    """wk-dead4: every script write that may touch r700[0x2b0..0x2b1] is found."""

    def scan(self, *texts):
        blocks = [('proc slot 1', [(1, t) for t in texts])]
        with patch.object(dead_code, 'script_blocks', lambda rom: blocks):
            found, _ = dead_code.cue_variable_writes(b'', path=Path('/nonexistent'))
        return found

    def test_constant_assignment_and_start(self):
        found = self.scan('r700[0x2b0]:t1 = 5', 'cmd_B745 0x7348 d: 24 c: r700[0x2b0]:t1 p: 0x1a')
        self.assertEqual((found['assign'], found['start'], found['other']), ([('proc slot 1', 5)], 1, []))

    def test_overlapping_writes_are_other(self):
        for text in ('r700[0x2b0]:t1 = (arg1)', 'r700[0x2af]:t1 = 3', 'r700[0x2b1]:t2 = 1',
                     'r700[0x2ae]:t9 = 0', 'r700[0x2b0.3]:t4 = 1', 'r700[0x2a0]:t1(9,8) = 1',
                     'r700[0x100]:t2(8,(arg1)) = 1', 'cmd_B745 0x1e6e r700[0x2b0]:t1 k: 2'):
            self.assertEqual(len(self.scan(text)['other']), 1, text)

    def test_reads_and_neighbors_are_not_writes(self):
        for text in ('r700[0x2af]:t2 = 4', 'r700[0x2b2]:t1 = 1', 'cmd_0D86 ((r700[0x2b0]:t1 == 3)) {',
                     'r700[0x10]:t2 = r700[0x2b0]:t1', 'r700[0x2a0]:t1(9,7) = 1'):
            found = self.scan(text)
            self.assertEqual((found['other'], found['assign']), ([], []), text)


class ScriptOptionCheckTests(unittest.TestCase):
    """The script-option data checks (rereview10): a bad value, an unreviewed plain-number line or
    a missing command fails; a reviewed plain-number line does not."""

    def run_check(self, values, failures):
        with patch.object(dead_code, 'option_values', return_value=(values, failures)):
            return dead_code._option_failures(b'', 0x2B8C, 'f', lambda v: v is not None and v & 1)

    def test_a_value_with_the_bit_fails(self):
        self.assertEqual(self.run_check([2, 0, None], []), [])
        self.assertEqual(len(self.run_check([2, 3], [])), 1)

    def test_only_reviewed_number_lines_are_dropped(self):
        reviewed = 'procedure 1232 named outside a call in slot 1756: cmd_B745 0xe7ca i: 1232'
        other = 'procedure 1232 named outside a call in slot 9: cmd_B745 0xe7cb i: 1232'
        self.assertEqual(self.run_check([2], [reviewed]), [])
        self.assertEqual(self.run_check([2], [other]), [other])
        self.assertEqual(len(self.run_check([2], ['slot 4 passes local1 as arg6 of proc_1232'])), 1)

    def test_no_command_fails(self):
        self.assertEqual(len(self.run_check([], [])), 1)

    def test_an_entry_from_outside_the_reviewed_callers_fails(self):
        code = ('\tthumb_func_start Maker\nMaker: @ 0x08000000\n\tbl Target\n'
                '\tthumb_func_start Other\nOther: @ 0x08000010\n\tldr r0, _08000018 @ =Target\n')
        rom = bytearray(0x40)
        with tempfile.TemporaryDirectory() as folder, \
                patch.object(dead_code, 'registry_rows', return_value=[]):
            path, table = Path(folder) / 'code.s', Path(folder) / 'functions.csv'
            path.write_text(code)
            table.write_text('addr,name,mode\n08000020,Target,thumb\n')
            failures = dead_code._entry_failures(bytes(rom), 'Target', ('Maker',), path=path, table=table)
            self.assertEqual(len(failures), 1)
            self.assertIn('Other', failures[0])
            struct.pack_into('<I', rom, 0x30, 0x08000021)
            self.assertEqual(len(dead_code._entry_failures(bytes(rom), 'Target', ('Maker', 'Other'), path=path,
                                                           table=table)), 1)


class NidhoggrDuelCommandTests(unittest.TestCase):
    """ledger13: the NidhoggrDuel command check fails on a planted packet, an unbounded receiver,
    a locked `-D 0`, an unnamed actor or ROM bytes that form a message to it."""
    START = (0, 'cmd_B745 0x7348 d: 0 c: 0')
    IDS = ('proc slot 1153', [(0, 'cmd_4A6F (arg1)'), (0, 'c: 1 {'), (1, 'local1 = 0x48c6'), (0, '}'),
                              (0, 'cmd_CD3A (local1)')])
    DUEL = (0, 'cmd_9906 0x917f 0x917f i: 1 D: 3 t: 3')

    def failures(self, lines, message=None):
        rom = bytearray(CueTests().rom())
        if message:
            struct.pack_into('<HBBHBB', rom, 0x1100, 0x917F, 4, 0, 0, message, 0)
        with tempfile.TemporaryDirectory() as folder, \
                patch.object(dead_code, 'script_blocks', return_value=[('proc slot 1', [self.START, *lines]), self.IDS]), \
                patch.object(dead_code, '_entry_failures', return_value=[]):
            path = Path(folder) / 'code.s'
            path.write_text('')
            return [f for f in dead_code._nidhoggr_duel_commands(bytes(rom), path)
                    if 'Enqueue' not in f and 'review stale' not in f]

    def test_the_shipped_shape_passes(self):
        lines = [self.DUEL, (0, 'cmd_B745 0xddd0 n: 0x917f k: 4 a: 18'),
                 (0, 'local1 = { proc_1154 100 <end> }'), (0, 'cmd_B745 0xddd0 n: local1 k: 4 a: 10')]
        self.assertEqual(self.failures(lines), [])

    def test_planted_violations_fail(self):
        self.assertTrue(self.failures([self.DUEL, (0, 'cmd_B745 0xddd0 n: 0x917f k: 4 a: 10')]))
        self.assertTrue(self.failures([self.DUEL, (0, 'cmd_B745 0xddd0 n: local2 k: 4 a: 31')]))
        self.assertTrue(self.failures([self.DUEL, (0, 'cmd_B745 0xddd0 n: 0x917f a: 1 k: arg1'),
                                         (0, 'proc_2 local3 <end>')]))
        self.assertEqual(self.failures([self.DUEL, (0, 'cmd_B745 0xddd0 n: 0x917f a: 1 k: arg1'),
                                         (0, 'proc_2 5 <end>')]), [])
        self.assertTrue(self.failures([(0, 'cmd_9906 0x917f 0x917f i: 1 t: 3')]))
        self.assertTrue(self.failures([(0, 'cmd_9906 0x917f local1 i: 0')]))
        self.assertTrue(self.failures([self.DUEL], message=30))
        self.assertEqual(self.failures([self.DUEL], message=17), [])


class Ledger14ChecksTests(unittest.TestCase):
    """ledger14: the minion state, staged effect `-O` and coffin kind checks fail on a planted
    violation and pass on the shipped shape."""

    def minion(self, extra=''):
        code = ('NidhoggrDuelMinionPool_SpawnActor: @ 0x08000000\n\tmovs r1, #1\n\tbl NidhoggrDuelMinion_SetState\n'
                'NidhoggrDuelMinion_UpdateAppearing: @ 0x08000010\n\tmovs r1, #2\n\tbl NidhoggrDuelMinion_SetState\n'
                'NidhoggrDuelMinion_ApplyHealthContact: @ 0x08000020\n\tmovs r1, #3\n\tbl NidhoggrDuelMinion_SetState\n'
                'NidhoggrDuelMinionPool_BeginAllDeaths: @ 0x08000030\n\tmovs r1, #3\n\tbl NidhoggrDuelMinion_SetState\n'
                'NidhoggrDuelMinion_Deactivate: @ 0x08000040\n\tmovs r1, #0\n\tbl NidhoggrDuelMinion_SetState\n'
                'NidhoggrDuelMinion_UpdateDying: @ 0x08000050\n\tbl NidhoggrDuelMinion_Deactivate\n' + extra)
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'code.s'
            path.write_text(code)
            return dead_code._nidhoggr_minion_states(b'', path)

    def test_minion_states(self):
        self.assertEqual(self.minion(), [])
        self.assertTrue(self.minion('NidhoggrDuelMinion_Other: @ 0x08000060\n\tmovs r1, #0\n\tbl NidhoggrDuelMinion_SetState\n'))
        self.assertTrue(self.minion('NidhoggrDuelMinion_Other: @ 0x08000060\n\tbl NidhoggrDuelMinion_Deactivate\n'))

    def options(self, check, lines):
        with patch.object(dead_code, 'script_blocks', return_value=[('proc slot 1', lines)]), \
                patch.object(dead_code, '_entry_failures', return_value=[]):
            return check(b'')

    def test_staged_effect_script(self):
        shipped = [(0, 'cmd_9906 0x28cb 0x28cb p: arg1 arg2 arg3 h: 1024 m: 512')]
        self.assertEqual(self.options(dead_code._staged_effect_script, shipped), [])
        self.assertTrue(self.options(dead_code._staged_effect_script, shipped + [(0, 'cmd_9906 0x28cb 0x28cb O: 1')]))
        self.assertTrue(self.options(dead_code._staged_effect_script, [(0, 'cmd_9906 0x28cb 0x28cb O: local1')]))

    def test_coffin_kind_four(self):
        shipped = [(0, 'cmd_9906 0xb50 0xb50 k: 8 O: 0x349'), (0, 'cmd_9906 0xb50 0x7351 k: 9 a: 0'),
                   (0, 'cmd_9906 0xa8f1 arg1 d: arg3 a: 1')]
        self.assertEqual(self.options(dead_code._coffin_kind_four, shipped), [])
        for planted in ('cmd_9906 0xb50 0xb50 k: 4', 'cmd_9906 0xb50 0xb50 a: 0', 'cmd_9906 0xb50 0xb50 k: 8 a: 10',
                        'cmd_9906 0xa8f1 arg1 w: 1'):
            self.assertTrue(self.options(dead_code._coffin_kind_four, shipped + [(0, planted)]), planted)


class GuardedTableBaseTests(unittest.TestCase):
    """A group may hold entry 0 of a table whose base a guarded caller loads (ledger10,
    AnimatedHazard_Noop): that caller's literal-pool word is allowed, any other word naming the
    entry is not."""

    def run_check(self, extra_word_at=None):
        from types import SimpleNamespace as F
        functions = {0x08000000: F(name='Caller'), 0x08000010: F(name='Dead'), 0x08000020: F(name='Next')}
        rom = bytearray(0x60)
        struct.pack_into('<I', rom, 0x08, 0x08000040)          # Caller's pool: the table base
        struct.pack_into('<I', rom, 0x40, 0x08000011)          # the table: entry 0 = Dead
        if extra_word_at is not None:
            struct.pack_into('<I', rom, extra_word_at, 0x08000040)
        code = {0x08000000: ['ldr r2, _08000008 @ =0x08000040']}
        group = (('Dead',), ((0x08000040, 0x08000044),), 'test', {'Caller': 1})
        with patch.dict(dead_code.GROUPS, clear=True):
            [(_, _, failures)] = list(dead_code.check(functions, {}, code, bytes(rom), {'t': group}))
        return failures

    def test_the_guarded_load_of_the_base_passes(self):
        self.assertEqual(self.run_check(), [])

    def test_another_word_naming_the_entry_fails(self):
        self.assertEqual(len(self.run_check(0x50)), 1)



@unittest.skipUnless(Path('baserom.gba').exists(), 'needs the local ROM')
class SlidingDoorsWaveTests(unittest.TestCase):
    def test_wave_windows_are_script_bytes_and_a_new_reference_fails(self):
        rom = bytearray(Path('baserom.gba').read_bytes())
        fake_refs = dead_code._coffin_bike_option_words(rom)
        self.assertTrue({0x08DE8B94, 0x08DE8BEC, 0x08E573B0} <= fake_refs)
        self.assertEqual(dead_code._sliding_doors_clear_selection(rom), [])
        rom[0x200:0x204] = (0x084749AC).to_bytes(4, 'little')
        self.assertIn('aligned reference into the wave at 08000200',
                      dead_code._sliding_doors_clear_selection(rom))


@unittest.skipUnless(Path('baserom.gba').exists() and Path('gen/code.s').exists(),
                     'needs the local ROM and disassembly')
class FallingObjectMapTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rom = Path('baserom.gba').read_bytes()
        cls.entries = dead_code.lz77_entries(cls.rom)
        cls.code = dead_code._code_functions(Path('gen/code.s'))
        with Path('symbols/functions.csv').open(newline='') as stream:
            cls.names = {r['name']: int(r['addr'], 16) for r in csv.DictReader(stream)}

    def test_compressed_map_has_no_external_reader(self):
        spans, failures = map_payloads.exclusions(self.rom, self.entries, self.code, self.names)
        self.assertEqual(failures, [])
        self.assertTrue(any(start <= 0x08692CA5 and 0x08692CA9 <= end for start, end, _ in spans))
        self.assertFalse(any(start <= 0x08686467 < end for start, end, _ in spans))

    def test_new_aligned_map_pointer_invalidates_the_exclusion(self):
        rom = bytearray(self.rom)
        struct.pack_into('<I', rom, 0x200, 0x08692CA4)
        spans, failures = map_payloads.exclusions(rom, self.entries, self.code, self.names)
        self.assertEqual(spans, [])
        self.assertIn('new aligned pointer into the reviewed compressed maps', failures)

    def test_direct_raw_map_option_invalidates_the_exclusion(self):
        script = map_payloads.script
        packet = script.Instruction(ROM, 6, dead_code.COMMAND,
                                    (script.Operand('int', 0x7806),),
                                    (('b', (script.Operand('int', 0x5524),)),))
        bindings = map_payloads.DIRECT_MAP_OPTIONS | {map_payloads.PILE_DRIVER: 'PileDriver_Create'}
        self.assertEqual(len(map_payloads.option_failures({1: (packet,)}, bindings)), 1)


if __name__ == '__main__':
    unittest.main()
