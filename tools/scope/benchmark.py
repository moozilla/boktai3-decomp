"""Time independent scope commands and require identical output and evidence.

Run from the repository root with build/venv/bin/python -m tools.scope.benchmark.
The default pair changes one field access in each draft. To test your own
drafts, pass a function name followed by one or more self-contained C files.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import statistics
import subprocess
import sys
import tempfile
import time


TUTORIAL = "TutorialOtenko_ConfigureInteractionChildFromScript"
COMMANDS = {"diff": [], "inverse": ["inverse"], "probe": ["probe"], "why": ["why", "all"]}


def example():
    src = Path("src/ui/title/tutorial_otenko.c").read_text()
    head, function = src.split("void " + TUTORIAL + "(void)\n{", 1)
    head += "void " + TUTORIAL + "(void)\n{"
    drafts = []
    for name, edit in [("store", "slot->handler.orientation = Script_GetKeywordValue('r', 0);"),
                       ("test", "if (slot->handler.orientation)")]:
        if function.count(edit) != 1:
            raise SystemExit("example changed, pass a function name and draft files")
        drafts.append((name, head + function.replace(edit, edit.replace("slot->handler.", "handler->"))))
    return drafts + [("typed", src)]


def evidence(folder):
    """Fingerprint the actual dumps, line info and object behind a report."""
    h = hashlib.sha256()
    paths = [folder / f for f in ("u.i", "u.s", "a.s", "u.o", "stderr.txt", "names.txt")]
    for path in paths + sorted(folder.glob("u.i.*")):
        if path.is_file():
            h.update(path.name.encode())
            h.update(hashlib.sha256(path.read_bytes()).digest())
    return h.digest()


def run(source, func, cmd, reuse):
    args = [sys.executable, "-m", "tools.scope.scope", str(source), func, *COMMANDS[cmd]]
    env = {k: v for k, v in os.environ.items()
           if not k.startswith(("AGBCC_", "CSE_", "SCOPE_")) or k == "SCOPE_SERVER"}
    env.update(SCOPE_RUN=source.parent.name, SCOPE_STATS="1", SCOPE_REUSE=str(int(reuse)))
    start = time.perf_counter()
    r = subprocess.run(args, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    elapsed = time.perf_counter() - start
    lines = r.stdout.splitlines(keepends=True)
    events = [s for s in lines if s.startswith("scope counts ")]
    result = "".join(s for s in lines if not s.startswith("scope counts "))
    if (r.returncode not in (0, 1) or len(events) != 1 or "Traceback (most recent" in result
            or "FAILED:" in result or not (source.parent / func / "u.o").is_file()):
        raise SystemExit(f"{cmd} did not produce a complete result\n" + r.stdout[-1200:])
    counts = json.loads(events[0].removeprefix("scope counts "))
    if not (counts.get("diagnostic", 0) + counts.get("diagnostic_hit", 0)):
        raise SystemExit(f"{cmd} did not inspect a compiler product")
    result = re.sub(r"\bcompile \d+(?:\.\d+)?s\b", "compile TIME", result)
    return elapsed, counts, (r.returncode, result, evidence(source.parent / func))


def measure(source, func, name, cmd, rounds):
    reference = None
    for label, reuse, count in [("off", False, rounds), ("first", True, 1), ("warm", True, rounds)]:
        times, work = [], []
        for _ in range(count):
            elapsed, counts, result = run(source, func, cmd, reuse)
            if reference is None:
                reference = result
            if result != reference:
                difference = "report" if result[:2] != reference[:2] else "compiler evidence"
                raise SystemExit(f"{name} {cmd} {label} differs from reference in {difference}")
            times.append(elapsed)
            work.append([counts.get(k, 0) for k in ("diagnostic", "trace", "bytes", "assembly", "prefix", "prefix_hit")])
        stages = [statistics.median(ns) for ns in zip(*work)]
        print(f"{name:<15} {cmd:<8} {label:<5}  {1000 * statistics.median(times):7.1f}"
              f""
              + "".join(f" {n:6g}" for n in stages), flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("function", nargs="?")
    parser.add_argument("drafts", nargs="*", type=Path)
    parser.add_argument("--rounds", type=int, default=3, help="samples for off and warm medians")
    parser.add_argument("--commands", choices=COMMANDS, nargs="+", default=["diff", "inverse", "probe"])
    args = parser.parse_args()
    if args.rounds < 1:
        parser.error("--rounds must be positive")
    if args.function and (not args.drafts or not re.fullmatch(r"[A-Za-z_]\w*", args.function)):
        parser.error("provide a function name followed by one or more C files")
    drafts = [(p.stem, p.read_text()) for p in args.drafts] if args.function else example()
    root = Path("build/scope")
    root.mkdir(parents=True, exist_ok=True)
    print("draft           command  reuse       ms   full  trace  forks     as    new shared")
    # Each edit replaces the same path in a new private run. Commands can
    # share previous compiler products, just as in an actual investigation.
    with tempfile.TemporaryDirectory(dir=root, prefix="timing-") as folder:
        source = root / Path(folder).name / "draft.c"
        for label, text in drafts:
            source.write_text(text)
            for command in args.commands:
                if not args.function and label == "typed" and command != "diff":
                    continue  # verify the successful edit without probing an exact match
                measure(source, args.function or TUTORIAL, label, command, args.rounds)


if __name__ == "__main__":
    main()
