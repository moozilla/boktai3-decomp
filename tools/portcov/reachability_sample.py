#!/usr/bin/env python3
"""Reproduce the December 1 and December 10 samples from frozen C ledgers."""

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
NEVER_CALLED_BASELINE = '158548aa312276316457085a661c39c53d7e5c9a'
NEVER_CALLED_SHA256 = '7d4ae727b531b4dff606434f98f4fb187857734e484cd48ef3bd3243e38392bd'
NEVER_CALLED_SEED = 'boktai3/cx-step/2026-12-10/v1'


def draw_rank(row):
    key = f'{SEED}\0{row["category"]}\0{row["address"]}'
    return hashlib.sha256(key.encode('utf-8')).digest(), row['address']


def never_called_sample(frame):
    data = subprocess.check_output(['git', 'show', f'{NEVER_CALLED_BASELINE}:coverage/frontier.tsv'])
    if hashlib.sha256(data).hexdigest() != NEVER_CALLED_SHA256:
        raise ValueError('The frozen never-called frontier digest changed')
    rows = [r for r in csv.DictReader(io.StringIO(data.decode('utf-8')), delimiter='\t')
            if r['class'] == 'never called']
    if len(rows) != len({r['address'] for r in rows}) or len(rows) < 60:
        raise ValueError('The never-called frontier has too few unique addresses')
    if not frame:
        rows = sorted(rows, key=lambda r: (
            hashlib.sha256(f'{NEVER_CALLED_SEED}\0{r["address"]}'.encode('utf-8')).digest(), r['address']))[:60]
    fields = ('address', 'function', 'category', 'unit')
    writer = csv.DictWriter(sys.stdout, fields, delimiter='\t', lineterminator='\n', extrasaction='ignore')
    writer.writeheader()
    writer.writerows(sorted(rows, key=lambda r: r['address']))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--frame', action='store_true', help='print the entire frozen sampling frame')
    parser.add_argument('--never-called', action='store_true', help='draw the December 10 never-called sample')
    args = parser.parse_args()
    if args.never_called:
        never_called_sample(args.frame)
        return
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
