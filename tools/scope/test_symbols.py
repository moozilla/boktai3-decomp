"""Symbol snapshots must also work with a worker's older ELF."""
import sys
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))
import scope


class SymbolSnapshotTests(unittest.TestCase):
    def test_inventory_fallback_preserves_elf_and_tracks_inventory(self):
        dependencies = []

        def uncached(name, paths, make):
            dependencies.extend(paths)
            return make()

        with patch.object(scope, "cached", side_effect=uncached), \
                patch.object(scope.check, "elf_symbols", return_value={"existing": (123, "OBJECT")}), \
                patch.object(scope.build, "ram_symbols", return_value={"existing": 456, "new": 789}):
            symbols = scope.elf_syms()
        self.assertEqual(symbols["existing"], (123, "OBJECT"))
        self.assertEqual(symbols["new"], (789, "OBJECT"))
        self.assertIn(str(Path(scope.ROOT) / "symbols" / "ram.csv"), dependencies)


if __name__ == "__main__":
    unittest.main()
