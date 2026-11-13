#!/usr/bin/env python3
"""List or check every C unit transitively including a changed header.

  header_units.py include/example.h [MORE_HEADERS...] [--check] [--jobs 2]

Quoted includes follow the build's source-directory, project-root (-iquote .),
then include-directory order. Angle includes search include/. All conditional
branches are included conservatively. Macro-expanded includes are rejected;
this tool does not claim a complete dependency set when one cannot be resolved.
The command reads source files; --check runs tools/check.py, never a ROM build.
"""
import argparse
from collections import defaultdict, deque
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
# Keep literals intact while masking comments, including comments in directives.
TOKENS = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|/\*.*?\*/|//[^\n]*', re.S)
INCLUDE = re.compile(r'^\s*#\s*include\s+(.+?)\s*$', re.M)
LITERAL = re.compile(r'^(?:"([^"]+)"|<([^>]+)>)$')


def include_targets(root, source):
    text = source.read_text().replace('\\\n', '')
    text = TOKENS.sub(lambda m: '\n' * m[0].count('\n') + ' ' if m[0].startswith('/') else m[0], text)
    targets = []
    for match in INCLUDE.finditer(text):
        literal = LITERAL.fullmatch(match[1].strip())
        if literal is None:
            raise ValueError(f'macro or unsupported include in {source.relative_to(root)}: {match[1]}')
        name = literal[1] or literal[2]
        directories = [source.parent, root, root / 'include'] if literal[1] else [root / 'include']
        target = next((directory / name for directory in directories if (directory / name).is_file()), None)
        if target is None:
            raise FileNotFoundError(f'cannot resolve {name} included by {source.relative_to(root)}')
        targets.append(target.resolve())
    return targets


def consumers(root, headers):
    """Return sorted root-relative C paths affected by HEADERS, following cycles safely."""
    root = Path(root).resolve()
    changed = set()
    for header in headers:
        path = (root / header).resolve()
        if not path.is_file():
            raise FileNotFoundError(f'header does not exist: {header}')
        changed.add(path)
    sources = {p.resolve() for p in (root / 'src').rglob('*.c')}
    pending = deque(sorted(sources))
    visited, reverse = set(), defaultdict(set)
    while pending:
        source = pending.popleft()
        if source in visited:
            continue
        visited.add(source)
        for target in include_targets(root, source):
            reverse[target].add(source)
            if target not in visited:
                pending.append(target)
    affected = set(changed)
    pending = deque(changed)
    while pending:
        for source in reverse[pending.popleft()]:
            if source not in affected:
                affected.add(source)
                pending.append(source)
    return sorted(p.relative_to(root) for p in affected & sources)


def check_units(root, paths, jobs):
    def check(path):
        result = subprocess.run([sys.executable, 'tools/check.py', str(path), '--quiet'],
                                cwd=root, capture_output=True, text=True)
        return path, result
    failed = []
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        for path, result in pool.map(check, paths):
            print(result.stdout + result.stderr, end='', flush=True)
            if result.returncode:
                failed.append(path)
    print(f'{len(paths) - len(failed)}/{len(paths)} units MATCH', file=sys.stderr)
    for path in failed:
        print(f'failed: {path}', file=sys.stderr)
    return 1 if failed else 0


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('headers', nargs='+', type=Path)
    parser.add_argument('--check', action='store_true', help='check each affected unit with the stock compiler')
    parser.add_argument('--jobs', type=int, default=2, help='parallel checks (default: 2)')
    args = parser.parse_args(argv)
    if args.jobs < 1:
        parser.error('--jobs must be positive')
    try:
        paths = consumers(ROOT, args.headers)
    except (OSError, ValueError) as error:
        parser.error(str(error))
    if args.check:
        return check_units(ROOT, paths, args.jobs)
    for path in paths:
        print(path)
    print(f'{len(paths)} affected units', file=sys.stderr)
    return 0


if __name__ == '__main__':
    sys.exit(main())
