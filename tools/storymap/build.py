"""Build Storymap, an offline index of GCL conditions and their consequences."""
import argparse
import base64
import collections
import gzip
import json
from pathlib import Path
import struct
import sys

HERE = Path(__file__).resolve().parent
STORY = "r708:0x3c:t1"
WIDTH = {1: 2, 2: 1, 3: 1, 4: 1, 6: 2, 8: 4, 9: 4}


def setup(root):
    global gcx, gclview, gclnames, areas, stages, places, saves
    sys.path[:0] = [str(root / "tools" / p) for p in ("assets", "studio", "")]
    import gcx, gclview, gclnames, areas, stages, places, saves
    if Path(gcx.ROOT).resolve() != root:
        raise ValueError("Use a fresh process for a different checkout")


def physical(region, off, bit, typ, index=0):
    """Canonicalize aliases as in Script_ReadTypedVariable, including bit carry."""
    if typ == 4:
        carry, bit = divmod(bit + index, 8)
        off += carry
    else:
        off += WIDTH[typ] * index
    return f"{region}:{off:#x}" + (f".{bit}" if typ == 4 else "") + f":t{typ}"


def walk(x):
    if isinstance(x, tuple):
        yield x
        for a in x[1:]:
            yield from walk(a)
    if isinstance(x, list):
        for a in x:
            yield from walk(a)


def literal(x):
    return x[1] if x[0] in ("int", "proc") else None


def scenes(image, bodies):
    """Use Studio's area grouping without creating or touching its stage cache."""
    entries = {p for p, body in bodies.items() if len(body) >= 2 and
               body[0][:2] == ("call", 861) and body[1][:2] == ("call", 864)}
    walker = stages.Walker(image.rom)
    # Match stages.build's secondary entry test (including early conditional loads).
    for p in range(1, 4096):
        span = walker.body(p)
        if span:
            for a in range(span[0], min(span[0] + 48, span[1])):
                if image.rom[a] >> 4 == 7:
                    q, _ = gcx.length(image.rom, a)
                    if struct.unpack_from("<H", image.rom, q)[0] == 861:
                        entries.add(p)
                    break
    todo, rooms = sorted(entries), []
    for p in todo:
        room = walker.scene(p)
        rooms.append(room)
        for door in room["doors"]:
            dst = door["scene"]
            if dst in bodies and dst not in entries:
                entries.add(dst)
                todo.append(dst)
    # Area numbers drift when stage detection changes. Anchor by scene ID,
    # then propagate labels only within a short-door component with consensus.
    labels, by_scene, notes = areas.vision_labels()
    parts = places.split([a["place"] for a in labels.values()] +
                         [s["place"] for s in notes.values()])
    maps = {r["scene"]: (r["stage"] or {}).get("map") for r in rooms}
    result = {}
    for group in areas.group(rooms):
        anchors = {by_scene[p] for p in group if p in by_scene}
        for p in group:
            note = notes.get(p, {})
            area = by_scene.get(p, next(iter(anchors)) if len(anchors) == 1 else None)
            label = note.get("place") or labels.get(area, {}).get("place")
            place, detail = parts.get(label, ("Unlabeled area", ""))
            result[p] = dict(place=place, detail=note.get("label") or detail,
                             area=area, component=group[0], map=maps[p],
                             confidence=note.get("confidence") or ("group" if label else None))
    return result


class Index:
    """Lower gclview's AST to statement sites with exact packet addresses."""

    def __init__(self, image):
        self.image = image
        self.b = image.rom
        self.rows = [None]  # signed IDs in guard stacks, negative for the other arm
        self.fields = {}
        self.opaque = 0
        self.names = gclnames.var_names()
        self.keys = gclnames.best("chara")
        self.registry = {}
        for k, cb in gcx.callback_names().items():
            name = self.keys.get(k, {})
            self.registry[k] = dict(cb=cb, label=name.get("english"), confidence=name.get("confidence"),
                                    family=stages.FAMILIES.get(k))
        self.procs = {int(r["proc"]): r for r in gclnames.rows("proc")}

    def var(self, x):
        _, region, off, bit, typ, count, idx = x
        base = physical(region, off, bit, typ)
        count = literal(count) if count else None
        family = f"{base}({count})" if count is not None else base
        i = self.expr(idx) if idx else 0
        dynamic = not isinstance(i, int)
        key = family if dynamic else physical(region, off, bit, typ, i)
        meta = self.fields.setdefault(key, {})
        r = self.names.get(family) or self.names.get(key)
        if count is not None:
            meta["family"] = family
            meta["count"] = count
            if not dynamic:
                meta["index"] = i
        if r:
            meta.update(label=r["english"], confidence=r["confidence"], source=r["evidence"])
        return ["index", key, i] if dynamic else key

    def expr(self, x):
        kind = x[0]
        if kind == "expr":
            return self.expr(x[1])
        if kind == "int":
            n = x[1]
            return n - 2**32 if n >= 2**31 else n
        if kind == "var":
            return self.var(x)
        if kind in ("arg", "local", "proc", "text"):
            return kind + str(x[1])
        if kind == "bin":
            return [gcx.OPS.get(x[1], "?"), self.expr(x[2]), self.expr(x[3])]
        if kind == "un":
            return [gcx.UNARY[x[1]], self.expr(x[2])]
        if kind == "block":
            # Native and procedure results are never inferred from their arguments.
            labels, args = [], []
            for s in x[1]:
                if s[0] == "call":
                    labels.append(f"proc {s[1]}")
                    args.extend(s[2])
                elif s[0] == "cmd":
                    labels.append(s[1] + (f" {s[3][0][1]:04X}" if s[3] and
                                          s[3][0][0] == "int" else ""))
                    args.extend(s[3][1:] if s[1] == "command" else s[3])
                    args.extend(y for _, vs in s[4] for y in vs)
                else:
                    labels.append("expression block")
            return ["?", " / ".join(labels), *map(self.expr, args)]
        if kind == "raw":
            self.opaque += 1
        return ["?", "opaque " + kind]

    def event(self, opts):
        """Resolve director run messages through this starter's p/P bindings."""
        import cutscenes

        options = dict(opts)
        number = literal(options["d"][0])
        first = self.expr(options["c"][0])
        info = dict(event=number, step=first, finish=literal(options["e"][0]))
        if not isinstance(first, int):
            return info  # resume at a computed step
        ids = list(map(literal, options.get("p", [])))
        scripts = list(map(literal, options.get("P", [])))
        runs = []
        for i, messages in enumerate(cutscenes.table()[number]):
            if i < first:
                continue
            if not messages:
                break
            for m in messages:
                if m["kind"] != 1 or m["cmd"] != 0 or m["to"] != cutscenes.DIRECTOR or not m["args"]:
                    continue
                who = m["args"][0] & 0xFFFF
                slot = ids.index(who) if who in ids else None
                target = scripts[slot] if slot is not None and slot < len(scripts) else None
                runs.append(dict(step=i, at=m["addr"], who=who, target=target, args=m["args"][1:]))
        return dict(info, runs=runs)

    def emit(self, kind, addr, guards, stops, trigger, operands, **info):
        r = dict(p=self.pid, at=gcx.ROM_BASE + addr, kind=kind, **info)
        if guards:
            r["guards"] = guards
        if stops:
            r["stops"] = stops[:]
        if trigger:
            r["trigger"] = trigger
        for node in walk(operands):
            if node[0] in ("proc", "call"):
                prop = "refs" if node[0] == "proc" else "inner"
                if node[1] not in r.setdefault(prop, []):
                    r[prop].append(node[1])
        self.rows.append(r)
        return len(self.rows) - 1

    def locate(self, q, vs):
        """Align immediate block operands to the original command's packet."""
        for x in vs:
            if x[0] == "block":
                return gcx.length(self.b, q)[0]
            _, q = gclview.value(self.b, q)
        raise ValueError("Expected block")

    def block(self, body, addr, guards, stops, trigger=None):
        for s in body:
            a = addr
            start, size = gcx.length(self.b, a)
            addr = start + size
            assert self.b[a] >> 4 == {"cmd": 6, "call": 7, "eval": 3}[s[0]]
            if s[0] == "cmd":
                _, name, _, args, opts = s
                first, length = gcx.arglist(self.b, start + 2)
                q = first + length
                packets = []
                for letter, vs in opts:
                    payload, n = gcx.length(self.b, q)
                    assert self.b[payload] == ord(letter)
                    packets.append((letter, vs, q, payload + 1))
                    q = payload + n
                if name == "print":  # output dropped, never use as a story gate
                    continue
                if name in ("if", "switch"):
                    tests = []
                    returns = []
                    if name == "if":
                        packets.insert(0, ("if", args, a, first))
                    for letter, vs, site, pos in packets:
                        arm = [-t for t in tests]
                        if letter in ("if", "i", "c"):
                            x = vs[0] if name == "if" else ("bin", 11, args[0], vs[0])
                            gid = self.emit("test", site, guards + arm, stops, trigger, x,
                                            raw=(gcx.operand(self.b, first)[0] + " == "
                                                 if name == "switch" else "") +
                                                gcx.operand(self.b, pos)[0],
                                            expr=self.expr(x), group=a + gcx.ROM_BASE,
                                            arm={"if": "if", "i": "elif", "c": "case"}[letter])
                            tests.append(gid)
                            arm.append(gid)
                        nested = stops[:]
                        self.block(vs[-1][1], self.locate(pos, vs), guards + arm, nested, trigger)
                        returns.extend(nested[len(stops):])
                    stops.extend(returns)
                    continue
            # The raw statement gives an independent check on the normalized meaning.
            raw = gcx.instructions(self.b, a, addr)[0][1].removesuffix(" <end>")
            info = dict(raw=raw)
            if s[0] == "eval":
                expr = self.expr(s[1])
                kind = "local"
                if expr[0] == "=" and s[1][2][0] == "var":
                    kind = "write"
                    info.update(dest=expr[1], value=expr[2])
                else:
                    info["expr"] = expr
                self.emit(kind, a, guards, stops, trigger, s[1], **info)
                continue
            if s[0] == "call":
                _, callee, args = s
                info.update(call=callee, args=list(map(self.expr, args)))
                kind = "call"
                if callee in stages.DOORS:
                    _, dst, ent = stages.DOORS[callee]
                    if len(args) >= max(dst, ent) and literal(args[dst - 1]):
                        info.update(scene=literal(args[dst - 1]), entrance=self.expr(args[ent - 1]))
                        kind = "door"
                self.emit(kind, a, guards, stops, trigger, args, **info)
                continue
            values = args + [x for _, vs in opts for x in vs if x[0] != "block"]
            kind = name
            if name in ("command", "chara") and args and literal(args[0]) is not None:
                info["key"] = literal(args[0])
                if name == "command" and info["key"] == 0x7348:
                    info.update(self.event(opts))
                    kind = "event"
            elif name == "call":
                kind = "computed"
            info["args"] = list(map(self.expr, values))
            # These three registry callbacks take an output reference first.
            # Only 7935 supplies a sequence of positional values to store.
            if (name == "command" and info.get("key") in (0x7935, 0x1E6E, 0x39C6)
                    and len(args) >= 2 and args[1][0] == "var"):
                ref, base = args[1], info["args"][1]
                if isinstance(base, list):
                    info["outputs"] = [base[1]]  # runtime subscript, family only
                elif info["key"] != 0x7935:
                    info["outputs"] = [base]  # flag test or pause latch
                else:
                    # ScriptUtilityReference.index is u16. Increment in elements,
                    # including bit carry, as in Script_WriteReferenceValue.
                    start_index = self.expr(ref[-1]) & 0xffff if ref[-1] else 0
                    info["outputs"] = [physical(*ref[1:5], start_index + j)
                                       for j in range(len(args) - 2)]
            row = self.emit(kind, a, guards, stops, trigger, values, **info)
            if kind == "return":
                stops.append(row)
            for _, vs, _, pos in packets:
                if vs and vs[-1][0] == "block":
                    self.block(vs[-1][1], self.locate(pos, vs), guards, stops[:], row)

    def build(self):
        bodies = {}
        procs = {}
        for p in range(1, len(self.image.procs) + 1):
            addr = self.image.proc_address(p - 1)
            if addr is None:
                continue
            bodies[p] = gclview.procedure(self.image, p)
            self.pid = p
            self.block(bodies[p], gcx.length(self.b, addr)[0], [], [])
            r = self.procs.get(p, {})
            procs[p] = dict(at=addr + gcx.ROM_BASE, name=r.get("name"), confidence=r.get("confidence"))
        # A bulk store can cover cells that have no explicit script operand.
        # Include their identities for navigation without projecting extra save data.
        for row in self.rows[1:]:
            for dest in row.get("outputs", []):
                self.fields.setdefault(dest, {"outputOnly": True})
        return dict(version=1, rows=self.rows, fields=self.fields, registry=self.registry,
                    procs=procs, scenes=scenes(self.image, bodies), opaque=self.opaque,
                    layout=dict(stamp=self.image.timestamp, copies=saves.COPIES,
                                sizes={k: n for k, (n, _) in saves.REGIONS.items()}))


def read_field(regions, key):
    """Read only the script-addressed scalar views. Never serialize raw saves."""
    region, addr, typ = key.split(":")
    if "(" in typ or region not in regions:
        return None
    offset, _, bit = addr.partition(".")
    off, t = int(offset, 16), int(typ[1:])
    fmt = {1: "h", 2: "B", 3: "B", 4: "B", 6: "h", 8: "H", 9: "i"}[t]
    if not 0 <= off <= len(regions[region]) - struct.calcsize("<" + fmt):
        return None
    value = struct.unpack_from("<" + fmt, regions[region], off)[0]
    return (value >> int(bit)) & 1 if bit else value


def snapshot(path, data):
    if path.stat().st_size != 8192:
        raise ValueError("Expected 8192-byte EEPROM")
    copies = saves.read_sav(path)["copies"]
    for copy, c in copies.items():
        if c["ok"] and struct.unpack_from("<I", c["game"])[0] == data["layout"]["stamp"]:
            regions = {"r708": c["vars"], "gs": c["game"] + c["game2"]}
            fields = {k: n for k, meta in data["fields"].items()
                      if not meta.get("outputOnly") and (n := read_field(regions, k)) is not None}
            return dict(copy=copy, scene=saves.fields(c)["scene"], values=fields)
    raise ValueError("No copy with valid checksums and script timestamp")


def collect(root, bank=None):
    setup(root.resolve())
    data = Index(gcx.Image(gcx.load_rom())).build()
    data["bank"] = []
    if bank:
        files = [p for p in sorted(bank.glob("*.sav")) if p.stem.isdecimal()]
        if not files:
            raise ValueError("Bank needs numbered .sav files")
        for path in files:
            try:
                data["bank"].append(dict(id=path.stem, **snapshot(path, data)))
            except ValueError as error:
                raise ValueError(f"{path.name} — {error}") from error
    return data


def encode(data):
    return json.dumps(data, ensure_ascii=False, separators=(",", ":")).encode()


def page(payload):
    bundle = base64.b64encode(gzip.compress(payload, compresslevel=6, mtime=0)).decode()
    html = (HERE / "shell.html").read_text(encoding="utf-8")
    for name in ("style.css", "engine.js", "app.js"):
        html = html.replace("{{" + name + "}}", (HERE / name).read_text(encoding="utf-8"))
    return html.replace("{{payload}}", bundle)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=HERE.parents[1])
    parser.add_argument("--out", type=Path, help="single HTML file (default build/storymap/index.html)")
    parser.add_argument("--bank", type=Path, help="include scalar inputs from numbered .sav files")
    parser.add_argument("--json", type=Path, help="also export a local machine-readable index")
    parser.add_argument("--no-html", action="store_true", help="generate data only")
    args = parser.parse_args()
    if args.no_html and args.out:
        parser.error("--out and --no-html cannot be used together")
    out = None if args.no_html else args.out or args.root / "build/storymap/index.html"
    if out and args.json and out.resolve() == args.json.resolve():
        parser.error("Choose separate HTML and JSON files")
    for path in (out, args.json):
        if path and (path.resolve().is_relative_to(HERE) or
                     path.resolve().suffix.lower() in (".gba", ".sav", ".sgm")):
            parser.error("Keep outputs outside the tool directory and separate from game files")
    try:
        data = collect(args.root, args.bank)
    except (ValueError, OSError) as error:
        parser.error(str(error))
    payload = encode(data)
    print(" · ".join(f"{len(data[k]) - int(k == 'rows'):,} {k}"
                     for k in ("procs", "scenes", "rows", "fields", "bank")))
    print(collections.Counter(r["kind"] for r in data["rows"][1:]))
    if args.json:
        args.json.parent.mkdir(parents=True, exist_ok=True)
        args.json.write_bytes(payload)
    if out:
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(page(payload), encoding="utf-8")
        print(f"Wrote {out.name} ({out.stat().st_size:,} bytes)")


if __name__ == "__main__":
    main()
