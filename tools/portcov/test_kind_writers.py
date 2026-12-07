"""Checks for kind_writers.py (wk-dead5): per-kind writer sets of the actor state field +0x2AA.
A synthetic program with a Ghoul table (rows 0-2) and a Bee table; row 2 of the Ghoul table is
stored by no Ghoul writer. Each test plants one way a value 2 could reach a Ghoul actor and
expects row 2 not to be proven."""
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import kind_writers as kw

ROM = 0x08000000
BEE, GHOUL = ROM + 0x100, ROM + 0x600     # 256 words apart: no row of one is a row of the other
NAMES = {'Ghoul_Init': ROM + 0x200, 'Ghoul_Row1': ROM + 0x210, 'Ghoul_Row2': ROM + 0x220,
         'Bee_Init': ROM + 0x300, 'Bee_Row': ROM + 0x310, 'Helper': ROM + 0x400, 'Shared_Set': ROM + 0x410,
         'Other': ROM + 0x420}


def lines(text):
    return [line.strip() for line in text.strip().splitlines()]


def install(table):
    return lines(f"""
        ldr r1, _08000F00 @ =0x{table:08X}
        movs r2, #0xa1
        lsls r2, r2, #2
        adds r2, r0, r2
        str r1, [r2]
    """)


def store(value, base='r0'):
    return lines(f"""
        movs r1, #{value}
        ldr r2, _08000F04 @ =0x000002AA
        adds r2, {base}, r2
        strb r1, [r2]
    """)


def program(**override):
    code = {
        'Ghoul_Init': install(GHOUL) + ['bx lr'],
        'Ghoul_Row1': store(1) + ['bx lr'],
        'Ghoul_Row2': ['bx lr'],
        'Bee_Init': install(BEE) + ['bx lr'],
        'Bee_Row': store(2) + ['bx lr'],
        'Helper': ['bx lr'],
        'Shared_Set': ['bx lr'],
        'Other': ['bx lr'],
    }
    code.update(override)
    rom = bytearray(0x1000)
    for at, rows in ((GHOUL, ('Ghoul_Init', 'Ghoul_Row1', 'Ghoul_Row2')), (BEE, ('Bee_Init', 'Bee_Row'))):
        for i, name in enumerate(rows):
            struct.pack_into('<I', rom, at - ROM + 4 * i, NAMES[name] | 1)
        struct.pack_into('<I', rom, at - ROM + 4 * len(rows), 2)     # data ends the rows
    return code, bytes(rom)


def proven(code, rom, table=GHOUL):
    result, problems, kinds = kw.report(code, rom, NAMES)
    return result[table]['proven'], problems, kinds


class KindWriterTests(unittest.TestCase):
    def test_baseline_row_two_is_proven_and_bee_store_stays_with_bee(self):
        rows, problems, kinds = proven(*program())
        self.assertEqual(problems, [])
        self.assertIn(2, rows)
        self.assertEqual(kinds['Bee_Row'], {f'{BEE:08X}'})
        self.assertEqual(kinds['Ghoul_Row1'], {f'{GHOUL:08X}'})

    def test_an_unentered_writer_writes_to_every_kind(self):
        rows, _, kinds = proven(*program(Shared_Set=store(2) + ['bx lr']))
        self.assertEqual(kinds['Shared_Set'], {kw.ALL})
        self.assertNotIn(2, rows)

    def test_a_literal_load_makes_a_function_any_kind(self):
        code, rom = program(Bee_Row=store(2) + ['bx lr'],
                            Ghoul_Row2=lines('ldr r3, _08000F08 @ =Bee_Row') + ['bx lr'])
        rows, _, kinds = proven(code, rom)
        self.assertEqual(kinds['Bee_Row'], {kw.ALL})
        self.assertNotIn(2, rows)

    def test_a_store_through_another_pointer_writes_to_every_kind(self):
        rows, _, _ = proven(*program(Bee_Row=lines('ldr r0, [r0, #0x40]') + store(2) + ['bx lr']))
        self.assertNotIn(2, rows)

    def test_a_helper_called_with_the_own_actor_keeps_the_callers_kind(self):
        code, rom = program(Bee_Row=['bl Helper', 'bx lr'], Helper=store(2) + ['bx lr'])
        rows, _, kinds = proven(code, rom)
        self.assertEqual(kinds['Helper'], {f'{BEE:08X}'})
        self.assertIn(2, rows)

    def test_a_helper_called_with_another_actor_is_any_kind(self):
        code, rom = program(Bee_Row=['ldr r0, [r0, #0x40]', 'bl Helper', 'bx lr'], Helper=store(2) + ['bx lr'])
        rows, _, kinds = proven(code, rom)
        self.assertEqual(kinds['Helper'], {kw.ALL})
        self.assertNotIn(2, rows)

    def test_a_ghoul_helper_storing_the_row_blocks_it(self):
        code, rom = program(Ghoul_Row1=['bl Helper', 'bx lr'], Helper=store(2) + ['bx lr'])
        self.assertNotIn(2, proven(code, rom)[0])

    def test_a_tail_call_is_followed(self):
        code, rom = program(Ghoul_Row1=['b Helper'], Helper=store(2) + ['bx lr'])
        self.assertNotIn(2, proven(code, rom)[0])

    def test_a_store_of_an_unknown_value_blocks(self):
        code, rom = program(Ghoul_Row1=lines("""
            ldrb r1, [r0, #0x10]
            ldr r2, _08000F04 @ =0x000002AA
            adds r2, r0, r2
            strb r1, [r2]
            bx lr"""))
        rows, _, _ = proven(code, rom)
        self.assertEqual(rows, [])

    def test_the_own_actor_is_forgotten_at_a_loop_head(self):
        code, rom = program(Bee_Row=['_08000312:'] + store(2) + ['b _08000312'])
        self.assertNotIn(2, proven(code, rom)[0])

    def test_a_value_carried_in_from_another_table_counts(self):
        # The Bee row installs the Ghoul table on its own actor: a Bee's field value (2) moves in.
        code, rom = program(Bee_Row=store(2) + install(GHOUL) + ['bx lr'])
        rows, _, _ = proven(code, rom)
        self.assertNotIn(2, rows)
        result, _, _ = kw.report(code, rom, NAMES, carry=False)
        self.assertIn(2, result[GHOUL]['open'])       # the what-if alone would miss it

    def test_an_unreviewed_slot_reader_blocks(self):
        code, rom = program(Other=lines("""
            movs r2, #0xa1
            lsls r2, r2, #2
            adds r2, r0, r2
            ldr r1, [r2]
            bx lr"""))
        rows, problems, _ = proven(code, rom)
        self.assertTrue(any('Other: reads a state-table slot' in p for p in problems))
        self.assertEqual(rows, [])

    def test_a_table_not_known_statically_blocks(self):
        code, rom = program(Other=lines("""
            ldr r1, [r0, #0x10]
            movs r2, #0xa1
            lsls r2, r2, #2
            adds r2, r0, r2
            str r1, [r2]
            bx lr"""))
        rows, problems, _ = proven(code, rom)
        self.assertTrue(any('not known statically' in p for p in problems))
        self.assertEqual(rows, [])

    def test_a_word_within_255_rows_of_a_table_start_is_its_row(self):
        code, rom = program(Bee_Row=store(2) + ['bx lr'])
        rom = bytearray(rom)
        struct.pack_into('<I', rom, GHOUL - ROM + 4 * 200, NAMES['Bee_Row'] | 1)
        rows, _, kinds = proven(code, bytes(rom))
        self.assertIn(f'{GHOUL:08X}', kinds['Bee_Row'])
        self.assertNotIn(2, rows)

    def test_a_stray_word_equal_to_a_function_address_makes_it_any_kind(self):
        code, rom = program(Bee_Row=store(2) + ['bx lr'])
        rom = bytearray(rom)
        struct.pack_into('<I', rom, 0x801, NAMES['Bee_Row'] | 1)    # unaligned, outside any table
        rows, _, kinds = proven(code, bytes(rom))
        self.assertEqual(kinds['Bee_Row'], {kw.ALL})
        self.assertNotIn(2, rows)


if __name__ == '__main__':
    unittest.main()
