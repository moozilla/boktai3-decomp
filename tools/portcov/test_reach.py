"""Checks for the static reachability graph (reach.py) and the script-row rule (dead_code.py)."""
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))
import dead_code
import reach
import rebuild

ROM = 0x08000000
CODE_END = ROM + 0x100   # code is the first 0x100 bytes; data follows

CODE = """\
\tthumb_func_start Entry
Entry: @ 0x08000000
\tbl Called
\tpop {pc}

\tthumb_func_start Called
Called: @ 0x08000010
\tbx lr

\tthumb_func_start Orphan
Orphan: @ 0x08000020
\tbl OrphanCallee
\tpop {pc}

\tthumb_func_start OrphanCallee
OrphanCallee: @ 0x08000030
\tbx lr

\tthumb_func_start Held
Held: @ 0x08000040
\tbx lr

\tthumb_func_start FallsThrough
FallsThrough: @ 0x08000050
\tadds r0, #1

\tthumb_func_start Next
Next: @ 0x08000060
\tbx lr

\tthumb_func_start Middle
Middle: @ 0x08000070
\tbx lr

\tthumb_func_start Library
Library: @ 0x08000080
\tbx lr
"""


def function(name, category='Effects'):
    return rebuild.Function(name, category, 'Unit', True, True)


class GraphTests(unittest.TestCase):
    def graph(self, rom, single=None):
        names = ['Entry', 'Called', 'Orphan', 'OrphanCallee', 'Held', 'FallsThrough', 'Next', 'Middle', 'Library']
        functions = {ROM + 0x10 * i: function(n, 'Libraries' if n == 'Library' else 'Effects')
                     for i, n in enumerate(names)}
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'code.s'
            path.write_text(CODE)
            single = {a for a, f in functions.items() if f.category != 'Libraries'} if single is None else single
            return functions, reach.Graph(functions, code_path=path, rom=bytes(rom), code_end=CODE_END,
                                          single=single)

    def test_calls_from_the_entry_reach_and_orphans_do_not(self):
        functions, graph = self.graph(bytearray(0x200))
        live = graph.search(graph.roots())
        names = {functions[a].name for a in live}
        self.assertEqual(names, {'Entry', 'Called'})

    def test_a_data_word_at_any_byte_offset_is_a_root(self):
        rom = bytearray(0x200)
        struct.pack_into('<I', rom, 0x103, ROM + 0x41)          # unaligned, in data
        functions, graph = self.graph(rom)
        self.assertIn(ROM + 0x40, graph.search(graph.roots()))
        # The same word inside a dead row is not.
        self.assertNotIn(ROM + 0x40, graph.search(graph.roots([(0x08000100, 0x08000108)])))

    def test_a_word_in_an_orphan_body_reaches_only_from_the_orphan(self):
        rom = bytearray(0x200)
        struct.pack_into('<I', rom, 0x2C, ROM + 0x41)           # Held in Orphan's literal pool
        functions, graph = self.graph(rom)
        self.assertNotIn(ROM + 0x40, graph.search(graph.roots()))
        struct.pack_into('<I', rom, 0x0C, ROM + 0x41)           # and in Entry's
        functions, graph = self.graph(rom)
        self.assertIn(ROM + 0x40, graph.search(graph.roots()))

    def test_unaligned_bytes_of_a_c_body_are_instructions(self):
        rom = bytearray(0x200)
        struct.pack_into('<I', rom, 0x0A, ROM + 0x41)           # Entry's instruction bytes
        functions, graph = self.graph(rom)
        self.assertNotIn(ROM + 0x40, graph.search(graph.roots()))
        functions, graph = self.graph(rom, single=set())       # hand assembly: counted
        self.assertIn(ROM + 0x40, graph.search(graph.roots()))

    def test_a_data_word_into_a_c_body_is_no_entry_but_into_assembly_is(self):
        rom = bytearray(0x200)
        struct.pack_into('<I', rom, 0x100, ROM + 0x74)          # middle of Middle (C)
        struct.pack_into('<I', rom, 0x104, ROM + 0x84)          # middle of Library
        functions, graph = self.graph(rom)
        live = graph.search(graph.roots())
        self.assertNotIn(ROM + 0x70, live)
        self.assertIn(ROM + 0x80, live)

    def test_a_body_that_can_continue_falls_into_the_next(self):
        rom = bytearray(0x200)
        struct.pack_into('<I', rom, 0x100, ROM + 0x51)
        functions, graph = self.graph(rom)
        live = graph.search(graph.roots())
        self.assertIn(ROM + 0x60, live)
        self.assertEqual(graph.edges[ROM + 0x50][ROM + 0x60], 'fallthrough')
        self.assertNotIn(ROM + 0x60, graph.edges.get(ROM + 0x40, {}))

    def test_conditional_branch_aliases_are_edges(self):
        self.assertTrue(reach.BRANCH.match('\tblo Next'))
        self.assertTrue(reach.BRANCH.match('\tbhs Next'))
        self.assertTrue(dead_code.BRANCH.match('\tblo Next'))

    def test_play_agreement_on_an_unreachable_function_fails(self):
        functions, graph = self.graph(bytearray(0x200))
        rows = {a: {'rom_agreement_kind': 'none'} for a in functions}
        result = reach.classify(functions, graph, rows, {})
        self.assertEqual(result[ROM + 0x20][0], reach.UNREACHABLE)
        self.assertEqual(result[ROM + 0x10][0], 'code-reachable')
        rows[ROM + 0x30] = {'rom_agreement_kind': 'staged-on-both'}
        reach.classify(functions, graph, rows, {})             # staged play proves nothing
        rows[ROM + 0x30] = {'rom_agreement_kind': 'play'}
        with self.assertRaises(SystemExit):
            reach.classify(functions, graph, rows, {})


class DataCheckTests(unittest.TestCase):
    BOOK = """\
\tthumb_func_start CollectionBook_UpdateMenu
CollectionBook_UpdateMenu: @ 0x08213888
\tpush {r4, r5, r6, r7, lr}
\tmov r7, r8
\tpush {r7}
\tmovs r1, #0
\tmov r8, r1
\tmov r5, r8
\tcmp r5, #0
\tbeq _08213AAE
\tadds r0, r4, #0
\tbl CollectionBook_RefreshPage
\tpop {r3}
\tmov r8, r3
\tpop {r4, r5, r6, r7}
\tpop {r1}
\tbx r1

\tthumb_func_start CollectionBook_Next
CollectionBook_Next: @ 0x08213B30
\tbx lr
"""

    def run_check(self, text):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'code.s'
            path.write_text(text)
            return dead_code._collection_book_page_flag(b'', path)

    def test_page_flag_written_only_with_zero(self):
        self.assertEqual(self.run_check(self.BOOK), [])
        changed = self.BOOK.replace('\tmov r5, r8\n', '\tmovs r2, #1\n\tmov r8, r2\n\tmov r5, r8\n')
        self.assertTrue(self.run_check(changed))
        unguarded = self.BOOK.replace('\tcmp r5, #0\n', '')
        self.assertTrue(self.run_check(unguarded))

    def test_a_guarded_literal_load_may_keep_its_pool_word(self):
        functions = {address: rebuild.Function(name, 'Objects', 'Gate', True, True) for address, name in
                     [(0x08000000, 'Gate_Init'), (0x08000020, 'Gate_Forced'), (0x08000030, 'Live')]}
        names = {f.name: a for a, f in functions.items()}
        rom = bytearray(0x40)
        struct.pack_into('<I', rom, 0x18, 0x08000021)       # Gate_Init's literal pool
        code = {0x08000000: ['\tldr r0, _08000018 @ =Gate_Forced']}
        groups = {'g': (('Gate_Forced',), (), '', {'Gate_Init': 1})}
        with patch.object(dead_code, 'GROUPS', groups):
            [(_, _, failures)] = dead_code.check(functions, names, code, bytes(rom))
            self.assertEqual(failures, [])
            struct.pack_into('<I', rom, 0x34, 0x08000021)   # another word, in Live's body
            [(_, _, failures)] = dead_code.check(functions, names, code, bytes(rom))
            self.assertEqual(len(failures), 1)


class ScriptRowTests(unittest.TestCase):
    def rom(self):
        rom = bytearray(0x08E87960 - ROM)
        for i, (cid, fn) in enumerate([(0x22FF, 0x08000101), (dead_code.COMMAND, 0x08000201),
                                       (dead_code.CHARA, 0x08000301)] + [(0x1000 + i, 0x08000401) for i in range(5)]):
            struct.pack_into('<II', rom, 0x08E8791C - ROM + 8 * i, cid, fn)
        for i, (key, fn) in enumerate([(0x0101, 0x08000501), (0x71BA, 0x08000601), (0x9053, 0x08000701)]):
            struct.pack_into('<II', rom, dead_code.REGISTRY - ROM + 8 * i, key, fn)
        return bytes(rom)

    def test_rows_no_instruction_selects(self):
        usage = ({0x22FF, dead_code.COMMAND, dead_code.CHARA}, {0x71BA}, [])
        with patch.object(dead_code, 'script_usage', return_value=usage), \
                patch.object(dead_code, 'COMMAND_TABLES', ((0x08E8791C, 3),)):
            rows = dead_code.unused_script_rows(self.rom())
        self.assertEqual([r for _, _, r in rows], ['registry key 0101 unused', 'registry key 9053 unused'])
        self.assertEqual(rows[0][:2], (dead_code.REGISTRY, dead_code.REGISTRY + 8))

    def test_a_key_that_is_not_a_constant_fails(self):
        usage = (set(), set(), ['proc slot 1: cmd_9906 arg1'])
        with patch.object(dead_code, 'script_usage', return_value=usage), self.assertRaises(SystemExit):
            dead_code.unused_script_rows(self.rom())


if __name__ == '__main__':
    unittest.main()
