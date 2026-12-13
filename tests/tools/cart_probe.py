"""Run a tiny local test entry in mGBA against unmodified game functions."""
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
EMU = ROOT / "tools/emu/harness"
BINARIES = ("clang", "arm-none-eabi-ld", "arm-none-eabi-objcopy")
needs_probe = unittest.skipUnless(os.access(EMU, os.X_OK) and all(shutil.which(x) for x in BINARIES),
                                 "needs mGBA, clang with ARM support and ARM binutils")


def run(entry, images, size):
    """Return EWRAM results from each private image. No save or coverage."""
    probe = Path(__file__).resolve().parent / "fixtures" / entry
    with tempfile.TemporaryDirectory(dir=ROOT / "build") as td:
        dest = Path(td)
        subprocess.run(["clang", "-target", "armv4t-none-eabi", "-mcpu=arm7tdmi", "-mthumb",
                        "-ffreestanding", "-Os", "-c", probe, "-o", "probe.o"],
                       cwd=dest, check=True, timeout=20)
        subprocess.run(["arm-none-eabi-ld", "-Ttext=0x08E88144", "--entry=Run",
                        "probe.o", "-o", "probe.elf"], cwd=dest, check=True, timeout=20)
        subprocess.run(["arm-none-eabi-objcopy", "-O", "binary", "-j", ".text", "probe.elf", "probe.bin"],
                       cwd=dest, check=True, timeout=20)
        driver = (dest / "probe.bin").read_bytes()
        test = dest / "test.txt"
        test.write_text(f"trace off\nrtc 1735732800\nwait 120\ndump result 02002000:{size:X}\n")
        env = {**os.environ, "BOKTAI3_NO_COVERAGE": "1", "BOKTAI3_EXEC_ONLY": "1"}
        env.pop("BOKTAI3_SAV", None)
        results = []
        for base in images:
            # Point the startup's AgbMain literal at the isolated driver.
            image = bytearray(base)
            if struct.unpack_from("<I", image, 0x344)[0] != 0x0800145D:
                raise ValueError("expected the original AgbMain pointer")
            struct.pack_into("<I", image, 0x344, 0x08E88145)
            image[0xE88144:0xE88144+len(driver)] = driver
            rom = dest / "test.gba"
            rom.write_bytes(image)
            subprocess.run([EMU, rom, test, dest], cwd=dest, check=True, env=env,
                           capture_output=True, timeout=30)
            results.append((dest / "result.bin").read_bytes())
        return results
