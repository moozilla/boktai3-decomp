#!/usr/bin/env python3
"""Struct layouts: the port's (clang, wasm32, the prepared headers) against the ROM build's
(agbcc, the original headers).

The port shares memory images with the ROM: battery saves, ROM tables read in place, the
GBA's RAM at its own addresses. A struct whose size or member offsets differ between the
two compilers (a 64-bit member aligned to 8 on wasm32, a packing or bit-field rule, a
header the port prepares differently) would read and write the wrong bytes without any
compile error. This test makes the difference a failure:

1. port/agent/gametypes.py has compiled every prepared header alone with clang
   (--target=wasm32, debug info): build/port/agent/types/<header>.o.
2. For each header, every complete named struct or union in that object (a tag, or a
   typedef of an anonymous one) gives its size and the byte offset of each named,
   non-bit-field member, as clang laid it out.
3. One C file per header includes the original header and asserts each of those numbers
   (`typedef char n[cond ? 1 : -1]`); it is preprocessed and compiled as the ROM build
   does (tools/build.py: cpp -nostdinc -I include, agbcc -O2 -mthumb-interwork). agbcc
   rejects a negative array size, so every failed assertion names a layout difference.

    python3 port/tests/layout_check.py [-j N] [--verbose]

Needs build/port/agent/types (python3 port/agent/gametypes.py) and agbcc
(build/tools/agbcc). Exit status 1 on any difference.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'port/agent'))
sys.path.insert(0, str(ROOT / 'tools'))
from gametypes import _name, _num, _ref, dwarf_entries  # noqa: E402
import build as rombuild  # noqa: E402

TYPES = ROOT / 'build/port/agent/types'
NEGATIVE = re.compile(r':(\d+): size of array `(\w+)\' is negative')


def layouts(obj):
    """[(C type name, size, [(member, offset)])] of the complete structs defined in obj."""
    entries = dwarf_entries(obj)
    named = {}
    for e in entries.values():
        if e['tag'] == 'typedef' and (to := _ref(e['at'].get('type'))) is not None:
            if entries[to]['tag'] in ('structure_type', 'union_type') and not _name(entries[to]['at'].get('name')):
                named.setdefault(to, _name(e['at'].get('name')))
    out, seen = [], set()
    for offset, e in entries.items():
        if e['tag'] not in ('structure_type', 'union_type') or e['at'].get('declaration') == 'true':
            continue
        tag = _name(e['at'].get('name'))
        ctype = f"{'struct' if e['tag'] == 'structure_type' else 'union'} {tag}" if tag else named.get(offset)
        if not ctype or ctype in seen or ctype.startswith('__'):
            continue
        seen.add(ctype)
        members = [(_name(c['at'].get('name')), _num(c['at'].get('data_member_location')) or 0)
                   for c in e['children'] if c['tag'] == 'member' and _name(c['at'].get('name'))
                   and not c['at'].get('bit_size')]
        out.append((ctype, _num(e['at'].get('byte_size')) or 0, members))
    return out


def check(obj, verbose):
    header = obj.relative_to(TYPES).with_suffix('.h')
    if not (ROOT / 'include' / header).exists():
        return header, 0, [], 'no original header', ()
    found = layouts(obj)
    lines, checks = ['#include "global.h"', f'#include "{header.as_posix()}"'], {}
    for ctype, size, members in found:
        n = len(checks)
        checks[f'L{n}'] = f'sizeof({ctype}) == {size}'
        lines.append(f'typedef char L{n}[sizeof({ctype}) == {size} ? 1 : -1];')
        for member, off in members:
            n = len(checks)
            checks[f'L{n}'] = f'offsetof({ctype}, {member}) == {off}'
            lines.append(f'typedef char L{n}[(unsigned long)&(({ctype} *)0)->{member} == {off} ? 1 : -1];')
    with tempfile.TemporaryDirectory(dir=ROOT / 'build') as scratch:
        src = Path(scratch) / 'layout.c'
        src.write_text('\n'.join(lines) + '\n')
        pre = subprocess.run(rombuild.CPP + ['-P', '-nostdinc', '-undef', '-I', 'include', '-iquote', '.', str(src)],
                             cwd=ROOT, capture_output=True, text=True)
        if pre.returncode:
            return header, len(checks), [], 'preprocessor: ' + pre.stderr.strip().splitlines()[0], ()
        cc = subprocess.run([rombuild.AGBCC, *rombuild.CFLAGS, '-o', '/dev/null'], input=pre.stdout,
                            cwd=ROOT, capture_output=True, text=True)
    failed = [checks[m[2]] for m in NEGATIVE.finditer(cc.stderr)]
    other = [line for line in cc.stderr.splitlines() if 'error' in line and 'is negative' not in line]
    if other and not failed:
        return header, len(checks), [], 'agbcc: ' + other[0], ()
    return header, len(checks), failed, None, [t for t, _, _ in found]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('-j', '--jobs', type=int, default=4)
    parser.add_argument('--verbose', action='store_true')
    args = parser.parse_args()
    objects = sorted(p for p in TYPES.rglob('*.o') if p.stem not in ('global', 'debug'))
    if not objects:
        sys.exit('No header objects: run python3 port/agent/gametypes.py first')
    total = headers = 0
    differences, skipped, records = [], [], set()
    with ThreadPoolExecutor(args.jobs) as pool:
        for header, checks, failed, problem, types in pool.map(lambda o: check(o, args.verbose), objects):
            records.update(types)
            if problem:
                skipped.append((header, problem))
                continue
            headers += 1
            total += checks
            differences += [(header, f) for f in failed]
    for header, f in differences:
        print(f'DIFFERS {header}: {f}')
    for header, problem in skipped:
        if args.verbose or 'no original header' not in problem:
            print(f'skipped {header}: {problem}')
    print(f'{total} size and offset checks of {len(records)} records in {headers} headers: {len(differences)} differ '
          f'({len(skipped)} headers skipped)')
    return 1 if differences else 0


if __name__ == '__main__':
    sys.exit(main())
