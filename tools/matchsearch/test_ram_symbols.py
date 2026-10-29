"""Named RAM relocation and frozen-inventory regression checks (no ROM needed)."""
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


if __name__ == "__main__":
    unittest.main()
