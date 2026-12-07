"""Write a reviewed scene-observer outcome for an existing movie recipe.

    build/venv/bin/python tools/portcov/outcome_probe.py RECIPE OBSERVER [--from POLL] [--at POLL,...]
                                                         [--name TEXT] [--write]

Replays the committed recipe (its keyRuns, staged commands, clock and solar log) on the port
with the ledger's own monitor (stage_probe.mjs) and prints the OBSERVER fields
(scene_observers.mjs) at every poll where one changes, from `--from` (default: the first
staged command's poll) to the close. With --write the recipe gains
`outcome: {observer, name, samples}` with samples at `--from`, each `--at` poll and the
closing poll. The probe is port-only and not evidence: the ledger replays the recipe on both
engines and enforces the controls (false at poll 0, after the load alone, without the stage).
"""
import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools' / 'portcov'))
from stage_recipe import WORK, probe  # noqa: E402


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('recipe')
    ap.add_argument('observer')
    ap.add_argument('--from', dest='start', type=int)
    ap.add_argument('--at', default='')
    ap.add_argument('--name')
    ap.add_argument('--write', action='store_true')
    ap.add_argument('--ignore', default='Timer$', help='fields (regex) whose changes alone are not printed')
    args = ap.parse_args()
    path = ROOT / 'tools/portcov/recipes' / f'{args.recipe}.json'
    recipe = json.loads(path.read_text())
    movie = {k: recipe[k] for k in ('keyRuns', 'commands', 'time', 'clock', 'initialSolar', 'solar') if k in recipe}
    save = WORK / 'bank' / f'{recipe["save"]["checkpoint"]}.sav'
    result = probe(save, movie, args.observer)
    fields, values = result['fields'], result['values']
    close = result['polls'] - 1
    commands = recipe.get('commands', [])
    start = args.start if args.start is not None else (commands[0]['afterTick'] if commands else 0)
    print(json.dumps({'polls': result['polls'], 'fault': result.get('fault'), 'error': result.get('error'),
                      'applied': result.get('applied'), 'staged': result.get('staged'), 'start': start}))
    keep = [i for i, f in enumerate(fields) if not re.search(args.ignore, f)]
    previous = None
    for tick in range(start, close + 1):
        row = [values[tick][i] for i in keep]
        if row != previous or tick == close:
            print(tick, dict(zip(fields, values[tick])))
        previous = row
    if args.write:
        ticks = sorted({start, *(int(t) for t in args.at.split(',') if t), close})
        samples = [{'tick': t, **dict(zip(fields, values[t]))} for t in ticks]
        if any(None in s.values() for s in samples):
            raise SystemExit('an observer field does not read at a sample poll')
        outcome = {'observer': args.observer, **({'name': args.name} if args.name else {}), 'samples': samples}
        recipe['outcome'] = outcome
        text = path.read_text().rstrip()
        # Keep the recipe's own formatting: append the outcome as the last key.
        if '"outcome"' in text:
            raise SystemExit('the recipe already has an outcome')
        text = text[:-1].rstrip() + ',\n  "outcome": ' + json.dumps(outcome, separators=(',', ':')) + '\n}\n'
        json.loads(text)
        path.write_text(text)
        print(f'wrote {path.relative_to(ROOT)}')


if __name__ == '__main__':
    main()
