"""Compare DISPSTAT writes using both installed mGBA library builds."""
from pathlib import Path
import shlex
import subprocess


def run_probe(out, label, make_args, expected):
    argv = ['make', '-nB', '-f', 'tools/emu/Makefile', 'build/emu/harness', *make_args]
    flags = shlex.split(next(line for line in subprocess.check_output(argv, text=True).splitlines()
                              if 'tools/emu/harness.c' in line))
    index = flags.index('tools/emu/harness.c')
    executable = out / label
    sources = sorted(Path('port/hw').glob('*.c'))
    flags[index:index + 1] = ['-Iport/include', '-Iinclude', *sources,
                              Path(__file__).with_suffix('.c')]
    flags[flags.index('-o') + 1] = executable
    subprocess.run(flags, check=True)
    output = subprocess.check_output([executable, 'baserom.gba'], text=True, timeout=15)
    print(label, '(mGBA match, port match, mGBA IRQ, port IRQ)')
    print(output, end='')
    rows = output.splitlines()
    assert rows[0] == 'line=160'
    assert rows[1:] == expected


def main():
    out = Path('build/lane9/vcount-compare')
    out.mkdir(parents=True, exist_ok=True)
    quiet = '0 0 0 0'
    run_probe(out, 'system-mgba', ['MGBA_SRC='], [quiet] * 5)
    run_probe(out, 'source-mgba', [], [quiet, '1 0 1 0', '1 0 0 0', quiet, '1 0 1 0'])


if __name__ == '__main__':
    main()
