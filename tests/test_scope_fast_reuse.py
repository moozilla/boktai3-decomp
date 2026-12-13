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

    def test_ordered_replies_overlap_assembly_and_errors_are_isolated(self):
        trace = []
        controls = [{"AGBCC_NOPRE": str(i)} for i in range(4)]
        self.server.submit.side_effect = lambda src, env: trace.append("send " + env["AGBCC_NOPRE"])
        self.server.receive.side_effect = ["first", None, "second", "first"]
        self.server.last_error = "rejected"

        def assemble(assembler, assembly, workdir):
            trace.append("as " + assembly)
            return assembly.encode(), ""

        self.assembler.side_effect = assemble
        with patch.dict(os.environ, SCOPE_PIPELINE="1"):
            rows = list(self.client.variants(self.program, ["f"], controls))
        self.assertEqual(trace, ["send 0", "send 1", "as first", "send 2", "send 3", "as second"])
        self.assertEqual([code and code[0] for code, _, _ in rows], [b"first", None, b"second", b"first"])
        self.assertEqual(rows[1], (None, None, "rejected"))
        self.assertEqual(rows[-1][1], [(0, 123)])
        self.server.abort.assert_not_called()

    def test_abandoned_batch_retires_the_pipe(self):
        self.server.receive.return_value = "ok"
        with patch.dict(os.environ, SCOPE_PIPELINE="1"):
            it = self.client.variants(self.program, ["f"], [{}, {}])
            next(it)
            it.close()
        self.assertEqual(self.server.submit.call_count, 2)
        self.server.abort.assert_called_once()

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

    def test_independent_trials_keep_modes_order_and_fallback_after_draining(self):
        s, events = self.scope, []
        changes = [("AGBCC_NOPRE", "4"), ("AGBCC_NOMOVE", "6:10"),
                   ("AGBCC_GIV", "11"), ("CSE_NOFOLLOW", "3")]
        client = Mock()
        client.address = 10

        def variants(pre, own, controls):
            events.append((pre, controls))
            for control in controls:
                if "AGBCC_GIV" in control:
                    yield None, None, "unsupported"
                else:
                    yield b"AB", [(0, 2)], ""
            # The caller may close after the final yield, without advancing again.

        client.variants = variants
        session = lambda src, func, env, plain: (client, plain, ("f",), {})

        def fallback(src, func, env):
            events.append(("fallback", env))
            return 8, {"counts": "fallback counts"}

        with patch.dict(os.environ, {"SCOPE_PIPELINE": "1"}, clear=True), \
                patch.object(s, "_fast_session", side_effect=session), \
                patch.object(s, "g_sensitive", return_value=True), \
                patch.object(s, "_measure_bytes", return_value=(3, "three", None, None)), \
                patch.object(s, "score", side_effect=fallback):
            results = s.trial_counts("f.c", "f", {}, changes)
        self.assertEqual(events, [(True, [{"AGBCC_NOPRE": "4"}]),
                                  (False, [{"AGBCC_NOMOVE": "6:10"}, {"AGBCC_GIV": "11"}]),
                                  (True, [{"CSE_NOFOLLOW": "3"}]), ("fallback", {"AGBCC_GIV": "11"})])
        self.assertEqual(results, [(3, "three"), (3, "three [-g compile]"), (8, "fallback counts"), (3, "three")])

    def test_preexisting_controls_and_symbolic_values_use_normal_scoring(self):
        s = self.scope
        with patch.dict(os.environ, {}, clear=True), patch.object(s, "_fast_session") as start, \
                patch.object(s, "score", return_value=(0, {"counts": "MATCH"})) as score:
            changes = [("AGBCC_NOPRE", "2"), ("CSE_NOFOLLOW", "6")]
            s.trial_counts("f.c", "f", {"AGBCC_NOPRE": "1"}, changes)
            self.assertEqual(score.call_args_list[0].args[-1], {"AGBCC_NOPRE": "1,2"})
            s.trial_counts("f.c", "f", {}, changes + [("CSE_NOCANON", "value")])
            self.assertEqual(score.call_count, 5)
            start.assert_not_called()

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
