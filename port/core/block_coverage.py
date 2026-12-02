"""Byte-per-block coverage of addressable game functions in the wasm port."""
import re

BASE = 0x02A00000  # above testbench scratch, below IWRAM
LIMIT = 0x03000000
DEFINE = re.compile(r'^define [^@]*@([\w.$-]+)\(')
LABEL = re.compile(r'^[-\w.$]+:(?:\s|$)')
PHI = re.compile(r'^\s+%[-\w.$]+ = phi\b')


def instrument(text, addresses, owner, unit, next_site):
    """Insert one byte store per pre-optimization IR block, keeping PHIs first."""
    result, ranges = [], []
    address = None
    pending = False
    for line in text.splitlines():
        if match := DEFINE.match(line):
            name = match[1]
            if name in addresses and owner.get(name) == unit:
                address, start = addresses[name] & ~1, next_site
                pending = True
        elif address is not None:
            if line == '}':
                ranges.append((address, start, next_site - start))
                address, pending = None, False
            elif LABEL.match(line):
                pending = True
            elif pending and line.startswith('  ') and not PHI.match(line):
                if BASE + next_site >= LIMIT:
                    raise ValueError('block coverage bitmap exceeds reserved wasm RAM')
                result.append(f'  store i8 1, ptr inttoptr (i32 {BASE + next_site} to ptr), align 1')
                next_site += 1
                pending = False
        result.append(line)
    return '\n'.join(result) + '\n', ranges, next_site
