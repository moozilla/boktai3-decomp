"""Which mGBA harness binary to run.

    from harness_path import harness      # (tools/emu on sys.path)
    subprocess.run([harness(), rom, script, out])

Order: $BOKTAI3_HARNESS; the worktree-local build/emu/harness, (re)built first with
`make -f tools/emu/Makefile build/emu/harness` when harness.c is newer and the mGBA
library is available; then tools/emu/harness (in a worktree, a symlink that
tools/worktree.sh points at the shared base's build of the same harness.c).
Shell scripts: `HARNESS=$(python3 tools/emu/harness_path.py)`.
"""
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
LOCAL = ROOT / 'build/emu/harness'
SHARED = ROOT / 'tools/emu/harness'
SOURCES = [ROOT / 'tools/emu/harness.c', ROOT / 'tools/emu/portcov_projection.h',
           ROOT / 'port/include/bike_peer.h', ROOT / 'port/include/distribution_peer.h',
           ROOT / 'port/include/rfu_code.h', ROOT / 'port/include/rfu_peer.h']


def is_fresh(binary=LOCAL):
    """True when the binary exists and is newer than every harness source."""
    try:
        built = binary.stat().st_mtime
    except OSError:
        return False
    return all(not s.exists() or s.stat().st_mtime <= built for s in SOURCES)


def build_local():
    """Bring build/emu/harness up to date (make's own rule); False if that fails."""
    try:
        result = subprocess.run(['make', '-s', '-f', 'tools/emu/Makefile', 'build/emu/harness'],
                                cwd=ROOT, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    except OSError:
        return False
    return result.returncode == 0


def harness(build=True):
    """Path of the harness to run (may not exist: callers skip or fail on that)."""
    if os.environ.get('BOKTAI3_HARNESS'):
        return Path(os.environ['BOKTAI3_HARNESS'])
    if build and not is_fresh():
        build_local()
    if is_fresh():
        return LOCAL
    return SHARED if SHARED.exists() else LOCAL


if __name__ == '__main__':
    print(harness())
