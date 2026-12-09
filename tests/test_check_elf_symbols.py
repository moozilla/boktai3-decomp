"""The stock unit checker uses the current inventory for renamed functions."""

from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import check


class ElfSymbolsTests(unittest.TestCase):
    def test_current_functions_override_stale_elf_bindings(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "build").mkdir()
            (root / "build/boktai3.elf").touch()
            (root / "symbols").mkdir()
            (root / "symbols/functions.csv").write_text(
                "addr,name,mode\n"
                "08000100,Overlay_Create,thumb\n"
                "08000200,Actor_Create,thumb\n"
                "08000300,ArmRoutine,arm\n"
            )
            (root / "symbols/data.csv").write_text(
                "addr,name,size,kind,confidence,source,notes\n"
                "02000000,gStaleName,4,,,,\n"
                "08600000,gNewTable,8,,,,\n"
            )
            elf_table = (
                "  1: 08000101 32 FUNC GLOBAL DEFAULT 1 Actor_Create\n"
                "  2: 08000301 16 FUNC GLOBAL DEFAULT 1 ArmRoutine\n"
                "  3: 02000000 4 OBJECT GLOBAL DEFAULT 2 gCurrentActor\n"
            )
            with patch.object(check, "ROOT", root), patch.object(
                check.build, "sh", return_value=elf_table
            ):
                self.assertEqual(check.elf_symbols(), {
                    "Actor_Create": (0x08000201, "FUNC"),
                    "ArmRoutine": (0x08000300, "FUNC"),
                    "gCurrentActor": (0x02000000, "OBJECT"),
                    "Overlay_Create": (0x08000101, "FUNC"),
                    "gStaleName": (0x02000000, "NOTYPE"),
                    "gNewTable": (0x08600000, "NOTYPE"),
                })
