"""Game concepts and their evidence: the Atlas landing page and concept dossiers.

This is a projection of atlas.py's decoded game index, never a second asset
index. Relations retain the field that supplied them. Systems are editorial
entry points into named code subsystems; their selection rule is shown rather
than presented as a recovered game table. All generated content stays in build/.
"""
import collections
import csv
import os
import re

SYSTEMS = [
    ("sun", "Sunlight and time", "The cartridge's light sensor, the day's solar schedule, and the world clock.",
     r"\b(solar|sun|clock|time palette|weather)\b"),
    ("combat", "Django and combat", "Follow the player, attacks, damage, weapons, and the objects they affect.",
     r"\b(player|damage|combat|target registry|weapon)\b"),
    ("vampires", "Vampires and bosses", "The game's named boss families and their behavior routines.",
     r"\b(nidhoggr|hresvelgr|vanargand|ratatosk|boss)\b"),
    ("dungeons", "Dungeons and exploration", "Doors, terrain, navigation, switches, hazards, and the rooms they connect.",
     r"\b(terrain|door|trap|switch|nav mesh|path|collision|dungeon)\b"),
    ("story", "Story and conversations", "Story events, dialogue, scene messages, and the scripts that stage them.",
     r"\b(scene message|dialogue|dialog|script virtual|game flag|state flags|text window|scene sequence)\b"),
    ("inventory", "Items and equipment", "Pickups, containers, inventory, crafting, and shops.",
     r"\b(item|container|inventory|forging|storage|shop|collection|solar bank|dark loan)\b"),
    ("save", "Saving and progression", "Save data, persistent flags, records, and game state.",
     r"\b(save|game state|game flag|state flags|record|play stats)\b"),
    ("presentation", "Animation and sound", "The animation, camera, lighting, and audio systems that bring scenes to life.",
     r"\b(animation|anim|camera|music|audio|palette|fade)\b"),
]
GROUPS = [("places", "Places", ("place",)), ("characters", "Characters", ("char",)),
          ("enemies", "Enemies and bosses", ("monster",)), ("items", "Items and equipment", ("item",)),
          ("systems", "How the game works", ("system",)), ("story", "The story", ("beat",))]
FIELDS = {
    "actors": "Brought to life by", "objects": "Game objects", "sprites": "Artwork", "small": "Sprite packages",
    "files": "Dialogue scripts", "effects": "Visual effects", "scenes": "Appears in", "found": "Found in", "area": "Part of",
    "scene": "Takes place in", "file": "Scene script", "songs": "Music and sound", "cutscenes": "Story scenes",
    "cutscene": "Story scene", "beats": "Story progress", "speakers": "Characters speaking", "chars": "Characters",
    "pic": "Artwork", "tilesets": "Tilesets", "members": "Includes",
}
KINDS = {"place": "place", "char": "character", "monster": "enemy", "item": "item", "system": "game system",
         "actor": "game object", "area": "area", "scene": "room", "beat": "story event", "unit": "code subsystem",
         "sprite": "sprite", "package": "sprite package", "song": "sound", "file": "script", "cut": "story scene"}
_CACHE = {}


def _id(value, field, entities):
    if not isinstance(value, str):
        return None
    if value in entities:
        return value
    if field in ("sprites", "effects"):
        return next((p + value for p in ("sprite:", "spr:") if p + value in entities), None)
    if field == "small" and "spr:" + value in entities:
        return "spr:" + value
    return None


def build(index):
    """Pure graph construction, also used by fixture tests without a ROM."""
    entities = {k: dict(v) for k, v in index["entities"].items()}
    places = collections.defaultdict(list)
    for e in list(entities.values()):
        if e["kind"] == "area":
            places[e.get("location") or e["title"]].append(e["id"])
    for title, members in places.items():
        key = "place:" + title
        entities[key] = {"id": key, "kind": "place", "key": title, "title": title, "members": members,
                         "order": min(entities[m].get("order", 999) for m in members)}
    for key, title, description, pattern in SYSTEMS:
        members = [e["id"] for e in entities.values() if e["kind"] == "unit" and re.search(pattern, e["title"], re.I)]
        entities["system:" + key] = {"id": "system:" + key, "kind": "system", "key": key, "title": title,
                                    "description": description, "members": members,
                                    "selection": "Editorial entry point: code subsystem names matching " + pattern}
    edges, seen = [], set()

    def edge(a, b, label, evidence):
        if b not in entities or a == b or (a, b, label) in seen:
            return
        seen.add((a, b, label))
        edges.append({"from": a, "to": b, "label": label, "evidence": evidence})

    for eid, e in entities.items():
        for field, label in FIELDS.items():
            vals = e.get(field, [])
            vals = vals if isinstance(vals, list) else [vals]
            for val in vals:
                target = _id(val, field, entities)
                if target:
                    edge(eid, target, label, "atlas." + field if field != "members" else
                         ("Subsystem name selection" if e["kind"] == "system" else "Area place labels"))
        if e["kind"] in ("actor", "char"):
            for area, rooms in e.get("areas", {}).items():
                for room in rooms:
                    edge(eid, "scene:" + str(room), "Placed in", "Scene script placement (atlas.areas)")
        if e["kind"] == "actor":
            edge(eid, "unit:" + e.get("subsystem", ""), "Behavior implemented by", "Callback's code subsystem")
        if e["kind"] == "scene":
            for door in e.get("doors", []):
                edge(eid, "scene:" + str(door.get("scene")), "Door leads to", "Stage script door destination")
        if e["kind"] == "beat":
            for setter in e.get("setters", []):
                if setter.get("scene"):
                    edge(eid, setter["scene"], "Story value set in", "GCL progress assignment")
    adjacency = collections.defaultdict(list)
    for edge_ in edges:
        adjacency[edge_["from"]].append(edge_)
        adjacency[edge_["to"]].append(edge_)
    return {"entities": entities, "edges": edges, "adjacency": dict(adjacency), "funcs": index.get("funcs", {})}


def load():
    import atlas
    newest = max(os.path.getmtime(os.path.join(atlas.ROOT, p)) for p in atlas.INPUTS
                 if os.path.exists(os.path.join(atlas.ROOT, p)))
    stamp = (newest, os.stat(atlas.CACHE).st_mtime_ns if os.path.exists(atlas.CACHE) else None)
    if _CACHE.get("stamp") != stamp:
        index = atlas.load()
        stamp = (newest, os.stat(atlas.CACHE).st_mtime_ns if os.path.exists(atlas.CACHE) else None)
        _CACHE.update(stamp=stamp, graph=build(index))
    return _CACHE["graph"]


def card(e):
    return {k: e[k] for k in ("id", "kind", "title", "description", "order", "shot", "icon", "palette", "portrait") if k in e}


def catalog(graph=None):
    graph = graph or load()
    entities = graph["entities"]
    return {"groups": [{"id": key, "title": title, "items": [card(e) for e in sorted(entities.values(),
            key=lambda e: (e.get("order", 9999), e["title"])) if e["kind"] in kinds]}
            for key, title, kinds in GROUPS], "counts": dict(collections.Counter(e["kind"] for e in entities.values()))}


def dossier(eid, graph=None):
    graph = graph or load()
    entities, adj = graph["entities"], graph["adjacency"]
    if eid not in entities:
        return None
    e = entities[eid]
    # Expand ownership only: a monster's actor, a place's areas/rooms, a
    # system's units/objects. Never recursively expand arbitrary neighbors.
    owned, frontier = {eid}, [eid]
    for _ in range(3):
        nxt = []
        for a in frontier:
            ent = entities[a]
            keys = ("actors", "members", "objects") + (("scenes",) if ent["kind"] == "area" else ())
            for field in keys:
                for b in ent.get(field, []):
                    if b in entities and b not in owned:
                        owned.add(b)
                        nxt.append(b)
        frontier = nxt
    # A room/place owns the objects its scene scripts place, for the purpose
    # of the dossier. Door destinations and unrelated rooms are not expanded.
    context_rooms = {a for a in owned if entities[a]["kind"] == "scene"}
    contextual = e["kind"] in ("scene", "area", "place")
    if contextual:
        occupants = {edge["from"] for room in owned if entities[room]["kind"] == "scene"
                     for edge in adj.get(room, []) if edge["to"] == room
                     and edge["label"] == "Placed in" and entities[edge["from"]]["kind"] == "actor"}
        owned.update(occupants)
    related = {}
    for a in sorted(owned):
        for edge in adj.get(a, []):
            target = edge["to"] if edge["from"] == a else edge["from"]
            if target == eid:
                continue
            if contextual and a not in context_rooms and entities[a]["kind"] == "actor" and entities[target]["kind"] in ("scene", "area"):
                if target not in owned:
                    continue
            # An incoming relationship keeps its direction in the evidence.
            key = (target, edge["label"])
            related.setdefault(key, dict(edge, entity=card(entities[target]), via=a, incoming=edge["to"] == a))
    relations = sorted(related.values(), key=lambda r: (r["entity"]["kind"], r["entity"].get("order", 9999), r["entity"]["title"]))
    names = set()
    for a in owned:
        ent = entities[a]
        unit = entities.get("unit:" + ent.get("subsystem", "")) if ent["kind"] == "actor" else None
        names.update(unit.get("funcs", []) if unit else ent.get("code", []))
        names.update(ent.get("funcs", []))
    funcs = graph["funcs"]
    code = [dict(funcs[n], name=n) for n in names if n in funcs]
    code.sort(key=lambda f: f["addr"])
    scenes = {a for a in owned if entities[a]["kind"] == "scene"}
    if not contextual:
        scenes.update(r["entity"]["id"] for r in relations if r["entity"]["kind"] == "scene")
    checkpoints = {}
    for a in owned | scenes:
        for ck in entities[a].get("checkpoints", []):
            checkpoints[ck["file"]] = ck
    captures = [card(entities[s]) for s in sorted(scenes) if entities[s].get("shot")]
    return {"entity": dict(e, kind_label=KINDS.get(e["kind"], e["kind"])), "relations": relations,
            "code": code, "captures": captures, "checkpoints": list(checkpoints.values()),
            "facts": {"related_concepts": len({r["entity"]["id"] for r in relations}), "functions": len(code),
                      "rooms": len(scenes), "captures": len(captures)},
            "evidence": "Connections come from decoded scene scripts, resource references, labels, and code subsystems. Each connection names its source."}


# A small lexical scanner keeps braces inside strings/comments out of switch
# analysis while retaining offsets into the original C for source citations.
_TOKEN = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', re.S)


def scrub(text):
    return _TOKEN.sub(lambda m: "".join("\n" if c == "\n" else " " for c in m.group()), text)


def _close(text, start, left, right):
    depth = 0
    for i in range(start, len(text)):
        depth += (text[i] == left) - (text[i] == right)
        if depth == 0:
            return i
    return None


def state_switches(source):
    """Describe explicit switch labels and same-field assignments, not a CFG.

    Conditional writes are possible transitions, not proven runtime edges.
    Nested switches are analyzed separately and excluded from outer labels.
    """
    text, out = scrub(source), []
    for m in re.finditer(r"\bswitch\s*\(", text):
        start = text.find("(", m.start())
        end = _close(text, start, "(", ")")
        if end is None:
            continue
        brace = end + 1
        while brace < len(text) and text[brace].isspace():
            brace += 1
        if brace >= len(text) or text[brace] != "{":
            continue
        close = _close(text, brace, "{", "}")
        if close is None:
            continue
        expr = text[start + 1:end].strip()
        body = text[brace + 1:close]
        # Mask nested switch bodies before reading this switch's case labels.
        for nested in reversed(list(re.finditer(r"\bswitch\s*\(", body))):
            p = body.find("(", nested.start())
            q = _close(body, p, "(", ")")
            b = body.find("{", q + 1) if q is not None else -1
            z = _close(body, b, "{", "}") if b >= 0 else None
            if z is not None:
                body = body[:nested.start()] + "".join("\n" if c == "\n" else " " for c in body[nested.start():z + 1]) + body[z + 1:]
        cases = list(re.finditer(r"\bcase\s+([^:]+):|\b(default)\s*:", body))
        states = []
        simple = re.fullmatch(r"[A-Za-z_]\w*(?:(?:->|\.)[A-Za-z_]\w*)*", re.sub(r"\s", "", expr))
        field = re.sub(r"\s", "", expr)
        field_pattern = r"\s*".join(re.escape(t) for t in re.split(r"(->|\.)", field))
        for i, case in enumerate(cases):
            label = (case.group(1) or "default").strip()
            stop = cases[i + 1].start() if i + 1 < len(cases) else len(body)
            fragment = body[case.end():stop]
            writes = re.findall(r"(?<![\w.>])" + field_pattern + r"\s*=\s*([A-Za-z_]\w*|0x[\da-fA-F]+|\d+)\s*;", fragment) if simple else []
            line = source.count("\n", 0, brace + 1 + case.start()) + 1
            states.append({"label": label, "line": line, "assignments": list(dict.fromkeys(writes))})
        if states:
            out.append({"expression": expr, "line": source.count("\n", 0, m.start()) + 1,
                        "states": states, "meaning": "Explicit case labels and possible next values assigned to the switched field. Conditions and indirect transitions require reading the C."})
    return out


def implementation(eid):
    """Readable source, shared types, direct calls, and explicit state evidence."""
    import codemap
    d = dossier(eid)
    if d is None:
        return None
    ix = codemap.load()
    names = {f["name"] for f in d["code"]}
    selected = [f for f in ix["functions"].values() if f["name"] in names]
    selected.sort(key=lambda f: f["addr"])
    nodes, switches, sources = [], [], []
    referenced = set()
    for f in selected:
        src = codemap._source(dict(f, kinds=[]))
        nodes.append({"id": f["addr"], "name": f["name"], "size": f["size"], "url": "/code#" + f["addr"]})
        if src:
            file, line, text, _ = src
            referenced.update(re.findall(r"\b[A-Za-z_]\w*\b", scrub(text)))
            sources.append({"name": f["name"], "addr": f["addr"], "file": file, "line": line, "text": text})
            for switch in state_switches(text):
                switches.append(dict(switch, function=f["name"], addr=f["addr"], file=file,
                                     source_line=(line or 1) + switch["line"] - 1))
    nodeids = {n["id"] for n in nodes}
    edges = [{"from": a, "to": b, "kind": "call"} for a in nodeids for b in ix["calls"].get(a, []) if b in nodeids]
    external = collections.Counter(b for a in nodeids for b in ix["calls"].get(a, []) if b not in nodeids)
    types = codemap.types()
    tags = referenced & set(types["defs"])
    tags.update(types["aliases"][t] for t in referenced & set(types["aliases"]) if types["aliases"][t] in types["defs"])
    structs = [dict(types["defs"][tag], name=tag) for tag in sorted(tags)]
    descriptions = []
    path = os.path.join(codemap.ROOT, "symbols", "progress_subsystems.csv")
    if os.path.exists(path):
        units = {f.get("unit", "").split("/", 1)[-1] for f in d["code"]}
        with open(path, encoding="utf-8") as stream:
            descriptions = [{"name": row["name"], "evidence": row["evidence"]} for row in csv.DictReader(stream) if row["name"] in units]
    return {"nodes": nodes, "edges": edges, "switches": switches, "types": structs, "sources": sources,
            "subsystems": descriptions,
            "services": [{"name": ix["functions"].get(a, {}).get("name", a), "addr": a, "calls": n} for a, n in external.most_common(24)],
            "limits": "Direct calls from disassembly; callback dispatch is not a direct call. Switch diagrams show explicit assignments, not a complete state machine. Shared types are selected by identifiers in these function bodies."}
