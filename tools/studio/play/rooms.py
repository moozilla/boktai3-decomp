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


@lru_cache(maxsize=1)
def directory():
    """Search the original design, including placements that are conditional."""
    from gclsubset import rooms
    scenes = []
    standard = set(rooms.ids())
    known = entries()
    for scene in sorted(standard | known.keys()):
        row = rooms.scene(scene)
        names = {}
        for s in row["sites"]:
            names.setdefault(s["kind"], []).append(_name(s))
        scenes.append(dict(id=scene, stage=row["stage"], objects=names,
                           standard=scene in standard, entrances=known.get(scene, [])))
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


def load(data):
    from gclsubset import rooms
    sources, report = _snapshot(data.get("edits", []))
    scene = data["scene"]
    if type(scene) is not int or (scene not in entries() and scene not in rooms.ids()):
        raise ValueError("Choose a room from the scene list")
    row = rooms.scene(scene, sources, report, actor_state=data.get("registry"))
    row["entrances"] = entries().get(scene, [])
    for site in row["sites"]:
        if scene not in site["owners"]:
            site["owners"] = sorted([scene, *site["owners"]])
        site["label"] = _name(site)
    return row


def revise(data):
    """Apply a typed request to the exact placement that was inspected."""
    from gclsubset import rooms
    pid, address, values = data["id"], data["address"], data["values"]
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
    if not values or all(site["args"].get(k) == v for k, v in values.items()):
        raise ValueError("Change at least one field")
    current = next((e for e in data.get("edits", []) if e["id"] == pid), {})
    revised = rooms.edit(pid, address, values, source=current.get("source"), base=current.get("address"),
                         allow_shared=allow or data.get("preview") is True)
    warnings = []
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
                after=values, warnings=warnings, shared=shared)
