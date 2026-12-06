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

Every scalar store through such a pointer whose address is in the BIOS region
(below 00004000) goes to SINK instead: the GBA drops it, and the port's BIOS
open-bus window (core/memory.c) must keep the latch word (m4aSoundInit and
ProximityVolume_TranslateBounds store through NULL-based pointers).
"""
import re

NATURAL = {'i16': 2, 'i32': 4, 'i64': 4, 'ptr': 4, 'float': 4, 'double': 4}
SCALAR = {'i8', *NATURAL}
# Where stores into the BIOS region go (dropped): unmapped on the GBA, above the port's
# wasm stack and data, never read.
SINK = 0x01FFFF00
NAME = r'%[-\w.$"]+'
LOAD = re.compile(r'^(\s+)(' + NAME + r') = load (volatile )?(\S+), ptr (' + NAME + r'), align (\d+)(.*)$')
STORE = re.compile(r'^(\s+)store (volatile )?(\S+) (.*), ptr (' + NAME + r'), align (\d+)(.*)$')
ALLOCA = re.compile(r'^\s+(' + NAME + r') = alloca ')
DERIVED = re.compile(r'^\s+(' + NAME + r') = (?:getelementptr(?: inbounds| nuw| nusw)* [^,]+, ptr|bitcast ptr|addrspacecast ptr) (' + NAME + r')\b')
DECLARE = 'declare ptr @llvm.ptrmask.p0.i32(ptr, i32)'


DEFINE = re.compile(r'^define [^@]*@("?[-\w.$]+"?)\(')
SCAN_DECLARE = 'declare void @port_wild_access(ptr, i32)'


# CPU open bus (port/core/memory.c port_open_bus_load): the load sites known to read an
# address no GBA device answers, keyed by the wild-scan site (unit, function, ordinal;
# port/build_game.py --wild-scan, tools/portcov/diagnostics/wild_scan.mjs), with the IR
# type and the ROM address of the original load instruction (the value is the opcode
# at that address + 4, read from the ROM at run time). A site whose IR type no longer
# matches stops the build: the unit changed and the ordinal must be found again.
OPEN_BUS = {
    # Anim_SetSequence on NULL animation data: the frame command at 0000E55E + 2n
    # (b29 poll 1951, ordinary play); ROM probe 08220D02 measured 4008.
    ('src/engine/video/anim/Anim_SetSequence.c', 'DisplaySequence_ReadCommand', 1): ('i16', 0x08220D00),
    # The same through Vanargand_UpdatePartAnimation's inlined DisplaySequence_StepSprite:
    # the three reads of *command (frame, horizontal and vertical flip) and the next
    # command's weight (bank0085-dream-strike poll 15945, ordinary play).
    ('src/bosses/vanargand/Vanargand_UpdatePartAnimation.c', 'DisplaySequence_StepSprite', 3): ('i16', 0x081A7326),
    ('src/bosses/vanargand/Vanargand_UpdatePartAnimation.c', 'DisplaySequence_StepSprite', 6): ('i16', 0x081A7332),
    ('src/bosses/vanargand/Vanargand_UpdatePartAnimation.c', 'DisplaySequence_StepSprite', 12): ('i16', 0x081A735E),
    ('src/bosses/vanargand/Vanargand_UpdatePartAnimation.c', 'DisplaySequence_ReadCommand', 1): ('i16', 0x081A73F2),
    # BgGfx_LoadTilemap with a layer whose map and metatile pointers are the BIOS latch word
    # E55EC002 (staged-effect-object-destroys poll 2199): the map read and the four metatile
    # reads of the full redraw (ROM 08216C4A..08216C80; the window the ROM writes at
    # 02037000 holds 1960/1960 and 18E0/3701, the opcodes at those loads + 4).
    ('src/engine/video/background_tilemap.c', 'BgGfx_LoadTilemap', 83): ('i16', 0x08216C4A),
    ('src/engine/video/background_tilemap.c', 'BgGfx_LoadTilemap', 84): ('i16', 0x08216C5E),
    ('src/engine/video/background_tilemap.c', 'BgGfx_LoadTilemap', 86): ('i16', 0x08216C68),
    ('src/engine/video/background_tilemap.c', 'BgGfx_LoadTilemap', 88): ('i16', 0x08216C76),
    ('src/engine/video/background_tilemap.c', 'BgGfx_LoadTilemap', 90): ('i16', 0x08216C80),
    # A floor-trap query with no trap pool (gTileTriggerManager NULL, staged-scene-queries
    # poll 1519): the pool's slot pointer is the latch word; its key and trigger flags.
    ('src/objects/floor_traps.c', 'FloorTrapPool_FindByName', 3): ('i32', 0x0810822E),
    ('src/objects/floor_traps.c', 'FloorTrapPool_IsReadyFromScript', 1): ('i16', 0x081082C2),
}
OPEN_BUS_DECLARE = 'declare i32 @port_open_bus_load(ptr, i32, i32)'
WIDTH = {'i8': 1, 'i16': 2, 'i32': 4, 'ptr': 4}


def open_bus_load(indent, dest, ty, pointer, site, n, key):
    want, rom = site
    if ty != want:
        raise SystemExit(f'align.py OPEN_BUS {key}: the load is {ty}, the table says {want}')
    call = f'{indent}%gba.bus.{n} = call i32 @port_open_bus_load(ptr {pointer}, i32 {rom}, i32 {WIDTH[ty]})'
    if ty == 'i32':
        return call.replace(f'%gba.bus.{n} =', f'{dest} =')
    if ty == 'ptr':
        return f'{call}\n{indent}{dest} = inttoptr i32 %gba.bus.{n} to ptr'
    return f'{call}\n{indent}{dest} = trunc i32 %gba.bus.{n} to {ty}'


def gba_align(text, sites=None, unit=''):
    """Return (text, count of masked accesses). With a `sites` list (the wild-access scan
    build, port/build_game.py --wild-scan), each masked access first calls
    port_wild_access(pointer, site) (port/game/wild.c) and appends (unit, function, ordinal,
    'load'/'store', type) to `sites`; the site id is its index there."""
    out, local, count, function, ordinal = [], set(), 0, '', 0

    def scan(indent, pointer, kind, ty):
        nonlocal ordinal
        ordinal += 1
        if sites is None:
            return
        log2 = {'i16': 1, 'i32': 2, 'i64': 2, 'ptr': 2, 'float': 2, 'double': 2}.get(ty, 0)
        out.append(f'{indent}call void @port_wild_access(ptr {pointer}, i32 {len(sites) | log2 << 28})')
        sites.append((unit, function, ordinal, kind, ty))

    for line in text.split('\n'):
        if line.startswith('define '):
            local = set()
            m = DEFINE.match(line)
            function, ordinal = (m[1].strip('"') if m else '?'), 0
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
            if pointer not in local:
                scan(indent, pointer, 'load', ty)
                site = OPEN_BUS.get((unit, function, ordinal))
                if site:
                    count += 1
                    out.append(open_bus_load(indent, dest, ty, pointer, site, count, (unit, function, ordinal)))
                    continue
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
            if pointer not in local:
                scan(indent, pointer, 'store', ty)
            if pointer not in local and ty in SCALAR:
                # The BIOS is read-only: a store below 00004000 goes to the sink, so the
                # open-bus window keeps the latch word (core/memory.c).
                count += 1
                n = count
                out.append(f'{indent}%gba.addr.{n} = ptrtoint ptr {pointer} to i32')
                out.append(f'{indent}%gba.bios.{n} = icmp ult i32 %gba.addr.{n}, 16384')
                out.append(f'{indent}%gba.store.{n} = select i1 %gba.bios.{n}, ptr inttoptr (i32 {SINK} to ptr), ptr {pointer}')
                target = f'%gba.store.{n}'
                if size and int(align) >= size:
                    target = f'%gba.align.{n}'
                    out.append(f'{indent}{target} = call ptr @llvm.ptrmask.p0.i32(ptr %gba.store.{n}, i32 {-size})')
                out.append(f'{indent}store {volatile or ""}{ty} {value}, ptr {target}, align {align}{rest}')
                continue
        out.append(line)
    text = '\n'.join(out)
    if count and DECLARE not in text:
        text += '\n' + DECLARE + '\n'
    if '@port_open_bus_load(' in text and OPEN_BUS_DECLARE not in text:
        text += OPEN_BUS_DECLARE + '\n'
    if sites is not None and '@port_wild_access(' in text and SCAN_DECLARE not in text:
        text += SCAN_DECLARE + '\n'
    return text, count
