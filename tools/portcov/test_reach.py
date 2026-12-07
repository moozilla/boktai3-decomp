"""Checks for the static reachability graph (reach.py) and the script-row rule (dead_code.py)."""
from functools import partial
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
        # The check itself is dead_code.proven()'s play audit, run on every ledger build.
        proven = partial(dead_code.proven, functions, {}, {}, graph.rom, graph=graph, modes={}, sources={},
                          resources=([], [], []))
        with patch.object(dead_code, 'GROUPS', {}), patch.object(dead_code, 'unused_script_rows', return_value=[]):
            dead = proven()
            self.assertIn(ROM + 0x30, dead)
            with self.assertRaises(SystemExit):
                proven(ran={ROM + 0x30})
            # frontier passes only ordinary-play witnesses: a staged one proves nothing.
            import frontier
            measurements = {'a': {'kind': 'play'}, 'b': {'kind': 'staged-on-both'}}
            self.assertEqual(frontier.ordinary({ROM + 0x10: 'a@5', ROM + 0x30: 'b@9'}, measurements), {ROM + 0x10})

    def test_an_add_pc_bx_veneer_enters_arm_code_and_its_return(self):
        # sub_08219624's shape: push {lr}; add r1, pc, #4; bx r1; then ARM ldr/add lr/bx and
        # `add r2, pc, #5` to a Thumb `pop {r0}; bx r0` return.
        code = ('\tthumb_func_start Entry\nEntry: @ 0x08000000\n\tpush {lr}\n\tadd r1, pc, #0x4\n\tbx r1\n'
                '\tthumb_func_start Arm\nArm: @ 0x08000008\n\t.byte 0\n'
                '\tthumb_func_start Back\nBack: @ 0x08000020\n\tpop {r0}\n\tbx r0\n'
                '\tthumb_func_start Orphan\nOrphan: @ 0x08000030\n\tbx lr\n')
        rom = bytearray(0x100)
        struct.pack_into('<HHH', rom, 0, 0xB500, 0xA101, 0x4708)
        struct.pack_into('<IIII', rom, 8, 0xE59F100C, 0xE28FE000, 0xE12FFF11, 0xE28F2009)  # add r2, pc, #9
        functions = {ROM + o: function(n) for o, n in ((0, 'Entry'), (8, 'Arm'), (0x20, 'Back'), (0x30, 'Orphan'))}
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'code.s'
            path.write_text(code)
            graph = reach.Graph(functions, code_path=path, rom=bytes(rom), code_end=CODE_END, single=set())
        self.assertEqual(set(graph.search(graph.roots())), {ROM, ROM + 8, ROM + 0x20})


class AuditTests(unittest.TestCase):
    """The rechecks of the closure: each must fail on a planted error."""
    NAMES = ['Entry', 'Intr', 'Master', 'Dead']     # at 08000000, 08000020, 08000040, 08000060

    def setup(self, rom, modes):
        """gen/code.s as gbadisasm writes it: Intr's ARM bl shows only when Master is labelled arm
        (otherwise the overlapping Thumb decode turns Intr into bytes)."""
        functions = {ROM + 0x20 * i: function(n) for i, n in enumerate(self.NAMES)}
        bodies = {'Entry': 'bl Intr', 'Intr': 'bl Master' if modes.get(ROM + 0x40) == 'arm' else '.byte 0'}
        text = ''.join(f'\t{modes.get(ROM + 0x20 * i, "thumb")}_func_start {n}\n{n}: @ 0x{ROM + 0x20 * i:08X}\n'
                       f'\t{bodies.get(n, "bx lr")}\n' for i, n in enumerate(self.NAMES))
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'code.s'
            path.write_text(text)
            graph = reach.Graph(functions, code_path=path, rom=bytes(rom), code_end=CODE_END, single=set())
        return functions, graph

    def audit(self, rom, modes, sources):
        functions, graph = self.setup(rom, modes)
        with patch.object(dead_code, 'GROUPS', {}), patch.object(dead_code, 'unused_script_rows', return_value=[]):
            return dead_code.proven(functions, {}, {}, bytes(rom), graph=graph, modes=modes, sources=sources,
                                    resources=([], [], []))

    def rfu_rom(self):
        """IntrSIO32's shape: an ARM function whose only call (an ARM bl) goes to another ARM
        function; gen/code.s knows neither call when the callee is labelled thumb."""
        rom = bytearray(0x100)
        struct.pack_into('<H', rom, 0, 0xF000)
        struct.pack_into('<H', rom, 2, 0xF800 | (0x20 - 4) >> 1)            # Entry: bl Intr
        struct.pack_into('<III', rom, 0x20, 0xE1A0C00D, 0xE92DD800, 0xEB000000 | (0x40 - 0x28 - 8) >> 2)
        struct.pack_into('<II', rom, 0x40, 0xE1A0C00D, 0xE92DD870)          # Master's APCS prologue
        return rom

    def test_rfu_regression_mislabelled_arm_callee(self):
        rom = self.rfu_rom()
        sources = {'Intr': ('arm', 'src/lib/rfu/librfu_intr.c'), 'Master': ('arm', 'src/lib/rfu/librfu_intr.c')}
        right = {ROM + 0x20: 'arm', ROM + 0x40: 'arm'}
        dead = self.audit(rom, right, sources)
        self.assertNotIn(ROM + 0x40, dead)              # the ARM bl is an edge once the modes are right
        self.assertIn(ROM + 0x60, dead)
        wrong = {ROM + 0x20: 'arm', ROM + 0x40: 'thumb'}
        with self.assertRaises(SystemExit) as caught:
            self.audit(rom, wrong, sources)
        message = str(caught.exception)
        self.assertIn('is thumb in symbols/functions.csv, arm by', message)
        self.assertIn('starts with ARM code E1A0C00D', message)
        self.assertIn('arm b at 08000028', message)

    def test_each_check_fails_alone(self):
        rom = self.rfu_rom()
        functions, graph = self.setup(rom, {ROM + 0x20: 'arm', ROM + 0x40: 'thumb'})
        dead = {ROM + 0x40, ROM + 0x60}
        self.assertTrue(dead_code.call_audit(graph, bytes(rom), dead, {ROM + 0x20: 'arm'}))
        self.assertTrue(dead_code.mode_audit(graph, bytes(rom), dead, {ROM + 0x40: 'thumb'}, {}))
        self.assertTrue(dead_code.mode_audit(graph, bytes(rom), set(), {ROM + 0x40: 'thumb'},
                                             {'Master': ('arm', 'x.c')}))
        self.assertTrue(dead_code.play_audit(functions, dead, {ROM + 0x60}))
        self.assertEqual(dead_code.play_audit(functions, dead, {ROM}), [])

    def test_thumb_decoder_finds_calls_at_any_halfword(self):
        rom = bytearray(0x100)
        struct.pack_into('<HHH', rom, 2, 0xF000, 0xF800 | (0x60 - 6) >> 1, 0)   # bl Dead at 08000002
        functions, graph = self.setup(rom, {})
        failures = dead_code.call_audit(graph, bytes(rom), {ROM + 0x60}, {})
        self.assertEqual(len(failures), 1)
        self.assertIn('bl at 08000002', failures[0])
        # A guarded caller a reviewed group names may keep its call.
        self.assertEqual(dead_code.call_audit(graph, bytes(rom), {ROM + 0x60}, {}, {(ROM, ROM + 0x60)}), [])

    def test_a_jump_table_word_is_not_an_add_pc(self):
        # Script_DecodeOperand's case: a jump-table word (an address inside its own body) whose low
        # halfword reads as `add r0, pc, #12`, landing on the next function's first byte.
        rom = bytearray(0xA200)
        struct.pack_into('<I', rom, 0xA0F0, 0x0800A003)
        functions = {ROM: function('Live'), ROM + 0xA100: function('Dead')}
        code = '\tthumb_func_start Live\nLive: @ 0x08000000\n\tbx lr\n\tthumb_func_start Dead\nDead: @ 0x0800A100\n\tbx lr\n'
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'code.s'
            path.write_text(code)
            graph = reach.Graph(functions, code_path=path, rom=bytes(rom), code_end=ROM + 0xA200, single=set())
        self.assertEqual(dead_code.call_audit(graph, bytes(rom), {ROM + 0xA100}, {}), [])
        struct.pack_into('<I', rom, 0xA0F0, 0x0900A003)                    # not into its own body
        self.assertEqual(len(dead_code.call_audit(graph, bytes(rom), {ROM + 0xA100}, {})), 1)

    def test_source_modes_read_the_compiler_line(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / 'a.c').write_text('// COMPILER: agbcc_arm\nvoid IntrSIO32(void)\n{\n}\n'
                                      'static u16 handshake_wait(u16 slot)\n{\n}\n')
            (root / 'b.c').write_text('void Thumb_Fn(int a,\n             int b)\n{\n}\n'
                                      'INCLUDE_ASM("asm/nonmatching", sub_08000000);\n')
            modes = dead_code.source_modes(root)
        self.assertEqual(modes['IntrSIO32'][0], 'arm')
        self.assertEqual(modes['handshake_wait'][0], 'arm')
        self.assertEqual(modes['Thumb_Fn'][0], 'thumb')
        self.assertEqual(modes['sub_08000000'][0], 'thumb')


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


class ResourceRuleTests(unittest.TestCase):
    """dead_code.resource_rules(): sample bodies and terrain streams are not pointers, only when
    the whole window is inside; decompressed entries are data."""

    def graph(self, rom):
        functions = {ROM: function('Entry'), ROM + 0x10: function('Target'), ROM + 0x20: function('Other')}
        code = ''.join(f'\tthumb_func_start {n}\n{n}: @ 0x{a:08X}\n\tbx lr\n' for a, n in
                       ((ROM, 'Entry'), (ROM + 0x10, 'Target'), (ROM + 0x20, 'Other')))
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'code.s'
            path.write_text(code)
            return reach.Graph(functions, code_path=path, rom=bytes(rom), code_end=CODE_END, single=set())

    def test_only_whole_windows_inside_an_excluded_body_are_dropped(self):
        rom = bytearray(0x200)
        struct.pack_into('<I', rom, 0x150, 0x08000011)       # Target's address inside a sample body
        graph = self.graph(rom)
        self.assertIn(ROM + 0x10, graph.roots())
        graph.apply_resources([(ROM + 0x140, ROM + 0x160, 'PCM sample body')], [])
        self.assertNotIn(ROM + 0x10, graph.roots())
        graph.apply_resources([(ROM + 0x140, ROM + 0x152, 'PCM sample body')], [])   # window straddles the end
        self.assertIn(ROM + 0x10, graph.roots())

    def test_a_decompressed_entry_is_data(self):
        graph = self.graph(bytearray(0x200))
        self.assertNotIn(ROM + 0x20, graph.roots())
        graph.apply_resources([], [(ROM + 0x180, b'\0\0\x21\0\0\x08\0')])        # unaligned, Thumb bit
        self.assertIn(ROM + 0x20, graph.roots())

    def test_a_group_word_inside_an_excluded_body_is_allowed(self):
        functions = {ROM: function('Gate_Init'), ROM + 0x20: function('Gate_Forced')}
        names = {f.name: a for a, f in functions.items()}
        rom = bytearray(0x200)
        struct.pack_into('<I', rom, 0x151, 0x08000021)
        groups = {'g': (('Gate_Forced',), (), '')}
        with patch.object(dead_code, 'GROUPS', groups):
            [(_, _, failures)] = dead_code.check(functions, names, {}, bytes(rom))
            self.assertEqual(len(failures), 1)
            [(_, _, failures)] = dead_code.check(functions, names, {}, bytes(rom),
                                                 excluded=[(ROM + 0x140, ROM + 0x160, 'PCM sample body')])
            self.assertEqual(failures, [])

    def test_the_terrain_reader_check(self):
        text = """\
\tthumb_func_start Script_LookupArchive
Script_LookupArchive: @ 0x0821A4E8
\tbx lr
\tthumb_func_start ScriptProc_Start
ScriptProc_Start: @ 0x0821A520
\tldr r0, _0821A588 @ =0x0000AE6C
\tldr r4, _0821A5FC @ =0x0000AF05
\tldr r1, _0821A600 @ =gUnk_08614D6C
\tbl Script_LookupArchive
\tthumb_func_start Terrain_UnpackHPResource
Terrain_UnpackHPResource: @ 0x08225C08
\tbl LZ77UnCompWram
\tthumb_func_start Terrain_LoadHP
Terrain_LoadHP: @ 0x08225C48
\tldr r0, _08225C64 @ =0x0000AE6C
\tbl ScriptProc_Start
\tbl Terrain_UnpackHPResource
\tbl Terrain_SetGrid
"""
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'code.s'
            path.write_text(text)
            self.assertEqual(dead_code._terrain_reader_failures(b'', path), [])
            path.write_text(text + '\tthumb_func_start Other\nOther: @ 0x08000000\n\tldr r0, _0 @ =0x0000AE6C\n')
            self.assertTrue(dead_code._terrain_reader_failures(b'', path))
            path.write_text(text.replace('\tbl Terrain_UnpackHPResource\n', ''))
            self.assertTrue(dead_code._terrain_reader_failures(b'', path))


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

    def test_the_main_block_is_decoded_too(self):
        sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'assets'))
        import gcx

        class Image:        # Script_LoadScript: mainBlock = body + body size + 8
            body, body_size = 0x104, 0x20
            rom = bytes(0x128) + bytes([0x83, 1, 2, 3])
        self.assertEqual(dead_code.main_block(gcx, Image()), (0x129, 0x12C))
        blocks = [('proc slot 0', [(0, 'cmd_9906 0x101')]), ('main block', [(0, 'cmd_B745 0x9053'), (0, 'cmd_9906 arg1')])]
        with patch.object(dead_code, 'script_blocks', return_value=blocks):
            commands, keys, problems = dead_code.script_usage(b'')
        self.assertEqual(keys, {0x101, 0x9053})
        self.assertEqual(problems, ['main block: cmd_9906 arg1'])

    def test_a_key_that_is_not_a_constant_fails(self):
        usage = (set(), set(), ['proc slot 1: cmd_9906 arg1'])
        with patch.object(dead_code, 'script_usage', return_value=usage), self.assertRaises(SystemExit):
            dead_code.unused_script_rows(self.rom())


def split_graph(edges, extra=()):
    """(graph, names) of a SimpleNamespace graph over the reviewed lists' names plus extra."""
    from types import SimpleNamespace
    every = list(reach.LINK_HARDWARE_SEEDS) + list(reach.LINK_PARTNER_GATES) \
        + [n for pair in reach.LINK_GUARDED_CALLS for n in pair] + list(extra) \
        + [n for a, out in edges.items() for n in (a, *out)]
    names = {}
    for n in every:
        names.setdefault(n, 0x100 + len(names))
    graph = SimpleNamespace(edges={names[a]: {names[b]: kind for b, kind in out.items()} for a, out in edges.items()},
                            names={a: n for n, a in names.items()})
    return graph, names


class LinkSplitTests(unittest.TestCase):
    """The link class's per-function estimate (wk-dead4, wk-fix5b); EEPROM and RTC are not link."""

    def split(self, edges, members=('A', 'B', 'C', 'rfu_CB_x')):
        graph, names = split_graph(edges, members)
        result = {names[n]: (reach.LINK, '') for n in members}
        split = reach.link_split(graph, result, names)
        return {n: split[names[n]] for n in members}

    def test_a_gate_stops_the_search(self):
        seed, gate = next(iter(reach.LINK_HARDWARE_SEEDS)), next(iter(reach.LINK_PARTNER_GATES))
        out = self.split({seed: {'A': 'call', gate: 'call', 'rfu_CB_x': 'load'}, gate: {'B': 'call'},
                          'A': {'C': 'load'}})
        self.assertEqual({n: side for n, (side, _) in out.items()},
                         {'A': reach.LINK_ADAPTER, 'rfu_CB_x': reach.LINK_ADAPTER,
                          'B': reach.LINK_PARTNER, 'C': reach.LINK_PARTNER})
        self.assertEqual(out['A'][1], f'from seed {seed}')
        self.assertEqual(out['C'][1], 'no direct-call path from a seed')

    def test_a_guarded_call_is_not_followed_but_another_path_is(self):
        (caller, callee), why = next(iter(reach.LINK_GUARDED_CALLS.items()))
        seed = 'RfuManager_Update'
        out = self.split({seed: {caller: 'call'}, caller: {callee: 'call'}}, (callee,))
        self.assertEqual(out[callee], (reach.LINK_PARTNER, f'guarded call from {caller}: {why}'))
        out = self.split({seed: {caller: 'call', 'A': 'call'}, caller: {callee: 'call'}, 'A': {callee: 'call'}},
                         (callee,))
        self.assertEqual(out[callee][0], reach.LINK_ADAPTER)

    def test_every_list_entry_has_a_reason(self):
        for table in (reach.LINK_HARDWARE_SEEDS, reach.LINK_PARTNER_GATES, reach.LINK_GUARDED_CALLS):
            for key, why in table.items():
                self.assertTrue(why.strip(), key)

    def test_an_unknown_seed_fails(self):
        from types import SimpleNamespace
        names = {n: i for i, n in enumerate(reach.LINK_PARTNER_GATES)}
        with self.assertRaises(SystemExit):
            reach.link_split(SimpleNamespace(edges={}, names={}), {}, names)

    def test_eeprom_and_rtc_are_not_link(self):
        self.assertFalse(reach.is_link(rebuild.Function('Eeprom_ReadBlock', 'Save', 'EEPROM SDK V124', True, True)))
        self.assertFalse(reach.is_link(rebuild.Function('SIIRTC_Probe', 'Clock', 'RTC', True, True)))
        self.assertTrue(reach.is_link(rebuild.Function('rfu_REQ_reset', 'Libraries', 'RFU SDK 1024', True, True)))


# The call paths notes/audit5_2026-12-07.md section 3 names, as they are in the matched C and the
# ROM graph (each edge checked against reach.Graph on 2026-12-07, notes/audit5-reach_2026-12-07.md;
# the seed hop RfuManager_StartConnect -> rfu_REQ_startSearchChild stands in for the search path).
AUDIT_EDGES = {
    'RfuManager_Update': {'RfuManager_DropFailingTargets': 'call', 'RfuManager_UpdateChildAdmissions': 'call',
                          'RfuManager_CheckChildNameSend': 'call'},
    'RfuManager_DropFailingTargets': {'rfu_changeSendTarget': 'call', 'rfu_NI_stopReceivingData': 'call'},
    'RfuManager_UpdateChildAdmissions': {'RfuManager_DisconnectAndWait': 'call'},
    'RfuManager_CheckChildNameSend': {'RfuManager_RequestMscCycleCompletion': 'call',
                                      'RfuManager_DisconnectAndWait': 'call'},
    'RfuManager_DisconnectAndWait': {'rfu_REQ_disconnect': 'call'},
    'RfuManager_StartConnect': {'rfu_REQ_startSearchChild': 'call'},
    'rfu_REQ_startSearchChild': {'rfu_CB_defaultCallback': 'load'},
    'rfu_CB_defaultCallback': {'rfu_STC_removeLinkData': 'call'},
    'Wireless_ResetAfterError': {'RfuManager_Stop': 'call'},
    'RfuManager_Stop': {'RfuManager_DisconnectAndWait': 'call'},
    'Wireless_StartChildSearch': {'rfu_setRecvBuffer': 'call'},
    'Wireless_SelectParentFromInput': {'WirelessController_RebuildAvailablePeerList': 'call'},
    'WirelessController_StartConfiguredLink': {'RfuManager_StartConfiguration': 'call'},
    'Wireless_RequestAdapterStop': {'RfuManager_RequestStopMode': 'call'},
}
AUDIT_PARTNER = ('rfu_changeSendTarget', 'rfu_NI_stopReceivingData', 'RfuManager_DisconnectAndWait',
                 'rfu_REQ_disconnect', 'RfuManager_RequestMscCycleCompletion', 'rfu_STC_removeLinkData')
AUDIT_ADAPTER = ('rfu_setRecvBuffer', 'WirelessController_RebuildAvailablePeerList',
                 'WirelessController_StartConfiguredLink', 'RfuManager_StartConfiguration',
                 'Wireless_RequestAdapterStop', 'Wireless_ResetAfterError')


class AuditFiveLinkTests(unittest.TestCase):
    """One test per function the audit named: each comes out on the side the matched C says."""

    def side(self, name):
        members = AUDIT_PARTNER + AUDIT_ADAPTER
        graph, names = split_graph(AUDIT_EDGES, members)
        result = {names[n]: (reach.LINK, '') for n in members}
        return reach.link_split(graph, result, names)[names[name]]


def _audit_test(name, side):
    def test(self):
        got, why = self.side(name)
        self.assertEqual(got, side, why)
        self.assertTrue(why)
    return test


for _name in AUDIT_PARTNER:
    setattr(AuditFiveLinkTests, f'test_partner_{_name}', _audit_test(_name, reach.LINK_PARTNER))
for _name in AUDIT_ADAPTER:
    setattr(AuditFiveLinkTests, f'test_adapter_{_name}', _audit_test(_name, reach.LINK_ADAPTER))


VIA_CODE = """\
\tthumb_func_start Entry
Entry: @ 0x08000000
\tbl Middle
\tpop {pc}

\tthumb_func_start Middle
Middle: @ 0x08000010
\tbl Leaf
\tpop {pc}

\tthumb_func_start Leaf
Leaf: @ 0x08000020
\tbx lr
"""


class ClassTests(unittest.TestCase):
    """wk-fix5b: the port-replaced class and the link-caller-only class."""

    def classify(self, middle, category='Effects', replaced=None, leaf='Leaf'):
        functions = {ROM: function('Entry'), ROM + 0x10: function(middle, category), ROM + 0x20: function(leaf)}
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'code.s'
            path.write_text(VIA_CODE)
            graph = reach.Graph(functions, code_path=path, rom=bytes(0x200), code_end=CODE_END, single=set(functions))
        rows = {a: {'rom_agreement_kind': 'none'} for a in functions}
        result = reach.classify(functions, graph, rows, {}, replaced=replaced)
        return result[ROM + 0x10], result[ROM + 0x20]

    def test_a_port_hw_definition_and_what_only_it_calls_are_replaced(self):
        middle, leaf = self.classify('Eeprom_ReadBlock', replaced={ROM + 0x10: 'port/hw/cartridge.c'})
        self.assertEqual(middle, (reach.REPLACED, 'port/hw/cartridge.c defines it'))
        self.assertEqual(leaf[0], reach.REPLACED)
        self.assertIn('only through a port stand-in', leaf[1])

    def test_a_replaced_dispatcher_outside_port_hw_keeps_its_callees(self):
        middle, leaf = self.classify('Callback_InvokeActor', replaced={ROM + 0x10: 'port/core/callback.c'})
        self.assertEqual(middle[0], reach.REPLACED)
        self.assertEqual(leaf[0], 'code-reachable')

    def _via_link(self, caller, leaf):
        middle, out = self.classify(caller, 'Link and wireless', leaf=leaf)
        self.assertEqual(middle[0], reach.LINK)
        self.assertEqual(out[0], reach.VIA_LINK)
        self.assertIn(caller, out[1])

    # The four ordinary functions the audit named, each with its one link caller (2026-12-07 run).
    def test_message_window_is_created(self):
        self._via_link('ScriptPanel_OpenTextWindow', 'MessageWindow_IsCreated')

    def test_text_window_manager_destroy_all_windows(self):
        self._via_link('WirelessStatusMenu_InitDisplay', 'TextWindowManager_DestroyAllWindows')

    def test_clock_panel_capture_time(self):
        self._via_link('SceneMenu_UpdateRecords', 'ClockPanel_CaptureTime')

    def test_count_try_queue_command(self):
        self._via_link('WirelessGameItems_PublishPendingEffects', 'Count_TryQueueCommand')

    def test_port_replaced_reads_port_units_and_skips_statics(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / 'port/hw').mkdir(parents=True)
            (root / 'port/build_game.py').write_text("PORT_UNITS = {\n    'port/hw/cartridge.c': False,\n}\n")
            (root / 'port/hw/cartridge.c').write_text(
                'static void Eeprom_Helper(void) { }\n'
                'uint16_t Eeprom_ReadBlock(uint16_t address,\n                         uint16_t *data)\n{\n}\n'
                'uint16_t Eeprom_VerifyBlock(uint16_t a, const uint16_t *d);\n')
            functions = {ROM: function('Eeprom_ReadBlock'), ROM + 4: function('Eeprom_Helper'),
                         ROM + 8: function('Eeprom_VerifyBlock')}
            self.assertEqual(reach.port_replaced(functions, root=root), {ROM: 'port/hw/cartridge.c'})

    def test_the_real_port_replaces_the_eeprom_driver(self):
        names = ('Eeprom_SetCapacity', 'Eeprom_ReadBlock', 'Eeprom_WriteBlock', 'Eeprom_VerifyBlock',
                 'Eeprom_WriteBlockWithFullDelay')
        functions = {ROM + 4 * i: function(n) for i, n in enumerate(names)}
        root = Path(__file__).resolve().parents[2]
        replaced = reach.port_replaced(functions, root=root)
        self.assertEqual({functions[a].name for a in replaced}, set(names))
        self.assertEqual(set(replaced.values()), {'port/hw/cartridge.c'})


if __name__ == '__main__':
    unittest.main()
