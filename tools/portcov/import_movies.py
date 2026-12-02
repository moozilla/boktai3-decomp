#!/usr/bin/env python3
"""Normalize archived Autopilot input recordings into reviewable replay recipes."""
import argparse
import hashlib
import itertools
import json
from pathlib import Path
import shutil


def key_runs(keys):
    return [[key, sum(1 for _ in group)] for key, group in itertools.groupby(keys)]


def import_movies(archive, bank, out, scratch):
    bank_saves = {path.stem: path.read_bytes() for path in sorted(bank.glob('*.sav'))}
    if not bank_saves:
        raise ValueError('Generate the battery bank with tools/assets/saves.py bank --make')
    for movie in sorted((archive / 'autopilot').glob('*/movie.json')):
        copy = scratch / movie.parent.name
        copy.mkdir(parents=True, exist_ok=True)
        data = json.loads(shutil.copyfile(movie, copy / 'movie.json').read_bytes())
        save = None
        if data['save']:
            source = Path(data['save'])
            # The archive may have moved since the recording was written.
            if source.name == 'battery.sav':
                source = archive / 'autopilot' / source.parent.name / source.name
            else:
                source = archive / 'saves' / source.name
            battery = shutil.copyfile(source, copy / 'battery.sav').read_bytes()
            for checkpoint, raw in bank_saves.items():
                if raw == battery:
                    save = {'checkpoint': checkpoint}
                    break
                if battery[:4] == bytes.fromhex('000000E6') and raw[4:] == battery[4:]:
                    save = {'checkpoint': checkpoint, 'solarBaseline': 230}
                    break
            if save is None:
                raise ValueError(f'{movie.parent.name}: battery is not reproducible from the save bank')
            save['sha256'] = hashlib.sha256(battery).hexdigest()
        keys, polls = data['movie'], data['readFrames']
        if len(keys) != data['frames'] or sorted(set(polls)) != polls or any(f < 0 or f >= len(keys) for f in polls):
            raise ValueError(f'{movie.parent.name}: inconsistent frame or poll data')
        recipe = {
            'save': save, 'keyRuns': key_runs(keys),
            'skipPollFrames': sorted(set(range(len(keys))).difference(polls)),
            'solar': data['solar'],
        }
        # Keep one line per key-run group, without expanding the original frame array.
        out.mkdir(parents=True, exist_ok=True)
        lines = ['{'] + [f'  {json.dumps(k)}: {json.dumps(v, separators=(",", ":"))},' for k, v in recipe.items()]
        lines[-1] = lines[-1][:-1]
        (out / f'{movie.parent.name}.json').write_text('\n'.join([*lines, '}', '']))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path, help='archived build directory containing autopilot/ and saves/')
    parser.add_argument('--bank', type=Path, default=Path('build/portcov/bank'))
    parser.add_argument('--out', type=Path, default=Path('tools/portcov/recipes'))
    parser.add_argument('--scratch', type=Path, default=Path('build/portcov/archive'))
    import_movies(**vars(parser.parse_args()))
