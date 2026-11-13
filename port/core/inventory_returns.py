#!/usr/bin/env python3
"""Inventory scalar return corrections from the compiled ABI audit and original C.

The audit proves that the compiled definition returns an i32 while callers
explicitly declare void. The source proves its exact scalar type and spelling.
Pointer returns, aliases and signatures without both kinds of evidence are
skipped. Outputs contain only source metadata, never ROM bytes.
"""
import argparse
import json
from pathlib import Path
import re

SCALAR = r'(s8|u8|s16|u16|s32|u32|int|unsigned int|signed int|unsigned|short|unsigned short)'


def inventory(root, audit):
    candidates = {}
    skipped = {}
    for conflict in audit['conflicts']:
        if conflict['declaration']['return'] != 'void' or conflict['definition']['return'] != 'i32':
            continue
        name = conflict['function']
        marker = 'wasm32-bound/'
        callee = conflict['callee']
        if marker not in callee:
            skipped[name] = 'not a bound game source'
            continue
        source = callee.split(marker, 1)[1].removesuffix('.ll')
        path = root / source
        if not source.startswith('src/') or '..' in Path(source).parts or not path.is_file():
            skipped[name] = 'missing original game source'
            continue
        pattern = r'^' + SCALAR + r'\s+' + re.escape(name) + r'\s*\([^;{}]*\)\s*\{'
        found = re.search(pattern, path.read_text(), re.M)
        if not found:
            skipped[name] = 'non-scalar, aliased or unrecognized definition'
            continue
        record = [found[1], source]
        if name in candidates and candidates[name] != record:
            raise RuntimeError('Ambiguous definition: ' + name)
        candidates[name] = record
    return dict(sorted(candidates.items())), dict(sorted(skipped.items()))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--audit', type=Path, default=Path('build/port/signatures.json'))
    parser.add_argument('--out', type=Path, default=Path('build/port/return-candidates.json'))
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    candidates, skipped = inventory(root, json.loads(args.audit.read_text()))
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(candidates, indent=2) + '\n')
    args.out.with_suffix('.skipped.json').write_text(json.dumps(skipped, indent=2) + '\n')
    print(f'{len(candidates)} verified scalar returns; {len(skipped)} other definitions left unchanged')


if __name__ == '__main__': main()
