"""Queries for a Field Lab catalog. Matching addresses and names are not alias evidence."""
from __future__ import annotations

from collections import defaultdict
import re
from .catalog import MODES, VERSION, at, trace


def number(text):
    """Offsets are decimal unless prefixed or written as 8-digit GBA addresses."""
    text = text.strip().lstrip("+")
    if not re.fullmatch(r"(?:0[xX][\da-fA-F]+|\d+)", text):
        return None
    return int(text, 16 if text.lower().startswith("0x") or re.fullmatch(r"0[2389]\d{6}", text) else 10)


def hex_address(text):
    return int(text, 16) if re.fullmatch(r"0[2389][\da-fA-F]{6}", text) else number(text)


def find(data, text):
    """Return (kind, id, byte) matches. A byte refers to the selected record's start."""
    if data.get("version") != VERSION:
        raise ValueError("Incompatible catalog. Rebuild the index.")
    q = re.sub(r"^(?:struct|union)\s+", "", text.strip(), flags=re.I)
    low = q.lower()
    if not low:
        return []
    recs, fields, functions = data["records"], data["fields"], data["functions"]
    address = hex_address(q)
    if address is not None:
        if address >= 0x02000000:
            found = []
            for ix, (_, addr, rid, ptr, count, _) in enumerate(data["globals"]):
                if addr is None:
                    continue
                extent = (4 if ptr else recs[rid]["size"] if rid is not None else 1) * max(count, 1)
                if addr <= address < addr + extent:
                    found.append(("global", ix, address - addr))
            for i, fn in enumerate(functions):
                if fn["addr"] and fn["addr"] <= address < fn["addr"] + max(1, fn["size"]):
                    found.append(("function", i, address - fn["addr"]))
            return found
        hits = [("field", i, address) for i, f in enumerate(fields) if f["off"] == address]
        return sorted(hits, key=lambda row: -sum(fields[row[1]]["uses"].values()))
    if low in {"?", "unknown", "padding", "gaps"}:
        classes = {"unknown", "gap"} if low in {"?", "unknown"} else {"gap"}
        priority = {}
        for i, _, _, score, kind in data["leads"]:
            if kind == "gap":
                priority.setdefault(i, score)
        return sorted([("field", i, f["off"]) for i, f in enumerate(fields) if f["class"] in classes],
                      key=lambda row: -priority.get(row[1], 0))
    match = re.fullmatch(r"([\w$]+)\s*(?:\+|:|\s)\s*(0x[\da-f]+|\d+)", low)
    if match:
        name, offset = match.groups()
        byte = number(offset)
        return [("record", i, byte) for i, r in enumerate(recs) if r["name"].lower() == name]
    if "." in low:
        path = low.split(".")
        def resolve(rid, pos, offset, depth):
            if depth >= len(path):
                return []
            result = []
            part = re.fullmatch(r"(\w+)((?:\[\d+\])*)", path[depth])
            if not part:
                return []
            for fid in recs[pos]["fields"]:
                f = fields[fid]
                byte = offset + f["off"]
                if not f["name"] and f["ref"] is not None and not f["ptr"]:
                    result.extend(resolve(rid, f["ref"], byte, depth))
                    continue
                if f["name"].lower() != part[1]:
                    continue
                indices = [int(s) for s in re.findall(r"\d+", part[2])]
                shape = f.get("shape", [])
                if len(indices) > len(shape) or any(i >= n for i, n in zip(indices, shape)):
                    continue
                stride = f["size"]
                for index, length in zip(indices, shape):
                    stride //= length
                    byte += index * stride
                if depth == len(path) - 1:
                    result.append(("record", rid, byte))
                elif f["ref"] is not None and not f["ptr"] and len(indices) == len(shape):
                    result.extend(resolve(rid, f["ref"], byte, depth + 1))
            return result
        return [row for i, r in enumerate(recs) if r["name"].lower() == path[0]
                for row in resolve(i, i, 0, 1)]
    rows = []
    def add(kind, ix, name, popularity=0):
        if low in name.lower():
            rank = 0 if low == name.lower() else 1 if name.lower().startswith(low) else 2
            rows.append((rank, -popularity, kind, ix, None))
    for ix, g in enumerate(data["globals"]):
        add("global", ix, g[0])
    for i, fn in enumerate(functions):
        add("function", i, fn["name"])
    for i, r in enumerate(recs):
        add("record", i, r["name"], r["uses"])
    for i, f in enumerate(fields):
        add("field", i, f["name"], sum(f["uses"].values()))
    exact = [r for r in rows if r[0] == 0]
    return [(kind, ix, off) for _, _, kind, ix, off in sorted(exact or rows)]


class Query:
    def __init__(self, data):
        if data.get("version") != VERSION:
            raise ValueError("Incompatible catalog. Rebuild the index.")
        self.data = data
        self.byfield = defaultdict(list)
        self.byfunc = defaultdict(list)
        for event in data["uses"]:
            self.byfield[event[0]].append(event)
            self.byfunc[event[1]].append(event)
        self.owners = defaultdict(list)
        for i, field in enumerate(data["fields"]):
            if field["ref"] is not None:
                self.owners[field["ref"]].append(i)
        self.links = defaultdict(list)
        for ix, rel in enumerate(data["relations"]):
            self.links[rel["a"]].append((rel["b"], ix))
            self.links[rel["b"]].append((rel["a"], ix))

    def site(self, idx):
        if idx is None:
            return None
        path, line, code = self.data["sites"][idx]
        name = self.data["files"][path]
        base = self.data["meta"]["source"]
        return {"location": f"{name}:{line}", "code": code,
                "url": f"{base}/{name}#L{line}" if base else None}

    def label(self, fi):
        f = self.data["fields"][fi]
        return self.data["records"][f["record"]]["name"] + "." + (f["name"] or "(anonymous)")

    def included(self, event, mode):
        return not mode or MODES[event[3]] == mode or (event[3] == "M" and mode in ("read", "write"))

    def access(self, event):
        fi, fn, site, kind, op, col = event
        function = self.data["functions"][fn]
        return {"field": self.label(fi), "function": function["name"], "address": function["addr"],
                "mode": MODES[kind], "operator": op, "column": col, **self.site(site)}

    def companions(self, idx, limit):
        """Other declared members used by the same functions, without conflating their objects."""
        fields = self.data["fields"]
        shared = defaultdict(dict)
        for fn in sorted({e[1] for e in self.byfield[idx]}):
            for event in self.byfunc[fn]:
                other = event[0]
                if other != idx and fields[other]["record"] == fields[idx]["record"]:
                    shared[other].setdefault(fn, event[2])
        order = sorted(shared, key=lambda i: (-len(shared[i]), fields[i]["off"], i))
        return [{"field": self.label(i), "offset": fields[i]["off"], "functions": len(shared[i]),
                 "example": self.site(next(iter(shared[i].values())))} for i in order[:limit]]

    def field(self, idx, limit, mode=None):
        f = self.data["fields"][idx]
        events = [self.access(e) for e in self.byfield[idx] if self.included(e, mode)][:limit]
        result = {"field": self.label(idx), "type": f["type"], "offset": f["off"], "bytes": f["size"],
                  "class": f["class"], "counts": f["uses"], "declaration": self.site(f["site"]),
                  "accessScope": "field declaration", "accesses": events, "sameFunctions": self.companions(idx, min(6, limit))}
        if f.get("shape"):
            result["shape"] = f["shape"]
        if f["ref"] is not None:
            result["pointerTo" if f["ptr"] else "contains"] = self.data["records"][f["ref"]]["name"]
        if f["bits"]:
            result.update(bit=f["bit"], bits=f["bits"])
        if "port" in f:
            port = (f["port"], f.get("portBit", 0), f.get("portBits", 0))
            result["portCoordinate"] = {"offset": port[0], "bit": port[1], "bits": port[2],
                                        "matches": port == (f["off"], f["bit"], f["bits"])}
        return result

    def related(self, ri, other, offset, limit=0, mode=None):
        d = self.data
        r = d["relations"][ri]
        path = trace(d, other, offset)
        # A nested leaf can belong to many different enclosing members.
        touched = {rid: {e[1] for i in at(d, rid, offset) for e in self.byfield[i]}
                   for rid in (r["a"], r["b"])}

        def relevance(item):
            kind, _, site, peer, a, b, _ = item
            file, line, _ = d["sites"][site]
            caller = any(fn["file"] == file and fn["line"] <= line <= fn["end"]
                         for fn in (d["functions"][i] for i in touched[a]))
            callee = peer is not None and any([fn["file"], fn["line"]] == d["sites"][peer][:2]
                                             for fn in (d["functions"][i] for i in touched[b]))
            return 2 * int(caller) + 2 * int(callee) + int(kind == "argument")

        proof = sorted(r["proof"], key=relevance, reverse=True)
        result = {"record": d["records"][other]["name"],
                  "status": "declarations only" if r["declarationsOnly"] else "possible view",
                  "declaration": self.site(d["records"][other]["site"]),
                  "fields": [self.label(i) for i, _ in path],
                  "anchors": r["anchors"], "witnesses": len(proof),
                  "evidence": [{"kind": k, "detail": label, "site": self.site(site), "peer": self.site(peer),
                                "from": self.site(d["records"][a]["site"]),
                                "to": self.site(d["records"][b]["site"]), "pointerDepth": depth}
                               for k, label, site, peer, a, b, depth in proof[:3]]}
        if limit:
            result["members"] = [self.field(i, limit, mode) for i, _ in path]
        return result

    def describe(self, item, limit=8, mode=None, compare=None):
        kind, idx, off = item
        d = self.data
        if kind == "function":
            fn = d["functions"][idx]
            pairs = self.byfunc[idx]
            return {"function": fn["name"], "address": fn["addr"], "bytes": fn["size"],
                    "location": f'{d["files"][fn["file"]]}:{fn["line"]}', "count": len(pairs),
                    "accesses": [self.access(e) for e in pairs if self.included(e, mode)][:limit]}
        if kind == "global":
            name, addr, rid, ptr, n, site = d["globals"][idx]
            obj = {"global": name, "address": addr, "pointerDepth": ptr, "count": n,
                   "declaration": self.site(site), "within": off,
                   "selectedAddress": addr + off if addr is not None and off is not None else addr,
                   "declarations": [self.site(s) for s in d["globalSites"][idx]]}
            if rid is not None:
                size = d["records"][rid]["size"]
                member = None if ptr or off is None or not size else off % size
                obj["target" if ptr else "storage"] = self.describe(("record", rid, member), limit, mode, compare)
            return obj
        if kind == "field":
            f = d["fields"][idx]
            idx, off = f["record"], f["off"] if off is None else off
        rec = d["records"][idx]
        result = {"record": rec["name"], "bytes": rec["size"], "declaration": self.site(rec["site"]),
                  "port": rec["port"], "offset": off,
                  "owners": [{"field": self.label(i), "pointer": bool(d["fields"][i]["ptr"]),
                              "offset": d["fields"][i]["off"], "site": self.site(d["fields"][i]["site"])}
                             for i in self.owners[idx][:limit]]}
        if off is None:
            result["fields"] = [{"field": self.label(i), "offset": d["fields"][i]["off"],
                                 "type": d["fields"][i]["type"]} for i in rec["fields"][:limit]]
        else:
            if off < 0 or off >= rec["size"]:
                result["fields"] = []
                result["status"] = "offset outside record"
                return result
            result["fields"] = [self.field(i, limit, mode) for i, _ in trace(d, idx, off)]
            peers = self.links[idx]
            if compare:
                peers = [(b, i) for b, i in peers if d["records"][b]["name"].lower() == compare.lower()]
                linked = {b for b, _ in peers}
                result["manual"] = [
                    {"record": r["name"], "status": "offset comparison only",
                     "declaration": self.site(r["site"]),
                     "fields": [self.label(i) for i, _ in trace(d, b, off)],
                     "members": [self.field(i, limit, mode) for i, _ in trace(d, b, off)]}
                    for b, r in enumerate(d["records"])
                    if r["name"].lower() == compare.lower() and b != idx and b not in linked]
                if not peers and not result["manual"]:
                    raise ValueError("Use a different exact record tag for --compare")
            peers = sorted(peers, key=lambda pair: (-len(d["relations"][pair[1]]["proof"]),
                                                    -len(d["relations"][pair[1]]["anchors"])))
            peers = [(b, i) for b, i in peers if compare or at(d, b, off)]
            result["related"] = [self.related(i, b, off, limit if compare else 0, mode)
                                 for b, i in peers[:limit]]
        return result

    def leads(self, text="", limit=10, category=None):
        rows = []
        for i, j, ri, score, kind in self.data["leads"]:
            if category and category != kind:
                continue
            if text.lower() not in f"{self.label(i)} {self.label(j)}".lower():
                continue
            f = self.data["fields"][j]
            rows.append({"focus": self.label(i), "peer": self.label(j), "offset": f["off"],
                         "focusDeclaration": self.site(self.data["fields"][i]["site"]),
                         "peerDeclaration": self.site(f["site"]),
                         "score": score, "kind": kind, "evidence":
                         self.related(ri, f["record"], f["off"])})
            if len(rows) == limit:
                break
        return rows
