#!/usr/bin/env python3
"""Offline visual impact analysis for the sprite palette pool. Never writes a ROM."""
import argparse
import base64
import bisect
from collections import Counter, defaultdict
import csv
import hashlib
import json
from pathlib import Path
import re
import struct
import sys
import zlib

HERE = Path(__file__).resolve().parent
FORMAT = "resourceimpact.palette.v1"
META_TAG = '<script id="impact-meta" type="application/json">'
PIXEL_TAG = '<script id="impact-pixels" type="application/octet-stream">'


def repository():
    for path in HERE.parents:
        if (path / "tools/assets/bigsprites.py").is_file() and (path / "tools/romlib.py").is_file():
            return path
    raise ValueError("Run the tool inside the repository.")


def output_directory(root, directory):
    build = (root / "build").resolve()
    path = (root / directory).resolve()
    if path == build or not path.is_relative_to(build) or "src" in path.relative_to(build).parts:
        raise ValueError("Choose a generated output directory inside build/, outside src/.")
    return path


def functions(root):
    """Look up an address only inside a known function interval."""
    path = root / "PROGRESS.json"
    if not path.exists():
        return lambda addr: None
    progress = json.loads(path.read_text())
    rows = sorted((int(f[1], 16), int(f[2]), f[0], f[5])
                  for cat in progress["categories"] for unit in cat["units"]
                  for f in unit["functions"])
    bases = [r[0] for r in rows]

    def lookup(address):
        pos = bisect.bisect_right(bases, address) - 1
        if pos < 0:
            return None
        start, size, name, idx = rows[pos]
        if address >= start + size:
            return None
        files = progress["files"]
        path = files[idx] if isinstance(idx, int) and 0 <= idx < len(files) else ""
        if not re.fullmatch(r"(?:src|include)/[A-Za-z0-9_./-]+", path) or ".." in path:
            path = ""
        return [name, start, path]
    return lookup


def variant_entries(text):
    """Preserve independent forms of evidence even when the same pair recurs."""
    for item in filter(None, text.split(";")):
        bank, evidence = item.split("@", 1)
        for chunk in evidence.split(" + "):
            kind, _, detail = chunk.partition(" ")
            if kind == "script" and re.fullmatch(r"C=-?\d+ \(base \d+\)", detail):
                yield int(bank), kind, detail
            elif kind in ("run", "code", "trace"):
                for label in detail.split():
                    if re.fullmatch(r"(?:sub_)?[0-9A-Fa-f]{8}", label):
                        yield int(bank), kind, int(label.removeprefix("sub_"), 16)
                    elif kind != "run" and re.fullmatch(r"[A-Za-z_]\w*", label):
                        yield int(bank), kind, label
                    else:
                        raise ValueError("Invalid caller reference")
            else:
                raise ValueError("Unexpected variant evidence type")


def observations(root, survey):
    # Each survey row is already deduplicated at capture time. No frequency claims.
    events = defaultdict(lambda: defaultdict(set))
    catalog = root / "data/sprite_palettes.csv"
    with catalog.open(newline="") as stream:
        for row in csv.DictReader(stream):
            h = row["hash"].upper()
            for bank, kind, ref in variant_entries(row["variants"]):
                events[h, bank][kind, ref]
    scenes = {}
    path = root / "build/centaur/sprite_pools.tsv"
    used = bool(survey and path.is_file())
    unknown = 0
    if used:
        with path.open(newline="") as stream:
            for row in csv.DictReader(stream, delimiter="\t"):
                h = row["hash"].upper()
                if not re.fullmatch("[0-9A-F]{4}", h):
                    unknown += 1
                    continue
                key = (h, int(row["pool"]))
                events[key]["run", int(row["caller"], 16)].add(int(row["scene"]))
        maps = path.with_name("scenes.json")
        if maps.exists():
            for row in json.loads(maps.read_text()):
                if re.fullmatch(r"[0-9A-Fa-f]{4}", str(row.get("map", ""))):
                    scenes[int(row["scene"])] = row["map"].upper()
    return events, scenes, used, unknown


def project(hashes, records, links, evidence, count, lookup):
    """Resolve IDs as AnimData_Load does in the startup 98F5/FF54 bank."""
    unresolved = []
    callers = {}
    for (h, bank), items in sorted(evidence.items()):
        details = []
        for (kind, ref), scenes in sorted(items.items(), key=lambda kv: str(kv[0])):
            if isinstance(ref, int) and ref not in callers:
                callers[ref] = lookup(ref)
            details.append([kind, ref, sorted(scenes)])
        matches = hashes.get(h, ())
        if not matches or not 0 <= bank < count:
            reason = "missing" if not matches else "range"
            unresolved.append([h, bank, reason, details])
            continue
        # ROM order matters. src/engine/video/sprite.c stops at the first ID match.
        key = matches[0], bank
        links.setdefault(key, [False, []])[1].extend(details)
    for r in records:
        r["duplicate"] = r["kind"] == "large" and len(hashes[r["hash"]]) > 1
        if r["duplicate"]:
            r["firstMatch"] = hashes[r["hash"]][0]
    return unresolved, callers


def indexed_frame(image, buffer, address, frame_id=None):
    """The decoder's red channel encodes (part bank << 4) | slot, zero is clear."""
    start = len(buffer)
    if image is None:
        return [start, 0, 0, address, frame_id, []]
    width, height = image.size
    raw = image.getchannel("R").tobytes()
    buffer.extend(raw)
    hist = Counter(raw)
    pairs = [val for code in sorted(hist) if code for val in (code, hist[code])]
    return [start, width, height, address, frame_id, pairs]


def generate(root, use_survey=True):
    sys.path[:0] = [str(root / "tools/assets"), str(root / "tools")]
    import archive
    import bigsprites
    import sprites
    from romlib import ROM_BASE, load_rom

    rom = load_rom()
    arcs = {ty: ents for _, ty, _, ents in archive.archives(rom)}
    # AnimData_InitPalettePool and AgbMain select explicit archive keys.
    pool = {h: a for h, a, _ in arcs[0x9B1B]}[0xC5E9]
    off = pool - ROM_BASE
    count, = struct.unpack_from("<H", rom, off)
    banks = [list(struct.unpack_from("<16H", rom, off + 4 + b * 32)) for b in range(count)]
    frames_blob = bytearray()
    records, links, hashes = [], {}, defaultdict(list)
    source = bigsprites.BigSprites(rom)
    # BigSprites decodes entry zero. Check that it is the bank used at startup.
    big_key, big_addr, _ = arcs[0x98F5][0]
    if big_key != 0xFF54:
        raise ValueError("Unexpected large sprite resource at entry zero")
    # An index image lets the viewer recolor real composited pixels without
    # inventing colors for transparent or obscured sprite parts.
    colors = [[(16 * group + slot, 0, 0) for slot in range(16)] for group in range(16)]
    for index, (h, _, _, _, _, start) in enumerate(source.records):
        frames = []
        # The decoder reads a word, but AnimResourceEntry.id occupies its low half.
        hashstr = f"{h & 0xFFFF:04X}"
        defaults = set()
        for i, frame in enumerate(source.frames(index)):
            defaults.add(frame[2])
            frames.append(indexed_frame(source.render(frame, colors[0]), frames_blob,
                                        big_addr + source.frames_at + start + 12 * i))
        if len(defaults) != 1 or next(iter(defaults)) not in range(count):
            raise ValueError(f"Inconsistent default palette for large record {index}")
        bank = defaults.pop()
        rid = len(records)
        hashes[hashstr].append(rid)
        links[rid, bank] = [True, []]
        records.append(dict(kind="large", hash=hashstr, addr=big_addr + 24 + index * 12,
                            base=bank, frames=frames, animations=[]))
    print(f"Decoded {len(records)} large sprite records.", flush=True)
    for h, addr, size in arcs[0xCB05]:
        start = addr - ROM_BASE
        package = sprites.Package(rom[start:start + size])
        frames, groups = [], set()
        for i, f in enumerate(package.frames()):
            parts = list(package.parts(f))
            groups.update(part["palette"] for part in parts)
            frames.append(indexed_frame(package.render(f, colors), frames_blob,
                                        addr + package.offs[0] + 20 * i, f["id"]))
        animations = []
        for i, anim in enumerate(package.animations()):
            if any(n >= len(frames) for n, _ in anim["keys"]):
                raise ValueError("Out-of-range frame in a package key table")
            animations.append([anim["id"], anim["keys"], addr + package.offs[1] + i * 8])
        rid = len(records)
        for group in sorted(groups):
            bank = package.h0 + group
            if not 0 <= bank < count:
                raise ValueError("Out-of-range package palette")
            links[rid, bank] = [True, []]
        records.append(dict(kind="package", hash=f"{h:04X}", addr=addr,
                            base=package.h0, frames=frames, animations=animations))
    evidence, scenes, survey, unknown = observations(root, use_survey)
    unresolved, callers = project(hashes, records, links, evidence, count, functions(root))
    edges = [[rid, b, default, events] for (rid, b), (default, events) in sorted(links.items())]
    data = {"version": 1, "sha1": hashlib.sha1(rom).hexdigest(), "pool": pool + 4, "banks": banks,
            "records": records, "links": edges, "callers": callers, "scenes": scenes, "survey": survey,
            "unresolved": unresolved, "unknownRows": unknown, "pixels": len(frames_blob)}
    return data, frames_blob


def counts(data):
    records = data["records"]
    return dict(banks=len(data["banks"]), large=sum(r["kind"] == "large" for r in records),
                packages=sum(r["kind"] == "package" for r in records),
                frames=sum(len(r["frames"]) for r in records),
                animations=sum(len(r["animations"]) for r in records),
                keys=sum(len(k) for r in records for _, k, _ in r["animations"]),
                links=len(data["links"]), defaults=sum(d for _, _, d, _ in data["links"]),
                observed=sum(any(x[0] == "run" for x in ev) for _, _, _, ev in data["links"]),
                inferred_only=sum(not d and not any(x[0] == "run" for x in ev)
                                  for _, _, d, ev in data["links"]),
                unresolved=len(data["unresolved"]), unknown_rows=data["unknownRows"],
                shadowed=sum("firstMatch" in r and r["firstMatch"] != i for i, r in enumerate(records)),
                used_banks=len({e[1] for e in data["links"]}))


def plan_changes(data, plan):
    """Validate and return a bank/slot mapping. This intentionally never applies bytes."""
    if not isinstance(plan, dict) or plan.get("format") != FORMAT or plan.get("base") != data["sha1"]:
        raise ValueError("Wrong edit-plan format or base ROM")
    rows = plan.get("changes")
    if not isinstance(rows, list) or len(rows) > 15 * len(data["banks"]):
        raise ValueError("Invalid changes list")
    edits = {}
    for row in rows:
        if not isinstance(row, list) or len(row) != 4 or not all(type(n) is int for n in row):
            raise ValueError("Changes must be [bank, slot, original, proposed] integers")
        b, i, before, after = row
        if not 0 <= b < len(data["banks"]) or not 1 <= i < 16 or (b, i) in edits:
            raise ValueError("Invalid or duplicate bank/slot")
        if before != data["banks"][b][i] or not 0 <= after <= 65535 or (before ^ after) & 0x8000:
            raise ValueError("Base value or protected bit mismatch")
        if before == after:
            raise ValueError("Empty edit")
        edits[b, i] = after
    return edits


def touched(record, bank, slots):
    """Count composited pixels under a candidate bank assignment across source frames."""
    part = 0 if record["kind"] == "large" else bank - record["base"]
    codes = {16 * part + i for i in slots}
    result = {}
    for i, frame in enumerate(record["frames"]):
        h = frame[5]
        n = sum(n for c, n in zip(h[::2], h[1::2]) if c in codes)
        if n:
            result[i] = n
    return result


def explain(data, slots):
    out = []
    for rid, bank, default, events in data["links"]:
        if bank not in slots:
            continue
        record = data["records"][rid]
        frames = touched(record, bank, slots[bank])
        scenes = {s for _, _, ids in events for s in ids if s >= 0}
        out.append(dict(bank=bank, hash=record["hash"], kind=record["kind"], record=rid,
                        address=record["addr"],
                        first_match=record.get("firstMatch", rid) if record["kind"] == "large" else None,
                        shadowed=record.get("firstMatch", rid) != rid, evidence=events,
                        default=default, observed=any(e[0] == "run" for e in events),
                        scenes=sorted(scenes), frames=len(frames), pixels=sum(frames.values()),
                        keys=sum(f in frames for _, keys, _ in record["animations"] for f, _ in keys)))
    return sorted(out, key=lambda r: (r["bank"], -r["pixels"], r["record"]))


def packed(raw):
    return base64.b64encode(zlib.compress(raw, 5)).decode("ascii")


def emit(path, data, pixels):
    page = (HERE / "viewer.html").read_text()
    meta = json.dumps(data, separators=(",", ":"), ensure_ascii=True).replace("<", "\\u003c")
    page = page.replace("/* THEME */", (HERE / "style.css").read_text())
    page = page.replace("/* PROGRAM */", (HERE / "viewer.js").read_text())
    page = page.replace("<!-- META -->", META_TAG + meta + "</script>")
    page = page.replace("<!-- PIXELS -->", PIXEL_TAG + packed(pixels) + "</script>")
    path.mkdir(parents=True, exist_ok=True)
    target = path / "index.html"
    if target.is_symlink() or (target.exists() and META_TAG not in target.read_text()):
        raise ValueError("Refusing to replace a different page")
    temp = path / ".impact-new.html"
    with temp.open("x") as fp:
        fp.write(page)
    temp.replace(target)


def read_page(path):
    html = (path / "index.html").read_text()
    if META_TAG not in html or PIXEL_TAG not in html:
        raise ValueError("Missing resource impact payload")
    return json.loads(html.split(META_TAG, 1)[1].split("</script>", 1)[0])


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("action", choices=["build", "inspect", "check-plan"])
    p.add_argument("--out", default="build/resourceimpact", help="repo-relative directory in build/")
    p.add_argument("--no-survey", action="store_true", help="omit optional Centaur scene logs")
    p.add_argument("--bank", type=int)
    p.add_argument("--slot", type=int)
    p.add_argument("--plan", type=Path)
    args = p.parse_args()
    if args.action != "build" and args.no_survey:
        p.error("--no-survey applies when generating a page. Inspect reads the saved index.")
    if args.action != "inspect" and (args.bank is not None or args.slot is not None):
        p.error("--bank and --slot apply only to inspect")
    if args.slot is not None and args.bank is None:
        p.error("--slot requires --bank")
    if args.action != "check-plan" and args.plan is not None:
        p.error("--plan applies only to check-plan")
    try:
        root = repository()
        path = output_directory(root, args.out)
        if args.action == "build":
            data, pixels = generate(root, not args.no_survey)
            emit(path, data, pixels)
            result = counts(data)
        else:
            data = read_page(path)
            if args.action == "inspect" and args.bank is None:
                result = counts(data)
            else:
                if args.action == "check-plan":
                    if args.plan is None:
                        p.error("supply --plan FILE")
                    changes = plan_changes(data, json.loads(args.plan.read_text()))
                    groups = defaultdict(set)
                    for b, i in changes:
                        groups[b].add(i)
                else:
                    if args.bank not in range(len(data["banks"])) or (
                            args.slot is not None and args.slot not in range(1, 16)):
                        p.error("invalid bank or opaque slot")
                    groups = {args.bank: range(1, 16) if args.slot is None else [args.slot]}
                result = explain(data, groups)
                # Preserve the list of assignments on stdout. A bank can be used
                # via a runtime override even when it has no indexed consumer.
                for bank in sorted(set(groups) - {row["bank"] for row in result}):
                    print(f"Warning: bank {bank} has no indexed assignment. Runtime use is unknown.",
                          file=sys.stderr)
        print(json.dumps(result, indent=2))
    except (ValueError, OSError, KeyError) as exc:
        p.error(str(exc))


if __name__ == "__main__":
    main()
