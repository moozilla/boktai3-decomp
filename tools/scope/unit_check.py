"""Check an entire matched translation unit after formatting it in place."""
import os
import subprocess
import tempfile

import build
import check
from romlib import ROOT, off


def unit_matches(code, start, offsets, expected, rom):
    """Check the ROM extent and each entry point, including adjacent identical bodies."""
    if not expected or any(name not in offsets or start + offsets[name] != address
                           for name, (address, size) in expected.items()):
        return False
    end = max(address + size for address, size in expected.values())
    return len(code) == end - start and code == rom[off(start):off(end)]


def stock_match(src, expected, symbols, rom):
    """Link the stock compiler's object once. Fall back to per-function diagnosis on failure."""
    with tempfile.TemporaryDirectory(dir=os.path.join(ROOT, "build")) as work:
        try:
            obj, start, _, code = check.linked_bytes(src, work, syms=symbols)
            if check.rodata_verdict(src, work, rom=rom, emit=lambda _: None) is False:
                return False
            offsets = {}
            for line in build.sh(["arm-none-eabi-nm", "--defined-only", obj]).splitlines():
                fields = line.split()
                if len(fields) == 3 and fields[1] in ("T", "t"):
                    offsets[fields[2]] = int(fields[0], 16) & ~1
            return unit_matches(code, start, offsets, expected, rom)
        except (OSError, SystemExit, subprocess.SubprocessError):
            return False
