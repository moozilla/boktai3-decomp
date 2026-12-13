"""Check the runtime codecs against the game readers and the linked newlib object."""
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

import cart_probe

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from assets import runtime_tables as tables, object_data

ROM = 0x08000000
BASE = Path(os.environ.get("BOKTAI3_ROM", ROOT / "baserom.gba"))
IMPURE = ROOT / "build/tools/agbcc/libc/reent/impure.o"


@unittest.skipUnless(BASE.is_file(), "needs local U33J ROM")
class RuntimeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rom = BASE.read_bytes()
        cls.raw = cls.rom[tables.START-ROM:tables.END-ROM]

    def test_library(self):
        # Exercise the same ranges as the manifest. Never print extracted filenames.
        class Verify:
            @staticmethod
            def check(address, raw, codec, *labels):
                if codec(raw) != raw:
                    raise AssertionError(f"library mismatch at {address:08X}")
        object_data.check(self.rom, Verify())
        for offset in [0x34, 0x2EC]:
            data = bytearray(self.rom[0xE87E54:0xE88144])
            data[offset] ^= 1
            with self.assertRaises(ValueError):
                object_data.newlib(data)

    @unittest.skipUnless(IMPURE.is_file() and shutil.which("arm-none-eabi-ld") and
                         shutil.which("arm-none-eabi-objcopy"), "needs built agbcc libc and ARM binutils")
    def test_newlib(self):
        with tempfile.TemporaryDirectory(dir=ROOT / "build") as td:
            subprocess.run(["arm-none-eabi-ld", "--section-start=.rodata=0x086032cc", "-Tdata=0x08e87e54",
                            "--entry=0", IMPURE, "-o", "impure.elf"], cwd=td, check=True)
            for section, addr, size in [(".rodata", 0x6032CC, 2), (".data", 0xE87E54, 752)]:
                subprocess.run(["arm-none-eabi-objcopy", "-O", "binary", "-j", section,
                                "impure.elf", "test.bin"], cwd=td, check=True)
                self.assertEqual((Path(td)/"test.bin").read_bytes(), self.rom[addr:addr+size])

    def test_link_aliases(self):
        self.assertEqual(tables.encode(tables.decode(self.raw)), self.raw)
        rows = tables._read(self.raw)
        for i in (0, 1):
            self.assertEqual(tables.movement_handler(rows, False, 32+i), tables.movement_handler(rows, True, i))
        for i in (0, 1, 2):
            self.assertEqual(tables.movement_handler(rows, True, 31+i)["callback"], rows["linkPhases"][i])
        self.assertIsNone(tables.movement_handler(rows, True, 33)["callback"])
        rows["linkFull"][0] = None
        with self.assertRaisesRegex(ValueError, "null slots"):
            tables.validate_edit(self.raw, tables._encode(rows))
        rows["paletteSlots"].reverse()
        with self.assertRaisesRegex(ValueError, "sorted"):
            tables.encode({"runtime.json": json.dumps(rows)})

    @cart_probe.needs_probe
    def test_readers(self):
        rows = tables._read(self.raw)
        rows["highlight"][0]["ticks"] += 2
        rows["solar"][1]["upper"] += 1
        rows["paletteSlots"][-1]["slot"] = 1
        edited = tables.encode({"runtime.json": json.dumps(rows)})
        tables.validate_edit(self.raw, edited)
        image = bytearray(self.rom)
        image[tables.START-ROM:tables.END-ROM] = edited
        sources = (tables._read(self.raw), rows)
        for source, actual in zip(sources, cart_probe.run("tables_probe.c", [self.rom, image], 906)):
            mapping = {row["key"]: row["slot"] for row in source["paletteSlots"]}
            expected = [mapping.get(k+d, 0) for k in mapping for d in (0, 1)]
            limits = tables.highlight_limits(source)
            expected.extend(next((r["color"] for r in limits if i <= r["limit"]), limits[0]["color"])
                            for i in range(64))
            expected.extend(v for row in source["solar"] for v in (row["lower"], row["upper"]))
            expected.append(0xBEEF)
            self.assertEqual(list(struct.unpack("<453H", actual)), expected)
