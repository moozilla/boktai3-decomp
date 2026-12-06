#!/usr/bin/env python3
"""Host test of the port's MP2K command handlers (port/tests/m4a_seq_test.c).

Compiles port/game/m4a_seq.c the way the port prepares game C and checks
ply_lfos, ply_mod and ply_modt against the ROM's m4a_1.s (ROM 0822F7DC,
0822FD64..0822FDB0). Handlers the test does not call stay unresolved.
"""
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'port/core'))
from prepare import prepare_headers, prepare_source


def main():
    os.chdir(ROOT)
    cc = os.environ.get('PORT_CC', '/opt/homebrew/opt/llvm/bin/clang')
    out = ROOT / 'build/port/m4a_seq'
    out.mkdir(parents=True, exist_ok=True)
    headers = out / 'include'
    prepare_headers(ROOT, headers, 'host')
    objects = []
    for name in ('port/game/m4a_seq.c', 'port/tests/m4a_seq_test.c'):
        source = out / Path(name).name
        source.write_text(prepare_source(ROOT / name, 'host'))
        obj = source.with_suffix('.o')
        subprocess.run([cc, '-std=gnu89', '-O2', '-Wno-everything', '-fno-builtin', '-I' + str(headers),
                        '-include', 'port/core/compat.h', '-c', str(source), '-o', str(obj)], check=True)
        objects.append(str(obj))
    binary = out / 'm4a_seq_test'
    undefined = ['-Wl,-undefined,dynamic_lookup'] if sys.platform == 'darwin' else ['-Wl,--unresolved-symbols=ignore-all']
    subprocess.run([cc, *objects, *undefined, '-o', str(binary)], check=True)
    result = subprocess.run([str(binary)])
    if result.returncode:
        sys.exit(f'm4a sequencer case {result.returncode} FAILED')
    print('host m4a sequencer: 6 cases PASS', flush=True)


if __name__ == '__main__':
    main()
