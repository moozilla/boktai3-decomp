#!/usr/bin/env python3
"""List non-void game functions whose control can reach the closing brace in the port build.

On the GBA such a function returns whatever r0 holds; compiled for the port the value is
undefined (CLAUDE.md, UBFIX). A caller that tests it then behaves differently from the ROM:
Hresvelgr_InitializeProjectilePool killed the boss's projectile pool this way
(notes/port-differences_2026-12-06.md). This compiles each game source with the port's
flags and -DUBFIX, syntax only, and reports clang's -Wreturn-type findings.

    python3 tools/port_fallthrough.py [-j2] [FILE.c ...]

Exit status 1 when any finding remains. A finding is fixed in the source: write the return
if the unit still matches (tools/check.py), else put it under #ifdef UBFIX naming the
inherited value. Requires build/port/game/include (port/build_game.py prepares it).
"""
import argparse
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'port'))
sys.path.insert(0, str(ROOT / 'port/core'))
from build_game import LLVM, game_sources  # noqa: E402

CC = str(LLVM / 'clang') if (LLVM / 'clang').exists() else 'clang'
HEADERS = ROOT / 'build/port/game/include'
FLAGS = ['--target=wasm32', '-ffreestanding', '-std=gnu89', '-fsyntax-only', '-funsigned-char',
         '-fno-builtin', '-Wno-everything', '-Wreturn-type', '-Wno-return-mismatch', '-DUBFIX',
         '-Iport/include', '-Iport/core', '-Iport/game', '-Iport/hw', '-I' + str(HEADERS),
         '-iquote', '.', '-include', 'port/core/compat.h']
FINDING = re.compile(r'^(\S+?):(\d+):\d+: warning: (non-void function does not return a value'
                     r'(?: in all control paths)?)')


def check(path):
    run = subprocess.run([CC, *FLAGS, str(path)], cwd=ROOT, capture_output=True, text=True)
    found = []
    for line in run.stderr.splitlines():
        m = FINDING.match(line)
        if m:
            found.append((m.group(1), int(m.group(2)), m.group(3)))
    return found


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('-j', '--jobs', type=int, default=2)
    ap.add_argument('files', nargs='*')
    args = ap.parse_args()
    if not HEADERS.is_dir():
        sys.exit(f'{HEADERS} is missing: run port/build_game.py once first')
    files = [Path(f) for f in args.files] or sorted(game_sources())
    with ThreadPoolExecutor(args.jobs) as pool:
        results = [f for found in pool.map(check, files) for f in found]
    for path, line, message in sorted(set(results)):
        try:
            path = Path(path).resolve().relative_to(ROOT)
        except ValueError:
            pass
        print(f'{path}:{line}: {message}')
    print(f'{len(set(results))} findings in {len(files)} files', file=sys.stderr)
    return 1 if results else 0


if __name__ == '__main__':
    sys.exit(main())
