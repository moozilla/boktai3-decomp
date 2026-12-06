#!/usr/bin/env python3
"""Write the reviewed outcomes of the staged actor scenarios (staged_outcomes.json).

Reads each `staged/KEY` run of the ledger (build/portcov/runs/staged/KEY):
`result.json` (the scenario's task watch and the ROM comparison) and
`staged-task-port.bin` (the created task on the port, 16 bytes per poll from
the poll before the block). Only runs whose task series the ROM reproduced
byte for byte (`rom.status` match) get an outcome. The rule, the same for
every scenario (tools/testbench/staged_outcome.mjs):

  * the task is absent at the poll before the block and present one poll
    later, with its update and destroy callbacks;
  * if its state (update callback, kill flag, position, health) or its
    presence never changes after that, the effect is `existence` and the
    outcome closes there;
  * otherwise it closes at the last change: `destroyed` when the task is gone
    by then, else `acts` (`changed` lists the fields that changed).

Registry actors (RoomActors, no task) get the same rule on the projection's
room-actor rows (`staged-room-v1`): `rom/portcov-expected.bin` holds the port's
portcov-v3 sample at every poll, which the ROM reproduced byte for byte. The
rows (category, ID) new one poll after the block are the staged actors; their
position and health are the state, and the outcome is `destroyed` when the rows
are gone by the last change.

Usage: build/venv/bin/python tools/testbench/staged_outcomes.py [--runs DIR]
Prints the counts by effect and the scenarios left without an outcome.
"""
import argparse
import csv
import json
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'tools/testbench/staged_outcomes.json'
TASK = 32


def names():
    with open(ROOT / 'symbols/functions.csv', newline='') as f:
        return {int(row[0], 16): row[1] for row in csv.reader(f) if row and row[0][:2] != 'ad'
                and all(c in '0123456789ABCDEFabcdef' for c in row[0])}


FIELDS = ('present', 'update', 'destroy', 'dead', 'position', 'hp')


def state(row, fields):
    if not row[0]:
        return (0,)
    flags, update, destroy = struct.unpack_from('<HII', row, 2)
    position = list(struct.unpack_from('<iii', row, 16)) if fields.get('pos') else None
    hp = struct.unpack_from('<h', row, 28)[0] if fields.get('hp') else None
    return (1, update, destroy, flags & 1, position, hp)


def changed(a, b):
    """Names of the fields that differ between two states."""
    if a[0] != b[0]:
        return ['present']
    return [name for name, x, y in zip(FIELDS[1:], a[1:], b[1:]) if x != y]


def sample(tick, st, symbol):
    if not st[0]:
        return {'tick': tick, 'present': 0}
    _, update, destroy, dead, position, hp = st
    out = {'tick': tick, 'present': 1, 'update': f'{update:08X}', 'destroy': f'{destroy:08X}', 'dead': dead,
           'names': [symbol.get(update & ~1, '?') if update else None,
                     symbol.get(destroy & ~1, '?') if destroy else None]}
    if position is not None:
        out['position'] = position
    if hp is not None:
        out['hp'] = hp
    return out


def outcome(run, symbol):
    result = json.loads((run / 'result.json').read_text())
    task, rom = result.get('task'), result.get('rom') or {}
    series = run / 'staged-task-port.bin'
    if result.get('status') != 'pass':
        return None, f'scenario {result.get("status")}'
    if not task or not series.exists():
        return None, f'no task watched (actor kind {(result.get("value") or {}).get("kind")})'
    if rom.get('status') != 'match':
        return None, f'ROM {rom.get("status")}: {rom.get("reason") or rom.get("field") or ""}'.strip()
    data = series.read_bytes()
    rows = [data[i:i + TASK] for i in range(0, len(data), TASK)]
    first = task['first']
    fields = task.get('fields') or {}
    states = [state(row, fields) for row in rows]
    if states[0][0]:
        return None, 'a task with this ID is present before the block'
    if len(states) < 2 or not states[1][0]:
        return None, 'the task is gone by the poll after the block'
    changes = [i for i in range(2, len(states)) if states[i] != states[i - 1]]
    samples = [sample(first, states[0], symbol), sample(first + 1, states[1], symbol)]
    kinds = sorted({name for i in changes for name in changed(states[i - 1], states[i])})
    if not changes:
        effect = 'existence'
    else:
        last = changes[-1]
        effect = 'acts' if states[last][0] else 'destroyed'
        if effect == 'destroyed' and last - 1 > 1:
            samples.append(sample(first + last - 1, states[last - 1], symbol))
        samples.append(sample(first + last, states[last], symbol))
    return {'effect': effect, 'changed': kinds, 'task': {'id': task['id'], 'first': first, 'fields': fields},
            'changes': len(changes), 'samples': samples}, None


HEADER, ACTOR = 24, 48  # tools/portcov/projection.mjs


def room_rows(data, family=0):
    """Each poll's actor rows of one projection family {(category, id): (position, hp)} from
    portcov-v3 samples: 0 room actors (category, ID), 1 scene actors (resource type, ID)."""
    polls, offset = [], 0
    while offset < len(data):
        count = data[offset + 19] + data[offset + 20] + data[offset + 21]
        rows = {}
        for n in range(count):
            row = offset + HEADER + n * ACTOR
            if data[row + 20] == family:
                key = struct.unpack_from('<II', data, row)
                rows[key] = (list(struct.unpack_from('<iii', data, row + 8)),
                             struct.unpack_from('<h', data, row + 24)[0] if data[row + 21] else None)
        polls.append(rows)
        offset += HEADER + count * ACTOR
    return polls


def room_sample(tick, keys, rows):
    actors = [{'type': k[0], 'id': k[1], 'position': rows[k][0], 'hp': rows[k][1]} for k in keys if k in rows]
    return {'tick': tick, 'actors': actors}


def room_outcome(run):
    result = json.loads((run / 'result.json').read_text())
    rom = result.get('rom') or {}
    kind = (result.get('value') or {}).get('kind')
    # Registry actors are room-actor rows; slot actors (pool entries) that the scene actor
    # manager lists show up as scene-actor rows.
    family = {'registry': 0, 'slot': 1}.get(kind)
    if family is None:
        return None, f'no task watched (actor kind {kind})'
    if result.get('status') != 'pass':
        return None, f'scenario {result.get("status")}'
    if rom.get('status') != 'match':
        return None, f'ROM {rom.get("status")}: {rom.get("reason") or rom.get("field") or ""}'.strip()
    commands = json.loads((run / 'movie.json').read_text()).get('commands') or []
    ticks = {c.get('afterTick') for c in commands}
    if len(ticks) != 1:
        return None, f'blocks after several polls {sorted(ticks)}'
    first = ticks.pop()
    polls = room_rows((run / 'rom/portcov-expected.bin').read_bytes(), family)
    if len(polls) != result.get('polls') or first + 1 >= len(polls):
        return None, 'projection samples do not cover the block'
    keys = sorted(set(polls[first + 1]) - set(polls[first]))
    if not keys:
        return None, f'no new {("room", "scene")[family]} actor one poll after the block'
    states = [tuple((k, *map(json.dumps, rows[k])) if k in rows else (k,) for k in keys) for rows in polls]
    changes = [i for i in range(first + 2, len(polls)) if states[i] != states[i - 1]]
    samples = [room_sample(first, keys, polls[first]), room_sample(first + 1, keys, polls[first + 1])]
    kinds = set()
    for i in changes:
        for a, b in zip(states[i - 1], states[i]):
            if len(a) != len(b):
                kinds.add('present')
            elif a != b:
                kinds.update(name for name, x, y in zip(('position', 'hp'), a[1:], b[1:]) if x != y)
    if not changes:
        effect = 'existence'
    else:
        last = changes[-1]
        effect = 'destroyed' if not any(k in polls[last] for k in keys) else 'acts'
        if effect == 'destroyed' and last - 1 > first + 1:
            samples.append(room_sample(last - 1, keys, polls[last - 1]))
        samples.append(room_sample(last, keys, polls[last]))
    room = {'first': first, 'actors': [list(k) for k in keys], **({'family': family} if family else {})}
    return {'effect': effect, 'changed': sorted(kinds), 'room': room,
            'changes': len(changes), 'samples': samples}, None


def scene_outcome(run):
    """`staged-scene-v1`: the block moves the game to another scene (projection header).

    For a scenario with no task or room outcome whose ROM status is match: the scene of
    the poll after the block, and the first later poll whose scene differs from it. The
    outcome closes at that poll; the stage-omitted control must stay in the old scene.
    """
    result = json.loads((run / 'result.json').read_text())
    rom = result.get('rom') or {}
    if result.get('status') != 'pass':
        return None, f'scenario {result.get("status")}'
    if rom.get('status') != 'match':
        return None, f'ROM {rom.get("status")}: {rom.get("reason") or rom.get("field") or ""}'.strip()
    commands = json.loads((run / 'movie.json').read_text()).get('commands') or []
    ticks = {c.get('afterTick') for c in commands}
    if len(ticks) != 1:
        return None, f'blocks after several polls {sorted(ticks)}'
    first = ticks.pop()
    data = (run / 'rom/portcov-expected.bin').read_bytes()
    scenes, offset = [], 0
    while offset < len(data):
        count = data[offset + 19] + data[offset + 20] + data[offset + 21]
        scenes.append(struct.unpack_from('<I', data, offset)[0])
        offset += HEADER + count * ACTOR
    if len(scenes) != result.get('polls') or first + 1 >= len(scenes):
        return None, 'projection samples do not cover the block'
    before = scenes[first + 1]
    change = next((i for i in range(first + 2, len(scenes)) if scenes[i] != before), None)
    if change is None:
        return None, 'no scene change after the block'
    return {'effect': 'scene', 'changed': ['scene'], 'scene': {'first': first},
            'samples': [{'tick': first + 1, 'scene': before}, {'tick': change, 'scene': scenes[change]}]}, None


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('--runs', type=Path, default=ROOT / 'build/portcov/runs/staged')
    args = parser.parse_args()
    symbol = names()
    outcomes, skipped = {}, {}
    for run in sorted(p for p in args.runs.iterdir() if (p / 'result.json').exists()):
        spec, why = outcome(run, symbol)
        if not spec and why.startswith('no task watched'):
            spec, why = room_outcome(run)
        if not spec and why.startswith('no task watched'):
            spec, why2 = scene_outcome(run)
            if not spec:
                why = f'{why}; {why2}'
        if spec:
            outcomes[run.name] = spec
        else:
            skipped[run.name] = why
    OUT.write_text(json.dumps({
        'note': 'Generated by tools/testbench/staged_outcomes.py from the ledger runs; '
                'checked on both engines by tools/testbench/staged_outcome.mjs.',
        'outcomes': outcomes}, indent=1) + '\n')
    effects = {}
    for spec in outcomes.values():
        effects[spec['effect']] = effects.get(spec['effect'], 0) + 1
    print(f'{len(outcomes)} outcomes: ' + ', '.join(f'{k} {v}' for k, v in sorted(effects.items())))
    for key, why in skipped.items():
        print(f'  {key}: {why}')


if __name__ == '__main__':
    main()
