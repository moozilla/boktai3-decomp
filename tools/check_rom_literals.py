#!/usr/bin/env python3
"""Fail on C initializers that hold a ROM function's address as an integer.

A table written `u32 t[] = {0x817C359, ...}` matches byte for byte, but the
addresses don't follow the code when it moves, and the shift test can't see
it because the shift opens a gap in the data region only. Name the functions
instead (`void *t[] = {Sabata_UpdateX, ...}`, or a typed function-pointer table).
Byte and halfword arrays are read as little-endian words too, so a table of
{key, callback} pairs written out as bytes is caught as well.
"""
import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
funcs = {}
for r in csv.DictReader(open(ROOT / "symbols/functions.csv")):
    funcs[int(r["addr"], 16) | (1 if r["mode"] == "thumb" else 0)] = r["name"]
INIT = re.compile(r"^[A-Za-z_][^;=(]*?\b(\w+)\s*(?:\[[^\]]*\]\s*)*=\s*\{(.*?)\};", re.M | re.S)
SMALL = [(re.compile(r"\b(u8|s8|char)\b"), 1), (re.compile(r"\b(u16|s16|short)\b"), 2)]
NUM = re.compile(r"(?<![\w.])(0[xX][0-9A-Fa-f]+|\d+)\b")
bad = 0
for src in sorted((ROOT / "src").rglob("*.c")):
    text = re.sub(r"/\*.*?\*/|//[^\n]*", "", src.read_text(), flags=re.S)
    for m in INIT.finditer(text):
        line = text.count("\n", 0, m.start()) + 1
        values = []
        for v in NUM.findall(m.group(2)):
            n = int(v, 16) if v[:2].lower() == "0x" else int(v)
            values.append(n)
            if n in funcs:
                print(f"{src.relative_to(ROOT)}:{line}: {m.group(1)} holds {v}, the address of {funcs[n]}")
                bad += 1
        decl = m.group(0)[:m.group(0).index("=")]
        size = next((n for r, n in SMALL if r.search(decl) and "*" not in decl), 0)
        if size:
            per = 4 // size
            for i in range(0, len(values) - per + 1, per):
                w = sum((values[i + k] & ((1 << (8 * size)) - 1)) << (8 * size * k) for k in range(per))
                if w in funcs:
                    print(f"{src.relative_to(ROOT)}:{line}: {m.group(1)} holds the address of {funcs[w]} "
                          f"as {size}-byte elements {i}..{i + per - 1}")
                    bad += 1
sys.exit(1 if bad else 0)
