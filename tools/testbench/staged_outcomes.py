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


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('--runs', type=Path, default=ROOT / 'build/portcov/runs/staged')
    args = parser.parse_args()
    symbol = names()
    outcomes, skipped = {}, {}
    for run in sorted(p for p in args.runs.iterdir() if (p / 'result.json').exists()):
        spec, why = outcome(run, symbol)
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
