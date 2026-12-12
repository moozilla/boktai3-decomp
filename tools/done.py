#!/usr/bin/env python3
"""The definition of done (docs/DONE.md) as a checklist with today's values.

  python3 tools/done.py              the checklist; runs the linter (warm compile cache: ~10 s)
  python3 tools/done.py --no-lint    linter figures from PROGRESS.md instead (as of its last
                                     regeneration; instant)
  python3 tools/done.py --list-target  the fixed source-quality target set: one line per
                                     function with an "objectionable" warning (track 2)

It reads what the other tools already wrote (PROGRESS.json, PROGRESS.md, coverage/ledger.tsv,
coverage/frontier.tsv, coverage/SUMMARY.md, notes/review/blind.tsv) and runs only
`tools/concessions.py`. It never builds the ROM, replays anything or rebuilds the ledger: the
slow checks (ROM build, shift test, port replays, unit tests) are listed as MANUAL with their
command. Status: PASS (at target), OPEN (not yet), MANUAL (run the command), INFO (reported,
not a gate), DECIDE (the owner has not chosen the target yet).
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import re
import subprocess
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ROM_SHA1 = "2651c5e6"  # prefix of the ROM's SHA-1 (README.md)

# Track 2. The two parked-constant kinds are "cosmetic or unprovable" (B); every other
# warning kind, including kinds the linter adds later, is "a reviewer would object" (A).
B_KINDS = ("literal-local", "literal-param")
# B is frozen at its 2026-12-06 values: it may fall, never rise.
B_CEILING = {"literal-local": 1694, "literal-param": 2876, "steering-debt": 4940}

LINT_LINE = re.compile(r"^(\S+?):(\d+): (warning|error) \[([\w-]+)\] ?(.*)$")
# Reviewed decision-8 calls (docs/DECISIONS.md row 8): literal-param sites an independent
# review passed. Each row excuses at most one matching linter site from the frozen
# comparison, so any unlisted rise still fails.
DECISION8_CALLS = ROOT / "notes" / "review" / "decision8_calls.tsv"
LINT_TOTAL = re.compile(r"^(error|warning)\s+([\w-]+)\s+([\d,]+)\s*$")
DEBT = re.compile(r"^steering debt: ([\d,]+)")


def num(text: str) -> int:
    return int(text.replace(",", ""))


# --- linter ------------------------------------------------------------------------------

def run_linter() -> str:
    python = ROOT / "build" / "venv" / "bin" / "python"
    exe = str(python) if python.exists() else sys.executable
    # The sites go to stdout and the totals to stderr.
    r = subprocess.run([exe, str(ROOT / "tools" / "concessions.py")], cwd=ROOT,
                       capture_output=True, text=True)
    return r.stdout + "\n" + r.stderr


def parse_linter(text: str) -> dict:
    """{'errors': {kind: n}, 'warnings': {kind: n}, 'debt': n, 'sites': [(path, line, kind)],
    'texts': [site text, parallel to sites]}"""
    out = {"errors": {}, "warnings": {}, "debt": None, "sites": [], "texts": []}
    for line in text.splitlines():
        m = LINT_LINE.match(line)
        if m:
            out["sites"].append((m.group(1), int(m.group(2)), m.group(4)))
            out["texts"].append(m.group(5))
            continue
        m = LINT_TOTAL.match(line)
        if m:
            out["errors" if m.group(1) == "error" else "warnings"][m.group(2)] = num(m.group(3))
            continue
        m = DEBT.match(line)
        if m:
            out["debt"] = num(m.group(1))
    return out


def lint_from_progress(text: str) -> dict:
    """The same totals from PROGRESS.md's two tables (scored kinds are the linter's errors)."""
    out = {"errors": {}, "warnings": {}, "debt": None, "sites": []}
    section = None
    for line in text.splitlines():
        if line.startswith("| Concession sites"):
            section = "errors"
        elif line.startswith("| Warnings"):
            section = "warnings"
        elif not line.startswith("|"):
            section = None if line.strip() else section
        m = re.match(r"^\| `([\w-]+)`(?: \(tracked, not scored\))? \| ([\d,]+)", line)
        if m and section and "tracked" not in line:
            if num(m.group(2)):
                out[section][m.group(1)] = num(m.group(2))
        m = re.search(r"Steering debt[^*]*\*\*([\d,]+)\*\*", line)
        if m:
            out["debt"] = num(m.group(1))
    return out


FUNC_HEAD = re.compile(r"^[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\(")


def enclosing_function(lines: list[str], lineno: int) -> str | None:
    """The function a 1-based line sits in: the nearest definition header above it (a line
    at column 0 with a name and a parenthesis, not a declaration). Approximate."""
    for i in range(min(lineno, len(lines)) - 1, -1, -1):
        line = lines[i]
        if line[:1] in ("#", " ", "\t", "}", "/", "") or line.rstrip().endswith(";"):
            continue
        m = FUNC_HEAD.match(line)
        if m and m.group(1) not in ("if", "while", "for", "switch", "return", "sizeof"):
            return m.group(1)
    return None


def target_set(sites: list[tuple[str, int, str]]) -> dict[tuple[str, str], Counter]:
    """(path, function) -> kinds, for every A-kind warning site."""
    cache: dict[str, list[str]] = {}
    out: dict[tuple[str, str], Counter] = {}
    for path, line, kind in sites:
        if kind in B_KINDS:
            continue
        if path not in cache:
            try:
                cache[path] = (ROOT / path).read_text(errors="replace").split("\n")
            except OSError:
                cache[path] = []
        name = enclosing_function(cache[path], line) or f"(file scope, line {line})"
        out.setdefault((path, name), Counter())[kind] += 1
    return out


def call_args(text: str, helper: str) -> list[list[str]]:
    """The argument lists of every `helper(...)` call in a linter site's text."""
    pattern = rf"\b{re.escape(helper)}\(([^()]*(?:\([^()]*\)[^()]*)*)\)"
    return [[a.strip() for a in m.group(1).split(",")] for m in re.finditer(pattern, text)]


def decision8_matches(lint: dict, rows: list[dict], read=None) -> int:
    """How many listed decision-8 rows match a distinct literal-param site: same file, same
    enclosing function, a call to the listed helper with the listed mask as an argument."""
    read = read or (lambda path: (ROOT / path).read_text(errors="replace").split("\n"))
    texts = lint.get("texts") or [""] * len(lint["sites"])
    cache: dict[str, list[str]] = {}
    used: set[int] = set()
    matched = 0
    for row in rows:
        for i, (path, line, kind) in enumerate(lint["sites"]):
            if i in used or kind != "literal-param" or path != row["file"]:
                continue
            if not any(row["mask"] in args for args in call_args(texts[i], row["helper"])):
                continue
            if path not in cache:
                try:
                    cache[path] = read(path)
                except OSError:
                    cache[path] = []
            if enclosing_function(cache[path], line) != row["function"]:
                continue
            used.add(i)
            matched += 1
            break
    return matched


def decision8_rows() -> list[dict]:
    return read_tsv(DECISION8_CALLS) if DECISION8_CALLS.exists() else []


# --- other sources -----------------------------------------------------------------------

def read_tsv(path: Path) -> list[dict]:
    with path.open(newline="") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def port_figures(ledger: list[dict], frontier: list[dict]) -> dict:
    """Partition the C progress inventory (ledger rows with in_progress == yes)."""
    cls = {r["address"]: r["class"] for r in frontier}
    rows = [r for r in ledger if r["in_progress"] == "yes"]
    c = Counter()
    for r in rows:
        kind = r["rom_agreement_kind"]
        if kind == "play":
            c["ordinary"] += 1
        elif kind == "staged-on-both":
            c["staged"] += 1
        elif kind == "linked-scripted-peer":
            # DECISIONS row 21: linked play is its own class, beside the agreed totals.
            c["linked play, scripted peer"] += 1
        elif r["port_recipes"] and cls.get(r["address"]) != "never called":
            c["entered, no agreement"] += 1
        else:
            c[cls.get(r["address"], "unclassified")] += 1
    total = len(rows)
    never = c["never called"]
    peer = c["needs a peer or hardware"]
    return {"total": total, "counts": c, "reachable": total - never,
            "one_console": total - never - peer, "agreed": c["ordinary"] + c["staged"]}


def matching_figures(progress: dict) -> dict:
    fns = [f for cat in progress["categories"] for u in cat["units"] for f in u["functions"]]
    exact = sum(1 for f in fns if f[3] == 100 and f[4] == 0)
    sub = sum(1 for f in fns if f[0].startswith("sub_"))
    units = [u["name"] for cat in progress["categories"] for u in cat["units"]]
    return {"functions": len(fns), "exact": exact, "sub": sub,
            "tentative_units": sum("tentative" in n for n in units), "units": len(units)}


def tree_counts() -> dict:
    nonmatching = 0
    ram, rom = set(), set()
    for tree in ("src", "include"):
        for path in (ROOT / tree).rglob("*.[ch]"):
            text = path.read_text(errors="replace")
            if tree == "src":
                nonmatching += len(re.findall(r"^#ifdef NONMATCHING", text, re.M))
            for name in re.findall(r"\bgUnk_([0-9A-Fa-f]{8})\b", text):
                (rom if name.startswith("08") else ram).add(name)
    return {"nonmatching": nonmatching, "gunk_ram": len(ram), "gunk_rom": len(rom)}


def low_confidence() -> tuple[int, int]:
    with (ROOT / "symbols" / "functions.csv").open(newline="") as f:
        rows = list(csv.DictReader(f))
    return sum(r["confidence"] == "low" for r in rows), len(rows)


def data_figures(text: str) -> dict:
    def pct(pattern):
        m = re.search(pattern, text)
        return float(m.group(1)) if m else None
    return {"rom": pct(r"ROM data matched: ([\d.]+)%"),
            "no_scripts": pct(r"Data without scripts: \*\*([\d.]+)%"),
            "identified": pct(r"format identified[^:]*: ([\d.]+)%"),
            "gcl": pct(r"Matched \(decompiles, recompiles byte-exact and is named\): ([\d.]+)%")}


def script_checks(units=None):
    """Check full integer counts without rounding the percentages printed in PROGRESS.md."""
    import romdata
    sc = romdata.script_figures(romdata.measure() if units is None else units)
    body = (sc["code"] == 560840 and sc["procedures"] == 5616 and sc["main"] is not None)
    structure = sc["linked"] == 67986 and sc["preserved"] == 0 and sc["unaccounted"] == 0
    named = body and sc["matched"] == sc["code"] and sc["main"] == "matched"
    return [
        ("PASS" if body else "OPEN", "GCL recompiled from editable source (gcl/progress.csv)",
         f"{sc['code']:,} bytes, {sc['procedures']:,} procedures, main {sc['main'] or 'missing'}",
         "560,840 bytes, 5,616 procedures and main"),
        ("PASS" if structure else "OPEN", "GCL directory, lengths, save signature and alignment",
         f"{sc['linked']:,} linked, {sc['preserved']} preserved, {sc['unaccounted']} unaccounted",
         "67,986 linked, 0 preserved, 0 unaccounted"),
        ("PASS" if not sc["unknown"] and structure else "OPEN", "GCL bytes of unknown purpose",
         f"{sc['unknown']:,}", "0"),
        ("PASS" if named else "OPEN", "GCL code with evidence for all required names",
         f"{sc['matched']:,} bytes, {sc['named']:,} procedures", "all procedures and main"),
        ("MANUAL", "Reproduce the GCL manifest", "python3 -m tools.gclsubset check", "exact"),
    ]


def rom_build() -> tuple[str, str]:
    rom = ROOT / "build" / "boktai3.gba"
    if not rom.exists():
        return "MANUAL", "no build/boktai3.gba here: run `make`"
    ok = hashlib.sha1(rom.read_bytes()).hexdigest().startswith(ROM_SHA1)
    newest = max((p.stat().st_mtime for t in ("src", "include") for p in (ROOT / t).rglob("*.[ch]")),
                 default=0)
    stale = " (older than the newest source: rebuild)" if newest > rom.stat().st_mtime else ""
    return ("PASS" if ok and not stale else "OPEN" if not ok else "MANUAL"), \
        ("SHA-1 matches" if ok else "SHA-1 differs") + stale


def replays_differing(summary: str) -> tuple[int, int] | None:
    """(replays that differ from the ROM, of which deliberate controls). A recipe named
    `...-control` is kept to differ (auto/t77-implicit-intro-control: no battery)."""
    m = re.search(r"ROM evidence: ([\d,]+) different", summary)
    if not m:
        return None
    controls = len(re.findall(r"^- `[^`]*-control` first differs", summary, re.M))
    return num(m.group(1)), controls


def blind_counts() -> Counter:
    path = ROOT / "notes" / "review" / "blind.tsv"
    return Counter(r["verdict"] for r in read_tsv(path)) if path.exists() else Counter()


# --- report ------------------------------------------------------------------------------

def checklist(lint: dict, lint_source: str) -> list[tuple[str, list[tuple[str, str, str, str]]]]:
    """[(track, [(status, item, today, target)])]"""
    progress = json.loads((ROOT / "PROGRESS.json").read_text())
    progress_md = (ROOT / "PROGRESS.md").read_text()
    summary = (ROOT / "coverage" / "SUMMARY.md").read_text()
    m = matching_figures(progress)
    t = tree_counts()
    p = port_figures(read_tsv(ROOT / "coverage" / "ledger.tsv"),
                     read_tsv(ROOT / "coverage" / "frontier.tsv"))
    d = data_figures(progress_md)
    low, named = low_confidence()
    blind = blind_counts()

    def st(ok: bool) -> str:
        return "PASS" if ok else "OPEN"

    errors = sum(lint["errors"].values())
    a = {k: n for k, n in lint["warnings"].items() if k not in B_KINDS}
    a_total = sum(a.values())
    tracks = []

    build_status, build_note = rom_build()
    tracks.append(("1. Matching", [
        (st(m["exact"] == m["functions"]), "functions byte-identical, no concession (PROGRESS.json)",
         f"{m['exact']:,} / {m['functions']:,}", f"{m['functions']:,}"),
        (st(t["nonmatching"] == 0), "#ifdef NONMATCHING drafts in src/", f"{t['nonmatching']}", "0"),
        (st(errors == 0), f"linter errors ({lint_source})",
         f"{errors} ({', '.join(f'{k} {n}' for k, n in lint['errors'].items()) or 'none'})", "0"),
        (build_status, "ROM build: `make` prints build/boktai3.gba: OK", build_note, "OK"),
        ("MANUAL", "shift test: `make shifttest`", "not run here", "every screenshot the same"),
        ("MANUAL", "port replays: `make port-verify`", "not run here", "every movie MATCH"),
        ("MANUAL", "unit tests: `python3 tools/test_all.py`", "not run here", "no failing directory"),
    ]))

    d8 = decision8_matches(lint, decision8_rows())
    b_rows = []
    for k in B_KINDS:
        n = lint["warnings"].get(k, 0)
        if k == "literal-param" and d8:
            b_rows.append((st(n - d8 <= B_CEILING[k]), f"B: `{k}` (frozen, may only fall)",
                           f"literal-param: {n - d8:,} (+{d8} reviewed decision-8 calls, listed)",
                           f"<= {B_CEILING[k]:,}"))
        else:
            b_rows.append((st(n <= B_CEILING[k]), f"B: `{k}` (frozen, may only fall)",
                           f"{n:,}", f"<= {B_CEILING[k]:,}"))
    debt = lint["debt"]
    target_note = ""
    if lint["sites"]:
        target_note = f" at {len(target_set(lint['sites'])):,} places (functions or declarations)"
    tracks.append(("2. Source quality", [
        (st(a_total == 0), "A: objectionable warning uses, unexcused (`--list-target`)",
         f"{a_total:,}{target_note} ({', '.join(f'{k} {n}' for k, n in sorted(a.items(), key=lambda x: -x[1]))})",
         "0, or each in the residue list"),
        *b_rows,
        (st(debt is not None and debt <= B_CEILING["steering-debt"]), "B: steering debt (frozen)",
         f"{debt:,}" if debt is not None else "?", f"<= {B_CEILING['steering-debt']:,}"),
        ("INFO", "blind review verdicts (not a gate)",
         f"natural {blind['natural']:,}, minor {blind['minor']:,}, contrived {blind['contrived']:,}", "-"),
    ]))

    c = p["counts"]
    one_left = p["one_console"] - p["agreed"]
    diff = replays_differing(summary)
    tracks.append(("3. Source port", [
        ("INFO", "C functions, less never called (dead, out of scope), = reachable",
         f"{p['total']:,} - {c['never called']:,} = {p['reachable']:,}", "-"),
        ("DECIDE", "needs a link peer or hardware", f"{c['needs a peer or hardware']:,} not entered",
         "out of scope, or a two-console fixture"),
        (st(one_left == 0), "agreed of the one-console reachable functions",
         f"{p['agreed']:,} / {p['one_console']:,} ({100 * p['agreed'] / p['one_console']:.2f}%)",
         f"{p['one_console']:,} less the accepted residue"),
        ("INFO", "  of which ordinary play / staged on both", f"{c['ordinary']:,} / {c['staged']:,}", "-"),
        ("INFO", "linked play, scripted peer (own class, beside the totals; DECISIONS row 21)",
         f"{c['linked play, scripted peer']:,} agreed only there", "-"),
        ("INFO", "  left: entered no agreement / linked only / real play / near a save / stageable",
         f"{c['entered, no agreement']:,} / {c['linked play, scripted peer']:,} / {c['needs real play']:,} / "
         f"{c['near a save']:,} / {c['stageable']:,} = {one_left:,}", "0"),
        (st(diff is not None and diff[0] == diff[1]),
         "ledger replays that differ from the ROM, other than deliberate controls",
         f"{diff[0] - diff[1]} ({diff[0]} differ, {diff[1]} a control)" if diff else "?", "0"),
    ]))

    tracks.append(("4. Names and data", [
        (st(m["sub"] == 0), "functions still named sub_XXXXXXXX", f"{m['sub']:,}", "0"),
        (st(t["gunk_ram"] == 0), "RAM objects still named gUnk_ (src/, include/)", f"{t['gunk_ram']}", "0"),
        ("DECIDE", "ROM tables still named gUnk_08...", f"{t['gunk_rom']:,}", "0, or out of scope"),
        ("INFO", "units marked (tentative); functions.csv confidence=low",
         f"{m['tentative_units']} of {m['units']}; {low:,} of {named:,}", "-"),
        (st(d["no_scripts"] is not None and d["identified"] is not None
            and d["no_scripts"] >= d["identified"]),
         "ROM data without scripts that round-trips (PROGRESS.md)", f"{d['no_scripts']}%",
         f">= identified share ({d['identified']}%)"),
        *script_checks(),
    ]))
    return tracks


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--no-lint", action="store_true", help="read linter totals from PROGRESS.md")
    ap.add_argument("--list-target", action="store_true", help="list the track-2 target set")
    args = ap.parse_args(argv)

    if args.list_target:
        targets = target_set(parse_linter(run_linter())["sites"])
        for (path, name), kinds in sorted(targets.items()):
            print(f"{path}\t{name}\t{', '.join(f'{k} {n}' for k, n in sorted(kinds.items()))}")
        print(f"{len(targets):,} functions, {sum(sum(k.values()) for k in targets.values()):,} sites",
              file=sys.stderr)
        return 0

    if args.no_lint:
        lint, source = lint_from_progress((ROOT / "PROGRESS.md").read_text()), "PROGRESS.md"
    else:
        lint, source = parse_linter(run_linter()), "tools/concessions.py"
    if not lint["warnings"] or lint["debt"] is None:
        print(f"done.py: could not read the linter totals from {source}", file=sys.stderr)
        return 2
    open_items = 0
    for track, items in checklist(lint, source):
        print(f"\n{track}")
        for status, item, today, target in items:
            open_items += status == "OPEN"
            print(f"  {status:6s} {item}\n         today {today}; target {target}")
    print(f"\n{open_items} OPEN items. Definitions and stopping rules: docs/DONE.md")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
