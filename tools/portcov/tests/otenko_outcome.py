"""Check whether the strict observation can distinguish the Tutorial Otenko operation.

The fixed projection cannot: a ROM run without the procedure matches every staged port
observation. The control therefore requires the ledger to withhold credit from a staged
recipe that has no reviewed outcome (a stageWitness with its command-omitted control).
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile


def check_body_intersection(result, manifest, rom):
    hits = dict(result['firstTicks'])
    evidence = set()
    rom_exec = (rom / 'total.exec').read_bytes()
    iwram_exec = (rom / 'total.iwram_exec').read_bytes()
    replacements = 0
    relocated_only = 0
    for entry in manifest['entries']:
        first = hits.get(entry['trace'])
        if first is None or first >= result['polls']:
            continue
        if not entry['original']:
            replacements += 1
            continue
        address = entry['rom']
        mode = 1 if entry['thumb'] else 2
        if rom_exec[(address - 0x08000000) // 2] & mode:
            evidence.add(address)
        # AgbMain copies this block to IWRAM address 03000000.
        elif 0x08000350 <= address < 0x0800145C and iwram_exec[(address - 0x08000350) // 2] & mode:
            evidence.add(address)
            relocated_only += 1
    assert set(result['rom']['entries']) == evidence
    print(f'{len(evidence)} paired bodies, {relocated_only} witnessed only in IWRAM on the ROM, '
          f'{replacements} replacement traces excluded')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runtime', type=Path, default=Path('.'),
                        help='built ledger checkout with bank 0086')
    args = parser.parse_args()
    root = args.runtime.resolve()
    movie = json.loads((root / 'tools/portcov/recipes/tutorial-otenko-controller.json').read_bytes())
    spec = movie.pop('save')
    bank = root / f"build/portcov/bank/{spec['checkpoint']}.sav"
    assert hashlib.sha256(bank.read_bytes()).hexdigest() == spec['sha256']
    game = root / 'build/port/game'
    wasm = game / 'game-blocks.wasm'
    trace = game / 'trace-blocks.json'
    manifest = json.loads(trace.read_bytes())
    assert hashlib.sha256(wasm.read_bytes()).hexdigest() == manifest['wasm_sha256']
    command, = movie['commands']
    assert command['op'] == 'callproc' and command['procedure'] == 1482
    dispatch_tick = command['afterTick']

    with tempfile.TemporaryDirectory(dir='build', prefix='review-otenko-') as temp:
        out = Path(temp).resolve()
        functions = out / 'functions.json'
        functions.write_text(json.dumps([e['trace'] for e in manifest['entries']]))
        portcov = dict(wasm=str(wasm), trace=str(trace), functions=str(functions))
        recipe = dict(kind='movie', movie=movie, save=str(bank), portcov=portcov)
        harness = root / 'build/emu/harness'
        env = {**os.environ, 'BOKTAI3_HARNESS': str(harness)}
        subprocess.run(['node', root / 'tools/portcov/run.mjs', 'run', out],
                       env=env, input=json.dumps(recipe), text=True, check=True, timeout=60)
        result = json.loads((out / 'measurement.json').read_bytes())
        assert result['kind'] == 'staged-on-both' and result['rom']['status'] == 'match'
        assert 0x081E9D84 in result['rom']['entries']  # TutorialOtenko_UpdateController
        rom = out / 'rom'
        check_body_intersection(result, manifest, rom)
        expected = (rom / 'portcov-expected.bin').read_bytes()
        script = (rom / 'harness.txt').read_text().replace(' trace\n', ' check\n')
        call = f'covcall {dispatch_tick} 1482\n'
        assert script.count(call) == 1
        env.update(BOKTAI3_SAV=str(bank), BOKTAI3_HEADLESS='1', BOKTAI3_NO_COVERAGE='1')
        for staged in (True, False):
            folder = out / ('present' if staged else 'omitted')
            folder.mkdir()
            # Observe the singleton pointer around dispatch using a separate mGBA dump.
            probe = f'tickdump controller {dispatch_tick}:{dispatch_tick + 3} 020003c8:4\n'
            (folder / 'harness.txt').write_text(script.replace(call, (call if staged else '') + probe))
            (folder / 'portcov-expected.bin').write_bytes(expected)
            run = subprocess.run([harness, root / 'baserom.gba', folder / 'harness.txt', folder],
                                 env=env, capture_output=True, text=True, check=True, timeout=45)
            status, polls, calls = re.search(r'^portcov-v\d+ (\w+) (\d+) (\d+)$',
                                              run.stdout, re.MULTILINE).groups()
            pointers = [word != 0 for word, in struct.iter_unpack('<I', (folder / 'controller.bin').read_bytes())]
            print(f'procedure {"present" if staged else "omitted"}: {status}, {polls} polls, '
                  f'{calls} commands, controller presence {pointers}')
            if staged:
                assert (status, int(polls), calls) == ('complete', result['polls'], '1')
                assert pointers == [False, True, True]
            else:
                assert calls == '0' and pointers and not any(pointers)
                omitted = status
        if omitted == 'complete':
            print('The projection cannot distinguish the omitted procedure; checking the ledger withholds credit')
            import sys
            sys.path.insert(0, str(root / 'tools/portcov'))
            import rebuild
            result['battery'] = rebuild.battery_class({'checkpoint': spec['checkpoint']})
            inventory = rebuild.inventory()
            _, agreed, *_, evidence = rebuild.calculate(inventory, {'otenko': result}, None, manifest['entries'])
            print(f'Equality alone pairs {len(evidence["projection"])} addresses; '
                  f'the ledger credits {len(agreed)} ({rebuild.uncredited(result)})')
            assert evidence['projection'], 'The positive replay no longer pairs any bodies'
            assert not agreed, 'A staged procedure without a reviewed outcome received credit'


if __name__ == '__main__':
    main()
