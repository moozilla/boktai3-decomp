"""GBA access alignment for game IR (port/build_game.py, stage 2).

The ARM7 drives a halfword access at A & ~1 and a word access at A & ~3: a store
through a misaligned pointer lands on the aligned address, and wasm would store
the bytes at A itself. Misaligned pointers come from wild values (a Crow's route
pointer FFFFFFFF reaching ProximityVolume_TranslateBounds); at the top of the
address space wasm's unaligned access also crosses 4 GiB and traps.

Every load and store of a naturally aligned 2-, 4- or 8-byte value through a
pointer that is not a local (alloca-derived) gets `llvm.ptrmask` with the GBA's
mask, so it touches the bytes the GBA touches. Loads read the aligned value
without the ARM's rotation of a misaligned LDR/LDRH (approximate). Accesses the C
declares unaligned (packed members, align 1) are left alone. InstCombine drops
the mask where it can prove the alignment.
"""
import re

NATURAL = {'i16': 2, 'i32': 4, 'i64': 4, 'ptr': 4, 'float': 4, 'double': 4}
NAME = r'%[-\w.$"]+'
LOAD = re.compile(r'^(\s+)(' + NAME + r') = load (volatile )?(\S+), ptr (' + NAME + r'), align (\d+)(.*)$')
STORE = re.compile(r'^(\s+)store (volatile )?(\S+) (.*), ptr (' + NAME + r'), align (\d+)(.*)$')
ALLOCA = re.compile(r'^\s+(' + NAME + r') = alloca ')
DERIVED = re.compile(r'^\s+(' + NAME + r') = (?:getelementptr(?: inbounds| nuw| nusw)* [^,]+, ptr|bitcast ptr|addrspacecast ptr) (' + NAME + r')\b')
DECLARE = 'declare ptr @llvm.ptrmask.p0.i32(ptr, i32)'


def gba_align(text):
    """Return (text, count of masked accesses)."""
    out, local, count = [], set(), 0
    for line in text.split('\n'):
        if line.startswith('define '):
            local = set()
        m = ALLOCA.match(line)
        if m:
            local.add(m[1])
        m = DERIVED.match(line)
        if m and m[2] in local:
            local.add(m[1])
        m = LOAD.match(line)
        if m:
            indent, dest, volatile, ty, pointer, align, rest = m.groups()
            size = NATURAL.get(ty)
            if size and pointer not in local and int(align) >= size:
                count += 1
                masked = f'%gba.align.{count}'
                out.append(f'{indent}{masked} = call ptr @llvm.ptrmask.p0.i32(ptr {pointer}, i32 {-size})')
                out.append(f'{indent}{dest} = load {volatile or ""}{ty}, ptr {masked}, align {align}{rest}')
                continue
        m = STORE.match(line)
        if m:
            indent, volatile, ty, value, pointer, align, rest = m.groups()
            size = NATURAL.get(ty)
            if size and pointer not in local and int(align) >= size:
                count += 1
                masked = f'%gba.align.{count}'
                out.append(f'{indent}{masked} = call ptr @llvm.ptrmask.p0.i32(ptr {pointer}, i32 {-size})')
                out.append(f'{indent}store {volatile or ""}{ty} {value}, ptr {masked}, align {align}{rest}')
                continue
        out.append(line)
    text = '\n'.join(out)
    if count and DECLARE not in text:
        text += '\n' + DECLARE + '\n'
    return text, count
