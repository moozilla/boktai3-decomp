"""Shared stock-VM probes for script regression tests."""
import csv
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

from . import project

HARNESS = project.ROOT / "tools/emu/harness"
# Each probe boots the cartridge (about 1-3 s), so these run only on request:
# BOKTAI3_EMU_TESTS=1, or tools/test_all.py --emu.
needs_harness = unittest.skipUnless(os.access(HARNESS, os.X_OK) and os.environ.get("BOKTAI3_EMU_TESTS"),
                                    "needs the local mGBA harness and BOKTAI3_EMU_TESTS=1")


def probes(image, **extra):
    """Boot an isolated test cartridge for 120 frames and trace calls plus named probes."""
    with tempfile.TemporaryDirectory(dir=project.ROOT / "build") as temp:
        dest = Path(temp)
        (dest / "test.gba").write_bytes(image)
        points = {"call": 0x0821AD08, **extra}
        commands = "".join(f"probe {name} {address:08X}\n" for name, address in points.items())
        (dest / "run.txt").write_text(f"trace off\nrtc 1735732800\n{commands}wait 120\nunprobe\n")
        env = {**os.environ, "BOKTAI3_NO_COVERAGE": "1", "BOKTAI3_EXEC_ONLY": "1"}
        env.pop("BOKTAI3_SAV", None)
        result = subprocess.run([HARNESS, dest / "test.gba", dest / "run.txt", dest],
                                cwd=dest, capture_output=True, timeout=30, env=env)
        if result.returncode:
            raise AssertionError(result.stderr[-1000:])
        with (dest / "probes.tsv").open() as f:
            return list(csv.DictReader(f, delimiter="\t"))


def calls(image):
    return [int(row["r0"], 16) for row in probes(image)]
