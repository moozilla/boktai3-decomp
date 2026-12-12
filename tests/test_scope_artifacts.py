"""Compiler products can be reused. Current placement and evidence are always required."""
from concurrent.futures import ThreadPoolExecutor
import hashlib
import os
from pathlib import Path
import sqlite3
import subprocess
import tempfile
import unittest
from unittest.mock import Mock, patch

from tools.matchsearch.evaluator import _load_scope
from tools.scope import artifacts


class TemporaryCache(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.base = Path(folder.name)
        self.path = self.base / "products.sqlite3"
        self.cache = artifacts.Store(self.path)
        self.addCleanup(self.cache.close)

    def patched(self, change):
        self.addCleanup(change.stop)
        return change.start()


class Products(TemporaryCache):
    def test_presence_order_and_damage(self):
        output = [b"input", b"", None, b"\x00\xffrtl"]
        cache = self.cache
        self.assertIsNone(cache.get(b"test", 4))
        cache.put(b"test", output)
        self.assertIsNone(cache.get(b"test", 3))
        self.assertIsNone(cache.get(b"test", 5))
        self.assertEqual(cache.get(b"test", 4), output)
        cache.close()
        self.assertEqual(cache.get(b"test", 4), output)
        with cache.connection() as conn:
            conn.execute("UPDATE products SET key=?", (b"other",))
        self.assertIsNone(cache.get(b"other", 4))
        bad = b"broken"
        with cache.connection() as conn:
            conn.execute("UPDATE products SET data=?, digest=?",
                         (bad, hashlib.sha256(b"other" + bad).digest()))
        self.assertIsNone(cache.get(b"other", 4))
        cache.close()
        self.path.write_bytes(b"not sqlite")
        self.assertIsNone(cache.get(b"test", 4))
        cache.put(b"test", output)  # Can't write cache. The compiler product still stands.

    def test_busy_writer_and_concurrent_readers(self):
        self.cache.put(b"initial", [b"text"])
        with sqlite3.connect(self.path) as other:
            self.addCleanup(other.close)
            other.execute("BEGIN IMMEDIATE")
            self.cache.put(b"trial", [b"text"])
            self.assertIsNone(self.cache.get(b"trial", 1))
            self.assertEqual(self.cache.get(b"initial", 1), [b"text"])

        def write(number):
            own = artifacts.Store(self.path)
            try:
                key = bytes([number])
                own.put(key, [key])
                # A busy cache can miss. It must never return another caller's inputs.
                self.assertIn(own.get(key, 1), (None, [key]))
                self.assertEqual(own.get(b"initial", 1), [b"text"])
            finally:
                own.close()
        with ThreadPoolExecutor(4) as pool:
            list(pool.map(write, range(16)))

    def test_bound(self):
        self.cache.limit = 128 * 1024
        for i in range(64):
            self.cache.put(bytes([i]), [os.urandom(4096)])
        self.assertIsNone(self.cache.get(b"\0", 1))
        self.assertTrue(self.cache.get(bytes([63]), 1))
        self.cache.put(b"giant", [os.urandom(self.cache.limit)])
        self.assertIsNone(self.cache.get(b"giant", 1))

    def test_new_content_same_size_and_time(self):
        tool = self.base / "compiler"
        tool.write_bytes(b"first")
        stamp = tool.stat().st_mtime_ns

        def key():
            return artifacts.key("bytes", "src", ["-O2"], {}, [tool])

        old = key()
        self.assertIsNotNone(old)
        tool.write_bytes(b"other")
        os.utime(tool, ns=(stamp, stamp))
        self.assertNotEqual(old, key())
        tool.unlink()
        self.assertIsNone(key())


class Compile(TemporaryCache):
    @classmethod
    def setUpClass(cls):
        cls.scope, cls.fast = _load_scope(Path(__file__).resolve().parents[1])

    def setUp(self):
        super().setUp()
        s = self.scope
        self.tool = self.base / "tool"
        self.tool.write_bytes(b"test")
        self.macros = self.base / "macros.inc"
        self.macros.write_text("v1")
        self.patched(patch.dict(os.environ, {"SCOPE_REUSE": "1", "SCOPE_AGBCC": "",
                                             "SCOPE_LINK": "0", "SCOPE_TRIM": "1"}))
        self.patched(patch.object(s.artifacts, "store", return_value=self.cache))
        self.patched(patch.object(s, "INSTR", str(self.tool)))
        self.patched(patch.object(s, "PASSES", ["rtl", "loop"]))
        self.patched(patch.object(s, "rom_name", return_value="f"))
        self.patched(patch.object(s, "diagnostic_source", side_effect=lambda pre, own: pre))
        self.flags = self.patched(patch.object(s.build, "cflags_for", return_value=["-O2"]))
        self.code = '# 1 "draft.c"\nvoid f() {}'

    def test_restore_complete_traces_and_discard_obsolete_dumps(self):
        def compiler(args, **kwargs):
            Path(kwargs["env"]["AGBCC_DUMPPRI"]).write_bytes(b"new")
            (self.base / "u.s").write_bytes(b"assembly")
            (self.base / "u.i.rtl").write_bytes(b"group\n;; Function f\nvalue\n;; Function g\nextra")
            return subprocess.CompletedProcess(args, 0, "", "warnings")

        cmd = self.patched(patch.object(subprocess, "run", side_effect=compiler))

        def run(pre=self.code, group=("f",), **env):
            return self.scope._diagnostic_product("draft.c", "f", env, str(self.base), pre, group)

        expected = self.code, 0, "warnings"
        self.assertEqual(run(), expected)
        for name in ("u.s", "u.i", "stderr.txt", "names.txt", "u.i.rtl", "u.i.loop"):
            (self.base / name).write_bytes(b"stale")
        self.assertEqual(run(), expected)
        self.assertEqual(cmd.call_count, 1)
        self.assertEqual((self.base / "u.i.rtl").read_bytes(), b"group\n;; Function f\nvalue\n")
        self.assertFalse((self.base / "u.i.loop").exists())
        self.assertEqual((self.base / "stderr.txt").read_text(), "warnings")
        self.assertEqual((self.base / "names.txt").read_text(), "new")
        self.assertEqual((self.base / "u.i").read_text(), self.code)
        self.assertEqual((self.base / "u.s").read_text(), "assembly")
        run(self.code.replace("draft", "other"))
        run(self.code.replace("1", "2"))
        run(group=("f", "g"))
        run(AGBCC_INVERSE="1")
        run(CSE_WHY_ALL="1")
        with patch.dict(os.environ, {"SCOPE_TRIM": "0"}):
            run()
        self.flags.return_value = ["-O1"]
        run()
        self.assertEqual(cmd.call_count, 8)
        for name in ("SCOPE_LINK", "SCOPE_AGBCC"):
            with patch.dict(os.environ, {name: "1"}):
                run()
        with patch.dict(os.environ, {"SCOPE_REUSE": "0"}):
            run()
        for _ in range(2):
            run(AGBCC_DUMPPRI=str(self.base / "external"))
        self.assertEqual(cmd.call_count, 13)

    def test_rejected_source_is_never_a_hit(self):
        result = subprocess.CompletedProcess([], 1, "", "error")
        with patch.object(subprocess, "run", return_value=result) as cmd:
            for _ in range(2):
                self.assertEqual(self.scope._diagnostic_product("f.c", "f", {}, str(self.base),
                                                               self.code, ("f",))[1:], (1, "error"))
            self.assertEqual(cmd.call_count, 2)

    def test_fast_hit_resolves_against_live_symbols_and_address(self):
        client = self.fast.Fast(str(self.tool), ["-O2"], [str(self.tool)], {"symbol": 10},
                                1, str(self.base))
        self.addCleanup(client.close)
        client.products = self.cache, str(self.macros)
        server = Mock()
        client.server = Mock(return_value=server)
        server.compile.return_value = "asm"
        self.patched(patch.object(self.fast, "assemble", return_value=(b"object", "")))

        def place(obj, own, symbols, address):
            place.data = [(address, address + 4)]
            return bytes([address, symbols["symbol"]]), 0, [], []

        self.patched(patch.object(self.fast, "place", place))
        self.assertEqual(client.bytes(self.code, ["f"])[0], b"\x01\x0a")
        client.rom_syms["symbol"] = 12
        client.address = 3
        self.assertEqual(client.bytes(self.code, ["f"])[0], b"\x03\x0c")
        self.assertEqual(client.data, [(3, 7)])
        self.assertEqual(server.compile.call_count, 1)
        client.bytes(self.code, ["f"], {"AGBCC_NOPRE": "1"})
        client.flags.append("-g")
        client.bytes(self.code, ["f"])
        self.macros.write_text("v2")
        client.bytes(self.code, ["f"])
        self.assertEqual(server.compile.call_count, 4)
        server.compile.return_value = '.incbin "other"'
        for _ in range(2):
            client.bytes(self.code + "\n", ["f"])
        self.assertEqual(server.compile.call_count, 6)

    def test_changed_macro_during_batch_cannot_poison_a_previous_key(self):
        client = self.fast.Fast(str(self.tool), ["-O2"], [str(self.tool)], {}, 1, str(self.base))
        self.addCleanup(client.close)
        client.products = self.cache, str(self.macros)
        server = Mock()
        client.server = Mock(return_value=server)
        server.receive.side_effect = ["A", "B", "C", "D"]
        before = self.macros.read_bytes()

        def assemble(tool, text, workdir):
            if text == "A":
                self.macros.write_bytes(b"new")
            return text.encode(), ""

        def place(obj, own, symbols, address):
            place.data = []
            return obj, 0, [], []

        self.patched(patch.dict(os.environ, SCOPE_PIPELINE="1"))
        self.patched(patch.object(self.fast, "assemble", side_effect=assemble))
        self.patched(patch.object(self.fast, "place", place))
        choices = [{"AGBCC_NOPRE": "1"}, {"AGBCC_NOPRE": "2"}]
        self.assertEqual([c for c, _, _ in client.variants(self.code, ["f"], choices)], [b"A", b"B"])
        self.macros.write_bytes(before)
        self.assertEqual([c for c, _, _ in client.variants(self.code, ["f"], choices)], [b"C", b"D"])
        self.assertEqual(server.submit.call_count, 4)
