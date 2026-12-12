"""Join typed member uses to declarations, source witnesses and optional port data."""
from __future__ import annotations

from collections import Counter, defaultdict
from functools import lru_cache
import hashlib
import json
import math
from pathlib import Path
import re

from .scan import FORMAT, Scanner, project_paths

VERSION = 4
MODES = {"R": "read", "W": "write", "M": "modify", "A": "address"}
OPAQUE = re.compile(r"^(unknown|unk|pad(?:ding)?|reserved|unused|field|unkn|_)(?:_?(?:0x)?[0-9a-f]+)?(?:_\d+)?$", re.I)
TRIVIAL = {"flags", "state", "position", "id", "kind", "x", "y", "z", "data", "next", "prev",
           "target", "timer", "size", "value", "type", "active", "count", "callback", "task", "mode"}


def classify(name):
    if not name:
        return "anonymous"
    if not OPAQUE.fullmatch(name):
        return "named"
    return "gap" if name.lower().startswith(("pad", "unused", "reserved")) else "unknown"


def function_map(root):
    meta = root / "PROGRESS.json"
    if not meta.is_file():
        return {}
    d = json.loads(meta.read_text())
    result = {}
    for category in d["categories"]:
        for unit in category.get("units", []):
            for name, address, size, _, _, ix, *aliases in unit.get("functions", []):
                if not isinstance(ix, int) or ix < 0 or ix >= len(d["files"]):
                    continue
                for spelling in [name, *aliases]:
                    if isinstance(spelling, str):
                        result[d["files"][ix], spelling] = (int(address, 16), size)
    return result


def safe_path(path):
    p = Path(path)
    if p.is_absolute() or ".." in p.parts or not path.startswith(("include/", "src/")):
        raise ValueError(f"invalid source path: {path!r}")
    return path


def overlap(field, offset):
    return field["off"] <= offset < field["off"] + field["size"]


def at(data, record, offset):
    return [i for i in data["records"][record]["fields"] if overlap(data["fields"][i], offset)]


def trace(data, record, offset, ancestors=()):
    """Select a declared member under a byte, recursively descending by-value storage."""
    if record in ancestors:
        return []
    result = []
    for i in at(data, record, offset):
        f = data["fields"][i]
        child = f["ref"]
        rel = offset - f["off"]
        result.append((i, rel))
        if child is not None and not f["ptr"]:
            size = data["records"][child]["size"]
            if size:
                result.extend(trace(data, child, rel % size, (*ancestors, record)))
    return result


def port_coordinate(member):
    """Normalize port/agent/gametypes.py word base + bit displacement to a byte and local bit."""
    off = member.get("off")
    if type(off) is not int or off < 0:
        return None
    if "bits" not in member and "bit" not in member:
        return off, 0, 0
    bit, width = member.get("bit"), member.get("bits")
    if type(bit) is not int or type(width) is not int or not 0 <= bit < 32 or width <= 0:
        return None
    byte, local = divmod(off * 8 + bit, 8)
    return byte, local, width


def summarize_port(record, fields, port):
    if not port or not record["file_name"].startswith("include/") or record["anonymous"]:
        return None
    other = port.get("types", {}).get(record["kind"] + " " + record["name"])
    if not other or other.get("k") != record["kind"]:
        return None
    positions = {f["name"]: port_coordinate(f) for f in other.get("fields", []) if f.get("name")}
    n = matched = 0
    size = other.get("size")
    different = size is not None and record["size"] != size
    for idx in record["fields"]:
        f = fields[idx]
        if not f["name"]:
            continue
        n += 1
        coord = positions.get(f["name"])
        if coord is None:
            continue
        f["port"], bit, width = coord
        if width or f["bits"]:
            f["portBit"], f["portBits"] = bit, width
        if coord == (f["off"], f["bit"], f["bits"]):
            matched += 1
        else:
            different = True
    complete = size is not None and matched == n and n > 0
    state = "different" if different else "agree" if complete else "partial"
    return {"state": state, "size": size, "matched": matched, "total": n}


def shared_anchors(data, a, b):
    """Nontrivial named coordinates can support a possible relationship, never create one."""
    def anchors(r):
        for i in data["records"][r]["fields"]:
            f = data["fields"][i]
            # Anchors are byte spans. Even a byte-aligned bitfield cannot
            # support a score through a plain byte with the same spelling.
            if not f["bits"] and f["class"] == "named" and f["name"] not in TRIVIAL and f["size"]:
                yield f["name"], f["off"], f["size"]
    return sorted(set(anchors(a)).intersection(anchors(b)), key=lambda x: (x[1], x[0], x[2]))


def discover(data):
    """Prioritize source-backed contradictions and holes. Never join by offset alone."""
    fields = data["fields"]
    results = []
    for ri, relation in enumerate(data["relations"]):
        a, b = relation["a"], relation["b"]
        witnesses = relation["proof"]
        support = len(relation["anchors"])
        for left, right in ((a, b), (b, a)):
            gaps = [i for i in data["records"][left]["fields"] if fields[i]["class"] != "anonymous"]
            for candidate in data["records"][right]["fields"]:
                alt = fields[candidate]
                if alt["class"] != "named" or not alt["uses"] or not alt["size"]:
                    continue
                for i in gaps:
                    src = fields[i]
                    if not overlap(src, alt["off"]) or src["name"] == alt["name"]:
                        continue
                    if (alt["off"] + alt["size"] > src["off"] + src["size"]
                            or src["bits"] or alt["bits"]):
                        continue
                    same = src["off"] == alt["off"] and src["size"] == alt["size"]
                    opaque = src["class"] != "named"
                    if not opaque and (not same or i > candidate or not src["uses"]):
                        continue
                    counts = alt["uses"]
                    writes = counts.get("W", 0) + counts.get("M", 0)
                    reads = counts.get("R", 0) + counts.get("M", 0)
                    if not reads and not writes:
                        continue
                    score = (8 * int(opaque) + 4 * int(same) + 3 * int(bool(reads and writes)) +
                             min(6, support) + min(4, len(witnesses)) + min(4, int(math.log2(1 + sum(counts.values())))))
                    results.append([i, candidate, ri, score, "gap" if opaque else "names"])
    return sorted(results, key=lambda x: (-x[3], x[0], x[1]))


class Catalog:
    def __init__(self, root, port=None, source_url=""):
        self.root = Path(root).resolve()
        self.port = port or {}
        self.rom = function_map(self.root)
        self.bykey = {}
        self.members = {}
        self.fn = {}
        self.paths = {}
        self.site_index = {}
        self.seen_events = set()
        self.prototypes = []
        self.calls = []
        self.globals = defaultdict(list)
        self.casts = []
        self.definitions = defaultdict(list)
        self.data = dict(version=VERSION, records=[], fields=[], functions=[], files=[], sites=[],
                         uses=[], relations=[], globals=[], globalSites=[], errors=[], leads=[],
                         meta={"source": source_url.rstrip("/"), "portStamp": self.port.get("stamp", ""),
                               "portFailed": self.port.get("failed", [])})

    def file(self, name):
        if name not in self.paths:
            self.paths[name] = len(self.paths)
            self.data["files"].append(safe_path(name))
        return self.paths[name]

    @lru_cache(maxsize=24)
    def lines(self, name):
        return (self.root / safe_path(name)).read_text(errors="replace").splitlines()

    def site(self, path, line):
        fileid = self.file(path)
        key = (fileid, line)
        if key not in self.site_index:
            lines = self.lines(path)
            text = lines[line - 1].strip() if 0 < line <= len(lines) else ""
            if len(text) > 230:
                text = text[:226] + " …"
            self.site_index[key] = len(self.site_index)
            self.data["sites"].append([fileid, line, text])
        return self.site_index[key]

    def record(self, key, name, path, line, size, kind, fields):
        d = self.data
        idx = self.bykey[key] = len(d["records"])
        record = dict(name=name or f"anonymous · {Path(path).name}:{line}", anonymous=not name,
                      file=self.file(path), file_name=path, line=line, size=size, kind=kind, fields=[],
                      site=self.site(path, line), uses=0)
        d["records"].append(record)
        for member, off, width, typename, target, ptr, n, lineno, bit, bits, *extra in fields:
            shape, source = extra or ([n] if n else [], path)
            field = dict(name=member, off=off, size=width, type=typename, ref=target or None, ptr=ptr, n=n,
                         record=idx, site=self.site(source, lineno), bit=bit, bits=bits, uses={})
            if shape:
                field["shape"] = shape
            field["class"] = classify(member)
            fi = len(d["fields"])
            self.members[key, member] = fi
            d["fields"].append(field)
            record["fields"].append(fi)
        record["port"] = summarize_port(record, d["fields"], self.port)
        del record["file_name"]

    def func(self, name, path, line, end, sig, private):
        idx = self.fn[path, name] = len(self.data["functions"])
        addr, size = self.rom.get((path, name), (None, 0))
        self.data["functions"].append(dict(name=name, file=self.file(path), line=line, end=end,
                                            addr=addr, size=size, private=private))
        if not private:
            for slot, rid in sig:
                self.definitions[name, slot].append((rid, self.site(path, line)))

    def use(self, key, name, path, line, col, fn, mode, op, function_path=None):
        field = self.members.get((key, name))
        function = self.fn.get((function_path or path, fn))
        if field is None or function is None:
            self.data["meta"]["unresolved"] = self.data["meta"].get("unresolved", 0) + 1
            return
        site = self.site(path, line)
        identity = (field, function, site, mode, col)
        if identity in self.seen_events:
            return
        self.seen_events.add(identity)
        self.data["uses"].append([field, function, site, mode, op, col])
        entry = self.data["fields"][field]
        counts = entry["uses"]
        counts[mode] = counts.get(mode, 0) + 1
        self.data["records"][entry["record"]]["uses"] += 1

    def load(self, stream):
        d = self.data
        complete = False
        digests = set()
        full = False
        for line in stream:
            kind, *args = json.loads(line)
            if kind == "record":
                self.record(*args)
            elif kind == "func":
                self.func(*args)
            elif kind == "use":
                self.use(*args)
            elif kind == "prototype":
                name, path, lineno, sig = args
                for slot, rid in sig:
                    self.prototypes.append((name, slot, rid, self.site(path, lineno)))
            elif kind == "call":
                name, slot, rid, path, lineno, fn = args
                self.calls.append((name, slot, rid, self.site(path, lineno)))
            elif kind == "cast":
                a, b, path, lineno, fn = args
                self.casts.append((a, b, self.site(path, lineno), fn))
            elif kind == "global":
                name, rid, ptr, count, path, lineno = args
                self.globals[name].append((rid, ptr, count, self.site(path, lineno)))
            elif kind == "error":
                d["errors"].append(args)
            elif kind == "start":
                if len(args) != 4 or args[2] != FORMAT or args[1] != Scanner.FLAGS:
                    raise ValueError("Stale observations. Rebuild without --reuse.")
                full = args[3]
                d["meta"].update(revision=args[0], flags=args[1])
            elif kind == "end":
                d["meta"]["counts"] = args[0]
                complete = True
            elif kind == "digest":
                path, digest = args
                if hashlib.sha256((self.root / safe_path(path)).read_bytes()).hexdigest() != digest:
                    raise ValueError(f"{path} changed after the scan. Rebuild observations first.")
                digests.add(path)
        if not complete or "revision" not in d["meta"] or len(digests) != d["meta"]["counts"].get("digest", 0):
            raise ValueError("Incomplete observation stream")
        if full and set(project_paths(self.root)) != digests:
            raise ValueError("Source file list changed. Rebuild without --reuse.")
        d["meta"]["checked"] = len(digests)
        self.lines.cache_clear()
        self.seen_events.clear()
        for f in d["fields"]:
            f["ref"] = self.bykey.get(f["ref"])
        self.join()
        d["leads"] = discover(d)
        return d

    def join(self):
        d = self.data
        graph = defaultdict(set)

        def connect(ka, kb, reason, label, site, paired=None, depth=None):
            a, b = self.bykey.get(ka), self.bykey.get(kb)
            if a is None or b is None or a == b:
                return
            # Group by unordered pair, retain the two endpoints in source order.
            # For declarations this order only associates each site with its type.
            graph[tuple(sorted((a, b)))].add((reason, label, site, paired, a, b, depth))

        for a, b, site, name in self.casts:
            connect(a, b, "conversion", name, site)
        for rows, reason in [(self.prototypes, "prototype"), (self.calls, "argument")]:
            for name, slot, key, site in rows:
                targets = self.definitions.get((name, slot), [])
                if len(targets) == 1:
                    other, paired = targets[0]
                    role = "return" if slot < 0 else f"argument {slot+1}"
                    connect(key, other, reason, f"{name} · {role}", site, paired)
        # A slot of pointers does not occupy the target's inline bytes.
        for name in sorted(set(self.globals) | set(self.port.get("globals", {}))):
            port = self.port.get("globals", {}).get(name, {})
            rows = self.globals.get(name, ())
            addr = port.get("addr") or self.port.get("data", {}).get(name)
            declarations = {}
            for i, (ka, ptr, count, site) in enumerate(rows):
                if ka not in self.bykey:
                    continue
                key = (ka, ptr, count)
                if key not in declarations:
                    declarations[key] = len(d["globals"])
                    d["globals"].append([name, addr, self.bykey[ka], ptr, count, site])
                    d["globalSites"].append([])
                d["globalSites"][declarations[key]].append(site)
                for kb, nptr, _, paired in rows[:i]:
                    if ptr == nptr:
                        connect(ka, kb, "global", name, site, paired, ptr)
            if not declarations and addr:
                d["globals"].append([name, addr, None, 0, 0, None])
                d["globalSites"].append([])
        for (a, b), witnesses in sorted(graph.items()):
            proof = sorted(witnesses, key=lambda x: (*x[:3], -1 if x[3] is None else x[3], *x[4:]))
            declarations = all(p[0] in ("prototype", "global") for p in proof)
            d["relations"].append(dict(a=a, b=b, proof=proof, declarationsOnly=declarations,
                                       anchors=shared_anchors(d, a, b)))
