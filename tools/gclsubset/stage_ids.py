"""Destination identities carried by GCL transitions.

A stage number is a persistent game variable. The scene procedure, stage,
and entrance selected together by a door are three distinct identifiers.
Only the stock script determines names. Never infer an edge by proximity,
one-way adjacency, geographic grouping or matching a resource hash alone.
"""
from collections import Counter, defaultdict
import re
import struct

from .stage_events import bind_events

# Handlers 1164, 1271 and 6356 register this string base with 1B77.
# 859 uses the same town, random and bike bounds and tests prologue.
FIRST = 243
LAST = 570
_SENTINELS = {0: "no_area", 527: "town_MIN", 540: "town_MAX", 541: "random_MIN",
              560: "random_MAX", 561: "bike_MIN", 569: "bike_MAX", 570: "prologue"}


def labels(rom, image):
    """Read the original names privately from the U33J text bank."""
    offsets, data = (image.base + x for x in image.sections[1:3])
    result = {}
    for i in range(LAST+1):
        off = struct.unpack_from("<I", rom, offsets+4*(FIRST+i))[0] & 0x7fffffff
        start = data+off
        end = rom.find(b"\0", start, start+64)
        if end == -1 or not re.fullmatch(rb"[A-Za-z_]\w*", rom[start:end]):
            raise ValueError(f"invalid stage key {i}")
        result[i] = rom[start:end].decode("ascii")
    if len(set(result.values())) != len(result) or not _SENTINELS.items() <= result.items():
        raise ValueError("unexpected U33J stage table")
    return result


# One-based call IDs. 934→935→936 stores these three values in the door's
# trap. 937 is the contact transition. The wrappers pair 953 (stage,
# entrance) with 952 (scene). 1144 records a retry route for the continue logic.
ROUTES = {934, 935, 936, 937, 938, 940, 941, 942, 943, 944, 946, 949, 950, 951, 1144}


def destination(call, procs):
    """Return a route only for a literal scene ref paired with a literal stage."""
    t = call["target"]
    if t not in ROUTES:
        return None
    prefix = "retry_" if t == 1144 else ""
    roles = {name: i-1 for i, name in procs[t]["args"].items()}

    def literal(field, kind):
        i = roles[prefix+field]
        args = call["args"]
        return args[i][1] if i < len(args) and args[i][0] == kind else None

    scene, stage = literal("scene", "ref"), literal("stage", "number")
    if scene is None or stage is None:
        return None
    return dict(scene=scene, stage=stage, entrance=literal("entrance", "number"),
                kind="retry" if prefix else "arrival", target=t, offset=call["offset"])


def routes(rows, procs):
    for pid, row in rows.items():
        for call in row["calls"]:
            edge = destination(call, procs)
            if edge:
                yield dict(edge, id=pid)


def _role(calls, groups, procs, assets):
    """Prove an operation by its reviewed callee and actual arguments.

    Require a resource pair in both archives to identify a map loader.
    A helper can have more than one role, e.g. doors and item placements.
    """
    labels = {
        "stage": "terrain", "entrance": "entrances", "door": "doors",
        "enemy": "enemies", "item": "items", "switch": "switches",
        "gate": "gates", "prop": "scenery", "crate": "crates",
        "floor_trap": "floor_traps", "statue": "statues",
        "light_fixture": "lights", "block": "blocks",
    }
    extra = {"lift": "lifts", "path_object": "moving_platforms", "hit_switch": "hit_switches",
             "falling_object": "falling_objects", "interaction": "interactions",
             "target_block": "target_blocks", "lun_group": "lun_groups"}
    found, specialized = {}, {}
    for c in calls:
        t, args = c["target"], c["args"]
        # Specialized secondary operations need not rename a helper
        # already identified by its doors, gates or terrain.
        kind = {1062: "target_block", 4942: "target_block", 1532: "lun_group"}.get(t, groups.get(t))
        if (kind not in labels and kind not in extra) or not procs.get(t, {}).get("verified") or not args:
            continue
        evidence = f"{t} {procs[t]['name']}"
        if kind == "stage":
            if len(args) < 3 or any(x[0] != "key" for x in args[:3]):
                continue
            map_key, hp_key = args[0][1], args[2][1]
            if map_key not in assets[0xc091] or hp_key not in assets[0xae6c]:
                continue
            evidence += f" map {map_key:04X} HP {hp_key:04X}"
        elif kind == "entrance" and t == 932:
            # Setting coordinates alone does not establish an arrival.
            continue
        elif kind == "door" and not destination(c, procs):
            continue
        # The newly identified key doors, custom crates and switches
        # often share a helper with another established role. Use them
        # as fallback evidence so old GCL project names keep resolving.
        fallback = t in {1083, 1158, 1174, 1184, 1185, 3275, 4948, 4963, 4964, 5572}
        (specialized if fallback else found).setdefault(kind, evidence)
    found = found or specialized
    if not found:
        return None
    primary = [k for k in labels if k in found][:2]
    if not primary:
        labels = extra
        primary = [k for k in labels if k in found][:2]
    return "_and_".join(labels[k] for k in primary), ", ".join(found[k] for k in primary)


def resolve(rom, image, rows, procs, groups):
    """Bind unambiguous names before the first source print.

    Group entries and helper names are derived independently of numeric
    proximity. Shared dispatchers and alternate scenes retain all incoming
    IDs for navigation, without receiving a synthetic name for credit.
    """
    import archive  # tools/assets, installed on the module path by project

    names = labels(rom, image)
    index = {i: dict(id=i, text=FIRST+i, key=key, arrivals=[]) for i, key in names.items()}
    roots = {pid for pid, row in rows.items() if row["room"]}
    # Six further entries choose either their flags or the scene mode
    # conditionally. Keep these distinct from rooms.ids()'s stable roots.
    conditional = set()
    for pid, row in rows.items():
        targets = [c["target"] for c in row["calls"]]
        if pid not in roots and targets and targets[0] == 861 and 553 in targets:
            setup = targets[:targets.index(553)]
            if 864 in setup and sorted(set(setup)) == [861, 864]:
                conditional.add(pid)
    entries = roots | conditional
    stages = defaultdict(set)
    forwarded = defaultdict(set)
    for edge in routes(rows, procs):
        scene, stage = edge["scene"], edge["stage"]
        if stage not in index or scene not in rows:
            raise ValueError(f"bad arrival {scene} stage {stage}")
        stages[scene].add(stage)
        edge["room"] = scene in entries
        edge["conditional"] = scene in conditional
        # E.g. 2203 schedules 1775 with its own name-entry callback.
        # This is a possible forwarded entry, never a direct door.
        calls = rows[scene]["calls"]
        if scene not in entries and len(calls) == 1 and calls[0]["target"] in roots:
            child = calls[0]["target"]
            edge["forwardScene"] = child
            forwarded[child].add(stage)
        index[stage]["arrivals"].append(edge)
    for info in index.values():
        info["scenes"] = sorted({v["scene"] for v in info["arrivals"]})
        info["forwardScenes"] = sorted({v["forwardScene"] for v in info["arrivals"] if "forwardScene" in v})
        info["shared"] = len(info["scenes"]) > 1
        for v in info["arrivals"]:
            v["stageIds"] = sorted(stages[v["scene"]])

    parents = defaultdict(set)
    for pid, row in rows.items():
        for target in row["links"]:
            parents[target].add(pid)
    assets = {key: {k for k, _, _ in entries} for _, key, _, entries in archive.archives(rom)
              if key in (0xc091, 0xae6c)}
    associations = {}
    taken = {row["name"] for row in procs.values() if row.get("name")}

    def bind(pid, name, evidence):
        if name in taken or procs.get(pid, {}).get("name"):
            return
        procs.setdefault(pid, dict(args={}, locals={})).update(
            name=name, evidence=evidence, confidence="high", verified=True)
        taken.add(name)

    for child, ids in forwarded.items():
        stages[child].update(ids)
    for scene, ids in sorted(stages.items()):
        keys = [names[n] for n in sorted(ids)]
        entry = scene in entries
        role = ("forwarded" if scene in forwarded else "conditional_room" if scene in conditional else
                "room" if entry else "destination")
        assoc = dict(stageIds=sorted(ids), stageKeys=keys, stageOwner=scene, stageOwners=[scene],
                     stageRole=role,
                     stageShared=len(ids) > 1 or any(index[n]["shared"] for n in ids))
        associations[scene] = assoc
        if not entry or scene in forwarded:
            continue
        info = index[assoc["stageIds"][0]]
        key = info["key"]
        first = info["arrivals"][0]
        proof = (f"{first['id']}+0x{first['offset']:x} calls {first['target']} with ref({scene}) "
                 f"and stage {info['id']} (text {info['text']}, {key}). "
                 f"{scene} sets up the scene via 861 and 864")
        if not assoc["stageShared"]:
            bind(scene, key, proof)

        # Only private, directly called helpers. A ref passed as a callback
        # is a potential other user, never sufficient evidence of a call.
        roles = {}
        for child in sorted({c["target"] for c in rows[scene]["calls"]}):
            if child in entries or child in stages or parents[child] != {scene}:
                continue
            role = _role(rows[child]["calls"], groups, procs, assets)
            if role:
                roles[child] = role
        counts = Counter(label for label, _ in roles.values())
        for child, (label, basis) in roles.items():
            associations[child] = dict(assoc, stageRole=label)
            if not assoc["stageShared"] and counts[label] == 1:
                bind(child, key+"_"+label,
                     f"{proof}. Its private helper {child} calls {basis}")
    # Some procedures serve multiple rooms in one stage. Retain every
    # owner for navigation without using this weaker link to name code.
    known = entries & stages.keys()
    for child, callers in parents.items():
        if child in associations or child in entries or not callers or not callers <= known:
            continue
        if any(not any(c["target"] == child for c in rows[pid]["calls"]) for pid in callers):
            continue
        ids = sorted(set().union(*(stages[pid] for pid in callers)))
        role = _role(rows[child]["calls"], groups, procs, assets)
        associations[child] = dict(stageIds=ids, stageKeys=[names[n] for n in ids],
                                   stageOwner=min(callers) if len(callers) == 1 else None,
                                   stageOwners=sorted(callers), stageRole=role[0] if role else "helper",
                                   stageShared=len(callers) > 1 or any(associations[c]["stageShared"]
                                                                       for c in callers))
    bind_events(rows, procs, associations, parents, entries, bind)
    return index, associations
