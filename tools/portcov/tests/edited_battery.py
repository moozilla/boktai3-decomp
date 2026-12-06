"""Replay the first two b26 polls: staged attribution for its edited battery, and no credit
for an interval without a reviewed closing observation."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runtime', type=Path, default=Path('.'),
                        help='ledger tree with the built wasm, harness, bank and observer')
    args = parser.parse_args()
    root = args.runtime.resolve()
    sys.path.insert(0, str(root / 'tools/portcov'))
    import rebuild

    work = Path('build').resolve()
    with tempfile.TemporaryDirectory(dir=work, prefix='review-battery-') as scratch:
        out = Path(scratch)
        rebuild.WORK = out
        rebuild.BANK = root / 'build/portcov/bank'
        bank = {row['checkpoint']: row for row in rebuild.read_json(rebuild.TOOL / 'bank.json')}
        recipe = next(recipe for recipe, _ in rebuild.recipes(bank) if recipe['id'] == 'auto/b26')
        battery = Path(recipe['save']).read_bytes()
        original = (rebuild.BANK / '0025.sav').read_bytes()
        assert battery[:4] != original[:4] and battery[4:] == original[4:]
        print(f'Battery header {original[:4].hex()} -> {battery[:4].hex()}')

        recipe = rebuild.movie_prefix(recipe, 1)
        game = root / 'build/port/game'
        trace = game / 'trace-blocks.json'
        manifest = rebuild.read_json(trace)
        wasm = game / 'game-blocks.wasm'
        assert hashlib.sha256(wasm.read_bytes()).hexdigest() == manifest['wasm_sha256']
        entries = manifest['entries']
        functions = out / 'functions.json'
        functions.write_text(json.dumps([e['trace'] for e in entries]))
        recipe['portcov'] = dict(wasm=str(wasm), trace=str(trace), functions=str(functions))
        cases = {}
        for name in ('movie', 'repeat'):
            folder = out / name
            replay = {**recipe, 'id': name}
            subprocess.run(['node', root / 'tools/portcov/run.mjs', 'run', folder],
                           input=json.dumps(replay), text=True, check=True, timeout=45)
            cases[name] = rebuild.read_json(folder / 'measurement.json')
        run = cases['movie']
        for measurement in cases.values():
            assert measurement['rom']['status'] == 'match' and measurement['polls'] == 2
        assert run['firstTicks'] == cases['repeat']['firstTicks']
        assert set(run['rom']['entries']) == set(cases['repeat']['rom']['entries'])
        for measurement in cases.values():
            measurement['battery'] = recipe['battery']
        inventory = rebuild.inventory()
        single = rebuild.calculate(inventory, {'movie': run}, None, entries)
        double = rebuild.calculate(inventory, cases, None, entries)
        assert single[0].keys() == double[0].keys() and single[1] == double[1]
        assert single[4]['projection'] == double[4]['projection']
        equality = sum(inventory[a].progress for a in single[4]['projection'])
        credited = sum(inventory[a].progress for a in single[1])
        print(f"{run['polls']} polls, kind {run['kind']}, battery {recipe['battery']}: equality alone pairs "
              f"{equality} C addresses, the ledger credits {credited} ({rebuild.uncredited(run)}); duplicate gain 0")
        assert equality > 0, 'The control no longer reproduces the boot prefix'
        assert run['kind'] == 'staged-on-both', 'Edited battery received ordinary attribution'
        assert credited == 0, 'A two-poll prefix without a reviewed outcome received credit'


if __name__ == '__main__':
    main()
