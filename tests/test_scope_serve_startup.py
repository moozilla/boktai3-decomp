"""The resident Scope server warms its caches after opening its socket."""
from pathlib import Path
import tempfile
import unittest
from unittest import mock

from tools.matchsearch.evaluator import _load_scope


class ServeStartup(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.scope, _ = _load_scope(Path(__file__).resolve().parents[1])

    def setUp(self):
        directory = self.enterContext(tempfile.TemporaryDirectory())
        self.socket_path = str(Path(directory) / "serve.sock")
        self.enterContext(mock.patch.object(self.scope, "SOCK", self.socket_path))
        self.enterContext(mock.patch.object(self.scope, "INSTR", self.scope.__file__))
        self.listener = self.enterContext(mock.patch.object(self.scope.socket, "socket")).return_value
        self.elf_symbols = self.enterContext(mock.patch.object(self.scope, "elf_syms"))
        self.inventory = self.enterContext(mock.patch.object(self.scope, "inventory"))
        self.rom_bytes = self.enterContext(mock.patch.object(self.scope, "rom_bytes"))

    def test_bind_failure_skips_cache_warmup(self):
        self.listener.bind.side_effect = PermissionError("socket denied")

        with self.assertRaises(PermissionError):
            self.scope.cmd_serve()

        self.listener.listen.assert_not_called()
        self.elf_symbols.assert_not_called()
        self.inventory.assert_not_called()
        self.rom_bytes.assert_not_called()

    def test_cache_failure_removes_new_socket(self):
        self.listener.bind.side_effect = lambda path: Path(path).touch()
        self.inventory.side_effect = RuntimeError("inventory unavailable")

        with self.assertRaisesRegex(RuntimeError, "inventory unavailable"):
            self.scope.cmd_serve()

        self.listener.listen.assert_called_once_with(16)
        self.listener.close.assert_called_once_with()
        self.assertFalse(Path(self.socket_path).exists())


if __name__ == "__main__":
    unittest.main()
