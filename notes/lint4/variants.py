#!/usr/bin/env python3
"""lint4: generic variant scorer. Each variant is a list of (old, new) replacements on a file.

Run from the repo root: python3 notes/lint4/variants.py SPEC.py [NAME...]
SPEC.py defines FILE, FUNC and V = {name: [(old, new), ...]}. Variant sources go to build/l4/<FUNC>/.
"""
import runpy
import subprocess
import sys
from pathlib import Path


def score(path, func):
    r = subprocess.run(["nice", "-n", "19", "python3", "tools/scope/scope.py", str(path), func],
                       capture_output=True, text=True)
    if "\nMATCH" in "\n" + r.stdout:
        return "MATCH"
    return next((l for l in r.stdout.splitlines() if "differ" in l), (r.stdout + r.stderr)[-300:])[:96]


def main():
    spec = runpy.run_path(sys.argv[1])
    src = Path(spec["FILE"]).read_text()
    out = Path("build/l4") / spec["FUNC"]
    out.mkdir(parents=True, exist_ok=True)
    for name in sys.argv[2:] or spec["V"]:
        s = src
        for old, new in spec["V"][name]:
            if old not in s:
                print(f"{name:16s} SPEC ERROR: {old[:60]!r} not found")
                break
            s = s.replace(old, new)
        else:
            p = out / f"{name}.c"
            p.write_text(s)
            print(f"{name:16s} {score(p, spec['FUNC'])}")


if __name__ == "__main__":
    main()
