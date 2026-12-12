"""Reproduce the 2026-12-12 grouping-loop evaluation using a prepared Scope checkout.

Run from the repository root. Uses the historical C and project headers in
git, and the current diagnostic compiler, symbols, ROM and generated files.
Writes only under build/scope. Checks every unchanged historical unit first.
"""
import argparse
from collections import Counter
import hashlib
import io
import json
import os
from pathlib import Path
import re
import statistics
import subprocess
import sys
import tarfile
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import concessions


BASE = "3b1f5b12fc"
RUN = "grouping-dec12"
WORK = Path("build/scope") / RUN
# The linter's unexcused non-player grouping-loop sites at BASE. The
# function is the caller for two sites in file-local inline helpers.
CASES = [
    ("ContactActor_UpdateRetreat", "bosses/count/ContactActor_UpdateRetreat", [14, 58, 63]),
    ("BatFlockBat_Wander", "effects/bat_flock", [447, 448, 449, 450]),
    ("ResourceRegistry_AllocateEntry", "engine/resource_registry", [16]),
    ("Random_InitValueTable", "engine/video/anim/Random_InitValueTable", [81]),
    ("Otenko_EnterProjectedIdle", "npc/otenko/Otenko_EnterProjectedIdle", [32]),
    ("PileDriverRig_TickRise", "objects/pile_driver/PileDriverRig_TickRise", [26]),
    ("SceneActorRegistry_UpdateActors", "scene/actor/registry/SceneActorRegistry_UpdateActors", [33]),
    ("TutorialOtenko_ConfigureInteractionChildFromScript", "ui/title/tutorial_otenko", [2288]),
    ("DarkLoan_CreateHiddenDisplay", "ui/town/dark_loan", [726]),
]


def unwrap(text, sites):
    """Remove only the two loop tokens. Preserve braces and line numbers."""
    code = concessions.strip(text)
    for site in sites:
        depth, i = 1, site.offset - 1
        while depth and i >= 0:
            depth += (code[i] == "}") - (code[i] == "{")
            i -= 1
        left = re.search(r"\bdo\s*$", code[:i + 1])
        right = re.compile(r"\}\s*while\s*\(\s*0\s*\)\s*;").match(code, site.offset)
        if depth or not left or not right:
            raise ValueError(f"Unexpected grouping syntax at line {site.line}")
        text = (text[:left.start()] + "  " + text[left.start() + 2:site.offset + 1]
                + re.sub(r"[^\n]", " ", text[site.offset + 1:right.end()]) + text[right.end():])
    return text


def historical_inputs():
    paths = [f"src/{stem}.c" for _, stem, _ in CASES]
    archive = subprocess.check_output(["git", "archive", BASE, "include", *paths])
    with tarfile.open(fileobj=io.BytesIO(archive)) as data:
        sources = {m.name: data.extractfile(m).read().decode() for m in data if m.isfile()}

    def redirect(m):
        # -iquote . resolves these before the checkout's current -I include.
        path = "include/" + m[1]
        return f'#include "{WORK / path}"' if path in sources else m[0]

    def write(path, text):
        dest = WORK / path
        dest.parent.mkdir(parents=True, exist_ok=True)
        content = re.sub(r'^[ \t]*#[ \t]*include[ \t]*["<]([^">]+)[">]', redirect, text, flags=re.M)
        if not dest.is_file() or dest.read_text() != content:
            dest.write_text(content)
        return dest

    for path, text in sources.items():
        if path.startswith("include/"):
            write(path, text)
    for (func, _, lines), path in zip(CASES, paths):
        text = sources[path]
        sites = [s for s in concessions.sites(text, path, kinds=("grouping-loop",)) if not s.excused]
        if [s.line for s in sites] != lines:
            raise ValueError(f"{path} does not reproduce the frozen linter sites")
        yield func, write(func + "-original.c", text), False
        for group in [[s] for s in sites] + ([sites] if len(sites) > 1 else []):
            tag = "-".join(str(site.line) for site in group)
            yield func, write(f"{func}-{tag}.c", unwrap(text, group)), True


def run(func, src, inverse, mode):
    command = [sys.executable, "tools/scope/scope.py", str(src), func]
    report = WORK / func / "inverse.json"
    if inverse:
        command.append("inverse")
    env = dict(os.environ, SCOPE_STATS="1", SCOPE_RUN=RUN, SCOPE_REUSE="0" if mode == "off" else "1")
    start = time.perf_counter()
    result = subprocess.run(command, capture_output=True, text=True, env=env)
    seconds = time.perf_counter() - start
    log = WORK / f"{mode}-{src.stem}.log"
    log.write_text(result.stdout + result.stderr)
    if result.returncode or (not inverse and not re.search("^MATCH$", result.stdout, re.M)):
        raise SystemExit(f"{src} failed, see {log}")
    if inverse:
        data = report.read_bytes()
        (WORK / f"{mode}-{src.stem}.json").write_bytes(data)
        trials = json.loads(data)["trials"]
        exact = sorted({t["kind"] for t in trials if t.get("result", {}).get("mismatch") == 0})
        stats = re.search(r"^scope counts (\{.*\})", result.stdout + result.stderr, re.M)
        print(f"{src.stem:62} {seconds:6.3f}s  {', '.join(exact) or 'no exact diagnostic'}")
        return seconds, bool(exact), json.loads(stats[1]), hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compare", action="store_true", help="also run twice with product reuse and check reports")
    args = parser.parse_args()
    cases = list(historical_inputs())
    for func, src, inverse in cases:
        if not inverse:
            run(func, src, False, "off")
    print(f"Historical originals match for all {len(CASES)} functions")
    hashes = {}
    for mode in (["off", "enabled", "warm"] if args.compare else ["off"]):
        timings, totals, hits = [], Counter(), 0
        for func, src, inverse in cases:
            if not inverse:
                continue
            seconds, exact, stats, digest = run(func, src, True, mode)
            if hashes.setdefault(src, digest) != digest:
                raise SystemExit(f"Different inverse report for {src} with {mode}")
            timings.append(seconds)
            hits += exact
            totals.update(stats)
        print(f"{mode}  {hits}/{len(timings)} exact diagnostics in {sum(timings):.3f}s"
              f"  median {statistics.median(timings):.3f}s  {dict(totals)}")


if __name__ == "__main__":
    main()
