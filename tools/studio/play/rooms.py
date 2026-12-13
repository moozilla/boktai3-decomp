"""Room construction in the running, possibly edited, GCL bank."""
import csv
from functools import lru_cache
import hashlib

from . import ROOT
from .staging import entries


def table(path):
    with (ROOT / path).open(encoding="utf-8", newline="") as source:
        yield from csv.DictReader(source)


@lru_cache(maxsize=1)
def _items():
    result = {}
    for row in table("data/items.csv"):
        if row["category"] == "item":
            index = int(row["id"], 16)
            name = row["en"].title() or row["jp"] or f"Item {index}"
            result[index] = dict(name=name, icon=row["icon"], jp=row["jp"])
    return result


def _name(site):
    args = site["args"]
    if site["kind"] == "item" and args.get("category") == 0:
        item = _items().get(args.get("item"))
        if item:
            return item["name"]
    if site["kind"] in ("door", "transition") and args.get("scene"):
        return "Door to " + str(args["scene"])
    if site["kind"] == "enemy" and isinstance(args.get("name"), int):
        name = site["helper"].removeprefix("spawn_").removesuffix("_by_kind")
        return f"{name.replace('_', ' ').capitalize()} · {args['name']:04X}"
    if site["kind"] == "entrance" and args.get("entrance") is not None:
        return "Entrance " + str(args["entrance"])
    return site["helper"].removeprefix("spawn_").replace("_", " ").capitalize()


def _placements(row):
    for site in row["sites"]:
        if site["kind"] == "entrance" and not site["deferred"]:
            yield site["args"].get("entrance", site["args"].get("appearance"))


def routes(row):
    """Offer only arrivals that a direct door can select and a player setup can use."""
    from gclsubset import rooms
    placed = set(_placements(row))
    result = []
    for stage in rooms.stages(row["id"]):
        entrances = sorted({e["entrance"] for e in stage["arrivals"]
                            if e["kind"] == "arrival" and e["scene"] == row["id"] and e["room"]
                            and type(e["entrance"]) is int and e["entrance"] in placed})
        result.extend(dict(stage=stage["id"], key=stage["key"], entrance=n) for n in entrances)
    return result


@lru_cache(maxsize=1)
def directory():
    """Search the original design, including placements that are conditional."""
    from gclsubset import rooms
    from assets import areas
    scenes = []
    world = areas.build()
    named = {int(r["proc"]): r for r in table("gcl/names/proc.csv")}
    standard = set(rooms.ids())
    known = entries()
    for scene in sorted(standard | known.keys()):
        row = rooms.scene(scene)
        names = {}
        for s in row["sites"]:
            names.setdefault(s["kind"], []).append(_name(s))
        area = world["scene_area"].get(scene)
        location = world["areas"][area] if area is not None else {}
        proc = named.get(scene)
        hint = {}
        if location.get("label"):
            hint = dict(place=location["label"], confidence=location["confidence"])
        if proc:
            hint["label"] = proc["name"].removeprefix("enter_").replace("_", " ").title()
            hint["confidence"] = proc["confidence"]
        scenes.append(dict(id=scene, stage=row["stage"], objects=names, hint=hint,
                           standard=scene in standard, entrances=known.get(scene, []), routes=routes(row)))
    return {"scenes": scenes, "items": _items()}


def _snapshot(edits):
    from gclsubset import project
    if not isinstance(edits, list) or len(edits) > 128:
        raise ValueError("Expected the session's active script edits")
    sources, changes = {}, []
    for edit in edits:
        pid, source = edit["id"], edit["source"]
        start, size = edit["address"], edit["size"]
        if (type(pid) is not int or pid <= 1 or pid in sources or not isinstance(source, str)
                or type(start) is not int or type(size) is not int or not 1 <= size <= 65535
                or not project.FREE <= start <= project.LIMIT - size or start % 4):
            raise ValueError("Invalid live procedure")
        sources[pid] = source
        changes.append(dict(id=pid, address=start, size=size, sourceSha256=hashlib.sha256(source.encode()).hexdigest()))
    return sources, {"changes": changes}


def references(data):
    from gclsubset import rooms
    sources, _ = _snapshot(data.get("edits", []))
    return rooms.reference_paths(data["id"], sources, extra_scenes=entries())


def load(data):
    from gclsubset import rooms
    sources, report = _snapshot(data.get("edits", []))
    scene = data["scene"]
    if type(scene) is not int or (scene not in entries() and scene not in rooms.ids()):
        raise ValueError("Choose a room from the scene list")
    row = rooms.scene(scene, sources, report, actor_state=data.get("registry"))
    row["entrances"] = entries().get(scene, [])
    row["routes"] = routes(row)
    for site in row["sites"]:
        if scene not in site["owners"]:
            site["owners"] = sorted([scene, *site["owners"]])
        site["label"] = _name(site)
    return row


def revise(data):
    """Apply a typed request to the exact placement that was inspected."""
    from gclsubset import rooms
    pid, address, values = data["id"], data["address"], data.get("values", {})
    if type(pid) is not int or type(address) is not int or not isinstance(values, dict):
        raise ValueError("Select a placement and supply its changed fields")
    row = load(data)
    matches = [s for s in row["sites"] if s["id"] == pid and s["address"] == address]
    if not matches:
        raise ValueError("The instruction is no longer part of this room. Refresh the map.")
    site = matches[0]
    shared = len(site["owners"]) > 1 or len(matches) > 1
    allow = data.get("allowShared") is True
    if shared and not allow and data.get("preview") is not True:
        raise ValueError("This instruction has several uses. Inspect its owners and allow a shared edit.")
    if set(values) - set(site["editable"]):
        raise ValueError("Only literal placement fields can be edited directly")
    if any(type(v) is not int for v in values.values()):
        raise ValueError("All placement fields must be integers")
    current = next((e for e in data.get("edits", []) if e["id"] == pid), {})
    options = dict(source=current.get("source"), base=current.get("address"),
                   allow_shared=allow or data.get("preview") is True)
    warnings = []
    route = None
    if "destination" in data:
        dest = data["destination"]
        if (values or not isinstance(dest, dict) or not {"scene", "entrance"} <= dest.keys()
                or set(dest) - {"scene", "entrance", "stage"} or any(type(n) is not int for n in dest.values())):
            raise ValueError("Choose a room, entrance and optional stage together, without other field edits")
        if not site.get("redirectable"):
            raise ValueError("Choose a door or transition with a literal destination")
        revised = rooms.retarget(pid, address, dest["scene"], dest["entrance"], stage_id=dest.get("stage"), **options)
        route = revised["route"]
        values = {k: route[k] for k in ("scene", "entrance", "stage")}
        # Re-evaluate the target in the active project. A previous edit, or
        # this very change in a shared script, can invalidate the stock map.
        sources, _ = _snapshot(data.get("edits", []))
        sources[pid] = revised["source"]
        target = rooms.scene(dest["scene"], sources)
        if dest["entrance"] not in _placements(target):
            raise ValueError("The edited room no longer places the player at that entrance")
        warnings.append("The arrival has a player placement. Story flags and the current dungeon still apply.")
    else:
        if not values:
            raise ValueError("Change at least one field")
        revised = rooms.edit(pid, address, values, **options)
    if all(site["args"].get(k) == v for k, v in values.items()):
        raise ValueError("Change at least one field")
    if shared:
        warnings.append("This edit affects every use of this instruction.")
    if site["kind"] == "enemy":
        from gclsubset import actors
        # Preserve the bound caller arguments when a helper receives a mixture
        # of literals and forwarded parameters. Report conflicts in this room.
        candidate = dict(site, args={**site["args"], **values})
        sites = [candidate if other is site else dict(other) for other in row["sites"]]
        actors.annotate(data["scene"], sites, data.get("registry"))
        warnings += candidate.get("warnings", [])
        if "name" in values:
            warnings.append("Other scripts that use the previous ID still point to the original enemy.")
        hp = (row.get("stage") or {}).get("hp")
        if hp and site["target"] in actors.ROUTED and ({"path", "point"} & values.keys()):
            path, point = (candidate["args"].get(k) for k in ("path", "point"))
            if type(path) is int and type(point) is int:
                rooms.enemy_position(hp, path, point)
    return dict(id=pid, line=site["line"], label=site["label"], source=revised["source"],
                owners=site["owners"], uses=len(matches), before={k: site["args"][k] for k in values},
                after=values, warnings=warnings, shared=shared, route=route)
