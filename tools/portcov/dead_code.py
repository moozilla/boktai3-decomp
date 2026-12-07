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

# name: (functions, tables as (start, end) ROM ranges, note[, {guarded caller: reference count}])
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
}

BRANCH = re.compile(r'^\s*(?:blx?|b(?:eq|ne|cs|cc|hs|lo|mi|pl|vs|vc|hi|ls|ge|lt|gt|le|al)?)\s+(\w+)(?:\s|$)')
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


def check(functions, names, code, rom):
    """Yield (group, addresses, failures) for every group."""
    by_name = {f.name: a for a, f in functions.items()}
    bodies = _bodies(functions)
    for group, (members, tables, _, *rest) in GROUPS.items():
        guards = rest[0] if rest else {}
        failures = [f'unknown function {n}' for n in members + tuple(guards) if n not in by_name]
        guarded = {by_name[n]: count for n, count in guards.items() if n in by_name}
        seen = dict.fromkeys(guarded, 0)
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
                elif hit and caller not in addresses:
                    failures.append(f'{caller:08X} {functions[caller].name if caller in functions else ""}: {line.strip()}')
        failures += [f'{functions[c].name}: {n} references into the group, {guarded[c]} reviewed'
                     for c, n in seen.items() if n != guarded[c]]
        for address in sorted(addresses):
            for value in (address, address | 1):
                failures += [f'pointer word to {functions[address].name} at {w:08X}'
                             for w in _words(rom, value) if not inside(w)]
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


def script_usage(rom):
    """(command ids, registry keys, problems) used by the compiled script image (tools/assets/gcx.py).

    Every instruction of every procedure, nested blocks included, is decoded; a `chara` or
    `command` whose key operand is not a constant is a problem (it could name any key)."""
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'assets'))
    import gcx
    image = gcx.Image(rom)
    commands, keys, problems = set(), set(), []
    # An instruction starts a line or an operand block ({ a; b }), possibly inside an expression.
    instruction = re.compile(r'(?:^|(?<=\{ )|(?<=; ))cmd_([0-9A-F]{4})(?: ([^\s;}]+))?')
    with gcx._lock:
        saved, gcx.COMMANDS = gcx.COMMANDS, {}     # every instruction prints as cmd_ID
        try:
            for pid in range(len(image.procs)):
                for _, text in gcx.disassemble(image, pid):
                    for match in instruction.finditer(text):
                        cid = int(match[1], 16)
                        commands.add(cid)
                        if cid in (CHARA, COMMAND):
                            key = match[2] or ''
                            if re.fullmatch(r'0x[0-9a-f]+|\d+', key):
                                keys.add(int(key, 0))
                            else:
                                problems.append(f'proc slot {pid}: {text.strip()}')
        finally:
            gcx.COMMANDS = saved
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


def unreachable(functions, rom, dead):
    """Functions no root reaches (tools/portcov/reach.py) once the proven groups `dead` are removed
    and the script rows no instruction selects are not counted as roots."""
    import reach
    graph = reach.Graph(functions, rom_path=None, rom=rom)
    rows = [(start, end) for start, end, _ in unused_script_rows(rom)]
    live = graph.search(graph.roots(rows) - dead, dead)
    return {a for a in functions if graph.owner(a) == a and a not in live} - dead


def proven(functions, names, code, rom):
    """Addresses of every function proven dead: the reviewed groups, each of which must pass its
    check (raise if any fails), and the static closure `unreachable()`."""
    dead = set()
    for group, addresses, failures in check(functions, names, code, rom):
        if failures:
            raise SystemExit(f'dead-code group {group!r} no longer proven:\n  ' + '\n  '.join(failures[:20]))
        dead |= addresses
    return dead | unreachable(functions, rom, dead)


def main():
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from rebuild import inventory
    import frontier
    functions = inventory()
    names, code = frontier.disassembly(Path('gen/code.s'))
    names.update((f.name, a) for a, f in functions.items())
    rom = Path('baserom.gba').read_bytes()
    dead = set()
    for group, addresses, failures in check(functions, names, code, rom):
        print(f'{group}: {len(addresses)} functions, {"PROVEN" if not failures else "FAILED"}')
        print('  ' + GROUPS[group][2])
        for a in sorted(addresses):
            print(f'  {a:08X} {functions[a].name}')
        for failure in failures:
            print('  !', failure)
        dead |= addresses
    rows = unused_script_rows(rom)
    closure = unreachable(functions, rom, dead)
    print(f'static closure: {len(closure)} functions no root reaches (tools/portcov/reach.py); '
          f'{len(rows)} script table rows no instruction selects')


if __name__ == '__main__':
    main()
