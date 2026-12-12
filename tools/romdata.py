#!/usr/bin/env python3
"""ROM data progress: the data region split into report units by kind
(docs/DATA_TRACKING.md). No ROM needed.

  romdata.py             per-kind summary

symbols/rom_data.csv lists the units: contiguous half-open ranges covering
ROM_DATA_START-ROM_DATA_END, each with a kind, a name, and the bytes whose
format is identified (decoded by a tool or the Studio; reviewed, not a match).

A byte is **matched** when a project tool decodes it to an editable,
meaningful form and re-encodes that form to the same bytes, verified by
tools/data_roundtrip.py against a local ROM and recorded (ranges and tool
names only) in symbols/data_roundtrip.csv. The build need not use that form.
For LZ77 blocks the decompressed content must round-trip; whether
recompression is byte-exact is reported separately (level lz-exact).

GCL scripts (kind "scripts") are matched per procedure instead, from
gcl/progress.csv: "matched" = decompiles and recompiles byte-exact and is
named. "decompiled" round-trips with unresolved names. "linked" counts the
rebuilt directory and lengths. "preserved" and "unknown" identify the save
signature and the unparsed gap respectively. Only "matched" earns credit.
"""
import csv
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT / "tools") not in sys.path:
    sys.path.insert(0, str(ROOT / "tools"))

ROM_DATA_START = 0x0824DAFC  # first byte of gen/data.s (after the code's alignment)
ROM_DATA_END = 0x08E88144    # end of used ROM; the zero padding after it is free space
UNITS = ROOT / "symbols/rom_data.csv"
MANIFEST = ROOT / "data/manifest.csv"
GCL_PROGRESS = ROOT / "gcl/progress.csv"
ROUNDTRIP = ROOT / "symbols/data_roundtrip.csv"
SYMBOLS = ROOT / "symbols/data.csv"

# report category id, label, in report order
KINDS = [("graphics", "Graphics"), ("palettes", "Palettes"), ("sound", "Sound"), ("text", "Text"),
         ("actors", "Actors"), ("tables", "Tables (code rodata)"), ("scripts", "Scripts (GCL)"),
         ("other", "Other/unknown")]
CATEGORY_PREFIX = "rom_"
LABEL_PREFIX = "ROM data: "


def load_units(path=UNITS):
    with open(path, newline="", encoding="utf-8") as f:
        rows = [{"start": int(r["start"], 16), "end": int(r["end"], 16), "kind": r["kind"],
                 "unit": r["unit"], "identified": int(r["identified"])} for r in csv.DictReader(f)]
    kinds = {k for k, _ in KINDS}
    pos = ROM_DATA_START
    for r in rows:
        if r["start"] != pos:
            raise ValueError(f"{path}: {r['unit']} starts at {r['start']:08X}, expected {pos:08X}")
        if r["end"] <= r["start"] or r["kind"] not in kinds or not 0 <= r["identified"] <= r["end"] - r["start"]:
            raise ValueError(f"{path}: bad row {r['unit']}")
        pos = r["end"]
    if pos != ROM_DATA_END:
        raise ValueError(f"{path}: units end at {pos:08X}, expected {ROM_DATA_END:08X}")
    return rows


def load_roundtrip(path=ROUNDTRIP):
    """[(start, end, what, tool, level)] from the round-trip manifest."""
    if not Path(path).exists():
        return []
    with open(path, newline="", encoding="utf-8") as f:
        rows = csv.DictReader(ln for ln in f if not ln.startswith("#"))
        return [(int(r["start"], 16), int(r["end"], 16), r["what"], r["tool"], r["level"]) for r in rows]


def gcl_records(path=GCL_PROGRESS):
    """Physical declarations and structure. Aliases never define multiple bodies."""
    rows, seen = [], set()
    if not Path(path).exists():
        return rows
    with open(path, newline="", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            pid, status = r["proc"], r["status"]
            a, n = int(r["start"], 16), int(r["size"])
            if pid in seen or n <= 0:
                raise ValueError(f"{path}: duplicate ID or empty extent for {pid}")
            seen.add(pid)
            if pid == "main" or (pid.isdecimal() and 1 <= int(pid) <= 16992 and pid == str(int(pid))):
                if status not in ("matched", "decompiled"):
                    raise ValueError(f"{path}: bad procedure status for {pid}")
                if "procedure" in r:
                    blockers = [int(r[k]) for k in ("procedure", "registry", "field", "arg", "local", "dynamic")]
                    if min(blockers) < 0 or bool(sum(blockers)) != (status == "decompiled"):
                        raise ValueError(f"{path}: inconsistent naming status for {pid}")
            else:
                structural = {"signature": "preserved", "directory": "linked", "alignment": "unknown",
                              "section3": "unknown", "body_size": "linked", "main_size": "linked"}
                if structural.get(pid) != status:
                    raise ValueError(f"{path}: bad structural entry {pid}")
            rows.append((a, a+n, pid, status))
    rows.sort()
    if any(prev[1] > cur[0] for prev, cur in zip(rows, rows[1:])):
        raise ValueError(f"{path}: overlapping GCL extents")
    return rows


def load_gcl(path=GCL_PROGRESS):
    """([matched spans], [decompiled-only spans]) of GCL procedures and main."""
    rows = gcl_records(path)
    return tuple([(a, b) for a, b, _, s in rows if s == status] for status in ("matched", "decompiled"))


def script_figures(units):
    """Executable, structural and opaque script bytes partition the script category."""
    scripts = [u for u in units if u["kind"] == "scripts"]
    result = {k: sum(u.get(k, 0) for u in scripts) for k in
              ("size", "matched", "decompiled", "linked", "preserved", "unknown", "procedures", "named")}
    result["code"] = result["matched"] + result["decompiled"]
    result["unaccounted"] = result["size"] - sum(result[k] for k in ("code", "linked", "preserved", "unknown"))
    result["main"] = next((u["main"] for u in scripts if u.get("main")), None)
    return result


def union(spans):
    out = []
    for a, b in sorted(spans):
        if out and a <= out[-1][1]:
            out[-1][1] = max(out[-1][1], b)
        else:
            out.append([a, b])
    return out


def overlap(spans, a, b):
    return sum(max(0, min(b, y) - max(a, x)) for x, y in spans)


def measure(units=UNITS, roundtrip=ROUNDTRIP, gcl=GCL_PROGRESS):
    """Units with size, matched, identified, GCL-decompiled bytes, and the
    LZ77 split of their matched bytes (lz_exact, lz_content)."""
    rt = load_roundtrip(roundtrip)
    data = union((s, e) for s, e, *_ in rt)
    lz_exact = union((s, e) for s, e, _, _, lv in rt if lv == "lz-exact")
    lz_content = union((s, e) for s, e, _, _, lv in rt if lv == "lz-content")
    records = gcl_records(gcl)
    covered = 0
    out = []
    for r in load_units(units):
        a, b = r["start"], r["end"]
        row = dict(r, size=b-a, label=dict(KINDS)[r["kind"]])
        if r["kind"] == "scripts":
            row.update(matched=0, decompiled=0, linked=0, preserved=0, unknown=0, named=0,
                       procedures=0, main=None, lz_exact=0, lz_content=0)
            for start, end, pid, status in records:
                if a <= start and end <= b:
                    covered += 1
                    row[status] += end-start
                    if pid == "main":
                        row["main"] = status
                    elif pid.isdecimal():
                        row["procedures"] += 1
                        row["named"] += int(status == "matched")
        else:
            row.update(matched=overlap(data, a, b), decompiled=0,
                       lz_exact=overlap(lz_exact, a, b), lz_content=overlap(lz_content, a, b))
        out.append(row)
    if covered != len(records):
        raise ValueError(f"{gcl}: GCL entries outside script units or crossing unit boundaries")
    return out


def named_symbols(path=SYMBOLS):
    with open(path, newline="", encoding="utf-8") as f:
        return sum(ROM_DATA_START <= int(r["addr"], 16) < ROM_DATA_END for r in csv.DictReader(f))


def by_kind(units):
    """[(kind, label, size, matched, identified, decompiled)] in KINDS order."""
    out = []
    for k, label in KINDS:
        us = [u for u in units if u["kind"] == k]
        out.append((k, label, sum(u["size"] for u in us), sum(u["matched"] for u in us),
                    sum(u["identified"] for u in us), sum(u["decompiled"] for u in us)))
    return out


def percent(count, total, places=1):
    """Display enough digits that even a single missing ROM byte stays visible."""
    if not total:
        return "n/a"
    value = 100 * count / total
    while count < total and round(value, places) == 100 and places < 8:
        places += 1
    return f"{value:.{places}f}%"


def main():
    units = measure()
    total = sum(u["size"] for u in units)
    for k, label, size, m, ident, dec in by_kind(units):
        coverage = f"{ident:,} bytes" if k == "scripts" else percent(ident, size)
        print(f"{label:22} {m:>9,} / {size:>10,} matched ({percent(m, size)}), identified {coverage}")
    sc = script_figures(units)
    print(f"GCL executable code    {sc['code']:>9,} bytes recompiled, {sc['matched']:,} fully named "
          f"({sc['named']:,} / {sc['procedures']:,} procedures, main {sc['main']})")
    print(f"GCL structure          {sc['linked']:>9,} linked, {sc['preserved']} preserved, "
          f"{sc['unknown']} unknown, {sc['unaccounted']} unaccounted")
    m = sum(u["matched"] for u in units)
    print(f"{'ROM data':22} {m:>9,} / {total:>10,} matched ({percent(m, total, 2)})")


if __name__ == "__main__":
    main()
