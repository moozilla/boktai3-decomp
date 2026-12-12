"""Try a room from a temporary copy of a local save. Never write the original."""
from collections import defaultdict
from functools import lru_cache
import struct

from . import saves

# These scripts contain the normal scene prologue but require procedure
# arguments. Continue supplies none. Use an actual caller that sets up the
# callback(s), including the save routine in 1797. The saved scene number
# is the caller, and the script may immediately return to another room.
CALLERS = {1775: 2203, 1777: 2202, 1797: 2209}


@lru_cache(maxsize=1)
def entries():
    """Prefer a literal, unconditional spawn. Include known door destinations.

    The scene walker follows doors even when their destination begins
    with a condition instead of the normal scene prologue.
    """
    from assets.areas import load_stages
    rows = load_stages()
    door = defaultdict(set)
    for row in rows:
        for link in row["doors"]:
            n = link.get("entrance")
            if type(n) is int:
                door[link["scene"]].add(n)
    result = {}
    for row in rows:
        scene = row["scene"]
        points = sorted(row["entrances"], key=lambda e: bool(e.get("cond")))
        options = {}
        for pt in points:
            key = pt.get("id")
            if type(key) is int:
                options.setdefault(key, dict(id=key, via="script", guards=pt.get("cond") or []))
        for key in sorted(door[scene]):
            options.setdefault(key, dict(id=key, via="door", guards=[]))
        if scene in CALLERS:
            for option in options.values():
                option["caller"] = CALLERS[scene]
        result[scene] = list(options.values())
    return result


def select(scene, entrance=None):
    if type(scene) is not int or scene not in entries():
        raise ValueError("Choose a room from the directory")
    options = entries()[scene]
    if not options:
        raise ValueError("No known entrance for this scene")
    if entrance is None:
        return options[0]
    if type(entrance) is not int or not any(r["id"] == entrance for r in options):
        raise ValueError("Choose one of this room's known entrances")
    return next(r for r in options if r["id"] == entrance)


def staging_save(name, scene, entrance):
    """Use the game's Continue path, including both checksums and the door latch."""
    path = saves().get(name) if isinstance(name, str) else None
    if not path:
        raise ValueError("Choose a local checkpoint for the player's equipment and progress")
    entry = select(scene, entrance)
    return continue_at(path, entry.get("caller", scene), entry["id"])


def continue_at(path, scene, entrance):
    """Encode a checked destination supplied by a room or course launcher."""
    from assets import saves as battery
    original = battery.read_sav(path)
    current = battery.current(original)
    if current is None:
        raise ValueError("Both copies of this save have invalid checksums")
    regions = {key: bytearray(current[key]) for key in battery.REGIONS}
    struct.pack_into("<I", regions["game"], 0x5a4, scene)
    struct.pack_into("<h", regions["vars"], 0x70, entrance)
    return battery.encode_sav(regions, header=original["header"], template=path)
