"""Value bounds for the cutscene step audit."""
from pathlib import Path
import struct
import sys
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent))
import cutscene_steps as steps
import script_arguments


def number(n):
    return steps.Operand('int', n)


def variable(region, offset, kind, index=None, bit=0):
    return steps.Operand('var', (region, offset, kind, bit),
                         (number(1), index) if index is not None else ())


def expr(op, left, right):
    return steps.Operand('expr', op, (left, right))


def assignment(address, left, right):
    return steps.Instruction(address, 3, args=(expr(22, left, right),))


def command(address, key, args=(), options=()):
    return steps.Instruction(address, 6, steps.dead_code.COMMAND, (number(key), *args), options)


class CutsceneStepsTests(unittest.TestCase):
    def test_decoder_preserves_vm_assignment_and_absolute_site(self):
        # Raw expression packet: local signed short at 0x2B0, literal 4, assignment, end.
        packet = bytes.fromhex('37 11 10 02 B0 C5 B6 A0 00')
        block = steps.Decoder(packet).block(0, len(packet))
        self.assertEqual(block, (assignment(steps.ROM, variable(steps.LOCAL, 0x2B0, 1), number(4)),))

    def test_cross_region_bit_guard(self):
        dest = (steps.RUN, 0xE3, 4, 0)
        hit = 8 * (steps.STEP - steps.RUN - 0xE3)
        self.assertEqual(steps.overlapping_indices(dest, steps.constant(hit), steps.STEP), {hit})
        self.assertFalse(steps.overlapping_indices(dest, steps.Values(-32768, 7), steps.STEP))

        area = variable(steps.GS, 0x5AC, 1)
        store = assignment(steps.ROM + 1, variable(*dest[:3], index=area), number(1))
        block = steps.Operand('block', parts=(store,))
        guarded = steps.Instruction(steps.ROM, 6, steps.IF, (expr(13, area, number(8)), block))
        audit = steps.Audit()
        audit.block((guarded,), {}, 963)
        self.assertFalse(audit.problems)
        audit.block((store,), {}, 963)
        self.assertTrue(any(f'index [{hit},' in error for error in audit.problems))

    def test_else_if_keeps_the_bounds_from_earlier_false_conditions(self):
        arg = steps.Operand('arg', 1)
        hit = steps.STEP - steps.RUN
        dest = variable(steps.RUN, 0, 2, arg)
        write = assignment(steps.ROM + 1, dest, number(9))
        empty = steps.Operand('block')
        body = steps.Operand('block', parts=(write,))
        first_test = expr(16, arg, number(hit))
        second_test = expr(16, arg, number(0))
        conditional = steps.Instruction(steps.ROM, 6, steps.IF, (first_test, empty),
                                        (('i', (second_test, body)),))
        audit = steps.Audit()
        audit.block((conditional,), {}, 1)
        self.assertFalse(audit.problems)
        audit.block((conditional,), steps.call_frame((steps.constant(hit),)), 2)
        self.assertFalse(any(key[0] == 2 for key in audit.indexed))

    def test_switch_skips_duplicate_cases_and_exhausted_default(self):
        arg = steps.Operand('arg', 1)
        dest = variable(steps.LOCAL, 0x2B0, 1)
        bodies = [steps.Operand('block', parts=(assignment(steps.ROM + i, dest, number(i)),))
                  for i in range(1, 5)]
        switch = steps.Instruction(steps.ROM, 6, steps.SWITCH, (arg,),
                                   (('c', (number(0), bodies[0])), ('c', (number(0), bodies[1])),
                                    ('c', (number(1), bodies[2])), ('d', (bodies[3],))))
        audit = steps.Audit()
        audit.block((switch,), steps.call_frame((steps.Values.of([0, 1]),)), 1)
        self.assertEqual({write.result.lo for writes in audit.writes.values() for write in writes}, {1, 3})

    def test_type_8_stride_and_write_width(self):
        var = (steps.LOCAL, 0, 8, 0)
        self.assertFalse(steps.overlapping_indices(var, steps.constant(1), steps.LOCAL + 7, 1))
        self.assertEqual(steps.overlapping_indices(var, steps.constant(1), steps.LOCAL + 6, 1), {1})
        self.assertEqual(steps.overlapping_indices(var, steps.constant(1 + (1 << 30)),
                                                   steps.LOCAL + 6, 1), {1 + (1 << 30)})

    def test_ewram_mirrors_include_32_bit_wrap_and_exclude_the_next_region(self):
        var = (steps.LOCAL, 0, 8, 0)
        stride = steps.EWRAM_BANK_SIZE // 4
        indices = {1, 1 + stride, 1 + 63 * stride, 1 + stride - (1 << 30)}
        outside = {1 - stride, 1 + 64 * stride}
        self.assertEqual(steps.overlapping_indices(var, steps.Values.of(indices | outside),
                                                   steps.LOCAL + 6, 1), indices)

    def test_indexed_bit_applies_descriptor_offset_in_each_ewram_mirror(self):
        var = (steps.LOCAL, 0, 4, 7)
        base = steps.EWRAM_BANK_SIZE * 8
        self.assertEqual(steps.overlapping_indices(var, steps.Values(base - 8, base + 1),
                                                   steps.LOCAL, 1), set(range(base - 7, base + 1)))

    def test_native_halfword_and_word_stores_align_down_in_a_mirror(self):
        for kind, offset, stride in ((1, 1, 2), (6, 1, 2), (9, 3, 4)):
            index = steps.EWRAM_BANK_SIZE // stride
            var = (steps.LOCAL, offset, kind, 0)
            self.assertEqual(steps.overlapping_indices(var, steps.constant(index), steps.LOCAL, 1), {index})
        byte_writes = (steps.LOCAL, 3, 8, 0)
        self.assertFalse(steps.overlapping_indices(byte_writes, steps.constant(steps.EWRAM_BANK_SIZE // 4),
                                                   steps.LOCAL, 1))

    def test_partial_step_write_reports_its_operand_separately_from_the_halfword(self):
        dest = variable(steps.RUN, 0, 2, number(steps.STEP - steps.RUN))
        audit = steps.Audit()
        audit.block((assignment(steps.ROM, dest, number(9)),), {}, 1)
        write, = steps.report(audit, b'')['writes']
        bounds, = write['ranges']
        self.assertEqual(bounds['overlapping_indices'], [steps.STEP - steps.RUN])
        self.assertEqual(bounds['source'], '9')
        self.assertEqual(bounds['operand_value'], [9])
        self.assertEqual(bounds['value'], {'min': -32768, 'max': 32767})

    def test_argument_replay_reports_full_and_partial_step_write_values(self):
        index, value = steps.Operand('arg', 1), steps.Operand('arg', 2)
        full = variable(steps.LOCAL, 0x2B0, 1)
        byte = variable(steps.RUN, 0, 2, index)
        hit = steps.STEP - steps.RUN + 1
        procedures = {
            1: (steps.Instruction(steps.ROM, 7, 2, (number(hit), number(65539))),),
            2: (assignment(steps.ROM + 1, full, value), assignment(steps.ROM + 2, byte, value)),
        }
        audit = steps.Audit()
        for proc, block in procedures.items():
            audit.block(block, {}, proc)
        steps.inspect_writer_entries(audit, procedures)
        first, second = (row for row in steps.report(audit, b'')['writes']
                         if not row['writer'].endswith('(map area)'))
        self.assertEqual(first['ranges'][0]['value'], {'min': -32768, 'max': 32767})
        self.assertEqual(first['modeled_writes'][0]['value'], [3])
        self.assertEqual(first['modeled_writes'][0]['write_mask'], '0xFFFF')
        witness, = second['modeled_writes']
        self.assertEqual(witness['operand_value'], [65539])
        self.assertEqual(witness['index'], [hit])
        self.assertEqual(witness['write_mask'], '0xFF00')
        self.assertEqual(witness['value'], {'min': -32768, 'max': 32767})

    def test_step_write_mask_for_a_mirrored_bit_in_the_high_byte(self):
        var = steps.RUN, 0, 4, 3
        mirror = 16 * steps.EWRAM_BANK_SIZE
        selected = 8 * (steps.STEP - steps.RUN + mirror + 1) + 2 - var[-1]
        self.assertEqual(steps.step_write_mask(var, (selected,)), 0x0400)

    def test_backup_uses_unsigned_reference_index_and_backup_base(self):
        offset = 0xA0
        index = (steps.STEP - steps.BACKUP_GS - offset) // 2
        dest = variable(steps.GS, offset, 1, number(index - 65536))
        audit = steps.Audit({steps.BACKUP: 'Script_SaveVariables'})
        audit.block((command(steps.ROM, steps.BACKUP, (dest,)),), {}, 907)
        self.assertTrue(any(f'with index [{index}]' in problem for problem in audit.problems))

    def test_repeated_frame_binds_arguments_and_carries_loop_counter(self):
        counter = variable(steps.LOCAL, 0x10, 2)
        operand = variable(steps.LOCAL, 0x2AC, 2, counter)
        body = (assignment(steps.ROM + 2, operand, steps.Operand('arg', 1)),
                assignment(steps.ROM + 3, counter, expr(4, counter, number(1))))
        repeat = command(steps.ROM + 1, steps.REPEAT, options=(
            ('a', (number(1),)), ('r', (number(4),)),
            ('d', tuple(map(number, (0, 1, 2, 3)))), ('e', (steps.Operand('block', parts=body),)),
        ))
        audit = steps.Audit()
        env = {}
        audit.block((assignment(steps.ROM, counter, number(0)), repeat), env, 965)
        self.assertEqual(env[counter], steps.constant(4))
        self.assertFalse(audit.problems)

    def test_start_uses_prior_assignment_and_reports_unknown_shared_values(self):
        step = variable(steps.LOCAL, 0x2B0, 1)
        start = command(steps.ROM + 1, steps.START, options=(('d', (number(239),)), ('c', (step,))))
        audit = steps.Audit()
        audit.block((assignment(steps.ROM, step, number(4)), start), {}, 1)
        audit.block((start,), {}, 2)
        audit.problems.add('indirect callback argument remains unknown')
        result = steps.report(audit, b'')
        self.assertEqual(result['starts'][0]['steps'], [4])
        self.assertEqual(result['starts'][1]['steps'], {'min': -32768, 'max': 32767})

    def test_argument_start_reports_observed_values_and_unrestricted_range(self):
        step = steps.Operand('arg', 1)
        start = command(steps.ROM + 1, steps.START, options=(('d', (number(86),)), ('c', (step,))))
        call = steps.Instruction(steps.ROM, 7, 2, (number(12),))
        procedures = {1: (call,), 2: (start,)}
        audit = steps.Audit()
        for proc, block in procedures.items():
            audit.block(block, {}, proc)
        steps.inspect_writer_entries(audit, procedures)
        row, = steps.report(audit, b'')['starts']
        self.assertEqual(row['steps'], {'min': -32768, 'max': 32767})
        self.assertEqual(row['modeled_entries'][0]['step'], [12])

    def test_story_writer_reports_argument_across_deferred_block_and_wrapper(self):
        value = steps.Operand('arg', 1)
        story = variable(steps.RUN, 0x3C, 1)
        setter = assignment(steps.ROM + 3, story, value)
        delayed_call = steps.Instruction(steps.ROM + 2, 7, 875, (value,))
        wrapper = command(steps.ROM + 1, steps.DELAY_ONCE, options=(
            ('a', (value,)), ('e', (steps.Operand('block', parts=(delayed_call,)),)),
        ))
        procedures = {5075: (steps.Instruction(steps.ROM, 7, 5079, (number(157),)),),
                      5079: (wrapper,), 875: (setter,)}
        audit = steps.Audit(callback_slots={(script_arguments.STORY_STEP, 2)})
        for proc, block in procedures.items():
            audit.block(block, {}, proc)
        steps.inspect_writer_entries(audit, procedures)
        row, = script_arguments.story_writes(audit)['direct_script_writes']
        self.assertEqual(row['unrestricted'], [{'source': 'arg1', 'value': {'min': -32768, 'max': 32767}}])
        self.assertIn([157], [entry['value'] for entry in row['modeled_entries']])

    def test_regression_detects_a_forbidden_keyword_supplied_through_a_wrapper(self):
        value = steps.Operand('arg', 1)
        constructor = command(steps.ROM + 2, 0xE02A, options=(('f', (value,)),))
        procedures = {1: (steps.Instruction(steps.ROM, 7, 2, (number(4),)),),
                      2: (steps.Instruction(steps.ROM + 1, 7, 3, (value,)),), 3: (constructor,)}
        audit = steps.Audit(watched_operands=script_arguments.WATCHED)
        for proc, block in procedures.items():
            audit.block(block, {}, proc)
        steps.inspect_writer_entries(audit, procedures)
        check = script_arguments.regressions(audit)['puzzle block flash']
        self.assertEqual(len(check['unrestricted_intervals']), 1)
        self.assertEqual(len(check['unexpected']), 1)
        self.assertIn('[[4]]', check['unexpected'][0])

    def test_loot_callbacks_preserve_saved_argument_positions(self):
        deposit = command(steps.ROM, steps.LOOT_DEPOSIT, options=(
            ('P', (number(1554),)), ('I', (number(1133),)), ('G', (number(7), number(-1))),
        ))
        audit = steps.Audit()
        audit.block((deposit,), {}, 1552)
        spawn, = audit.calls[(1552, steps.ROM, 1554, 'LootDepositFeedback_SetState')]
        member, = audit.calls[(1552, steps.ROM, 1133, 'LootDeposit_CallMemberScript')]
        self.assertEqual(spawn[3], steps.Values(0, 255))
        self.assertEqual(member[3:], tuple(map(steps.constant, (7, -1, 0, -1, 0, 0, 0, 0, -1))))

    def test_pause_setter_keeps_known_bits_from_a_procedure_argument(self):
        value = steps.Operand('arg', 1)
        pause = command(steps.ROM + 1, 0x6206, options=(('p', (expr(18, value, number(1)),)),))
        audit = steps.Audit(watched_operands=script_arguments.WATCHED)
        audit.block((pause,), steps.call_frame((steps.Values.of((2, 5)),)), 1016)
        ranges, = audit.operand_ranges.values()
        _, values = next(iter(ranges))
        self.assertEqual(values, (steps.Values.of((0, 1)),))

    def test_constant_switch_writing_return_local_requires_a_total_assignment(self):
        selected = steps.Operand('local', 1)
        body = (('c', (number(1), steps.Operand('block', parts=(assignment(steps.ROM + 1, selected, number(4)),)))),
                ('d', (steps.Operand('block', parts=(assignment(steps.ROM + 2, selected, number(7)),)),)))
        ret = steps.Instruction(steps.ROM + 3, 6, steps.RETURN, (selected,))
        switch = steps.Instruction(steps.ROM, 6, steps.SWITCH, (steps.Operand('arg', 1),), body)
        self.assertEqual(steps.constant_returns((switch, ret)), steps.Values.of((4, 7)))
        switch = steps.Instruction(steps.ROM, 6, steps.SWITCH, (steps.Operand('arg', 1),), body[:1])
        self.assertEqual(steps.constant_returns((switch, ret)), steps.UNKNOWN)

    def test_possible_duel_send_requires_receiver_id_as_well_as_command(self):
        packet = command(steps.ROM, 0xDDD0, options=(
            ('n', (steps.Operand('arg', 1),)), ('k', (number(4),)), ('a', (number(10),)),
        ))
        audit = steps.Audit(watched_operands=script_arguments.WATCHED)
        audit.block((packet,), steps.call_frame((steps.constant(12345),)), 1)
        audit.block((packet,), steps.call_frame((steps.constant(0x917F),)), 2)
        rows = script_arguments.candidate_packet_sends(audit)['nidhoggr duel unselected handlers']
        self.assertEqual(len(rows['unrestricted']), 1)
        self.assertEqual(rows['unrestricted'][0]['values'], [[0x917F], [4], [10]])

    def test_new_native_writer_is_reported(self):
        code = {'NewHandler': ['bl Script_WriteReferenceValue']}
        audit = steps.Audit()
        steps.audit_native(audit, code, steps.NATIVE_KEYS)
        self.assertTrue(any('Script_WriteReferenceValue: added callers' in e and 'NewHandler' in e
                            for e in audit.problems))

    def test_floor_switch_replays_callback_arguments_without_closing_other_entries(self):
        dest = variable(steps.RUN, 0x133, 4, steps.Operand('arg', 6))
        writer = assignment(steps.ROM + 1, dest, number(1))
        hit = 8 * (steps.STEP - steps.RUN - 0x133)
        switch = command(steps.ROM, steps.FLOOR_SWITCH, options=(
            ('R', (steps.Operand('proc', 2),)), ('W', (steps.Operand('arg', 4),)),
        ))
        audit = steps.Audit()
        audit.block((switch,), steps.call_frame(tuple(map(steps.constant, (0, 0, 0, 7)))), 1)
        audit.block((switch,), steps.call_frame(tuple(map(steps.constant, (0, 0, 0, hit)))), 1)
        audit.block((writer,), {}, 2)
        steps.inspect_writer_entries(audit, {1: (switch,), 2: (writer,)})
        entries = next(iter(audit.modeled_indices.values()))
        self.assertEqual({(index.lo, hits) for _, _, _, index, hits in entries}, {(7, ()), (hit, (hit,))})
        self.assertEqual(audit.callback_literals[2][0]['keyword'], 'R')
        self.assertTrue(audit.problems)

    def test_trap_passes_saved_halfwords_to_deferred_block_and_procedure(self):
        callee = steps.Operand('proc', 3)
        inline = steps.Instruction(steps.ROM + 1, 7, 2, (steps.Operand('arg', 7), steps.Operand('arg', 11)))
        trap = steps.Instruction(steps.ROM, 6, steps.TRAP, options=(
            ('w', (number(-1),)), ('s', (number(65538),)), ('e', (steps.Operand('block', parts=(inline,)),)),
        ))
        audit = steps.Audit()
        audit.block((trap,), {}, 1)
        self.assertEqual(audit.calls[(1, steps.ROM + 1, 2, 'inline')], {(steps.constant(65535), steps.constant(2))})
        trap = steps.Instruction(steps.ROM, 6, steps.TRAP, options=(('p', (callee,)),))
        audit.block((trap,), {}, 1)
        args, = audit.calls[(1, steps.ROM, 3, 'Trap_DispatchEvent')]
        self.assertEqual(len(args), 14)
        self.assertEqual(args[6:], (steps.constant(0),) * 8)

    def test_writer_callback_forwarded_through_a_wrapper(self):
        install = command(steps.ROM + 1, steps.LIGHT_FIXTURE, options=(
            ('p', (steps.Operand('arg', 1),)), ('a', (steps.Operand('arg', 2),)),
        ))
        call = steps.Instruction(steps.ROM, 7, 2, (steps.Operand('proc', 3), number(6)))
        writer = assignment(steps.ROM + 2, variable(steps.RUN, 0x145, 4, steps.Operand('arg', 3)), number(1))
        procedures = {1: (call,), 2: (install,), 3: (writer,)}
        audit = steps.Audit()
        for proc, block in procedures.items():
            audit.block(block, {}, proc)
        steps.inspect_writer_entries(audit, procedures)
        entries = next(iter(audit.modeled_indices.values()))
        self.assertEqual(entries, {(2, steps.ROM + 1, 'LightFixture_RunScript', steps.constant(6), ())})
        self.assertTrue(audit.problems)

    def test_door_callback_passes_four_saved_arguments_when_manual(self):
        args = (steps.Operand('proc', 3), number(0), *map(number, (7, 8, 9, 10)))
        audit = steps.Audit()
        audit.block((command(steps.ROM, steps.SLIDING_DOOR, options=(('k', args),)),), {}, 1)
        audit.block((command(steps.ROM + 1, steps.SLIDING_DOOR,
                             options=(('k', (args[0], number(1), *args[2:])),)),), {}, 1)
        key = (1, steps.ROM, 3, 'SlidingDoors_UpdateController')
        self.assertEqual(audit.calls, {key: {tuple(map(steps.constant, (7, 8, 9, 10)))}})

    def test_computed_vm_target_keeps_its_operand_and_range(self):
        target = variable(steps.LOCAL, 0x24, 2)
        call = steps.Instruction(steps.ROM, 6, steps.CALL, args=(target,))
        audit = steps.Audit()
        audit.block((call,), {}, 1)
        row, = steps.report(audit, b'')['unresolved_call_targets']
        self.assertEqual(row['operand'], 'r700[0x24]:t2')
        self.assertEqual(row['range'], {'min': 0, 'max': 255})

    def test_computed_vm_target_replays_forwarded_argument_and_masks_mode_bit(self):
        argument = steps.Operand('arg', 1)
        entry = steps.Instruction(steps.ROM, 7, 1, (number(steps.S32[0] + 3),))
        wrapper = steps.Instruction(steps.ROM + 1, 7, 2, (argument,))
        call = steps.Instruction(steps.ROM + 2, 6, steps.CALL, args=(argument,))
        procedures = {0: (entry,), 1: (wrapper,), 2: (call,), 3: ()}
        audit = steps.Audit()
        for proc, block in procedures.items():
            audit.block(block, {}, proc)
        steps.inspect_writer_entries(audit, procedures)
        result = steps.report(audit, b'')
        unresolved, = result['unresolved_call_targets']
        replay, = result['modeled_call_targets']
        self.assertEqual(replay['site'], unresolved['site'])
        self.assertEqual({tuple(frame['target_ids']) for frame in replay['entries'] if 'target_ids' in frame}, {(3,)})
        self.assertTrue(any('raw_target_range' in frame for frame in replay['entries']))

    def test_call_zero_does_not_replay_the_main_block(self):
        argument = steps.Operand('arg', 1)
        main_call = steps.Instruction(steps.ROM, 6, steps.CALL, args=(argument,))
        zero_call = steps.Instruction(steps.ROM + 1, 7, 0, (number(2),))
        procedures = {0: (main_call,), 1: (zero_call,), 2: ()}
        audit = steps.Audit()
        for proc, block in procedures.items():
            audit.block(block, {}, proc)
        steps.inspect_writer_entries(audit, procedures)
        self.assertFalse(audit.modeled_call_targets)
        self.assertIn((1, steps.ROM + 1, 0, 'inline'), audit.calls)

    def test_choice_message_walk_reports_all_three_candidate_command_kinds(self):
        rom = bytearray(0x70)
        struct.pack_into('<I', rom, 0x00, steps.ROM + 0x10)
        struct.pack_into('<I', rom, 0x10, steps.ROM + 0x20)
        struct.pack_into('<III', rom, 0x20, steps.ROM + 0x40, steps.ROM + 0x48, steps.ROM + 0x50)
        for offset, kind, command in ((0x40, 2, 41), (0x48, 7, 4), (0x50, 4, 30), (0x58, 4, 12)):
            struct.pack_into('<HBxxxB', rom, offset, 0x917F, kind, command)
        struct.pack_into('<I', rom, 0x2C, steps.ROM + 0x58)
        with mock.patch.object(steps.dead_code, 'CUTSCENE_TABLE', steps.ROM):
            walk, = steps.choice_message_walks(rom, steps.constant(0), steps.constant(0))
        self.assertFalse(walk['failures'])
        self.assertEqual(walk['message_count'], 4)
        self.assertEqual([(r['receiver_kind'], r['command'], r['receiver_id'])
                          for r in walk['candidate_commands']], [(2, 41, 0x917F), (7, 4, 0x917F), (4, 30, 0x917F)])

    def test_scene_entry_command_replays_u16_id_and_tracks_backup(self):
        scene = steps.Operand('arg', 1)
        entry = steps.Instruction(steps.ROM, 7, 1, (number(0x10023),))
        load = steps.Instruction(steps.ROM + 1, 6, steps.LOAD_SCENE, args=(scene,))
        dest = variable(steps.GS, steps.SAVED_ENTRY, 9)
        save = command(steps.ROM + 2, steps.BACKUP, (dest,))
        procedures = {0: (entry,), 1: (load, save)}
        audit = steps.Audit({steps.BACKUP: 'Script_SaveVariables'})
        for proc, block in procedures.items():
            audit.block(block, {}, proc)
        steps.inspect_writer_entries(audit, procedures)
        result = steps.report(audit, b'')
        row, = result['scene_entry_commands']
        self.assertEqual(row['operands'], [{'source': 'arg1', 'range': {'min': 0, 'max': 65535}}])
        self.assertEqual(row['modeled_entries'][0]['value'], [0x23])
        self.assertEqual({row['target'] for row in result['saved_scene_writes']},
                         {'active save field', 'backup save field'})

    def test_cutscene_script_slots_use_first_matching_id_and_flag_reuse(self):
        start = command(steps.ROM, steps.START, options=(
            ('d', (number(9),)), ('c', (number(0),)),
            ('p', tuple(map(number, (2, 2, 3, 4)))),
            ('P', tuple(map(number, (0x10006, 7, 0)))),
            ('e', (number(0x10008),)),
        ))
        audit = steps.Audit()
        audit.block((start,), {}, 1)
        report = steps.report(audit, b'')
        table, = report['cutscene_callback_tables'][0]['tables']
        self.assertEqual(table['script_slots'], [
            {'slot': 0, 'message_id': [2], 'procedure': [6]},
            {'slot': 2, 'message_id': [3], 'procedure': [0]},
            {'slot': 3, 'message_id': [4], 'procedure': {'min': 0, 'max': 65535}},
        ])
        self.assertEqual(table['on_finish'], [8])
        self.assertEqual(audit.calls[(1, steps.ROM, 8, 'SceneMessages_Update (on finish)')], {()})
        self.assertEqual(audit.calls[(1, steps.ROM, 6, 'SceneMessages_FindScript')], {(steps.UNKNOWN,) * 8})
        self.assertEqual({target for _, _, target, _ in audit.calls}, {6, 8, None})

    def test_choice_callback_uses_cancel_byte_and_four_zero_filled_operands(self):
        first = command(steps.ROM, steps.CHOICE_MENU, options=(
            ('p', (number(3),)), ('c', (number(256),)), ('A', tuple(map(number, (9, 10)))),
        ))
        second = command(steps.ROM + 1, steps.CHOICE_MENU, options=(
            ('p', (number(4),)), ('c', (number(257),)),
        ))
        audit = steps.Audit()
        audit.block((first, second), {}, 1)
        rows = steps.report(audit, b'')['choice_callbacks']
        self.assertEqual(rows[0]['frames'], [{'target': [3], 'arguments': [
            {'min': 0, 'max': 127}, [9], [10], [0], [0],
        ]}])
        self.assertEqual(rows[1]['frames'], [{'target': [4], 'arguments': [
            {'min': -1, 'max': 127}, [0], [0], [0], [0],
        ]}])

    def test_text_callback_table_preserves_procedure_width_and_marks_unwritten_slots(self):
        first = command(steps.ROM, steps.MESSAGE_WINDOW_OPEN, options=(('p', (number(0x10006), number(0))),))
        second = command(steps.ROM + 1, steps.MESSAGE_WINDOW_CHOICES)
        audit = steps.Audit()
        audit.block((first, second), {}, 1)
        tables = [row['tables'] for row in steps.report(audit, b'')['text_callback_tables']]
        self.assertEqual(tables, [
            [{'written_slots': [[0x10006], [0]], 'unwritten_slots': 14, 'overflows_table': False}],
            [{'written_slots': [], 'unwritten_slots': 16, 'overflows_table': False}],
        ])
        self.assertEqual(audit.calls[(1, steps.ROM, 0x10006, 'TextState_RunSelectedProcedures')], {()})
        self.assertEqual(audit.calls[(1, steps.ROM, 0, 'TextState_RunSelectedProcedures')], {()})

    def test_step_preserving_ui_tail_rejects_other_modes_and_overlapping_writes(self):
        clear = command(steps.ROM, steps.MESSAGE_CLEAR)
        hud = command(steps.ROM + 1, steps.HUD_MODE, options=(('m', (number(7),)),))
        other = command(steps.ROM + 2, steps.HUD_MODE, options=(('m', (number(6),)),))
        call = steps.Instruction(steps.ROM + 3, 7, 1)
        overlap = assignment(steps.ROM + 4, variable(steps.LOCAL, 0x2B1, 2), number(1))
        procedures = {1: (clear,), 2: (call, hud), 3: (call, other), 4: (clear, overlap)}
        self.assertEqual(steps.preserves_step_through_ui(procedures, steps.NATIVE_KEYS), {1, 2})
        self.assertFalse(steps.preserves_step_through_ui(procedures, {}))

    def test_computed_callback_tracks_direct_and_cross_region_writes(self):
        slot = variable(steps.LOCAL, 0x24, 9)
        source = steps.Operand('arg', 1)
        launch = steps.Instruction(steps.ROM, 6, steps.CALL, args=(slot,))
        setter = assignment(steps.ROM + 1, slot, source)
        hit = steps.LOCAL + 0x24 - steps.RUN
        alias = assignment(steps.ROM + 2, variable(steps.RUN, 0, 2, number(hit)), number(9))
        procedures = {1: (launch,), 2: (setter, alias)}
        audit = steps.Audit(callback_slots=steps.callback_slots(procedures))
        audit.block(procedures[2], steps.call_frame((steps.constant(128),)), 2)
        direct, indexed = steps.report(audit, b'')['callback_slot_writes']
        self.assertEqual(direct['slot'], '0x1E24')
        self.assertEqual(direct['ranges'][0]['source'], 'arg1')
        self.assertEqual(direct['ranges'][0]['value'], [128])
        self.assertEqual(indexed['ranges'][0]['overlapping_indices'], [hit])

    def test_deferred_script_copies_at_most_eight_arguments(self):
        scheduled = command(steps.ROM, steps.DELAY_ONCE, options=(
            ('p', (steps.Operand('proc', 2),)), ('a', tuple(map(number, range(10)))),
        ))
        inline = steps.Instruction(steps.ROM + 2, 7, 3, (steps.Operand('arg', 1),))
        block = command(steps.ROM + 1, steps.DELAY_REPEAT, options=(
            ('e', (steps.Operand('block', parts=(inline,)),)), ('a', (number(7),)),
        ))
        audit = steps.Audit()
        audit.block((scheduled, block), {}, 1)
        self.assertEqual(audit.calls[(1, steps.ROM, 2, 'DelayedScript_Update')],
                         {tuple(map(steps.constant, range(8)))})
        self.assertEqual(audit.calls[(1, steps.ROM + 2, 3, 'inline')], {(steps.constant(7),)})

    def test_defeat_frame_distinguishes_a_placement_from_an_actor_lookup(self):
        callback = steps.Operand('proc', 2)
        placement = command(steps.ROM, 0x05A5, options=(('D', (callback,)), ('G', tuple(map(number, (4, 5, 6))))))
        setter = command(steps.ROM + 1, steps.ACTOR_PROPERTIES, options=(('D', (callback,)),))
        audit = steps.Audit()
        audit.block((placement, setter), {}, 1)
        args, = audit.calls[(1, steps.ROM, 2, 'Ghoul_UpdateDefeat (initial placement)')]
        self.assertEqual(args[3:6], tuple(map(steps.constant, (4, 5, 6))))
        self.assertEqual(audit.calls[(1, steps.ROM + 1, 2, 'F200 actor lookup')], {(steps.UNKNOWN,) * 8})

@unittest.skipUnless(Path('baserom.gba').exists() and Path('gen/code.s').exists(), 'needs the local ROM and disassembly')
class ShippedCutsceneStepsTests(unittest.TestCase):
    def test_shipped_sites_and_open_aliases(self):
        rom = Path('baserom.gba').read_bytes()
        audit = steps.scan(rom)
        result = steps.report(audit, rom)
        self.assertIn((1, 0x08DD6BA3, 14105, 'inline'), audit.calls)
        self.assertEqual(result['unmapped_call_targets'], [{
            'site': 'call 1104 (slot 1103) at 08DE2946', 'via': 'call command', 'target_ids': [0],
        }])
        self.assertEqual(len(result['starts']), 230)
        self.assertEqual(len(result['cutscene_callback_tables']), 230)
        for row in result['cutscene_callback_tables']:
            for table in row['tables']:
                self.assertIsInstance(table['on_finish'], list)
                self.assertTrue(all(isinstance(slot['procedure'], list) for slot in table['script_slots']))
        lesson_choice = next(frame for row in result['choice_callbacks'] for frame in row['modeled_entries']
                             if frame['target'] == [12017])
        self.assertEqual(lesson_choice['arguments'], [{'min': 0, 'max': 127}, [0], [0], [0], [0]])
        lesson_start = [row for row in result['choice_step_routes'] if row['scene'] == [239]]
        self.assertEqual({(row['selection'], tuple(row['step']), row['unknown']) for row in lesson_start},
                         {(0, (4,), False), (1, (8,), False)})
        self.assertEqual(len(result['choice_step_routes']), 20)
        self.assertEqual(len(result['text_callback_tables']), 102)
        text_targets = {target for row in result['modeled_call_targets']
                        if row['via'] == 'TextState_RunSelectedProcedures'
                        for entry in row['entries'] for target in entry.get('target_ids', ())}
        self.assertTrue({2891, 2917, 3310, 3331, 3814, 4315, 4317, 4319, 5017, 12016} <= text_targets)
        for row in result['choice_step_routes']:
            self.assertFalse(row['unknown'], row)
            walk, = row['message_walks']
            self.assertFalse(walk['failures'], row)
            self.assertGreater(walk['message_count'], 0, row)
            self.assertFalse(walk['candidate_commands'], row)
        self.assertEqual(sum(row['shared_step'] for row in result['starts']), 10)
        self.assertEqual(sum(row['writer'] == 'assignment' and row['offset'] == '0x20B0'
                             for row in result['writes']), 20)
        self.assertFalse(any('slot 962)' in row for row in result['failures']))
        self.assertTrue(any('slot 1246)' in row for row in result['failures']))
        self.assertTrue(any('global step 28: cutscene 239' in row for row in result['failures']))
        self.assertTrue(any('slot 1246)' in row['site'] and row['modeled_entry_indices']
                            and all(not entry['hits'] for entry in row['modeled_entry_indices'])
                            for row in result['writes']))
        self.assertEqual(result['writer_callback_literals'][1085][0]['keyword'], 'R')
        self.assertTrue(any('slot 3677)' in row['site'] and
                            any(entry['via'] == 'LightFixture_RunScript' and not entry['hits']
                                for entry in row['modeled_entry_indices'])
                            for row in result['writes']))
        self.assertTrue(any('slot 1185)' in row['site'] and
                            any(entry['via'] == 'SlidingDoors_UpdateController' and not entry['hits']
                                for entry in row['modeled_entry_indices'])
                            for row in result['writes']))
        self.assertFalse(any('missing Script_Call in defeat handler' in row for row in result['failures']))
        defeats = next(row['modeled_entry_indices'] for row in result['writes'] if 'slot 1640)' in row['site'])
        self.assertEqual(sorted(entry['index'][0] for entry in defeats), [0, 1, 2, 3, 3, 3, 4, 5, 5])
        actors = result['registered_actor_parameter_sources']
        self.assertEqual(len(actors['constructors']), 18)
        self.assertEqual(len(actors['script_packets']), 71)
        self.assertFalse(actors['initializers_missing_parameter_load'])
        self.assertFalse(actors['parameter_loaders_outside_registration'])
        self.assertEqual({row['constructor']: row['other_constructor_address_words']
                          for row in actors['constructors'] if row['other_constructor_address_words']},
                         {'Golem_Create': ['084A640F']})
        self.assertTrue(all(row['third_g_range'] is None for row in actors['script_packets'] if row['key'] == 'F200'))
        self.assertEqual({row['slot'] for row in result['callback_slot_writes']},
                         {'0x1E24', '0x1E8C', '0x1E98', '0x1ED8', '0x1EDC', '0x1F54', '0x1F58'})
        slot_setter = next(row for row in result['callback_slot_writes']
                           if row['slot'] == row['destination_base'] == '0x1E8C')
        self.assertEqual({value for frame in slot_setter['modeled_entries']
                          if isinstance(frame['value'], list) for value in frame['value']},
                         {4593, 4600, 4667, 4669, 4676, 4691, 4812, 4814})
        self.assertTrue(any(isinstance(frame['value'], dict) for frame in slot_setter['modeled_entries']))
        loads = [row for row in result['scene_entry_commands'] if row['handler'] == 'SceneLifecycle_LoadFromScript']
        self.assertEqual(len(loads), 53)
        self.assertEqual(sum(row['operands'][0]['source'] == 'arg1' for row in loads), 2)
        backup_area = next(row for row in result['saved_scene_writes']
                           if row['target'] == 'backup save field' and '08DDD0FB' in row['site'])
        self.assertEqual(backup_area['ranges'][0]['overlapping_indices'], list(range(-12792, -12776)))
        start = next(row for row in result['starts'] if row['shared_step'] and row['scenes'] == [239])
        self.assertEqual(start['literal_scene_owners'], [6201])
        self.assertEqual(start['same_scene_literals'], [0, 4, 6, 8, 10])
