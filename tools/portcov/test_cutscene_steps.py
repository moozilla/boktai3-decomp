"""Value bounds for the cutscene step audit."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import cutscene_steps as steps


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

    def test_type_8_stride_and_write_width(self):
        var = (steps.LOCAL, 0, 8, 0)
        self.assertFalse(steps.overlapping_indices(var, steps.constant(1), steps.LOCAL + 7, 1))
        self.assertEqual(steps.overlapping_indices(var, steps.constant(1), steps.LOCAL + 6, 1), {1})
        self.assertEqual(steps.overlapping_indices(var, steps.constant(1 + (1 << 30)),
                                                   steps.LOCAL + 6, 1), {1 + (1 << 30)})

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

    def test_new_native_writer_is_reported(self):
        code = {'NewHandler': ['bl Script_WriteReferenceValue']}
        audit = steps.Audit()
        steps.audit_native(audit, code, steps.NATIVE_KEYS)
        self.assertTrue(any('Script_WriteReferenceValue: added callers' in e and 'NewHandler' in e
                            for e in audit.problems))


@unittest.skipUnless(Path('baserom.gba').exists() and Path('gen/code.s').exists(), 'needs the local ROM and disassembly')
class ShippedCutsceneStepsTests(unittest.TestCase):
    def test_shipped_sites_and_open_aliases(self):
        rom = Path('baserom.gba').read_bytes()
        result = steps.report(steps.scan(rom), rom)
        self.assertEqual(len(result['starts']), 230)
        self.assertEqual(sum(row['shared_step'] for row in result['starts']), 10)
        self.assertEqual(sum(row['writer'] == 'assignment' and row['offset'] == '0x20B0'
                             for row in result['writes']), 20)
        self.assertFalse(any('slot 962)' in row for row in result['failures']))
        self.assertTrue(any('slot 1246)' in row for row in result['failures']))
        self.assertTrue(any('global step 28: cutscene 239' in row for row in result['failures']))
        start = next(row for row in result['starts'] if row['shared_step'] and row['scenes'] == [239])
        self.assertEqual(start['literal_scene_owners'], [6201])
        self.assertEqual(start['same_scene_literals'], [0, 4, 6, 8, 10])
