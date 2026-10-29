"""Named RAM relocation and frozen-inventory regression checks (no ROM needed)."""
import ast
import os
import pickle
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace

from tools.matchsearch.evaluator import Evaluator


class RamSymbolTests(unittest.TestCase):
    def evaluator(self, root):
        evaluator = Evaluator.__new__(Evaluator)
        evaluator.repo = root
        original = {"Existing": (0x02000000, "OBJECT")}
        evaluator.scope = SimpleNamespace(elf_syms=lambda: original)
        evaluator.build = SimpleNamespace(ram_symbols=lambda: {
            "Existing": 0x02000004, "NamedRam": 0x020001AC})
        evaluator._dependency_stamps = []
        return evaluator, original

    def test_ram_fills_missing_symbols_without_overriding_or_mutating_elf(self):
        with tempfile.TemporaryDirectory() as directory:
            evaluator, original = self.evaluator(Path(directory))
            symbols = evaluator._load_rom_symbols()
            self.assertEqual(symbols["NamedRam"], (0x020001AC, "OBJECT"))
            self.assertEqual(symbols["Existing"], (0x02000000, "OBJECT"))
            self.assertNotIn("NamedRam", original)

    def test_creation_and_changes_invalidate_frozen_ram_resolution(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path = root / "symbols" / "ram.csv"
            path.parent.mkdir()
            evaluator, _ = self.evaluator(root)
            evaluator._load_rom_symbols()
            del evaluator.build
            evaluator.validate_environment()
            path.write_text("addr,name\n020001AC,NamedRam\n")
            with self.assertRaisesRegex(RuntimeError, "RAM symbol inventory changed"):
                evaluator.validate_environment()
            evaluator, _ = self.evaluator(root)
            evaluator._load_rom_symbols()
            del evaluator.build
            evaluator.validate_environment()
            path.write_text("addr,name\n020001AC,RenamedRam\n")
            with self.assertRaisesRegex(RuntimeError, "RAM symbol inventory changed"):
                evaluator.validate_environment()


class ScopeRamSymbolTests(unittest.TestCase):
    def test_cached_scope_symbols_follow_ram_creation_and_edits(self):
        scope = Path(__file__).resolve().parents[1] / "scope" / "scope.py"
        tree = ast.parse(scope.read_text())
        functions = [node for node in tree.body if isinstance(node, ast.FunctionDef)
                     and node.name in {"cached", "elf_syms"}]
        code = compile(ast.Module(body=functions, type_ignores=[]), "scope-symbols", "exec")
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "build").mkdir()
            (root / "build" / "boktai3.elf").write_bytes(b"fixture")
            (root / "symbols").mkdir()
            ram = root / "symbols" / "ram.csv"
            original = {"Existing": (0x02000000, "OBJECT")}

            def ram_symbols():
                return ({"NamedRam": int(ram.read_text(), 16), "Existing": 0x02000004}
                        if ram.exists() else {})

            namespace = {"os": os, "pickle": pickle, "ROOT": str(root), "_MEMO": {},
                         "CACHE": str(root / "cache"), "build": SimpleNamespace(ram_symbols=ram_symbols),
                         "check": SimpleNamespace(elf_symbols=lambda: original)}
            exec(code, namespace)
            symbols = namespace["elf_syms"]
            self.assertNotIn("NamedRam", symbols())
            ram.write_text("020001AC")
            self.assertEqual(symbols()["NamedRam"], (0x020001AC, "OBJECT"))
            self.assertEqual(symbols()["Existing"], original["Existing"])
            ram.write_text("020002AC\n")
            self.assertEqual(symbols()["NamedRam"], (0x020002AC, "OBJECT"))
            self.assertNotIn("NamedRam", original)


if __name__ == "__main__":
    unittest.main()
