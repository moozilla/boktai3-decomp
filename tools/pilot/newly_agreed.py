#!/usr/bin/env python3
"""Functions a partial ledger agrees in ordinary play that the committed ledger does not.

    build/venv/bin/python tools/portcov/rebuild.py -j2 --entry-only --only pilot-continuous
    python3 tools/pilot/newly_agreed.py [build/portcov/partial/ledger.tsv] [--list]

Counts functions in C progress whose partial-ledger row is `play` (an ordinary,
reviewed strict replay) and whose committed coverage/ledger.tsv row is not;
`from none` are those the committed ledger had no agreement for at all (the
rest move from staged to ordinary).
"""
import csv
import sys
from collections import Counter


def load(path):
    with open(path, newline='') as f:
        return {r['address']: r for r in csv.DictReader(f, delimiter='\t')}


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    partial = load(args[0] if args else 'build/portcov/partial/ledger.tsv')
    committed = load('coverage/ledger.tsv')
    print('partial kinds:', dict(Counter(r['rom_agreement_kind'] for r in partial.values())))
    newly = [a for a, r in partial.items() if r['rom_agreement_kind'] == 'play' and r['in_progress'] == 'yes'
             and committed.get(a, {}).get('rom_agreement_kind') != 'play']
    none = [a for a in newly if committed.get(a, {}).get('rom_agreement_kind', 'none') == 'none']
    print(f'{len(newly)} newly agreed in ordinary play, {len(none)} with no agreement before, '
          f'{len(newly) - len(none)} moved from staged')
    if '--list' in sys.argv:
        for a in newly:
            print(a, partial[a]['function'], partial[a]['category'],
                  committed.get(a, {}).get('rom_agreement_kind', 'none'), sep='\t')


if __name__ == '__main__':
    main()
