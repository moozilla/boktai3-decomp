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

BRANCH = re.compile(r'^\s*(?:blx?|b(?:eq|ne|cs|cc|mi|pl|vs|vc|hi|ls|ge|lt|gt|le|al)?)\s+(\w+)(?:\s|$)')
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


def proven(functions, names, code, rom):
    """Addresses of every group function whose group passes the check; raise if any fails."""
    dead = set()
    for group, addresses, failures in check(functions, names, code, rom):
        if failures:
            raise SystemExit(f'dead-code group {group!r} no longer proven:\n  ' + '\n  '.join(failures[:20]))
        dead |= addresses
    return dead


def main():
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from rebuild import inventory
    import frontier
    functions = inventory()
    names, code = frontier.disassembly(Path('gen/code.s'))
    names.update((f.name, a) for a, f in functions.items())
    rom = Path('baserom.gba').read_bytes()
    for group, addresses, failures in check(functions, names, code, rom):
        print(f'{group}: {len(addresses)} functions, {"PROVEN" if not failures else "FAILED"}')
        print('  ' + GROUPS[group][2])
        for a in sorted(addresses):
            print(f'  {a:08X} {functions[a].name}')
        for failure in failures:
            print('  !', failure)


if __name__ == '__main__':
    main()
