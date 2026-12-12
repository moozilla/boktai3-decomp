"""Find and edit direct GCL room construction sites with their original guards.

This is a call graph, not a playthrough. Static branches are retained and
script references (e.g. exits to other rooms) do not become call edges.
"""
from collections import defaultdict, deque
import copy
from functools import lru_cache
import hashlib
import json
from pathlib import Path
import subprocess

from . import actors, project as p, stage_ids, wanted
from .actors import actor_records as actor_records, actor_state as actor_state

import hp as terrain  # tools/assets, installed on the module path by project

# Argument roles come from the same reviewed bindings as the compiler. Stop at
# each public helper, before its anonymous internals and local defaults.
GROUPS = {
    "stage": (876, 884, 885),
    "palette": (888,),
    "area": (895, 896),
    "entrance": (*range(909, 923), 924, 925, 927, 932),
    "door": (934, 935, 936, 938, 946, 949, 950),
    "transition": (937, 940, 941, 942, 943, 944, 945, 951),
    "interaction": (1030, 1158, 1771, 4948, 5572),
    "prop": (1059, 1060, 1092, 1093),
    "gate": (1071, 1097, 1098, 1100, 1101, 1102, 1184, 1185),
    "floor_trap": (1079, 1080, 1235),
    "switch": (1083, 1084, 1087, 1165, 1166),
    "path_object": (1108, 1109, 1110, 1111),
    "lift": (1114, 1115, 1116),
    "hit_switch": (1089, 1090),
    "falling_object": (1231, 1232),
    "item": (1118, 1119, 1128, 1131, 1132),
    "character": (1155, 1156, 1677, 8796),
    "light_fixture": (1172, 1173, 1174, 3275),
    "solar_stand": (1182, 1183),
    "barrier": (1091,),
    "collision": (1180,),
    "statue": (1219,),
    "crate": (1224, 1225, 1226, 4963, 4964),
    "mission_reward": (1248,),
    "block": (1062, 4941, 4942),
    "boss": (6557, 13052),
    "enemy": (9737, *range(1495, 1540), *range(1541, 1548), 1549, 1550, *range(1557, 1563),
              1564, 1565, 1567, 1568, 1570, 1571, 1573, 1577, 1579, 1580, 1581, 1582, 1585,
              1586, 1587, 1588, 1594, 1597, 1599, 1600, 1612, 1615, 1617, 1620, 1621,
              1623, 1624, 1625, 1626, 1627),
}
KINDS = {target: kind for kind, ids in GROUPS.items() for target in ids}
CENTER = {1059, 1060, 1062, 1079, 1080, 1089, 1090, 1092, 1172, 1173, 1174, 1182, 1183, 1224, 1225, 1226, 3275, 5572}


@lru_cache(maxsize=1)
def _maps():
    return terrain.entries(p._bank().rom)


@lru_cache(maxsize=32)
def _map(key):
    raw = _maps().get(key)
    p._check(raw is not None, f"unknown HP resource {key:X}")
    return terrain.decode(raw)


def item_position(hp, x, z, facing=2):
    """Resolve proc 1127 using an integer HP resource key or an edited hp.decode map."""
    grid = _map(hp) if type(hp) is int else hp
    return terrain.item_position(grid, x, z, facing)


def enemy_position(hp, path, point=0):
    """Initial position of a patrol on a decoded HP route, before AI or terrain overrides."""
    grid = _map(hp) if type(hp) is int else hp
    paths = grid.get("paths") if isinstance(grid, dict) else None
    p._check(isinstance(paths, list) and type(path) is int and 0 <= path < len(paths),
             "unknown patrol path")
    p._check(type(point) is int and 0 <= point < len(paths[path]), "unknown patrol point")
    row = paths[path][point]
    x, z = row["x"], row["z"]
    return dict(x=x, y=terrain.floor_height(grid, x, z), z=z, direction=row["dir"])


def _index(units, bank):
    data = json.dumps(dict(units=units, symbols=bank.symbols), ensure_ascii=False).encode()
    try:
        run = subprocess.run(["node", str(Path(__file__).with_suffix(".js"))], cwd=p.ROOT,
                             input=data, capture_output=True, timeout=30)
    except (OSError, subprocess.TimeoutExpired) as exc:
        raise ValueError("unable to index GCL room calls") from exc
    p._check(not run.returncode, run.stderr.decode("utf-8", "replace").strip())
    return {int(k): v for k, v in json.loads(run.stdout).items()}


def _roots(bank):
    return {pid for pid, r in bank.records.items()
            if [q.get("target") for q in r["packets"][:2]] == [861, 864]}


def ids():
    """One-based IDs of stock room entry procedures in increasing order."""
    return sorted(_roots(p._bank()))


def stage(stage_id):
    """One stock game stage by ID or key, with literal arrivals, aliases and code locations."""
    bank = p._bank()
    if isinstance(stage_id, str):
        stage_id = next((i for i, row in bank.stage_index.items() if row["key"] == stage_id), None)
    p._check(type(stage_id) is int and stage_id in bank.stage_index, "expected a stage key or ID in 0..570")
    return copy.deepcopy(bank.stage_index[stage_id])


def stages(pid):
    """Stock stage records for an entry procedure or its attributed private helper."""
    bank = p._bank()
    p._id(pid, bank)
    return [stage(n) for n in bank.records[pid].get("stageIds", ())]


def _owners(rows, roots):
    owners = defaultdict(set)
    for scene in roots:
        stack = [scene]
        while stack:
            pid = stack.pop()
            if scene in owners[pid]:
                continue
            owners[pid].add(scene)
            for target in rows[pid]["links"]:
                if target and target not in roots and target in rows:
                    stack.append(target)
    return {k: sorted(v) for k, v in owners.items()}


@lru_cache(maxsize=1)
def _stock():
    bank = p._bank()
    rows = _index([dict(id=pid, source=r["source"], references=True) for pid, r in bank.records.items()], bank)
    for pid, row in rows.items():
        r = bank.records[pid]
        table = {q["offset"]: q for q in r["packets"]}
        p._check(row["size"] == r["size"] and all(
            table[c["offset"]].get("target", 0) == c["target"] and table[c["offset"]]["line"] == c["line"]
            for c in row["calls"]), f"proc {pid} room source map disagrees with the ROM")
    roots = _roots(bank)
    return rows, roots, _owners(rows, roots)


def reference_paths(pid, edits=None, *, extra_scenes=()):
    """Return a reference path to this procedure from each connected scene.

    The map follows calls and stops at known placements. A stored callback
    or expression can still refer to a script outside that walk. Prefer
    a path through the map even when an indirect reference is shorter.
    """
    bank = p._bank()
    p._id(pid, bank)
    rows, roots, _ = _stock()
    if edits:
        rows = {**rows, **_index([dict(id=q, source=s) for q, s in edits.items()], bank)}
    scenes = roots.union(extra_scenes)
    references, placed = defaultdict(list), defaultdict(list)
    for owner, record in rows.items():
        for target in record["links"]:
            references[target].append(owner)
        for call in record["calls"]:
            target = call["target"]
            if target and target not in KINDS:
                placed[target].append(owner)

    def walk(edges):
        paths = {pid: [pid]}
        queue = deque([pid])
        while queue:
            target = queue.popleft()
            if target in roots:
                continue
            for source in edges[target]:
                if source not in paths:
                    paths[source] = [source, *paths[target]]
                    queue.append(source)
        return {s: path for s, path in paths.items() if s in scenes}

    direct = walk(placed)
    return {scene: dict(path=direct.get(scene, path), mapped=scene in direct)
            for scene, path in walk(references).items()}


def _arguments(call, inherited):
    """Substitute proven forwarded values. Never fold expressions or read runtime state."""
    values = []
    for arg in call["args"]:
        if arg[0] == "arg" and not call["deferred"] and 1 <= arg[1] <= len(inherited):
            values.append(inherited[arg[1]-1][:2])
        else:
            values.append(arg)
    return values


NATIVE = {
    "trigger": ("trap", ("box", "actor", "event", "on_trigger")),
    "background": ("Background_LoadMaps", ("map", "tileset")),
    "terrain": ("Terrain_Load", ("hp", "grid", "boxes", "paths", "nav_mesh")),
}


def _roles(bank, target, native=None):
    if not target:
        return dict(enumerate(NATIVE[native][1], 1))
    return bank.symbols["procs"].get(target, {}).get("args", {})


def _site(bank, pid, start, call, values):
    target = call["target"]
    roles = _roles(bank, target, call.get("native"))
    args, types, editable = {}, {}, []
    for i, value in enumerate(values, 1):
        if i not in roles:
            continue
        label = roles[i]
        kind = value[0]
        types[label] = kind
        args[label] = value[1] if kind in ("key", "ref", "number", "text") else None
        callback = label in ("scene", "script", "callback", "proc") or label.startswith(("on_", "before_"))
        direct = call["args"][i-1]
        literal = direct[0] == "number" or (
            direct[0] == "key" and target in actors.NAMED and label == "name")
        if target and literal and not callback and len(direct) == 4 and label != "unused":
            editable.append(label)
    out = dict(id=pid, address=start + call["offset"], offset=call["offset"], line=call["line"],
               target=target or None, helper=bank.records[target]["name"] if target else NATIVE[call["native"]][0],
               kind=KINDS[target] if target else call["native"], args=args, types=types, editable=editable)
    if out["kind"] in ("door", "transition"):
        edge = stage_ids.destination(call, bank.symbols["procs"])
        out["redirectable"] = bool(edge and edge["kind"] == "arrival" and edge["entrance"] is not None
                                   and "stage" in editable and "entrance" in editable)
    if target in stage_ids.ROUTES and "stage" in args and args["stage"] in bank.stage_index:
        dest = bank.stage_index[args["stage"]]
        out["destination"] = dict(id=dest["id"], key=dest["key"], text=dest["text"],
                                  shared=dest["shared"], scenes=dest["scenes"].copy())
        if args.get("scene") is not None and args["scene"] not in dest["scenes"]:
            out.setdefault("warnings", []).append("This stage and scene have no direct stock arrival together")
    if target in actors.DISPATCH:
        choices = actors.DISPATCH[target]
        out["variants"] = [dict(kind=k, target=q, name=bank.records[q]["name"]) for k, q in choices.items()]
        out["selected"] = choices.get(args.get("kind"))
    roll = wanted.encounter(out.get("selected", target))
    if roll:
        out["wanted"] = roll
    if target in CENTER:
        dx, dz = (args.get("dx"), args.get("dz")) if target == 1092 else (0, 0)
        if all(type(v) is int for v in (args.get("x"), args.get("z"), dx, dz)):
            out["center"] = dict(x=args["x"] + 128 + dx, z=args["z"] + 128 + dz)
    return out


def scene(scene_id, edits=None, report=None, *, actor_state=None):
    """Ordered placement sites under a root, with paths, branch tests and callback context.

    Provide the current edit dictionary and its rebuild report for relocated images.
    stageIds and stageKeys identify stock destinations. Use each site's actual
    args for edited routes. The standard entry signature is 861 followed by 864.
    Other IDs can be inspected too. Owners lists only standard entries.
    """
    bank = p._bank()
    p._id(scene_id, bank)
    rows, roots, owners = _stock()
    starts = {}
    if edits:
        units = []
        for pid, source in edits.items():
            p._id(pid, bank)
            p._check(isinstance(source, str) and 0 < len(source) <= p.MAX_SOURCE, "invalid room source")
            units.append(dict(id=pid, source=source))
        p._check(sum(map(len, edits.values())) < 16 << 20, "room edits exceed 16 MiB")
        rows = {**rows, **_index(units, bank)}
        owners = _owners(rows, roots)
    if report:
        starts = {pid: addr for addr, pid in report.get("order", [])}
        changes = {c["id"]: c for c in report["changes"]}
        p._check(changes.keys() == (edits or {}).keys(), "supply sources for the entire edit report")
        for pid, c in changes.items():
            p._check(c["size"] == rows[pid]["size"], "source does not match rebuilt block size")
            if c.get("sourceSha256"):
                digest = hashlib.sha256(edits[pid].encode()).hexdigest()
                p._check(c["sourceSha256"] == digest, "source does not match rebuilt procedure")
            starts[pid] = c["address"]
    sites = []
    skipped = set()
    visits = 0

    def walk(pid, inherited, path, guards, deferred):
        nonlocal visits
        visits += 1
        p._check(visits < 50000 and len(path) < 128, "room call graph too large")
        path = [*path, pid]
        for call in rows[pid]["calls"]:
            target = call["target"]
            args = _arguments(call, inherited)
            when = guards + call["guards"]
            later = deferred or call["deferred"]
            if not target or target in KINDS:
                site = _site(bank, pid, starts.get(pid, bank.records[pid]["address"]), call, args)
                site.update(path=path, guards=when, owners=owners.get(pid, []).copy(), deferred=later)
                sites.append(site)
            elif target not in rows or target in roots or target in path:
                skipped.add(target)
            else:
                walk(target, args, path, when, later)

    walk(scene_id, [], [], [], False)
    stages = [s["args"] for s in sites if s["kind"] == "stage"]
    unique = stages[0] if stages and all(x == stages[0] for x in stages) else None
    if not stages:
        # A few arenas issue the native commands directly. Terrain -n is
        # ignored by the engine, so use the actual map load (-d) instead.
        def one(kind, key):
            values = {s["args"].get(key) for s in sites if s["kind"] == kind}
            return values.pop() if len(values) == 1 else None
        world = one("background", "map")
        hp = one("terrain", "hp")
        if world is not None and hp is not None:
            unique = dict(map=world, tileset=one("background", "tileset"), hp=hp)
    hp = (unique or {}).get("hp")
    actors.annotate(scene_id, sites, actor_state)
    if type(hp) is int:
        for site in sites:
            if site["target"] in actors.ROUTED:
                path, point = (site["args"].get(k) for k in ("path", "point"))
                if type(path) is int and type(point) is int:
                    try:
                        pos = enemy_position(hp, path, point)
                    except ValueError as exc:
                        site.setdefault("warnings", []).append(str(exc))
                    else:
                        site.update(position=pos, center=dict(x=pos["x"], z=pos["z"]))
                continue
            if site["kind"] != "item":
                continue
            params = [site["args"].get(k) for k in ("x", "z", "facing")]
            if all(type(n) is int for n in params):
                try:
                    pos = item_position(hp, *params)
                except ValueError:
                    # Unknown user resource or coordinates outside the helper's domain.
                    continue
                site.update(position=pos, center=dict(x=pos["x"], z=pos["z"]))
    identity = bank.records[scene_id]
    return dict(id=scene_id, stage=unique, sites=sites, skipped=sorted(skipped),
                stageIds=identity.get("stageIds", []).copy(), stageKeys=identity.get("stageKeys", []).copy(),
                stageShared=identity.get("stageShared", False))


def edit(pid, address, values, source=None, *, base=None, allow_shared=False):
    """Change direct integer roles on a placement call, preserving all other source."""
    return _edit(pid, address, values, source, base, allow_shared, False)


def route(scene_id, entrance, *, stage_id=None):
    """Pair one observed stock transition with its matching placement on arrival.

    Guards are reported, never evaluated. This cannot prove that the destination
    is reachable with a particular save, story state or dungeon assignment.
    """
    bank = p._bank()
    p._id(scene_id, bank)
    p._check(type(entrance) is int and 0 <= entrance <= 32767, "expected an entrance number")
    if stage_id is not None:
        stage_id = stage(stage_id)["id"]
    matches = {}
    for item in stages(scene_id):
        if stage_id is not None and item["id"] != stage_id:
            continue
        for edge in item["arrivals"]:
            if (edge["room"] and edge["scene"] == scene_id and edge["entrance"] == entrance
                    and edge["kind"] == "arrival"):
                matches.setdefault(item["id"], []).append(edge)
    p._check(matches, "no direct stock arrival for this scene, stage and entrance")
    p._check(len(matches) == 1, "several stages use this arrival, supply stage_id")
    sid, edges = next(iter(matches.items()))
    placement = []
    for site in scene(scene_id)["sites"]:
        if site["kind"] != "entrance" or site["deferred"]:
            continue
        if site["args"].get("entrance", site["args"].get("appearance")) == entrance:
            placement.append({k: site[k] for k in ("id", "line", "address", "helper", "guards", "args")})
    p._check(placement, "no corresponding stock player placement at this entrance")
    return dict(scene=scene_id, stage=sid, key=bank.stage_index[sid]["key"], entrance=entrance,
                arrivals=edges, placements=placement)


def retarget(pid, address, to_scene, entrance, source=None, *, stage_id=None, base=None, allow_shared=False):
    """Repoint one explicit door or transition, preserving guards, callbacks and trigger."""
    dest = route(to_scene, entrance, stage_id=stage_id)
    values = {k: dest[k] for k in ("scene", "entrance", "stage")}
    result = _edit(pid, address, values, source, base, allow_shared, True)
    result["route"] = dest
    return result


def _edit(pid, address, values, source, base, allow_shared, transition):
    bank = p._bank()
    p._id(pid, bank)
    p._check(pid and pid not in KINDS, "choose the call in the room, outside shared placement helpers")
    p._check(isinstance(values, dict) and values, "expected edited integer fields")
    stock, _, owners = _stock()
    p._check(allow_shared or len(owners.get(pid, ())) <= 1, "procedure shared by several rooms")
    row = bank.records[pid]
    start = row["address"] if base is None else base
    p._check(type(start) is int and type(address) is int and p.ROM <= start <= address < p.LIMIT,
             "expected a cartridge address in the given procedure")
    if source is None:
        source = row["source"]
    p._check(isinstance(source, str) and 0 < len(source) <= p.MAX_SOURCE, "invalid room source")
    calls = (stock[pid] if source == row["source"] else
             _index([dict(id=pid, source=source)], bank)[pid])["calls"]
    matches = [(i,c) for i,c in enumerate(calls)
               if c["offset"] <= address - start < c["offset"] + c["size"]]
    p._check(matches, "no placement at this address")
    i, call = matches[-1]
    p._check(call["target"] in KINDS, "address does not select a placement helper")
    original = _site(bank, pid, start, call, call["args"])
    roles = {name: slot-1 for slot, name in _roles(bank, call["target"]).items()}
    if transition:
        p._check(original["kind"] in ("door", "transition") and
                 stage_ids.destination(call, bank.symbols["procs"]) is not None and
                 original["types"].get("entrance") == "number", "expected a direct literal door or transition")
    replacements = []
    for name, value in values.items():
        slot = roles.get(name)
        if transition and name == "scene":
            ref = call["args"][slot]
            p._check(ref[0] == "ref" and len(ref) == 4, "expected a direct scene reference")
            target = bank.symbols["procs"].get(value, {}).get("name") or str(value)
            replacements.append((ref[2], ref[3], target))
            continue
        p._check(name in original["editable"],
                 f"{name} is not a direct editable integer")
        bits = 16 if name in ("x", "y", "z", "dx", "dz", "height", "destination_x", "destination_z") else 32
        p._check(type(value) is int and -(1 << (bits-1)) <= value < 1 << (bits-1),
                 f"{name} needs a signed {bits}-bit integer")
        if call["target"] in (1184, 1185):
            if name == "key_item":
                p._check(44 <= value <= 47, "expected a key item in 44..47 for the lock messages")
            if name == "id":
                p._check(0 <= value < 32, "keyed door bit outside 0..31")
        if call["target"] in (1083, 1084, 1087) and name == "switch_no":
            p._check(0 <= value < 48, "floor switch bit outside 0..47")
        if call["target"] in (1172, 1173, 1174, 3275) and name in ("switch_no", "argument"):
            p._check(0 <= value < 16, "candle stand bit outside 0..15")
        if call["target"] in actors.DISPATCH and name == "kind":
            p._check(value in actors.DISPATCH[call["target"]], "unsupported enemy variant")
        if call["target"] in actors.ROUTED and name in ("path", "point", "alternate_path"):
            p._check(0 <= value <= 255, "patrol indices must fit one byte")
        if call["target"] == 1248 and name == "record":
            p._check(0 <= value < 15, "mission record outside 0..14")
        _, _, a, b = call["args"][slot]
        if name == "name" and call["target"] in actors.NAMED:
            p._check(1 <= value <= 0xFFFF, "enemy name needs a nonzero 16-bit key")
            if call["args"][slot][0] == "key":
                value = f"0x{value:04x}"
        replacements.append((a,b,value))
    data = source.encode("utf-16-le")
    for a, b, value in sorted(replacements, reverse=True):
        data = data[:2*a] + str(value).encode("utf-16-le") + data[2*b:]
    source = data.decode("utf-16-le")
    p._check(len(source) <= p.MAX_SOURCE, "revised room source too large")
    updated = _index([dict(id=pid, source=source)], bank)[pid]["calls"][i]
    site = _site(bank, pid, start, updated, updated["args"])
    p._check(updated["target"] == call["target"] and values.items() <= site["args"].items(),
             "revised placement does not match the request")
    return dict(source=source, **site)
