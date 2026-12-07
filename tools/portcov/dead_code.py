"""Reviewed dead-code groups: functions the ROM never runs although the port has entered them.

The frontier's per-function rule ("never called": no inbound branch, no pointer word, no known
creator) cannot see a group that only calls itself. Each group here names its functions and the
data tables that hold their pointers; `proven()` checks the claim against the ROM every time the
ledger is written, and fails loudly if it no longer holds:

* every `bl`/`b` and every code address load in `gen/code.s` that targets a group function sits
  inside a group function;
* every four-byte word in the ROM, at any byte offset, equal to a group function's address (with
  or without the Thumb bit) lies inside a group function's body (its literal pool) or inside one
  of the group's tables;
* every word in the ROM equal to an address inside a group table lies inside a group function,
  and no code address load names one from outside the group.

A group passes only as a whole, so a live caller anywhere makes the whole group fail the check.

Beside the reviewed groups, `unreachable()` computes the static closure: every function that no
root of the reference graph in tools/portcov/reach.py reaches (the entry, the RAM overlays, and
every function a data word anywhere in the ROM points at), once the groups below are removed and
the script command rows that no instruction of the script image selects (`unused_script_rows()`)
no longer count as roots. It is recomputed from the ROM, `gen/code.s` and the script image on every
ledger build; docs/BUGS.md describes the rules.

A group may also name guarded call sites: callers outside the group whose calls into it sit behind
a condition that a reviewed argument (docs/BUGS.md) shows never holds. The check then allows
exactly the listed number of references from each named caller and no other; the argument itself
is the review, so every guarded group cites its BUGS.md entry.

    build/venv/bin/python tools/portcov/dead_code.py      # print the groups and their proofs
"""
from pathlib import Path
import re
import struct
import sys

ROM = 0x08000000

# name: (functions, tables as (start, end) ROM ranges, note[, {guarded caller: reference count}
#        [, data check: a function of CHECKS, run on the ROM, that returns the failures]])
GROUPS = {
    'scene particle pool': (
        ('LinearMote_CreateDefaultMode', 'LinearMote_CreateWithMode', 'LinearMote_Create',
         'SceneMovingParticle_AllocateEntry', 'LinearMote_UpdateAlternatingFrame', 'LinearMote_UpdateMotion',
         'LinearMote_Remove', 'ScriptedColliderPool_RunIdleHook', 'ParticleEffectPool_GetOrCreate',
         'ParticleEffectPool_Init', 'ParticleEffectPool_Update', 'ParticleEffectPool_DestroyTask'),
        ((0x08610808, 0x08610814),),
        'The two LinearMote_Create wrappers have no caller; the pool and its slot callbacks (the '
        'three-word table at 08610808) are reached only from LinearMote_Create. docs/BUGS.md D-entry.'),
    'RTC retry wait': (
        ('Clock_WaitCycles',),
        (),
        'Each caller retries an SIIRTC call up to five times and waits only after a failure. Every '
        'call follows Clock_BeginRtcAccess, whose Rtc_Initialize clears the software lock '
        'gRtcProtected, and the Rtc_* routines return 0 only when that lock is held, so the first '
        'try always succeeds and the wait never runs. docs/BUGS.md D5.',
        {'Clock_CheckRtcDate': 1, 'Clock_WriteDateTime': 1, 'Clock_ReadValidatedRtcDateTime': 1}),
    'status panel account selection': (
        ('StatusPanel_BeginAccountSelection', 'StatusPanel_BeginSelection', 'StatusPanel_BeginDetail',
         'StatusPanel_BeginAnimatedTransition', 'StatusPanel_ResetSelectionAnimations',
         'StatusPanel_DrawProjectedBalance', 'StatusPanel_UpdateGaugePosition', 'StatusPanel_GetDirectionAxis',
         'PauseMenu_RefreshPriceDigits', 'PauseMenu_UpdateQuantityInput', 'MenuPrompt_RampDisplay',
         'MenuPrompt_UpdateChoice', 'MenuPrompt_FadeChoice', 'MenuPrompt_UpdateDetail',
         'MenuPrompt_FinishDelayedChoice', 'Hud_UpdateFirstPostScriptWait'),
        (),
        'StatusPanel_BeginAccountSelection has no caller and no pointer word; the quantity-input, '
        'detail and prompt callbacks below it are installed only from inside the group. '
        'docs/BUGS.md D7.'),
    'item action kinds 10-14': (
        ('PauseMenu_BeginVitalRatioExchange', 'PauseDisplay_BeginRandomTransition',
         'PauseMenu_BeginTypeThirteenItemUse', 'PauseMenu_BeginTypeFourteenItemUse',
         'PlayerStatusPanel_RestoreStats', 'PauseMenu_RequestSecondaryEffectMode',
         'PauseMenu_ClearItemSlotValues', 'PauseMenu_ClearEquippedItemState',
         'SceneMenuPanel_FinishResultMotion', 'MenuTransition_AnimateMetersToTarget',
         'MenuTransition_UpdateWidgetFlicker', 'SceneHud_AnimateActionResult', 'SceneHud_TickActionResult',
         'SceneHud_RefillActionStatB', 'SceneHud_FinishStatBRefill', 'SceneMenuPanel_AdvanceAfterMotion',
         'SceneHud_ShowActionResultText', 'MotionSequence_AdvanceAfterDelay', 'SceneHud_UpdateTimedMessage',
         'Presentation_ApplyIndexedGraphicData',
         'HealthBurstEffect_Create', 'HealthBurstEffect_Init', 'HealthBurstEffect_InitCollider',
         'HealthBurstEffect_InitParticlePool', 'HealthBurstEffect_InitSprites', 'HealthBurstEffect_InitIcon',
         'SceneEffectGroup_Remove', 'HealthBurstEffect_OnUpdate', 'HealthBurstEffect_UpdateIconApproach',
         'HealthBurstEffect_UpdateIconShake', 'HealthBurstEffect_UpdateShockwave',
         'HealthBurstEffect_UpdateBursts', 'HealthBurstEffect_UpdateBurstSprites',
         'HealthBurstEffect_StartBurst', 'HealthBurstEffect_UpdateFadeOut', 'FlickerParticle_UpdatePool',
         'FlickerParticle_StartSecondaryBurst', 'FlickerParticle_UpdateSecondaryMotion'),
        # Entries 10 and 12-14 of the item-effect table at 08611BF0 (one word per action kind),
        # which PauseMenu_ApplyItemSlot indexes from its base by the item's kind.
        ((0x08611C18, 0x08611C1C), (0x08611C20, 0x08611C2C)),
        'SceneHud_DispatchSelectedAction and PauseMenu_ApplyItemSlot select these by the item '
        'definition\'s action kind (gUnk_08E61280 +2); no id a bag can hold has kind 10-14, and '
        'the Health burst is created only when the kind-12 request is set. docs/BUGS.md D8.',
        {'SceneHud_DispatchSelectedAction': 4, 'SceneHud_FinishPageExit': 1}),
    'collection book page refresh': (
        ('CollectionBook_RefreshPage',),
        (),
        'CollectionBook_UpdateMenu calls it only when its page-changed flag (r8) is nonzero, and r8 is '
        'set to 0 in the prologue and never written again before the epilogue. docs/BUGS.md D11.',
        {'CollectionBook_UpdateMenu': 1}, 'collection_book_page_flag'),
    # Its 25 data windows equal to UpdateForcedDirection's address lie in PCM sample bodies (21)
    # and terrain LZ77 streams (4), which the resource rule excludes (resource_rules()).
    'cell gate forced and conditional updates': (
        ('PassageBarrier_UpdateForcedDirection', 'PassageBarrier_UpdateConditionalBarrier',
         'PassageBarrier_TestForcedPassage', 'PassageBarrier_ClampPlayerEdge', 'PassageBarrier_TestTraversalMode'),
        (),
        'PassageBarrier_InitializeFromScript installs UpdatePassageBarrier when bit 0 of the gate\'s '
        '`-t` value is set (default 9) and these only otherwise; every cell gate the scripts place '
        '(`chara 71BA`) takes `-t` from its procedure\'s argument, and every call passes 17 or 9. '
        'docs/BUGS.md D12.',
        {'PassageBarrier_InitializeFromScript': 2}, 'cell_gate_flags'),
}

# Groups whose data check passes but whose functions' addresses also occur as four-byte words in
# data the resource rule does not exclude. They are checked and printed, never counted; one becomes
# a group when a rule that a tool can check shows those words are not read as code pointers.
CANDIDATES = {}

BRANCH = re.compile(r'^\s*(?:blx?|b(?:eq|ne|cs|cc|hs|lo|mi|pl|vs|vc|hi|ls|ge|lt|gt|le|al)?)\s+(\w+)(?:\s|$)')
POOL = re.compile(r'^\s*ldr\s+\w+,\s*_([0-9A-F]{8})\s+@ =')
LITERAL = re.compile(r'@ =(0x[0-9A-Fa-f]+|\w+)')


def _bodies(functions):
    """Each function's [start, end) in ROM: to the next function symbol."""
    starts = sorted(a for a in functions if ROM <= a < 0x0A000000)
    return {a: (a, b) for a, b in zip(starts, starts[1:] + [starts[-1] + 4])}


def _words(rom, value):
    needle, hits, i = struct.pack('<I', value), [], -1
    while (i := rom.find(needle, i + 1)) >= 0:
        hits.append(ROM + i)
    return hits


def function_lines(name, path=Path('gen/code.s')):
    """The instruction lines of one function in the generated disassembly."""
    lines, inside = [], False
    for line in path.read_text().splitlines():
        if re.match(r'\s*(?:thumb|arm|non_word_aligned_thumb)_func_start\s', line):
            if inside:
                break
            inside = line.split()[-1] == name
        elif inside and line.startswith('\t') and not line.strip().startswith('.'):
            lines.append(line.strip())
    return lines


def option_values(rom, key, option):
    """(values, failures): every value the `option` keyword of `chara KEY` / `command KEY` takes in
    the script image. A constant counts as itself, a missing option as None, and `argN` as the
    N-th argument of every call of the holding procedure, each of which must be a constant; the
    procedure's id may appear nowhere else in the image (no `-p`, no variable call)."""
    # Procedure slots, and the main block (pid None), whose calls count like any other.
    lines = [(int(label.split()[-1]) if label.startswith('proc') else None, text)
             for label, block in script_blocks(rom) for _, text in block]
    values, failures, holders = [], [], {}
    for pid, text in lines:
        for match in re.finditer(r'(?:^|(?<=\{ )|(?<=; ))cmd_(9906|B745) (0x[0-9a-f]+)([^;}]*)', text):
            if int(match[2], 16) != key:
                continue
            tokens = match[3].split()
            if f'{option}:' not in tokens:
                values.append(None)
                continue
            value = tokens[tokens.index(f'{option}:') + 1]
            if re.fullmatch(r'-?\d+|0x[0-9a-f]+', value):
                values.append(int(value, 0))
            elif re.fullmatch(r'arg\d+', value) and pid is not None:
                holders.setdefault(pid + 1, set()).add(int(value[3:]))   # calls use slot + 1
            else:
                failures.append(f'proc slot {pid}: {text.strip()}')
    for proc, arguments in holders.items():
        for pid, text in lines:
            for call in re.finditer(rf'\bproc_{proc} ([^;}}]*)', text):
                tokens = call[1].split()
                for n in arguments:
                    token = tokens[n - 1] if n <= len(tokens) else '<end>'
                    if re.fullmatch(r'-?\d+|0x[0-9a-f]+', token):
                        values.append(int(token, 0))
                    else:
                        failures.append(f'slot {pid} passes {token} as arg{n} of proc_{proc}')
            rest = re.sub(rf'\bproc_{proc}\b', '', text)
            if re.search(rf'(?<![\w#]){proc}(?!\w)|(?<!\w){proc:#x}(?!\w)', rest):
                failures.append(f'procedure {proc} named outside a call in slot {pid}: {text.strip()}')
    return values, failures


def _cell_gate_flags(rom):
    values, failures = option_values(rom, 0x71BA, 't')
    if not values:
        failures.append('no cell gate found in the script image')
    failures += [f'cell gate with -t {v}' for v in values if v is not None and not v & 1]
    return failures


def _collection_book_page_flag(rom, path=Path('gen/code.s')):
    lines = function_lines('CollectionBook_UpdateMenu', path)
    failures = []
    writes = [i for i, line in enumerate(lines) if re.match(r'\w+\s+r8,', line)]
    for i in writes:
        source = lines[i].split(',')[1].strip()
        if lines[i - 1] not in (f'movs {source}, #0', f'pop {{{source}}}'):
            failures.append(f'r8 written by {lines[i]} after {lines[i - 1]}')
        if lines[i - 1].startswith('pop') and not any(line.startswith('pop') and 'pc' in line or line.startswith('bx')
                                                       for line in lines[i + 1:i + 4]):
            failures.append(f'r8 restored before the end: {lines[i]}')
    calls = [i for i, line in enumerate(lines) if line == 'bl CollectionBook_RefreshPage']
    for i in calls:
        if lines[i - 4:i - 1] != ['mov r5, r8', 'cmp r5, #0', lines[i - 2]] or not lines[i - 2].startswith('beq'):
            failures.append(f'RefreshPage call not behind r8: {lines[i - 4:i]}')
    if len(calls) != 1 or len(writes) != 2:
        failures.append(f'{len(calls)} calls and {len(writes)} writes of r8, expected 1 and 2')
    return failures


CHECKS = {'cell_gate_flags': _cell_gate_flags, 'collection_book_page_flag': _collection_book_page_flag}


def check(functions, names, code, rom, candidates=None, excluded=()):
    """Yield (group, addresses, failures) for every group. A pointer word wholly inside an
    `excluded` (start, end, ...) range of the resource rule is not a reference."""
    spans_excluded = sorted((s, e) for s, e, *_ in excluded)

    def resource(location):
        import bisect
        i = bisect.bisect_right(spans_excluded, (location, 1 << 40)) - 1
        return i >= 0 and spans_excluded[i][0] <= location and location + 4 <= spans_excluded[i][1]

    by_name = {f.name: a for a, f in functions.items()}
    bodies = _bodies(functions)
    for group, (members, tables, _, *rest) in {**GROUPS, **(candidates or {})}.items():
        guards = rest[0] if rest else {}
        failures = [f'unknown function {n}' for n in members + tuple(guards) if n not in by_name]
        if len(rest) > 1:
            failures += [f'data check {rest[1]}: {f}' for f in CHECKS[rest[1]](rom)]
        guarded = {by_name[n]: count for n, count in guards.items() if n in by_name}
        seen = dict.fromkeys(guarded, 0)
        pools = set()
        addresses = {by_name[n] for n in members if n in by_name}
        spans = [bodies[a] for a in addresses] + list(tables)

        def inside(location):
            return any(start <= location < end for start, end in spans)

        def in_group_code(location):
            return any(bodies[a][0] <= location < bodies[a][1] for a in addresses)

        for caller, lines in code.items():
            for line in lines:
                target = None
                if match := BRANCH.match(line):
                    target = names.get(match[1])
                elif match := LITERAL.search(line):
                    label = match[1]
                    target = int(label, 16) if label.startswith('0x') else names.get(label)
                if target is None:
                    continue
                hit = target & ~1 in addresses or any(s <= target < e for s, e in tables)
                if hit and caller in guarded:
                    seen[caller] += 1
                    if pool := POOL.search(line):     # the reviewed load's literal pool word
                        pools.add(int(pool[1], 16))
                elif hit and caller not in addresses:
                    failures.append(f'{caller:08X} {functions[caller].name if caller in functions else ""}: {line.strip()}')
        failures += [f'{functions[c].name}: {n} references into the group, {guarded[c]} reviewed'
                     for c, n in seen.items() if n != guarded[c]]
        for address in sorted(addresses):
            for value in (address, address | 1):
                failures += [f'pointer word to {functions[address].name} at {w:08X}'
                             for w in _words(rom, value) if not inside(w) and w not in pools and not resource(w)]
        for start, end in tables:
            for value in range(start, end):
                failures += [f'pointer word to table {value:08X} at {w:08X}'
                             for w in _words(rom, value) if not in_group_code(w)]
        yield group, addresses, failures


# The script VM's command tables: the built-in and engine tables of {u32 command id, handler}
# (Script_RegisterBuiltinCommands, Script_RegisterEngineCommands; the only two
# Script_RegisterCommandTable calls), and the registry of {u32 key, callback} that `chara` and
# `command` search by key (Script_GetActorFactory, its only reader), ending at a null callback.
COMMAND_TABLES = ((0x0861418C, 6), (0x08E8791C, 8))
REGISTRY = 0x08603300
CHARA, COMMAND = 0x9906, 0xB745


def main_block(gcx, image):
    """(start, end) file offsets of the payload of the image's main block, which Script_RunMainBlock runs:
    Script_LoadScript sets mainBlock = body + body size + 8 (body = the section's size word)."""
    packet = image.body - 4 + image.body_size + 8
    start, n = gcx.length(image.rom, packet)
    return start, start + n


def script_blocks(rom):
    """[(label, [(depth, text)])]: every procedure of the script image and its main block,
    disassembled with every instruction printed as cmd_ID."""
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'assets'))
    import gcx
    image = gcx.Image(rom)
    with gcx._lock:
        saved, gcx.COMMANDS = gcx.COMMANDS, {}     # every instruction prints as cmd_ID
        try:
            blocks = [(f'proc slot {pid}', gcx.disassemble(image, pid)) for pid in range(len(image.procs))]
            blocks.append(('main block', gcx.instructions(rom, *main_block(gcx, image))))
        finally:
            gcx.COMMANDS = saved
    return blocks


def script_usage(rom):
    """(command ids, registry keys, problems) used by the compiled script image (tools/assets/gcx.py).

    Every instruction of every procedure and of the main block (Script_RunMainBlock), nested
    blocks included, is decoded; a `chara` or `command` whose key operand is not a constant is a
    problem (it could name any key)."""
    commands, keys, problems = set(), set(), []
    # An instruction starts a line or an operand block ({ a; b }), possibly inside an expression.
    instruction = re.compile(r'(?:^|(?<=\{ )|(?<=; ))cmd_([0-9A-F]{4})(?: ([^\s;}]+))?')
    for label, lines in script_blocks(rom):
        for _, text in lines:
            for match in instruction.finditer(text):
                cid = int(match[1], 16)
                commands.add(cid)
                if cid in (CHARA, COMMAND):
                    key = match[2] or ''
                    if re.fullmatch(r'0x[0-9a-f]+|\d+', key):
                        keys.add(int(key, 0))
                    else:
                        problems.append(f'{label}: {text.strip()}')
    return commands, keys, problems


def registry_rows(rom):
    """[(row address, key, callback)] of the script command registry."""
    rows, address = [], REGISTRY
    while True:
        key, callback = struct.unpack_from('<II', rom, address - ROM)
        if not callback:
            return rows
        rows.append((address, key, callback))
        address += 8


def unused_script_rows(rom):
    """[(start, end, reason)] of command-table and registry rows no script instruction can select.

    Raises if a `chara` or `command` key is not a constant (then any row could be selected)."""
    commands, keys, problems = script_usage(rom)
    if problems:
        raise SystemExit('dead_code.py: script keys that are not constants:\n  ' + '\n  '.join(problems[:20]))
    dead = []
    for base, count in COMMAND_TABLES:
        for row in range(base, base + 8 * count, 8):
            cid, = struct.unpack_from('<I', rom, row - ROM)
            if cid not in commands:
                dead.append((row, row + 8, f'command {cid:04X} unused'))
    dead += [(row, row + 8, f'registry key {key:04X} unused') for row, key, _ in registry_rows(rom) if key not in keys]
    return dead


def unreachable(functions, rom, dead, graph=None, resources=None):
    """Functions no root reaches (tools/portcov/reach.py) once the proven groups `dead` are removed,
    the script rows no instruction selects are not counted as roots, and the resource rule
    (`resource_rules()`) is applied: words wholly inside PCM sample bodies and terrain LZ77 streams
    are not pointers, and the decompressed output of every LZ77 archive entry is data."""
    import reach
    graph = graph or reach.Graph(functions, rom_path=None, rom=rom)
    excluded, blobs, failures = resources if resources is not None else resource_rules(rom)
    if failures:
        raise SystemExit('dead_code.py: the resource rule no longer holds:\n  ' + '\n  '.join(failures[:20]))
    graph.apply_resources(excluded, blobs)
    rows = [(start, end) for start, end, _ in unused_script_rows(rom)]
    live = graph.search(graph.roots(rows) - dead, dead)
    return {a for a in functions if graph.owner(a) == a and a not in live} - dead


# --- Resource rule (notes/audit-reach_2026-12-07.md, D12) ----------------------------------------
#
# A four-byte window counts as a possible pointer everywhere in the ROM, which keeps a function
# alive when its address happens to occur inside sound samples or compressed data. Two kinds of
# bytes are excluded, each only when all four bytes of the window lie inside:
#
# * the body of a DirectSound sample that tools/m4a.py enumerates from the song table (wave
#   header + 16 to + 16 + size): the m4a mixer (SoundMainRAM) reads it as signed 8-bit PCM;
# * the compressed stream of an entry of the terrain archive (type AE6C): its only reader is
#   Terrain_LoadHP, which hands the entry to Terrain_UnpackHPResource; that returns it as is only
#   when it starts with "HP" and otherwise LZ77-decompresses it to EWRAM and uses the copy. Every
#   AE6C entry is a valid LZ77 stream (so never "HP"), and the type and archive key occur only in
#   ScriptProc_Start and Terrain_LoadHP.
#
# Checked here on every build: the entries decode, nothing else names the type or archive key,
# the reader calls are as described, and no aligned word anywhere in the ROM points into an
# excluded body (the bytes are reached only through the sample header or the archive lookup).
# The map archive (C091) is not excluded: some of its readers hand the entry to Bg_SetupLayers
# without decompressing (see the note). The decompressed output of every LZ77 archive entry (all
# types) is scanned as data instead: a word there equal to a function start is a root.

TERRAIN_TYPE, TERRAIN_KEY = 0xAE6C, 0xAF05
POINTER_MAPS = (Path('symbols/pointers.txt'), Path('gen/pointers.txt'))


def sample_bodies(rom):
    """[(start, end)] of every DirectSound sample body tools/m4a.py enumerates."""
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
    import m4a
    bodies = []
    for header, end in sorted(m4a.walk(rom).samples.items()):
        if end == header + 16:
            continue    # a 4-bit programmable wave: 16 bytes, no header
        size, = struct.unpack_from('<I', rom, header + 12 - ROM)
        bodies.append((header + 16, header + 16 + size))
    return bodies


def lz77_entries(rom):
    """[(type, hash, address, size, decompressed or None, compressed length)] of every archive
    entry that starts with the LZ77 tag."""
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'assets'))
    import archive
    import lz77
    out = []
    for _, kind, _, entries in archive.archives(rom):
        for name, address, size in entries:
            if rom[address - ROM] == 0x10:
                result = lz77.decompress(rom, address - ROM)
                data, used = result if result else (None, 0)
                out.append((kind, name, address, size, data, used))
    return out


def _terrain_reader_failures(rom, path=Path('gen/code.s')):
    failures = []
    text = path.read_text() if path.exists() else ''
    owners = {}
    current = None
    for line in text.splitlines():
        if match := re.match(r'^(\w+): @ 0x', line):
            if not line.startswith('_'):
                current = match[1]
        for value, label in ((TERRAIN_TYPE, 'type'), (TERRAIN_KEY, 'key')):
            if re.search(rf'@ =0x0000{value:04X}\b', line):
                owners.setdefault(label, set()).add(current)
    if owners.get('type') != {'ScriptProc_Start', 'Terrain_LoadHP'}:
        failures.append(f'terrain type AE6C loaded by {sorted(owners.get("type", ()))}')
    if owners.get('key') != {'ScriptProc_Start'}:
        failures.append(f'terrain archive key AF05 loaded by {sorted(owners.get("key", ()))}')
    calls = [line for line in function_lines('Terrain_LoadHP', path) if line.startswith('bl ')]
    if calls[:2] != ['bl ScriptProc_Start', 'bl Terrain_UnpackHPResource'] or calls.count('bl ScriptProc_Start') != 1:
        failures.append(f'Terrain_LoadHP calls {calls}')
    if 'bl LZ77UnCompWram' not in function_lines('Terrain_UnpackHPResource', path):
        failures.append('Terrain_UnpackHPResource does not decompress')
    # The archive directory is searched only by Script_LookupArchive, called only by ScriptProc_Start.
    for pattern, expected in ((r'\bScript_LookupArchive\b', {'ScriptProc_Start'}), (r'08614D6C', {'ScriptProc_Start'})):
        callers = {owner for owner, line in _code_refs(text) if re.search(pattern, line)}
        if callers != expected:
            failures.append(f'{pattern} referenced by {sorted(callers)}')
    return failures


def _code_refs(text):
    """(function, line) for every branch or literal line of gen/code.s text, labels excluded."""
    current = None
    for line in text.splitlines():
        if match := re.match(r'^(\w+): @ 0x', line):
            if not line.startswith('_'):
                current = match[1]
            continue
        if line.startswith('\t') and (BRANCH.match(line) or '@ =' in line):
            yield current, line


def resource_rules(rom, path=Path('gen/code.s')):
    """(excluded [(start, end, reason)], blobs [(entry address, decompressed bytes)], failures)."""
    import bisect
    failures = []
    excluded = [(s, e, 'PCM sample body') for s, e in sample_bodies(rom)]
    entries = lz77_entries(rom)
    terrain = [e for e in entries if e[0] == TERRAIN_TYPE]
    if len(terrain) != 528:
        failures.append(f'{len(terrain)} LZ77 terrain entries, expected 528')
    for kind, name, address, size, data, used in terrain:
        if data is None or used > size:
            failures.append(f'terrain entry {name:04X} at {address:08X} is not a whole LZ77 stream')
        else:
            excluded.append((address, address + used, f'terrain entry {name:04X} (LZ77)'))
    failures += _terrain_reader_failures(rom, path)
    # The only BIOS decompression the code uses is LZ77 to WRAM (svc 0x11): no Huffman (0x13), RLE
    # (0x14, 0x15) or VRAM LZ77 (0x12) data can hide pointers that the LZ77 scan below misses.
    other = sorted(set(re.findall(r'\bsvc #(0x1[2-8])\b', path.read_text() if path.exists() else '')))
    if other:
        failures.append(f'BIOS decompression calls {other}: their inputs are not scanned decompressed')
    # No pointer of the project's pointer maps points into an excluded body: its bytes are reached
    # only through the sample header or the archive lookup. The maps are symbols/pointers.txt
    # (words the emulator saw loaded as pointers) and gen/pointers.txt (the relocatable build's
    # pointer scan) outside the script image; inside the image the scan's hits are bytecode, whose
    # real 32-bit operands are decoded and checked instead. (A scan of every aligned word is no
    # use: flag constants such as 0x08808850 in literal pools land in the 3.6 MB by chance.)
    spans = sorted(excluded)

    def into(value):
        i = bisect.bisect_right(spans, (value, 1 << 40)) - 1
        return spans[i][2] if i >= 0 and spans[i][0] < value < spans[i][1] else None

    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'assets'))
    import gcx
    image = (gcx.IMAGE, ROM + main_block(gcx, gcx.Image(rom))[1])     # main_block gives file offsets
    for pointers in POINTER_MAPS:
        if not pointers.exists():
            failures.append(f'{pointers} missing: cannot check pointers into excluded bytes')
            continue
        for line in pointers.read_text().split():
            if not re.fullmatch(r'[0-9A-Fa-f]{8}', line):
                continue
            location = int(line, 16)
            if not ROM <= location < ROM + len(rom) - 3 or image[0] <= location < image[1]:
                continue
            value, = struct.unpack_from('<I', rom, location - ROM)
            if body := into(value):
                failures.append(f'pointer {value:08X} at {location:08X} ({pointers}) points into {body}')
    for label, lines in script_blocks(rom):
        for _, text in lines:
            for token in re.findall(r'\b0x[0-9a-f]{7,8}\b', text):
                if body := into(int(token, 16)):
                    failures.append(f'script constant {token} in {label} points into {body}')
    blobs = [(address, data) for _, _, address, size, data, used in entries if data is not None and used <= size]
    return excluded, blobs, failures


# --- Independent rechecks of the closure (notes/audit-reach_2026-12-07.md) -----------------------
#
# The closure trusts gen/code.s for the instruction edges. Two cheap checks do not:
# `call_audit` decodes the ROM bytes of every live body at every halfword (Thumb) or word (ARM)
# and fails if a branch, call or pc-relative address lands on a dead function; `mode_audit` fails
# if a function's functions.csv mode disagrees with the `// COMPILER:` line of the C file that
# defines it, or if a dead Thumb-labelled function starts with ARM code (the 2026-12-07 audit
# found six ARM RFU functions labelled thumb, whose calls gen/code.s could not show). A third,
# `play_audit`, fails if the game ran a dead function in ordinary play.

ARM_START = ((0xFFFFFFFF, 0xE1A0C00D),    # mov ip, sp: the APCS frame agbcc -marm emits
             (0xFFFF0000, 0xE92D0000),    # stmfd sp!, {...}
             (0xFFFFFFF0, 0xE12FFF10))    # bx rN: an ARM trampoline


def symbol_modes(path=Path('symbols/functions.csv')):
    """{address: 'arm' | 'thumb'} from symbols/functions.csv."""
    import csv
    with path.open(newline='') as source:
        return {int(r['addr'], 16): r['mode'] for r in csv.DictReader(source)}


DEFINITION = re.compile(r'^[A-Za-z_][^;{}()=#/]*?\b(\w+)\s*\([^;{}]*\)\s*\{', re.M)


def source_modes(root=Path('src')):
    """{function name: (mode, file)} for every function a C file under root defines (or includes
    with INCLUDE_ASM), the mode being that file's `// COMPILER:` line (agbcc_arm is ARM)."""
    found = {}
    for path in sorted(root.rglob('*.c')):
        text = path.read_text(errors='replace')
        mode = 'arm' if re.search(r'^//\s*COMPILER:\s*\w*_arm\b', text, re.M) else 'thumb'
        names = {m[1] for m in DEFINITION.finditer(text)} - {'if', 'while', 'for', 'switch', 'return'}
        names |= set(re.findall(r'INCLUDE_ASM\("[^"]*", (\w+)\)', text))
        for name in names:
            found.setdefault(name, (mode, str(path)))
    return found


def _sext(value, bits):
    sign = 1 << (bits - 1)
    return (value & (sign - 1)) - (value & sign)


def decoded_targets(rom, start, end, mode):
    """[(location, target, kind)] of every branch, call and pc-relative address in rom[start:end)
    decoded at every halfword (thumb) or word (arm), whether or not it is an instruction."""
    import numpy as np
    out = []
    if mode == 'thumb':
        start += start & 1
        h = np.frombuffer(rom[start - ROM:end - ROM + 2], dtype='<u2').astype(np.int64)
        n = (end - start) // 2
        h, nxt = h[:n], h[1:n + 1] if len(h) > n else np.append(h[1:n], 0)
        pc = start + 2 * np.arange(n, dtype=np.int64) + 4
        bl = np.nonzero(((h & 0xF800) == 0xF000) & ((nxt & 0xF800) == 0xF800))[0]
        hi = h[bl] & 0x7FF
        hi = hi - ((hi & 0x400) << 1)
        out += [(int(pc[i] - 4), int(pc[i] + (int(o) << 12) + (int(l) << 1)), 'bl')
                for i, o, l in zip(bl, hi, nxt[bl] & 0x7FF)]
        b = np.nonzero((h & 0xF800) == 0xE000)[0]
        out += [(int(pc[i] - 4), int(pc[i]) + 2 * _sext(int(h[i]) & 0x7FF, 11), 'b') for i in b]
        bc = np.nonzero(((h & 0xF000) == 0xD000) & ((h & 0x0F00) < 0x0E00))[0]
        out += [(int(pc[i] - 4), int(pc[i]) + 2 * _sext(int(h[i]) & 0xFF, 8), 'bcc') for i in bc]
        add = np.nonzero((h & 0xF800) == 0xA000)[0]
        out += [(int(pc[i] - 4), (int(pc[i]) & ~3) + 4 * (int(h[i]) & 0xFF), 'add pc') for i in add]
    else:
        start = (start + 3) & ~3
        n = (end - start) // 4
        w = np.frombuffer(rom[start - ROM:start - ROM + 4 * n], dtype='<u4').astype(np.int64)
        pc = start + 4 * np.arange(n, dtype=np.int64) + 8
        br = np.nonzero(((w >> 25) & 7 == 5) & ((w >> 28) != 0xF))[0]
        out += [(int(pc[i] - 8), int(pc[i]) + 4 * _sext(int(w[i]) & 0xFFFFFF, 24), 'arm b') for i in br]
        add = np.nonzero((w & 0x0FFF0000) == 0x028F0000)[0]
        for i in add:
            rot, imm = (int(w[i]) >> 8 & 0xF) * 2, int(w[i]) & 0xFF
            out.append((int(pc[i] - 8), int(pc[i]) + ((imm >> rot | imm << (32 - rot)) & 0xFFFFFFFF), 'arm add pc'))
    return out


def guarded_pairs(functions):
    """{(caller, callee)}: references the reviewed groups allow from their guarded callers."""
    by_name = {f.name: a for a, f in functions.items()}
    pairs = set()
    for members, _, _, *rest in GROUPS.values():
        for caller in (rest[0] if rest else {}):
            pairs |= {(by_name.get(caller), by_name.get(m)) for m in members}
    return pairs


def call_audit(graph, rom, dead, modes, allowed=frozenset()):
    """Failures: a branch, call or pc-relative address decoded anywhere in a live body that lands
    on a dead function (bl/arm b anywhere in it; b, bcc and add pc on its first byte)."""
    import reach
    failures = []
    starts = graph.starts
    for i, start in enumerate(starts):
        if start in dead:
            continue
        end = starts[i + 1] if i + 1 < len(starts) else graph.code_end
        overlay = next(((s, e) for s, e in reach.OVERLAYS if s <= start < e), None)
        for location, target, kind in decoded_targets(rom, start, end, modes.get(start, 'thumb')):
            if overlay and not overlay[0] <= target < overlay[1]:
                continue    # copied to RAM: a relative branch out of the overlay is not into ROM code
            owner = graph.owner(target)
            if owner not in dead or (start, owner) in allowed:
                continue
            word, = struct.unpack_from('<I', rom, (location & ~3) - ROM)
            if kind in ('b', 'bcc', 'add pc') and start <= word & ~1 < end:
                continue    # a jump-table word (an address in its own body) is data, not an instruction
            if kind in ('bl', 'arm b') or target & ~1 == owner:
                failures.append(f'{kind} at {location:08X} in live {start:08X} {graph.names.get(start, "")} '
                                f'-> {target:08X} in dead {owner:08X} {graph.names.get(owner, "")}')
    return failures


def mode_audit(graph, rom, dead, modes, sources):
    """Failures: a functions.csv mode that disagrees with its C file's COMPILER line, or a dead
    function labelled thumb that starts with an ARM prologue."""
    failures = []
    for address, mode in modes.items():
        name = graph.names.get(address, '')
        if name in sources and sources[name][0] != mode:
            failures.append(f'{address:08X} {name} is {mode} in symbols/functions.csv, '
                            f'{sources[name][0]} by {sources[name][1]}')
    for address in sorted(dead):
        if modes.get(address, 'thumb') != 'thumb' or not ROM <= address < graph.code_end:
            continue
        word, = struct.unpack_from('<I', rom, address - ROM)
        if any(word & mask == value for mask, value in ARM_START):
            failures.append(f'dead {address:08X} {graph.names.get(address, "")} is labelled thumb '
                            f'but starts with ARM code {word:08X}')
    return failures


def play_audit(functions, dead, ran):
    """Failures: a function proven dead that the game ran in ordinary play."""
    return [f'{a:08X} {functions[a].name if a in functions else ""} ran in ordinary play'
            for a in sorted(set(ran) & set(dead))]


def proven(functions, names, code, rom, ran=frozenset(), graph=None, modes=None, sources=None,
           resources=None):
    """Addresses of every function proven dead: the reviewed groups, each of which must pass its
    check, and the static closure `unreachable()`. Raises if a group fails, or if the closure
    fails a recheck: `call_audit`, `mode_audit`, and `play_audit` against `ran`, the functions
    with an ordinary-play ROM agreement (the ledger build passes them)."""
    import reach
    resources = resource_rules(rom) if resources is None else resources
    dead = set()
    for group, addresses, failures in check(functions, names, code, rom, excluded=resources[0]):
        if failures:
            raise SystemExit(f'dead-code group {group!r} no longer proven:\n  ' + '\n  '.join(failures[:20]))
        dead |= addresses
    graph = graph or reach.Graph(functions, rom_path=None, rom=rom)
    dead |= unreachable(functions, rom, dead, graph, resources)
    modes = symbol_modes() if modes is None else modes
    sources = source_modes() if sources is None else sources
    failures = (play_audit(functions, dead, ran) + mode_audit(graph, rom, dead, modes, sources)
                + call_audit(graph, rom, dead, modes, guarded_pairs(functions)))
    if failures:
        raise SystemExit('dead_code.py: the closure fails a recheck (an edge is missing; see '
                         'notes/audit-reach_2026-12-07.md):\n  ' + '\n  '.join(failures[:20]))
    return dead


def main():
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from rebuild import inventory
    import frontier
    functions = inventory()
    names, code = frontier.disassembly(Path('gen/code.s'))
    names.update((f.name, a) for a, f in functions.items())
    rom = Path('baserom.gba').read_bytes()
    resources = resource_rules(rom)
    excluded, blobs, problems = resources
    print(f'resource rule: {len(excluded)} excluded bodies ({sum(e - s for s, e, _ in excluded)} bytes), '
          f'{len(blobs)} LZ77 entries scanned decompressed; {"HOLDS" if not problems else "FAILS"}')
    for problem in problems:
        print('  !', problem)
    dead = set()
    for group, addresses, failures in check(functions, names, code, rom, excluded=excluded):
        print(f'{group}: {len(addresses)} functions, {"PROVEN" if not failures else "FAILED"}')
        print('  ' + GROUPS[group][2])
        for a in sorted(addresses):
            print(f'  {a:08X} {functions[a].name}')
        for failure in failures:
            print('  !', failure)
        dead |= addresses
    for group, addresses, failures in check(functions, names, code, rom, CANDIDATES, excluded):
        if group not in CANDIDATES:
            continue
        print(f'candidate {group}: {len(addresses)} functions, not counted')
        print('  ' + CANDIDATES[group][2])
        data = [f for f in failures if f.startswith('data check')]
        words = [f for f in failures if f.startswith('pointer word') and int(f.split()[-1], 16) >= 0x0824DAFC]
        other = [f for f in failures if f not in data and f not in words]
        print(f'  data check {"passes" if not data else "FAILS"}; {len(words)} words in data outside the code; '
              f'{len(other)} other references')
        for failure in data + other:
            print('  !', failure)
    rows = unused_script_rows(rom)
    closure = unreachable(functions, rom, dead, resources=resources)
    print(f'static closure: {len(closure)} functions no root reaches (tools/portcov/reach.py); '
          f'{len(rows)} script table rows no instruction selects')


if __name__ == '__main__':
    main()
