#!/usr/bin/env python3
"""Control: the ledger replay rejects a corrupted solar schedule (notes/audit-solar_2026-12-07.md, C).

    python3 tools/portcov/tests/solar_control.py [RECIPE_ID] [--committed-only]

Replays one short scheduled recipe through the ledger's own path (rebuild.measure, run.mjs,
measure.mjs) with its committed schedule and with four corruptions of it: one handler delta
one higher, one sensor change added, one sync too many at the end (the port ends with an
unconsumed sync) and one sync too few. The committed schedule must match the ROM; every
corruption must be rejected. Needs baserom.gba, build/emu/harness and the port build that
tools/portcov/rebuild.py prepares (run `rebuild.py --plan` first). Writes under
build/portcov/tests/solar-control.
"""
import json
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / 'tools/portcov'))
sys.path.insert(0, str(ROOT / 'tools'))
os.chdir(ROOT)
import rebuild  # noqa: E402

DECODE = ("import { decodeSolarSchedule } from './port/agent/session.mjs';"
          "import fs from 'node:fs';"
          "const field = JSON.parse(fs.readFileSync(0, 'utf8'));"
          "const { format, ...rest } = decodeSolarSchedule(field);"
          "console.log(JSON.stringify(rest));")


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    wanted = args[0] if args else 'auto/lane9-rtc-fixed-date'
    recipe = next(r for r, _ in rebuild.recipes(rebuild.load_bank()) if r['id'] == wanted)
    field = recipe['movie']['solarIrqs']
    plain = json.loads(subprocess.run(['node', '--input-type=module', '-e', DECODE], input=json.dumps(field),
                                      text=True, capture_output=True, check=True).stdout)
    syncs = plain['syncs']
    middle = next(i for i in range(len(syncs) // 2, len(syncs)) if syncs[i])
    variants = {
        'committed': field,
        'handler delta +1': {**plain, 'syncs': [*syncs[:middle], syncs[middle] + 1, *syncs[middle + 1:]]},
        'sensor change added': {**plain, 'lux': [*plain.get('lux', []), [sum(syncs) // 2, 200]]},
        'one sync too many': {**plain, 'syncs': [*syncs, 0]},
        'one sync too few': {**plain, 'syncs': syncs[:-1]},
    }
    if '--committed-only' in sys.argv:
        variants = {'committed': field}
    wasm = rebuild.GAME / 'game-blocks.wasm'
    options = {'wasm': str(wasm), 'functions': str(rebuild.WORK / 'functions.json'),
               'trace': str(rebuild.GAME / 'trace-blocks.json'), 'blocks': str(rebuild.GAME / 'blocks.json')}
    if not all(Path(p).is_file() for p in options.values()):
        sys.exit('Prepare the port build first: python3 tools/portcov/rebuild.py --plan')
    os.environ['BOKTAI3_HARNESS'] = str(rebuild.HARNESS.resolve())
    out = rebuild.WORK / 'tests' / 'solar-control'
    out.mkdir(parents=True, exist_ok=True)
    failures = []
    for i, (label, schedule) in enumerate(variants.items()):
        variant = {**recipe, 'id': f'tests/solar-control/{wanted.split("/")[-1]}-{i}', 'movie': {**recipe['movie'], 'solarIrqs': schedule}}
        data, _ = rebuild.measure(variant, out / f'{wanted.split("/")[-1]}-{i}.json.gz', options, fresh=True)
        rom = data.get('rom', {})
        print(f'{label}: ROM {rom.get("status")}: {rom.get("reason", "")}')
        if (rom.get('status') == 'match') != (label == 'committed'):
            failures.append(label)
    if failures:
        sys.exit(f'solar_control: not as expected: {", ".join(failures)}')
    print('solar_control: ok')


if __name__ == '__main__':
    main()
