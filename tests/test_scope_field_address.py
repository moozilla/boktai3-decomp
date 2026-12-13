"""Infer field expressions from real operand forms, never from pseudo numbering alone."""
from types import SimpleNamespace
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import Mock
import unittest

from tools.matchsearch.evaluator import _load_scope
from tools.scope import field_address as field


def add(dst, base, k):
    return f"(set (reg:SI {dst}) (plus:SI (reg/v:SI {base}) (const_int {k})))"


def access(addr, store=False, mode="QI"):
    mem = f"(mem/s:{mode} {addr} 0)"
    reg = f"(reg:{mode} 89)"
    return f"(set {mem} {reg})" if store else f"(set {reg} {mem})"


def gap(offset=6, opcode="ldrb", reverse=False):
    short, long = f"{opcode} r0, [r7, #{offset}]", f"{opcode} r0, [r1]"
    if reverse:
        short, long = long, short
    return [{"tag": "-", "rom": "mov r1, r8"}, {"tag": "-", "rom": long},
            {"tag": "+", "draft": short, "uid": 30}]


class FieldInference(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.scope, _ = _load_scope(Path(__file__).resolve().parents[1])

    def setUp(self):
        self.full = "slot->part.flag"
        self.short = "part->flag"
        self.src = ["struct Part *part = &slot->part;", "part->flag = value;",
                    "if (slot->part.flag)", "if (!part->flag)"]
        self.inline = "(plus:SI (reg/v:SI 32) (const_int 6))"
        self.lines = {1: 1, 9: 2, 10: 2, 29: 3, 30: 3, 40: 4}
        self.insns = {1: add(32, 28, 172), 10: access(self.inline, True),
                      29: add(54, 28, 178), 30: access("(reg:SI 54)"), 40: access(self.inline)}

    def infer(self, rows=None):
        rtl = [(u, "insn", t) for u, t in sorted(self.insns.items())]
        return list(field.proposals(self.scope, rtl, self.lines, self.src, rows or gap()))

    def test_restore_only_the_store_or_first_test(self):
        self.assertEqual(self.infer()[0]["edits"], [(2, self.short, self.full)])
        self.src[1] = self.full + " = value;"
        self.src[2] = "if (part->flag)"
        self.insns[9] = add(48, 28, 178)
        self.insns[10] = access("(reg:SI 48)", True)
        del self.insns[29]
        self.insns[30] = access(self.inline)
        self.assertEqual(self.infer()[0]["edits"], [(3, self.short, self.full)])

    def test_restore_a_short_later_test_independently(self):
        self.src[3] = "if (!slot->part.flag)"
        self.lines[39] = 4
        self.insns[39] = add(64, 28, 178)
        self.insns[40] = access("(reg:SI 64)")
        rows = gap(reverse=True)
        rows[-1]["uid"] = 40
        self.assertEqual(self.infer(rows)[0]["edits"], [(4, self.full, self.short)])

    def test_no_guess_with_ambiguous_alignment_wrong_uid_or_multiple_definitions(self):
        self.assertFalse(self.infer(gap() + gap()))
        self.assertFalse(self.infer(gap(7)))
        self.assertFalse(self.infer(gap(6, "ldrh")))
        self.assertFalse(self.infer(gap(reverse=True) + [{"tag": "-", "rom": "ldrb r0, [r1]"}]))
        self.assertFalse(list(field.load_changes([{"tag": "+", "draft": "ldrb r0, [r1]", "uid": 7}])))
        self.insns[2] = add(32, 33, 172)
        self.assertFalse(self.infer())
        del self.insns[2]
        del self.lines[29]  # address computed in a different header
        self.assertFalse(self.infer())

    def test_immediate_limit_depends_on_width(self):
        self.insns[1] = add(32, 28, 25)
        self.insns[29] = add(54, 28, 31)
        self.assertFalse(self.infer())  # both fit a byte load
        self.insns[1] = add(32, 28, 26)
        self.insns[29] = add(54, 28, 32)
        self.assertTrue(self.infer())

    def test_comparison_and_halfword_update_use_expand_before_commoning(self):
        self.src = ["struct Point *p = &obj->position;", "if (height > p->y)",
                    "else if (height < p->y)", "if ((p->y -= 4) < height)", "p->y = height;"]
        self.lines = {1: 1, 2: 2, 3: 3, 30: 4, 31: 4, 32: 4, 33: 5}
        addr = "(plus:SI (reg:SI 32) (const_int 2))"
        self.insns = {u: access(addr, u in (32, 33), "HI") for u in self.lines}
        self.insns[1] = add(32, 22, 100)
        edits = self.infer(gap(2, "ldrh"))[0]["edits"]
        self.assertEqual(edits, [(line, "p->y", "obj->position.y") for line in (2, 3, 4, 5)])

    def test_file_markers_and_repeated_expression(self):
        edits = [(2, self.short, self.full)]
        pre = '# 2 "header.h"\npart->flag\n# 2 "main.c" 2\npart->flag\n'
        fixed = field.replace_lines(pre, edits, "main.c")
        self.assertEqual(fixed, '# 2 "header.h"\npart->flag\n# 2 "main.c" 2\nslot->part.flag\n')
        self.assertIsNone(field.replace_lines(pre + pre, edits, "main.c"))
        self.assertIsNone(field.replace_lines("body\npart->flag = part->flag;\n", edits))

    def test_replay_needs_actual_rom_bytes_plain_and_debug(self):
        with TemporaryDirectory() as root:
            path = Path(root, "draft.c")
            path.write_text("\n".join(self.src))

            def preprocess(src, env, func):
                return f'# 1 "{src}"\n' + Path(root, src).read_text()

            scope = SimpleNamespace(ROOT=root, preprocess=preprocess, fast_compile=Mock(),
                                    inventory=lambda: ({}, {}, {"F": 2}), rom_name=lambda *a: "F",
                                    rom_bytes=lambda: b"AB", off=lambda a: 0)
            plan = self.infer()[0]

            def verify():
                return field.verify(scope, path.name, "F", root, plan, path.read_text())

            scope.fast_compile.return_value = (b"AA", 0, [])
            self.assertIsNone(verify())
            scope.fast_compile.side_effect = [(b"AB", 0, []), (b"AA", 0, [])]
            self.assertIsNone(verify())
            scope.preprocess = lambda *args: preprocess(*args) + "changed " + args[0]
            self.assertIsNone(verify())  # changing include content invalidates the edit
            self.assertEqual(scope.fast_compile.call_count, 3)
            self.assertEqual(list(Path(root).iterdir()), [path])
