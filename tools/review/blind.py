#!/usr/bin/env python3
"""Blind naturalness review: manifest, chunking, merging and reporting.

The verdicts come from blind reviewers (fresh agents that see only the rubric and the C);
this tool never judges anything. It needs no ROM.

  blind.py manifest [--out FILE]   every function under src/ (not src/lib): path, function,
                                   first and last line, hash of the function's text
  blind.py chunks N [--dir DIR]    split the functions without a current verdict into chunk
                                   files of about N functions, one directory together
  blind.py merge OUT... [--dir DIR]  fold reviewer output files into notes/review/blind.tsv;
                                   each OUT pairs with the chunk file of the same name
  blind.py report [--against REV]  natural / minor / contrived counts, by category, and the
                                   change against the committed table

Reviewer output: one tab-separated row per function: path, function, verdict, tags (comma
separated, or empty / "-"), evidence.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import re
import subprocess
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

TABLE = Path("notes/review/blind.tsv")
CHUNK_DIR = Path("build/review/chunks")
COLUMNS = ["path", "function", "verdict", "tags", "evidence", "hash", "commit"]
VERDICTS = ("natural", "minor", "contrived")
TAGS = {
    "parked-constant", "odd-helper", "flag-accessor", "pointer-temp", "value-reuse",
    "cast-noise", "control-flow", "decl-order", "union-or-alias", "magic-numbers", "naming",
}


# --- finding functions -------------------------------------------------------------------

def _mask(text: str) -> str:
    """Blank out comments, string and character literals and preprocessor lines, keeping
    every offset and newline, so braces and names can be matched on the code alone."""
    out = list(text)
    i, n = 0, len(text)
    line_start = True
    while i < n:
        c = text[i]
        if line_start and c in " \t":
            i += 1
            continue
        if line_start and c == "#":
            while i < n and text[i] != "\n":
                if text[i] == "\\" and i + 1 < n and text[i + 1] == "\n":
                    out[i] = " "
                    i += 2
                    continue
                out[i] = " "
                i += 1
            continue
        line_start = c == "\n"
        if text.startswith("//", i):
            while i < n and text[i] != "\n":
                out[i] = " "
                i += 1
            continue
        if text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if text[k] != "\n":
                    out[k] = " "
            i = j
            continue
        if c in "\"'":
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            for k in range(i + 1, min(j, n)):
                out[k] = " "
            i = j + 1
            continue
        i += 1
    return "".join(out)


def _names(text: str) -> list[str]:
    """Function names defined in the text, from the repo's own finder."""
    from split import source_functions

    return list(dict.fromkeys(source_functions(text, with_asm=False, resolve_aliases=False)))


DEF = r"\b%s\s*\(([^;{}()]|\([^()]*\))*\)\s*\{"


def function_spans(text: str) -> list[tuple[str, int, int]]:
    """(name, first line, last line) of each non-static top-level function definition,
    1-based and inclusive. A function-defining macro line counts as a one-line function."""
    masked = _mask(text)
    mlines = masked.split("\n")
    spans = []
    for name in _names(text):
        found = None
        for m in re.finditer(DEF % re.escape(name), masked):
            if masked.count("{", 0, m.start()) == masked.count("}", 0, m.start()):
                found = m
                break
        if found is None:
            m = re.search(r"^[A-Z][A-Z0-9_]+\(\s*%s\s*[,)]" % re.escape(name), masked, re.M)
            if m:
                ln = masked.count("\n", 0, m.start()) + 1
                spans.append((name, ln, ln))
            continue
        depth, i = 0, found.end() - 1
        while i < len(masked):
            if masked[i] == "{":
                depth += 1
            elif masked[i] == "}":
                depth -= 1
                if depth == 0:
                    break
            i += 1
        first = masked.count("\n", 0, found.start()) + 1
        # The return type and storage class may sit on the lines above the name.
        while first > 1:
            pm = mlines[first - 2]
            if not pm.strip() or pm.rstrip().endswith((";", "}", "{")):
                break
            first -= 1
        last = masked.count("\n", 0, i) + 1
        spans.append((name, first, last))
    return sorted(spans, key=lambda s: s[1])


def text_hash(text: str) -> str:
    return hashlib.sha1(text.encode()).hexdigest()[:12]


def manifest(root: Path = ROOT) -> list[dict]:
    rows = []
    for path in sorted((root / "src").rglob("*.c")):
        rel = path.relative_to(root).as_posix()
        if rel.startswith("src/lib/"):
            continue
        text = path.read_text(errors="replace")
        lines = text.split("\n")
        for name, first, last in function_spans(text):
            body = "\n".join(lines[first - 1:last])
            rows.append({"path": rel, "function": name, "first": first, "last": last,
                         "hash": text_hash(body)})
    return rows


# --- table -------------------------------------------------------------------------------

def read_table(path: Path) -> dict[tuple[str, str], dict]:
    if not path.exists():
        return {}
    with path.open(newline="") as f:
        return {(r["path"], r["function"]): r for r in csv.DictReader(f, delimiter="\t")}


def parse_table(text: str) -> dict[tuple[str, str], dict]:
    if not text.strip():
        return {}
    return {(r["path"], r["function"]): r
            for r in csv.DictReader(text.splitlines(), delimiter="\t")}


def write_table(path: Path, rows: dict[tuple[str, str], dict]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="") as f:
        w = csv.DictWriter(f, COLUMNS, delimiter="\t", lineterminator="\n", extrasaction="ignore")
        w.writeheader()
        for key in sorted(rows):
            w.writerow(rows[key])


def head_commit(root: Path = ROOT) -> str:
    r = subprocess.run(["git", "rev-parse", "--short=10", "HEAD"], cwd=root,
                       capture_output=True, text=True)
    return r.stdout.strip() or "unknown"


def pending(rows: list[dict], table: dict) -> list[dict]:
    return [r for r in rows
            if (r["path"], r["function"]) not in table
            or table[(r["path"], r["function"])]["hash"] != r["hash"]]


def make_chunks(rows: list[dict], size: int) -> list[list[dict]]:
    """About `size` functions per chunk. Whole directories are packed while they fit (a chunk
    may run to a quarter over `size` to keep one together); a directory too big for that is
    split, filling the current chunk first, so chunks do not come out small."""
    by_dir = defaultdict(list)
    for r in rows:
        by_dir[r["path"].rsplit("/", 1)[0]].append(r)
    limit = size + size // 4
    chunks, cur = [], []
    for d in sorted(by_dir):
        group = by_dir[d]
        if len(cur) + len(group) <= limit:
            cur += group
        elif len(group) <= size:
            chunks.append(cur)
            cur = list(group)
        else:
            while len(cur) + len(group) > limit:
                take = size - len(cur)
                cur += group[:take]
                group = group[take:]
                chunks.append(cur)
                cur = []
            cur += group
        if len(cur) >= size:
            chunks.append(cur)
            cur = []
    if cur:
        chunks.append(cur)
    return [c for c in chunks if c]


CHUNK_COLUMNS = ["path", "function", "first", "last", "hash", "commit"]


def write_chunks(chunks, directory: Path, commit: str) -> list[Path]:
    directory.mkdir(parents=True, exist_ok=True)
    taken = {p.stem for p in directory.glob("c*.tsv")}
    out, n = [], 0
    for chunk in chunks:
        while f"c{n:04d}" in taken:
            n += 1
        p = directory / f"c{n:04d}.tsv"
        taken.add(p.stem)
        with p.open("w", newline="") as f:
            w = csv.DictWriter(f, CHUNK_COLUMNS, delimiter="\t", lineterminator="\n",
                               extrasaction="ignore")
            w.writeheader()
            for r in chunk:
                w.writerow({**r, "commit": commit})
        out.append(p)
    return out


class MergeError(ValueError):
    pass


def parse_review(text: str) -> list[dict]:
    rows = []
    for n, line in enumerate(text.splitlines(), 1):
        if not line.strip() or line.startswith("path\t"):
            continue
        parts = line.split("\t")
        if len(parts) < 3:
            raise MergeError(f"line {n}: expected path, function, verdict, tags, evidence")
        parts += [""] * (5 - len(parts))
        path, function, verdict, tags, evidence = (p.strip() for p in parts[:4] + ["\t".join(parts[4:])])
        if verdict not in VERDICTS:
            raise MergeError(f"line {n}: unknown verdict {verdict!r}")
        tag_list = [t.strip() for t in tags.split(",") if t.strip() and t.strip() != "-"]
        bad = [t for t in tag_list if t not in TAGS]
        if bad:
            raise MergeError(f"line {n}: unknown tag {', '.join(bad)}")
        rows.append({"path": path, "function": function, "verdict": verdict,
                     "tags": ",".join(tag_list), "evidence": " ".join(evidence.split())})
    return rows


def merge(table: dict, review: list[dict], chunk: list[dict]) -> list[str]:
    """Fold one reviewer file into the table; returns problems (rows missing, extra or
    duplicated). Rows are taken only for functions the chunk listed."""
    listed = {(r["path"], r["function"]): r for r in chunk}
    seen = Counter((r["path"], r["function"]) for r in review)
    problems = [f"duplicate {p}:{f}" for (p, f), k in seen.items() if k > 1]
    problems += [f"not in chunk {p}:{f}" for (p, f) in seen if (p, f) not in listed]
    problems += [f"missing {p}:{f}" for (p, f) in listed if (p, f) not in seen]
    for r in review:
        key = (r["path"], r["function"])
        if key in listed and seen[key] == 1:
            c = listed[key]
            table[key] = {**r, "hash": c["hash"], "commit": c["commit"]}
    return problems


def read_chunk(path: Path) -> list[dict]:
    with path.open(newline="") as f:
        return list(csv.DictReader(f, delimiter="\t"))


# --- report ------------------------------------------------------------------------------

def counts(table: dict) -> tuple[Counter, dict[str, Counter]]:
    total, by_cat = Counter(), defaultdict(Counter)
    for (path, _), r in table.items():
        total[r["verdict"]] += 1
        parts = path.split("/")
        by_cat[parts[1] if len(parts) > 2 else "(top)"][r["verdict"]] += 1
    return total, by_cat


def report(table: dict, previous: dict, live: list[dict] | None = None) -> str:
    total, by_cat = counts(table)
    old, old_cat = counts(previous)
    out = []

    def row(name, c, o):
        n = sum(c.values())
        cells = []
        for v in VERDICTS:
            d = c[v] - o[v]
            cells.append(f"{c[v]}" + (f" ({d:+d})" if d else ""))
        pct = f"{100 * c['natural'] / n:.1f}%" if n else "-"
        return f"| {name} | {n} | " + " | ".join(cells) + f" | {pct} |"

    out.append("| category | judged | natural | minor | contrived | natural share |")
    out.append("|---|---|---|---|---|---|")
    out.append(row("**tree**", total, old))
    for cat in sorted(by_cat):
        out.append(row(cat, by_cat[cat], old_cat.get(cat, Counter())))
    if live is not None:
        todo = len(pending(live, table))
        out.append("")
        out.append(f"functions in tree: {len(live)}; without a current verdict: {todo}; "
                   f"queue (not natural): {total['minor'] + total['contrived']}")
    return "\n".join(out)


def self_grades(directory: Path) -> dict[tuple[str, str], dict]:
    """The last self-grade row per function in the naturalize logs, for rewritten functions
    (at least one compile attempt)."""
    rows = {}
    for log in sorted(directory.glob("*.tsv")):
        with log.open(newline="") as f:
            for r in csv.DictReader(f, delimiter="\t"):
                try:
                    tries = int(r.get("compiles") or 0)
                except ValueError:
                    tries = 0
                if tries > 0 and r.get("verdict_after") in VERDICTS:
                    rows[(r["path"], r["function"])] = dict(r, log=log.name)
    return rows


def agreement(table: dict, grades: dict) -> tuple[dict[str, Counter], list[tuple[dict, dict]], int]:
    """Blind verdicts for self-graded functions: {self grade: Counter(blind verdict)}, the
    (grade, blind row) pairs, and how many graded functions have no blind row. A grade whose
    path moved is matched by function name when the name is unique in the table."""
    by_name = defaultdict(list)
    for key in table:
        by_name[key[1]].append(key)
    out, pairs, unmatched = defaultdict(Counter), [], 0
    for key, g in grades.items():
        b = table.get(key)
        if b is None and len(by_name.get(key[1], [])) == 1:
            b = table[by_name[key[1]][0]]
        if b is None:
            unmatched += 1
            continue
        out[g["verdict_after"]][b["verdict"]] += 1
        pairs.append((g, b))
    return out, pairs, unmatched


def committed_table(rev: str, root: Path = ROOT) -> dict:
    r = subprocess.run(["git", "show", f"{rev}:{TABLE.as_posix()}"], cwd=root,
                       capture_output=True, text=True)
    return parse_table(r.stdout) if r.returncode == 0 else {}


# --- command line ------------------------------------------------------------------------

def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    m = sub.add_parser("manifest")
    m.add_argument("--out")
    c = sub.add_parser("chunks")
    c.add_argument("size", type=int)
    c.add_argument("--dir", default=str(CHUNK_DIR))
    g = sub.add_parser("merge")
    g.add_argument("outputs", nargs="+")
    g.add_argument("--dir", default=str(CHUNK_DIR))
    r = sub.add_parser("report")
    r.add_argument("--against", default="HEAD")
    s = sub.add_parser("selfgrade", help="blind verdicts against the naturalize self-grades")
    s.add_argument("--logs", default=str(ROOT / "notes" / "naturalize"))
    a = ap.parse_args(argv)
    table_path = ROOT / TABLE

    if a.cmd == "manifest":
        rows = manifest()
        f = open(a.out, "w") if a.out else sys.stdout
        w = csv.DictWriter(f, ["path", "function", "first", "last", "hash"], delimiter="\t",
                           lineterminator="\n")
        w.writeheader()
        w.writerows(rows)
        return 0
    if a.cmd == "chunks":
        directory = Path(a.dir)
        listed = set()
        for p in directory.glob("c*.tsv"):
            if not (directory.parent / "out" / p.name).exists():
                listed |= {(r["path"], r["function"], r["hash"]) for r in read_chunk(p)}
        todo = [r for r in pending(manifest(), read_table(table_path))
                if (r["path"], r["function"], r["hash"]) not in listed]
        paths = write_chunks(make_chunks(todo, a.size), directory, head_commit())
        print(f"{len(todo)} functions without a current verdict (not already in an open "
              f"chunk) -> {len(paths)} chunks")
        for p in paths:
            print(p)
        return 0
    if a.cmd == "merge":
        table = read_table(table_path)
        status = 0
        for out in a.outputs:
            out = Path(out)
            chunk = read_chunk(Path(a.dir) / out.name)
            try:
                review = parse_review(out.read_text())
            except MergeError as e:
                print(f"{out}: rejected: {e}")
                status = 1
                continue
            problems = merge(table, review, chunk)
            for p in problems:
                print(f"{out}: {p}")
            if problems:
                status = 1
            print(f"{out}: {len(review)} rows")
        write_table(table_path, table)
        return status
    if a.cmd == "report":
        print(report(read_table(table_path), committed_table(a.against), manifest()))
        return 0
    if a.cmd == "selfgrade":
        table, grades = read_table(table_path), self_grades(Path(a.logs))
        agree, pairs, unmatched = agreement(table, grades)
        print("| self-grade after rewrite | functions | blind natural | blind minor | blind contrived |")
        print("|---|---|---|---|---|")
        for g in VERDICTS:
            c = agree.get(g, Counter())
            n = sum(c.values())
            if n:
                cells = " | ".join(f"{c[v]} ({100 * c[v] / n:.0f}%)" for v in VERDICTS)
                print(f"| {g} | {n} | {cells} |")
        print(f"\nrewritten functions graded: {len(grades)}; without a blind row: {unmatched}")
        return 0
    return 1


if __name__ == "__main__":
    sys.exit(main())
