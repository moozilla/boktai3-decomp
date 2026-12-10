#!/usr/bin/env python3
"""Replay procedure arguments into reviewed native packets and story-step writes."""

import argparse
from collections import defaultdict
from itertools import product
import json
from pathlib import Path

import cutscene_steps as script
import dead_code


STORY_STEP = script.RUN + 0x3C
SEND = dead_code.SEND_MESSAGE_COMMAND, None

# Check the script predicates behind the counted groups. The existing register
# checks also cover the native branches, table references, and ROM data aliases.
# A missing operand is represented by None so each check can use the C default.
REGRESSION_RULES = (
    ('camera-relative render list', 0x30AD, ('v',), lambda v: v not in (None, 0)),
    ('camera-relative render list', 0x7539, ('v',), lambda v: v not in (None, 0)),
    ('puzzle block flash', 0xE02A, ('f',), lambda f: bool((f or 0) & 4)),
    ('falling object hit collider', 0x2B8C, ('f',), lambda f: bool((f or 0) & 1)),
    ('staged effect script wait', 0x28CB, ('O',), lambda o: o not in (None, 0)),
    ('coffin kind-4 display states', 0x0B50, ('k', 'a'), lambda k, a: k in (None, 4) or a not in (None, 0)),
    ('coffin kind-4 display states', 0xA8F1, ('w',), lambda w: w not in (None, 0)),
    ('coffin configured kind', 0x0B50, ('k', 'a'), lambda k, a: k is None),
    ('sliding door messages 2, 3 and 5', SEND, (0, 1),
     lambda name, first: name is not None and (name & 0xFFFF) == 0x6D69 and
     (first is None or (first & 0xFFFF) not in (0, 1))),
)

# Include the other packet inputs used in the candidate investigations.
REGISTRY_INPUTS = {key: selectors for _, key, selectors, _ in REGRESSION_RULES if key != SEND}
REGISTRY_INPUTS.update({0x6D69: (0,), 0xDDD0: ('n', 'k', 'a'), 0x917F: (0, 'i', 'D'),
                        0x6206: ('p',), script.LOOT_DEPOSIT: ('I', 'P')})
WATCHED = {(opcode, key): selectors for key, selectors in REGISTRY_INPUTS.items()
           for opcode in (dead_code.CHARA, dead_code.COMMAND)}
WATCHED[SEND] = (0, 1)


def display(values):
    return [script.values_text(value) if value is not None else None for value in values]


def exact_arguments(values):
    """Yield finite alternatives. An interval remains an unresolved frame."""
    if any(value is not None and value.exact is None for value in values):
        return None
    return product(*(value.exact if value is not None else (None,) for value in values))


def regressions(audit):
    checks = defaultdict(lambda: {'packet_count': 0, 'unrestricted_intervals': set(),
                                  'observed_intervals': set(), 'unexpected': set(), 'missing_packets': set()})
    for group, packet, _, bad in REGRESSION_RULES:
        row = checks[group]
        before = row['packet_count']
        for (proc, address, opcode, key), alternatives in audit.operand_ranges.items():
            if ((opcode, key) if key is None else key) != packet:
                continue
            row['packet_count'] += 1
            site = script.location(proc, address)
            for _, values in alternatives:
                choices = exact_arguments(values)
                if choices is None:
                    row['unrestricted_intervals'].add(site)
                elif any(bad(*args) for args in choices):
                    row['unexpected'].add(f'{site}: {display(values)}')
            for caller, callsite, via, values in audit.modeled_operands.get((proc, address, opcode, key), ()):
                choices = exact_arguments(values)
                frame = f'{site} from {script.location(caller, callsite)} via {via}'
                if choices is None:
                    row['observed_intervals'].add(frame)
                elif any(bad(*args) for args in choices):
                    row['unexpected'].add(f'{frame}: {display(values)}')
        if row['packet_count'] == before:
            row['missing_packets'].add(f'{packet[0] if packet == SEND else packet:04X}')
    return {group: {key: sorted(value) if isinstance(value, set) else value for key, value in row.items()}
            for group, row in sorted(checks.items())}


def story_writes(audit):
    direct = []
    aliases = []
    modeled_callers = set()
    for (target, width, key), ranges in sorted(audit.callback_slot_writes.items()):
        if target != STORY_STEP:
            continue
        proc, address, writer, base, offset, kind, _ = key
        site = script.location(proc, address)
        if (base + offset, kind, width) != (STORY_STEP, 1, 2) or any(
                index != script.constant(0) for index, *_ in ranges):
            aliases.append({'site': site, 'writer': writer, 'base': f'0x{base + offset:X}',
                            'type': kind, 'matching_indices': len({hit for *_, hits in ranges for hit in hits})})
            continue
        observed = audit.modeled_callback_writes.get((target, width, key), ())
        modeled_callers.update(caller for caller, *_ in observed)
        direct.append({'site': site, 'writer': writer, 'unrestricted': sorted([
            {'source': script.operand_text(source) if source is not None else None,
             'value': script.values_text(script.cast(value, 16))} for _, value, source, _ in ranges
        ], key=str), 'modeled_entries': sorted([
            {'caller': script.location(caller, callsite), 'via': via,
             'value': script.values_text(script.cast(value, 16))} for caller, callsite, via, value in observed
        ], key=str)})
    inputs = [
        {'site': script.location(proc, address), 'target': target, 'via': via,
         'arguments': sorted((display(values) for values in frames), key=str)}
        for (proc, address, target, via), frames in sorted(audit.calls.items(), key=repr)
        if target in modeled_callers
    ]
    return {'direct_script_writes': direct, 'partial_or_indexed_script_writes': aliases,
            'inputs_to_modeled_callers': inputs}


def candidate_packet_sends(audit):
    criteria = {
        'player cues 41 and 42': ((1, 8, (2,)), (2, 8, dead_code.CUE_COMMANDS)),
        'screen commands 2 and 4': ((1, 8, (7,)), (2, 8, tuple(dead_code.SCREEN_COMMANDS.values()))),
        'nidhoggr duel unselected handlers': (
            (0, 16, (0x917F,)), (1, 8, (4,)), (2, 8, dead_code.NIDHOGGR_DUEL_COMMANDS),
        ),
    }
    result = {name: {'unrestricted': [], 'observed': []} for name in criteria}
    for key, alternatives in sorted(audit.operand_ranges.items()):
        proc, address, _, target = key
        if target != 0xDDD0:
            continue
        for name, fields in criteria.items():
            def matches(values):
                for position, width, accepted in fields:
                    value = script.cast(values[position] or script.constant(0), width, unsigned=True)
                    if all(value.within(n, n) is None for n in accepted):
                        return False
                return True

            site = script.location(proc, address)
            result[name]['unrestricted'].extend(sorted([
                {'site': site, 'values': display(values)} for _, values in alternatives if matches(values)
            ], key=str))
            result[name]['observed'].extend(sorted([
                {'site': site, 'caller': script.location(caller, callsite), 'via': via, 'values': display(values)}
                for caller, callsite, via, values in audit.modeled_operands.get(key, ()) if matches(values)
            ], key=str))
    return result


def report(audit):
    packets = []
    for key, alternatives in sorted(audit.operand_ranges.items()):
        proc, address, opcode, target = key
        packets.append({
            'site': script.location(proc, address), 'opcode': f'{opcode:04X}',
            'registry_key': f'{target:04X}' if target is not None else None,
            'selectors': audit.watched_operands[opcode, target],
            'unrestricted': sorted([
                {'sources': [script.operand_text(source) if source is not None else None for source in sources],
                 'values': display(values)} for sources, values in alternatives
            ], key=str),
            'modeled_entries': sorted([
                {'caller': script.location(caller, site), 'via': via, 'values': display(values)}
                for caller, site, via, values in audit.modeled_operands.get(key, ())
            ], key=str),
        })
    return {'story_step': story_writes(audit), 'packets': packets, 'register_regression': regressions(audit),
            'candidate_packet_sends': candidate_packet_sends(audit),
            'audit_diagnostics': sorted(audit.problems)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--rom', type=Path, default=Path('baserom.gba'))
    parser.add_argument('--code', type=Path, default=Path('gen/code.s'))
    args = parser.parse_args()
    audit = script.scan(args.rom.read_bytes(), args.code, watched_operands=WATCHED, watched_slots={(STORY_STEP, 2)})
    result = report(audit)
    print(json.dumps(result, indent=2))
    return any(row['unexpected'] or row['missing_packets'] for row in result['register_regression'].values())


if __name__ == '__main__':
    raise SystemExit(main())
