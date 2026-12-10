#!/usr/bin/env python3
"""lint4: test a PileDriverRig state-change macro family at every site it would cover.

Run from the repo root: python3 notes/lint4/pdr_family.py [FORM...]
For each form, every PileDriverRig_Tick*/Check* file is rewritten so that each
`PileDriverRig_SetState(rig, N);` that ends its path (optionally followed by a
bare `return;`) uses the form, then each function is compiled with scope.
Variants are written to build/l4/pdr/ (not committed; regenerate with this script).
"""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(".")
DIR = ROOT / "src/objects/pile_driver"
OUT = ROOT / "build/l4/pdr"
OUT.mkdir(parents=True, exist_ok=True)

# function -> list of SetState state numbers whose site ends the path (eligible).
SITES = {
    "PileDriverRig_CheckContactTransition": None,
    "PileDriverRig_TickWandering": None,
    "PileDriverRig_TickKnockback": None,
    "PileDriverRig_TickReturn": None,
    "PileDriverRig_TickContactPause": None,
    "PileDriverRig_TickHideBurst": None,
    "PileDriverRig_TickRise": None,
    "PileDriverRig_TickHoverSelection": None,
    "PileDriverRig_TickSubjectAction": None,
}

FORMS = {
    # set state and return, as a statement macro
    "ret": "#define RIG_CHANGE_STATE(rig, s) do { PileDriverRig_SetState(rig, s); return; } while (0)\n",
    # set state, no return (control: the plain call)
    "noret": "#define RIG_CHANGE_STATE(rig, s) do { PileDriverRig_SetState(rig, s); } while (0)\n",
}

# The TickRise loop, as the plain statements (the macro then supplies the return).
RISE_LOOP = re.compile(r"\n\s*// The loop's end note.*?\n.*?\n\s*do \{\n(.*?)\n\s*return;\n\s*\} while \(0\);", re.S)


def rewrite(text, macro, func):
    text = RISE_LOOP.sub(lambda m: "\n" + m.group(1), text)
    lines = text.split("\n")
    out = []
    i = 0
    while i < len(lines):
        line = lines[i]
        m = re.match(r"(\s*)PileDriverRig_SetState\(rig, (\d+)\);\s*$", line)
        if m:
            nxt = lines[i + 1].strip() if i + 1 < len(lines) else ""
            if nxt == "return;":
                out.append(f"{m.group(1)}RIG_CHANGE_STATE(rig, {m.group(2)});")
                i += 2
                continue
            if nxt in ("}", "} else", "} else {") or nxt.startswith("} else") or nxt == "else" or nxt == "else {":
                out.append(f"{m.group(1)}RIG_CHANGE_STATE(rig, {m.group(2)});")
                i += 1
                continue
        out.append(line)
        i += 1
    text = "\n".join(out)
    # insert the macro after the last #include
    idx = text.rfind("#include")
    idx = text.index("\n", idx) + 1
    return text[:idx] + macro + text[idx:]


def main():
    forms = sys.argv[1:] or list(FORMS)
    for form in forms:
        print(f"== {form}")
        for func in SITES:
            src = (DIR / f"{func}.c").read_text()
            new = rewrite(src, FORMS[form], func)
            path = OUT / f"{func}.{form}.c"
            path.write_text(new)
            uses = new.count("RIG_CHANGE_STATE(rig,")
            r = subprocess.run(["nice", "-n", "19", "python3", "tools/scope/scope.py", str(path), func],
                               capture_output=True, text=True)
            res = "MATCH" if "\nMATCH" in "\n" + r.stdout else next(
                (l for l in r.stdout.splitlines() if "differ" in l), r.stdout[-200:] + r.stderr[-200:])
            print(f"  {func:40s} uses={uses}  {res[:90]}")


if __name__ == "__main__":
    main()
