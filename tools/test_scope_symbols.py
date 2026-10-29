"""RAM rename resolution without rebuilding the baseline ELF."""
import importlib.util
from pathlib import Path
import unittest
from unittest.mock import patch


SPEC = importlib.util.spec_from_file_location("scope_symbol_test", Path(__file__).parent / "scope" / "scope.py")
scope = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(scope)


class RamSymbolTests(unittest.TestCase):
    def test_current_names_extend_the_baseline_and_key_the_cache(self):
        baseline = {"gUnk_0203B400": (0x0203B400, "OBJECT"), "existing": (0x03000000, "OBJECT")}
        dependencies = []

        def uncached(name, paths, make):
            dependencies.extend(paths)
            return make()

        with patch.object(scope, "cached", side_effect=uncached), \
                patch.object(scope.check, "elf_symbols", return_value=baseline.copy()), \
                patch.object(scope.build, "ram_symbols", return_value={
                    "gRandomTable": 0x0203B400, "gPadState": 0x03005260,
                    "existing": 0x03000004,
                }):
            symbols = scope.elf_syms()

        self.assertEqual(symbols["gRandomTable"], (0x0203B400, "OBJECT"))
        self.assertEqual(symbols["gPadState"], (0x03005260, "OBJECT"))
        self.assertEqual(symbols["gUnk_0203B400"], baseline["gUnk_0203B400"])
        self.assertEqual(symbols["existing"], baseline["existing"])
        self.assertIn(str(Path(scope.ROOT) / "symbols" / "ram.csv"), dependencies)


if __name__ == "__main__":
    unittest.main()
