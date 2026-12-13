#!/usr/bin/env python3
"""Run every repository test suite: each Python unittest directory in its own interpreter,
then each directory of node tests (`.mjs` files that import `node:test`) with `node --test`.

Tests that boot the cartridge in the mGBA harness are opt-in: pass --emu (or set
BOKTAI3_EMU_TESTS=1). Run them before a batch integration."""
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

TREES = ('tests', 'tools', 'port')
NODE_TEST = re.compile(r"""from\s+['"]node:test['"]|require\(\s*['"]node:test['"]\s*\)""")


def node_suites(root):
    """Directory -> sorted node test files (any .mjs that imports node:test)."""
    suites = {}
    for tree in TREES:
        for path in sorted((root / tree).rglob('*.mjs')):
            if 'node_modules' in path.parts:
                continue
            if NODE_TEST.search(path.read_text(errors='replace')):
                rel = path.relative_to(root)
                suites.setdefault(rel.parent.as_posix(), []).append(rel.as_posix())
    return dict(sorted(suites.items()))


def main():
    root = Path(__file__).resolve().parents[1]
    suites = sorted({path.parent.relative_to(root).as_posix()
                     for tree in TREES
                     for path in (root / tree).rglob('test_*.py')})
    # The suites import capstone, pycparser and PIL, which only the project venv has
    # (docs/SOURCE_LAYOUT.md); under a bare `python3` they fail at import or re-exec badly.
    venv = root / 'build' / 'venv' / 'bin' / 'python'
    python = str(venv) if venv.exists() else sys.executable
    args = sys.argv[1:]
    if '--emu' in args:
        args.remove('--emu')
        os.environ['BOKTAI3_EMU_TESTS'] = '1'
    failed = []
    for suite in suites:
        print(f'Running unittest discovery in {suite}', flush=True)
        result = subprocess.run([python, '-m', 'unittest', 'discover', '-s', suite, *args],
                                cwd=root)
        if result.returncode:
            failed.append(suite)
    node = shutil.which('node')
    nodes = node_suites(root)
    if not node:
        print(f'SKIPPED node tests ({sum(map(len, nodes.values()))} files in {len(nodes)} '
              'directories): node is not on PATH', flush=True)
    else:
        for suite, files in nodes.items():
            print(f'Running node --test in {suite} ({len(files)} files)', flush=True)
            result = subprocess.run([node, '--test', *files], cwd=root,
                                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            summary = [line for line in result.stdout.splitlines()
                       if re.match(r'# (tests|pass|fail|skipped|todo) ', line)]
            print('  ' + ', '.join(line[2:] for line in summary), flush=True)
            if result.returncode:
                print(result.stdout, flush=True)
                failed.append(f'{suite} (node)')
    if failed:
        print('Failed test directories: ' + ', '.join(failed), file=sys.stderr)
    else:
        print('All test directories passed.', flush=True)
    return bool(failed)


if __name__ == '__main__':
    raise SystemExit(main())
