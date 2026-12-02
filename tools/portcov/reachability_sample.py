#!/usr/bin/env python3
"""Reproduce the December 1 reachability sample from the frozen C ledger."""

import argparse
import csv
import hashlib
import io
import subprocess
import sys
from collections import defaultdict


BASELINE = '097ed1ec7504f2aa52fd42695cb1d3f4167625fc'
LEDGER = 'coverage/ledger.tsv'
LEDGER_SHA256 = '3255ea4c834549f5ca8fb385317194642d74167997f79905a6841af324dd97f2'
SEED = 'boktai3/portcov/lane8/2026-12-01/v1'
FIELDS = ('category', 'stratum_size', 'address', 'function', 'unit')


def draw_rank(row):
    key = f'{SEED}\0{row["category"]}\0{row["address"]}'
    return hashlib.sha256(key.encode('utf-8')).digest(), row['address']


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--frame', action='store_true', help='print the entire frozen sampling frame')
    args = parser.parse_args()
    data = subprocess.check_output(['git', 'show', f'{BASELINE}:{LEDGER}'])
    if hashlib.sha256(data).hexdigest() != LEDGER_SHA256:
        raise ValueError('The frozen ledger digest changed')

    strata = defaultdict(list)
    seen = set()
    for row in csv.DictReader(io.StringIO(data.decode('utf-8')), delimiter='\t'):
        address = row['address']
        if address in seen:
            raise ValueError(f'Duplicate ledger address {address}')
        seen.add(address)
        if row['in_progress'] == 'yes' and not row['port_recipes']:
            strata[row['category']].append(row)

    selected = []
    for rows in strata.values():
        for row in rows if args.frame else [min(rows, key=draw_rank)]:
            selected.append({**row, 'stratum_size': len(rows)})
    writer = csv.DictWriter(sys.stdout, FIELDS, delimiter='\t', lineterminator='\n', extrasaction='ignore')
    writer.writeheader()
    writer.writerows(sorted(selected, key=lambda row: row['address']))


if __name__ == '__main__':
    main()
