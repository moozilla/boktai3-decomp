#!/usr/bin/env python3
"""Fail on C initializers that hold a ROM function's address as an integer.

A table written `u32 t[] = {0x817C359, ...}` matches byte for byte, but the
addresses don't follow the code when it moves, and the shift test can't see
it because the shift opens a gap in the data region only. Name the functions
instead (`void *t[] = {Sabata_UpdateX, ...}`, or a typed function-pointer table).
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
NUM = re.compile(r"(?<![\w.])(0[xX][0-9A-Fa-f]+|\d+)\b")
bad = 0
for src in sorted((ROOT / "src").rglob("*.c")):
    text = re.sub(r"/\*.*?\*/|//[^\n]*", "", src.read_text(), flags=re.S)
    for m in INIT.finditer(text):
        for v in NUM.findall(m.group(2)):
            n = int(v, 16) if v[:2].lower() == "0x" else int(v)
            if n in funcs:
                line = text.count("\n", 0, m.start()) + 1
                print(f"{src.relative_to(ROOT)}:{line}: {m.group(1)} holds {v}, the address of {funcs[n]}")
                bad += 1
sys.exit(1 if bad else 0)
