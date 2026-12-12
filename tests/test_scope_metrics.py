"""Instruction speedups must preserve the exact tie choice and listing."""
from itertools import product
from pathlib import Path
import unittest

from tools.matchsearch.evaluator import _load_scope


def alignment(a, b):
    """Independent DP with tuple scores, taking the final diagonal first."""
    grid = [[(0, 0, []) for _ in range(len(b) + 1)] for _ in range(len(a) + 1)]
    for i, x in enumerate(a, 1):
        for j, y in enumerate(b, 1):
            choices = []
            if x[0] == y[0]:
                count, exact, path = grid[i - 1][j - 1]
                choices.append((count + 1, exact + (x == y), path + [(i - 1, j - 1)]))
            choices.extend([grid[i - 1][j], grid[i][j - 1]])
            grid[i][j] = max(choices, key=lambda z: z[:2])
    return grid[-1][-1][2]


class InstructionMetrics(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.scope, _ = _load_scope(Path(__file__).resolve().parents[1])

    def test_repetitions_suffixes_and_empty_inputs(self):
        variants = [list(t) for i in range(4) for t in product(("ar0", "ar1", "br0"), repeat=i)]
        for a in variants:
            for b in variants:
                found = self.scope.lcs_anchors([x[0] for x in a], [y[0] for y in b], a, b)
                self.assertEqual(found, alignment(a, b), (a, b))

    def test_prefix_tie_keeps_last_possible_copy(self):
        self.assertEqual(self.scope.lcs_anchors(["s"], ["s", "s", "t"], ["a"], ["a", "a", "b"]), [(0, 1)])

    def test_pool_value_and_function_extent_are_not_cached(self):
        addr = 0x08010000
        insn = bytes.fromhex("00487047")
        code = insn + (addr + 9).to_bytes(4, "little")
        self.assertEqual(self.scope.decode(code, addr, [(4, 8)])[0][2], "ldr r0, =0x8010009")
        self.assertEqual(self.scope.decode(code + b"\0\0", addr, [(4, 8)])[0][-1], 8)
        other = bytearray(insn + b"\xA0\0\0\0")
        self.assertEqual(self.scope.decode(other, addr, [(4, 8)])[0][2], "ldr r0, =0xA0")
        self.assertEqual(self.scope.decode(other, addr, [(0, 4)])[0][2], ".word 0x47704800")

    def test_mode_address_and_second_halfword(self):
        addr = 0x08010000
        code = bytes.fromhex("1eff2fe1")
        self.assertEqual(self.scope.decode(code, addr, [], arm=True)[0][2], "bx lr")
        self.assertNotEqual(self.scope.decode(code, addr, [])[0][2], "bx lr")
        call = bytes.fromhex("00f002f8")
        first = self.scope.decode(call, addr, [])[0]
        self.assertNotEqual(first[2], self.scope.decode(call, addr + 4, [])[0][2])
        self.assertNotEqual(first[2], self.scope.decode(call[:2] + b"\x04\xf8", addr, [])[0][2])
