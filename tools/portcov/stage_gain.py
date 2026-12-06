"""Functions a partial ledger run newly credits against the committed ledger.

    build/venv/bin/python tools/portcov/stage_gain.py [RECIPE_REGEX]

Reads build/portcov/partial/ledger.tsv (from `rebuild.py --only ...`) and
coverage/ledger.tsv. Prints, per recipe matching the regex, the functions whose
ROM agreement cutoff names that recipe and which the committed ledger does not
credit, marked `new-entry` when the committed ledger has no port entry for them
(a frontier function) and with their frontier class.
"""
import csv
import re
import sys
from collections import defaultdict
from pathlib import Path


def rows(path):
    with open(path, newline='') as f:
        return {r['address']: r for r in csv.DictReader(f, delimiter='\t')}


def main():
    pattern = re.compile(sys.argv[1] if len(sys.argv) > 1 else r'auto/staged-')
    partial, committed = rows('build/portcov/partial/ledger.tsv'), rows('coverage/ledger.tsv')
    frontier = rows('coverage/frontier.tsv') if Path('coverage/frontier.tsv').exists() else {}
    gained = defaultdict(list)
    for address, row in partial.items():
        witness = row['rom_agreement_through_tick']
        if not witness or not pattern.search(witness):
            continue
        old = committed.get(address, {})
        if old.get('rom_agreement_through_tick'):
            continue
        recipe = witness.split('@')[0]
        status = 'new-entry' if not old.get('port_recipes') else 'entered'
        gained[recipe].append((address, row['function'], status, frontier.get(address, {}).get('class', '')))
    total = 0
    for recipe, items in sorted(gained.items()):
        progress = [i for i in items if partial[i[0]]['in_progress'] == 'yes']
        print(f'{recipe}: {len(items)} newly credited ({len(progress)} in C progress), '
              f'{sum(i[2] == "new-entry" for i in items)} were unentered')
        for address, name, status, klass in items:
            print(f'  {address} {name} {status} {klass}')
        total += len(items)
    print(f'total {total}')


if __name__ == '__main__':
    main()
