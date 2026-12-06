"""Replay the bright-edge recipe with a private mGBA Timer 3 event probe."""
import csv
import json
import os
from pathlib import Path
import shlex
import subprocess
from tempfile import TemporaryDirectory


def main():
    here = Path(__file__).resolve().parent
    recipe = Path('tools/portcov/recipes/lane9-solar-bright-edge.diagnostic')
    checkpoint = json.loads(recipe.read_text())['save']['checkpoint']
    battery = Path('build/saves', checkpoint + '.sav')
    out = Path('build/lane9/solar-timing/replay')
    out.mkdir(parents=True, exist_ok=True)
    subprocess.run(['node', 'tools/portcov/lane9_observe.mjs', recipe, out / 'original', '--rom-only'],
                   check=True)

    lines = (out / 'original/harness.txt').read_text().splitlines()
    first_edge = lines.index('lux 1')
    command, keys, count = lines[first_edge - 1].split()
    assert (command, keys) == ('holdt', 'NONE') and int(count) > 15
    prefix = lines[:first_edge - 1]
    prefix.extend([f'holdt NONE {int(count) - 15}', 'timertrace',
                   'probe pad 08219B24', 'probe irq 08243D28',
                   'holdt NONE 15', lines[first_edge], 'holdt NONE 45'])
    script = out / 'trace.txt'
    script.write_text('\n'.join(prefix) + '\n')

    with TemporaryDirectory(dir=out) as temp:
        source = Path(temp) / 'harness.c'
        executable = Path(temp) / 'harness'
        with (here / 'lane9-solar-timer-probe.patch').open('rb') as patch:
            subprocess.run(['patch', '-s', '-o', source, 'tools/emu/harness.c'], stdin=patch, check=True)
        build = subprocess.check_output(
            ['make', '-nB', '-f', 'tools/emu/Makefile', 'build/emu/harness'], text=True)
        compile_args = shlex.split(next(line for line in build.splitlines() if 'tools/emu/harness.c' in line))
        index = compile_args.index('tools/emu/harness.c')
        compile_args[index:index + 1] = ['-Itools/emu', str(source)]
        compile_args[compile_args.index('-o') + 1] = str(executable)
        subprocess.run(compile_args, check=True)
        env = {**os.environ, 'BOKTAI3_SAV': str(battery.resolve()),
               'BOKTAI3_NO_COVERAGE': '1', 'BOKTAI3_HEADLESS': '1'}
        with (out / 'harness.log').open('w') as log:
            subprocess.run([executable, 'baserom.gba', script, out], env=env,
                           stdout=log, stderr=subprocess.STDOUT, check=True, timeout=60)

    with (out / 'probes.tsv').open() as log:
        probes = list(csv.DictReader(log, delimiter='\t'))
    assert sum(row['probe'] == 'pad' for row in probes) == 60
    handler_calls = sum(row['probe'] == 'irq' for row in probes)
    with (out / 'timer.tsv').open() as log:
        overflows = list(csv.DictReader(log, delimiter='\t'))
    pending = [row for row in overflows if int(row['if'], 16) & 0x40]
    mixer = sum(0x030035f0 <= int(row['pc'], 16) < 0x030039f0 for row in pending)
    print(f'{len(overflows)} overflows, {handler_calls} handler calls, '
          f'{len(pending)} overflows with Timer 3 already pending, {mixer} in SoundMainRAM')
    assert (len(overflows), handler_calls, len(pending), mixer) == (1340, 1212, 128, 127)
    assert all(row['ime'] == '0' for row in pending)


if __name__ == '__main__':
    main()
