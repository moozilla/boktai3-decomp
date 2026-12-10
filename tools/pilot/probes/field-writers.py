#!/usr/bin/env python3
"""field-writers.py DIS OFFSET [-v]: list stores that may write a struct field at OFFSET (> 0x7F).

DIS is `arm-none-eabi-objdump -d -M force-thumb build/boktai3.elf` output. For each literal-pool
load of OFFSET (ldr rX, [pc] whose comment shows the value) it follows rX for the next 12
instructions: a store `str*/strb/strh ..., [.., rX]` or an `adds rA, rX` / `adds rA, rB, rX`
whose result is then a store base is reported as WRITE; other uses are counted as reads (-v
prints them too). A static screen, not a proof: accesses through another base (a pointer to a
neighboring member, or OFFSET built by arithmetic) are not seen.
"""
import re
import sys

dis, off = sys.argv[1], int(sys.argv[2], 0)
lines = open(dis).read().splitlines()
lit = set()
for l in lines:
    m = re.match(r'\s*([0-9a-f]+):\s+([0-9a-f]{8})\s+\.word\s+0x([0-9a-f]+)', l)
    if m and int(m.group(3), 16) == off:
        lit.add(int(m.group(1), 16))
fn = None
ins = re.compile(r'\s*([0-9a-f]+):\s+[0-9a-f ]+\t(\S+)\s*(.*)')
reads = writes = 0
for i, l in enumerate(lines):
    m = re.match(r'([0-9a-f]+) <(.+)>:', l)
    if m:
        fn = m.group(2)
        continue
    m = ins.match(l)
    if not m or not m.group(2).startswith('ldr'):
        continue
    a = re.search(r'@\s*\(?([0-9a-f]+)', m.group(3))
    if 'pc' not in m.group(3) or not a or int(a.group(1), 16) not in lit:
        continue
    regs = {m.group(3).split(',')[0].strip()}
    kind = 'read'
    for l2 in lines[i + 1:i + 13]:
        m2 = ins.match(l2)
        if not m2:
            continue
        op, args = m2.group(2), m2.group(3)
        ops = [x.strip(' []') for x in args.split('@')[0].split(',')]
        if op.startswith('add') and any(r in ops[1:] for r in regs):
            regs.add(ops[0])
            continue
        if op.startswith('str') and any(r in ops[1:] for r in regs):
            kind = 'WRITE ' + op + ' ' + args.split('@')[0]
            break
        if op.startswith(('ldr', 'mov')) and ops and ops[0] in regs and not any(r in ops[1:] for r in regs):
            regs.discard(ops[0])
        if not regs:
            break
    if kind == 'read':
        reads += 1
    else:
        writes += 1
    if kind != 'read' or '-v' in sys.argv:
        print(f'{m.group(1)} {fn} {kind}')
print(f'# offset {off:#x}: {len(lit)} literals, {reads} read sites, {writes} write sites', file=sys.stderr)
