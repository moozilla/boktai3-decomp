"""A byte-only replay may share assembly, never a placement or a diagnostic effect."""
import os
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import Mock, patch

from tools.matchsearch.evaluator import _load_scope
from tools.scope import fast


class FastAssembly(unittest.TestCase):
    def setUp(self):
        directory = TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.binary = Path(directory.name, "as")
        self.binary.write_bytes(b"assembler")
        self.client = fast.Fast("compiler", ["-g"], [str(self.binary)], {"target": 123},
                                0, directory.name)
        self.addCleanup(self.client.close)
        self.server = Mock()
        self.client.server = Mock(return_value=self.server)
        self.server.compile.return_value = "example"
        self.program = "int f(void) {return 1;}\nint g(void) {return 2;}"
        self.assembler = Mock(return_value=(b"object", ""))
        self.patch(patch.object(fast, "assemble", self.assembler))
        self.patch(patch.dict(os.environ, {"SCOPE_REUSE": "1"}))

        def place(obj, own, symbols, address):
            place.data = [(address, symbols["target"])]
            return (obj, tuple(own), address, symbols["target"]), 0, [], []

        self.patch(patch.object(fast, "place", place))

    def patch(self, change):
        change.start()
        self.addCleanup(change.stop)

    def test_repeat_runs_compiler_and_fixup_but_places_for_new_symbols_and_group(self):
        knobs = {"AGBCC_GIV": "15"}
        with patch.object(fast, "split_source", wraps=fast.split_source) as split:
            before, _ = self.client.bytes(self.program, ["f"], knobs)
            self.client.rom_syms["target"] = 456
            self.client.address = 42
            changed, _ = self.client.bytes(self.program, ["f"], {"AGBCC_NOGIV": "15"})
            extra, _ = self.client.bytes(self.program, ["f", "g"])
            self.assertEqual(split.call_count, 2)
        self.assertEqual(self.server.compile.call_count, 3)
        self.assertEqual(knobs, {"AGBCC_GIV": "15"})
        self.assertEqual(self.server.compile.call_args_list[0].args[1]["AGBCC_BYTES_ONLY"], "1")
        self.assertEqual(self.assembler.call_count, 1)
        self.assertEqual(before, (b"object", ("f",), 0, 123))
        self.assertEqual(changed, (b"object", ("f",), 42, 456))
        self.assertEqual(extra, (b"object", ("f", "g"), 42, 456))
        self.assertEqual(self.client.data, [(42, 456)])
        self.client.fixup = lambda text: text + " changed"
        self.client.bytes(self.program, ["f"])
        self.assertEqual(self.assembler.call_count, 2)

    def test_no_stale_entries_on_rebuilt_assembler_or_changed_flags(self):
        self.client.bytes(self.program, ["f"])
        stamp = self.binary.stat().st_mtime_ns
        replacement = self.binary.with_name("new")
        replacement.write_bytes(b"123456789")
        os.utime(replacement, ns=(stamp, stamp))
        replacement.replace(self.binary)
        self.client.bytes(self.program, ["f"])
        self.client.assembler.append("-new")
        self.client.bytes(self.program, ["f"])
        self.assertEqual(self.assembler.call_count, 3)

    def test_no_reuse_of_external_inputs_or_errors(self):
        for assembly in ('.include "other.inc"', '.INCBIN "data"'):
            self.server.compile.return_value = assembly
            self.client.bytes(self.program, ["f"])
            self.client.bytes(self.program, ["f"])
        self.assertEqual(self.assembler.call_count, 4)
        self.assembler.side_effect = [(None, "rejected"), (b"valid", "")]
        self.server.compile.return_value = "same"
        self.assertIn("rejected", self.client.bytes(self.program, ["f"])[1])
        self.assertEqual(self.client.bytes(self.program, ["f"])[0][0], b"valid")
        self.assertEqual(self.client.bytes(self.program, ["f"])[0][0], b"valid")

    def test_opt_out_and_bounded_retention(self):
        with patch.dict(os.environ, {"SCOPE_REUSE": "0"}):
            for _ in range(2):
                self.client.bytes(self.program, ["f"])
            self.assertEqual(self.assembler.call_count, 2)
            self.assertIsNone(self.server.compile.call_args.args[1])
        for i in range(110):
            self.server.compile.return_value = str(i)
            self.client.bytes(self.program, ["f"])
        self.assertLess(len(self.client._objects), 110)
        self.client.close()
        self.assertFalse(self.client._objects)
        self.assertEqual(self.client._bytes_used, 0)


class Metrics(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.scope, _ = _load_scope(Path(__file__).resolve().parents[1])

    def test_pool_ranges_are_part_of_score_and_exact_match_resets_metrics(self):
        s = self.scope
        rom, mine, addr = b"\x01\x20\x70\x47", b"\x02\x20\x70\x47", 0x8000000
        with patch.object(s, "fast_compile", side_effect=[(mine, addr, []),
                          (mine, addr, [(0, 4)]), (mine, addr, []), (rom, addr, [])]), \
                patch.object(s, "inventory", return_value=({}, {"F": addr}, {"F": 4})), \
                patch.object(s, "rom_bytes", return_value=rom), \
                patch.dict(os.environ, {"SCOPE_REUSE": "1"}):
            a = s.fast_score("f.c", "F", {})
            metrics = s.fast_score.shape, s.fast_score.fuzzy
            self.assertNotEqual(a, s.fast_score("f.c", "F", {}))
            self.assertEqual(a, s.fast_score("f.c", "F", {}))
            self.assertEqual(metrics, (s.fast_score.shape, s.fast_score.fuzzy))
            self.assertEqual(s.fast_score("f.c", "F", {}), (0, "MATCH"))
            self.assertEqual((0, 100.0), (s.fast_score.shape, s.fast_score.fuzzy))

    def test_reference_index_preserves_duplicates_levels_and_pass(self):
        with TemporaryDirectory() as wd:
            Path(wd, "u.i.regmove").write_text(
                "(note 1 0 2 NOTE_INSN_LOOP_BEG)\n"
                "(insn 2 1 3 (set (reg:SI 22) (plus:SI (reg/v:SI 22) (reg:SI 23))) (nil))\n"
                "(note 3 2 4 NOTE_INSN_LOOP_END)\n"
                "(insn 4 3 0 (set (reg:SI 24) (reg:SI 22)) (expr_list (reg:SI 22)))\n")
            refs = self.scope.ref_mentions(wd, 22)
            self.assertEqual(refs, [(2, 2), (2, 2), (4, 1)])
            refs.clear()
            self.assertTrue(self.scope.ref_mentions(wd, 22))
            self.assertEqual(self.scope.ref_mentions(wd, 23), [(2, 2)])
            self.assertFalse(self.scope.ref_mentions(wd, 22, "flow"))

    def test_statement_index_tracks_new_names_files_and_replacements(self):
        with TemporaryDirectory() as root:
            src = Path(root, "src")
            src.mkdir()
            cache = Path(root, "index")
            first, second = src / "first.c", src / "second.c"
            first.write_text("A(1); B(2);")
            stamp = first.stat().st_mtime_ns

            def counts(*names):
                users = self.scope._statement_users(root, set(names), cache)
                return {name: len(files) for name, files in users.items()}

            self.assertEqual(counts("A"), {"A": 1})
            self.assertEqual(counts("B"), {"B": 1})
            second.write_text("A(1); A(2);")
            self.assertEqual(counts("A", "B"), {"A": 2, "B": 1})
            tmp = src / "tmp"
            tmp.write_text(second.read_text())
            os.utime(tmp, ns=(stamp, stamp))
            tmp.replace(first)
            self.assertEqual(counts("A", "B"), {"A": 2})
            second.unlink()
            self.assertEqual(counts("A", "B"), {"A": 1})
            cache.write_bytes(b"oops")
            self.assertEqual(counts("A", "B"), {"A": 1})
