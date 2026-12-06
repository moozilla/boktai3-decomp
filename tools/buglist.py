#!/usr/bin/env python3
"""Check that docs/BUGS.md names only functions that exist, at their addresses.

Every backticked name shaped like a function (`Prefix_Action`) must be in
symbols/functions.csv, and a name followed by an address, as in
"`Name` (08051B70)" or a table row "| `Name` and `Other` | 08051B70 |" (the
first name of the cell), must have that address. Renames
in functions.csv then fail this check instead of leaving the catalog stale.

    python3 tools/buglist.py            # exit 1 and list problems, if any
"""
import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FUNCTION = re.compile(r'`([A-Z][A-Za-z0-9]*_[A-Za-z0-9_]+)`')
NAME = re.compile(r'`([A-Za-z_][A-Za-z0-9_]*)`')
WITH_ADDRESS = re.compile(r'`([A-Za-z_][A-Za-z0-9_]*)` \((08[0-9A-F]{6})\b')
ADDRESS = re.compile(r'08[0-9A-F]{6}')


def load_functions(path):
    with open(path, newline='') as f:
        return {row['name']: row['addr'].upper() for row in csv.DictReader(f)}


def check(text, functions):
    problems = []
    for lineno, line in enumerate(text.splitlines(), 1):
        for name in FUNCTION.findall(line):
            if name not in functions:
                problems.append(f'{lineno}: `{name}` is not in symbols/functions.csv')
        pairs = WITH_ADDRESS.findall(line)
        cells = [cell.strip() for cell in line.strip().strip('|').split('|')]
        if line.startswith('|'):
            # a table row: the first name in a cell goes with an address in the next cell
            for cell, following in zip(cells, cells[1:]):
                first = NAME.search(cell)
                if first and ADDRESS.fullmatch(following):
                    pairs.append((first.group(1), following))
        for name, addr in pairs:
            have = functions.get(name)
            if have is None:
                problems.append(f'{lineno}: `{name}` ({addr}) is not in symbols/functions.csv')
            elif have != addr:
                problems.append(f'{lineno}: `{name}` is at {have}, not {addr}')
    return problems


def main(argv):
    doc = Path(argv[1]) if len(argv) > 1 else ROOT / 'docs' / 'BUGS.md'
    problems = check(doc.read_text(), load_functions(ROOT / 'symbols' / 'functions.csv'))
    for problem in problems:
        print(f'{doc.name}:{problem}')
    return 1 if problems else 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))
