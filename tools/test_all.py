#!/usr/bin/env python3
"""Run every repository Python unittest directory in its own interpreter."""
import subprocess
import sys
from pathlib import Path


def main():
    root = Path(__file__).resolve().parents[1]
    suites = sorted({path.parent.relative_to(root).as_posix()
                     for tree in ('tests', 'tools', 'port')
                     for path in (root / tree).rglob('test_*.py')})
    # The suites import capstone, pycparser and PIL, which only the project venv has
    # (docs/SOURCE_LAYOUT.md); under a bare `python3` they fail at import or re-exec badly.
    venv = root / 'build' / 'venv' / 'bin' / 'python'
    python = str(venv) if venv.exists() else sys.executable
    failed = []
    for suite in suites:
        print(f'Running unittest discovery in {suite}', flush=True)
        result = subprocess.run([python, '-m', 'unittest', 'discover', '-s', suite, *sys.argv[1:]],
                                cwd=root)
        if result.returncode:
            failed.append(suite)
    if failed:
        print('Failed test directories: ' + ', '.join(failed), file=sys.stderr)
    return bool(failed)


if __name__ == '__main__':
    raise SystemExit(main())
