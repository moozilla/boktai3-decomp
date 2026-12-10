#!/usr/bin/env python3
"""lint4: the "start wandering" statement macro at every site (run from the repo root).

Forms of the macro (in the header) and the sites:
  START4 (Randomize; speed = 448; verticalStep = 96; SetState(3)): TickRise, TickHoverSelection
  START2 (Randomize; SetState(3)): CheckContactTransition, TickSubjectAction x2, TickContactPause
Each form is tried with and without a trailing `return;` inside the do-while(0).
Writes build/l4/pdr/w_*.c and scores them with scope.
"""
import re
import subprocess
from pathlib import Path

D = Path("src/objects/pile_driver")
OUT = Path("build/l4/pdr")
OUT.mkdir(parents=True, exist_ok=True)

S4 = ("PileDriverRig_RandomizeMovement(rig);", "rig->speed = 448;", "rig->verticalStep = 96;",
      "PileDriverRig_SetState(rig, 3);")
S2 = ("PileDriverRig_RandomizeMovement(rig);", "PileDriverRig_SetState(rig, 3);")


def macro(name, stmts, ret):
    body = " ".join(s.replace("rig", "(rig)") for s in stmts)
    return f"#define {name}(rig) do {{ {body}{' return;' if ret else ''} }} while (0)\n"


def replace_seq(text, stmts, name, drop_return):
    lines = text.split("\n")
    out, i, n = [], 0, 0
    while i < len(lines):
        window = [l.strip() for l in lines[i:i + len(stmts)]]
        if tuple(window) == stmts:
            indent = re.match(r"\s*", lines[i]).group(0)
            out.append(f"{indent}{name}(rig);")
            i += len(stmts)
            n += 1
            if drop_return and i < len(lines) and lines[i].strip() == "return;":
                i += 1
            continue
        out.append(lines[i])
        i += 1
    return "\n".join(out), n


def plain_rise(text):
    # TickRise's grouping loop removed: its statements, then the return
    return re.sub(r"\n\s*// The loop's end note.*?\n.*?\n\s*do \{\n(.*?)\n(\s*return;)\n\s*\} while \(0\);",
                  lambda m: "\n" + m.group(1) + "\n" + m.group(2), text, flags=re.S)


def score(path, func):
    r = subprocess.run(["nice", "-n", "19", "python3", "tools/scope/scope.py", str(path), func],
                       capture_output=True, text=True)
    if "\nMATCH" in "\n" + r.stdout:
        return "MATCH"
    return next((l for l in r.stdout.splitlines() if "differ" in l), r.stdout[-200:] + r.stderr[-200:])[:80]


def main():
    plan = [("START4", S4, ["PileDriverRig_TickRise", "PileDriverRig_TickHoverSelection"]),
            ("START2", S2, ["PileDriverRig_CheckContactTransition", "PileDriverRig_TickSubjectAction",
                            "PileDriverRig_TickContactPause"])]
    for name, stmts, funcs in plan:
        for ret in (False, True):
            print(f"== {name} {'with' if ret else 'without'} return")
            for func in funcs:
                text = plain_rise((D / f"{func}.c").read_text())
                new, n = replace_seq(text, stmts, name, drop_return=ret)
                idx = new.index("\n", new.rfind("#include")) + 1
                new = new[:idx] + macro(name, stmts, ret) + new[idx:]
                p = OUT / f"w_{func}.{name}.{int(ret)}.c"
                p.write_text(new)
                print(f"  {func:40s} sites={n} {score(p, func)}")


if __name__ == "__main__":
    main()
