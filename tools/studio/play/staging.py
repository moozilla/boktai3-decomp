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

# These arrivals are registered as Continue callbacks, outside the normal
# room walk. The source, stage and entrance are checked against the GCL
# index in test_studio_rooms. Do not offer them as player placements.
CONTINUATIONS = {
    2824: (2829, 26, 52, "Sabata’s farewell"),
    5279: (5340, 339, 59, "Dark Castle return without a player"),
    6212: (6220, 516, 52, "Trinity’s account of the Dark Era"),
}

# The loan scene is called by 872. The results script loads 6360 directly.
# A bare call to 1001 skips scene_common_init and renders a black screen.
# Use 4217, the real room used by the existing dark-loans-overdue fixture.
EVENTS = {
    1001: (872, "Dark Loan penalty"),
    6360: (6354, "Coffin Bike prize check"),
}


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
        if scene in CONTINUATIONS:
            source, stage, entrance, label = CONTINUATIONS[scene]
            options.setdefault(entrance, dict(id=entrance, via="continue", source=source, stage=stage,
                                              label=label, guards=[]))
        if scene in EVENTS:
            source, label = EVENTS[scene]
            options["event"] = dict(id="event", via="event", source=source, label=label, guards=[])
            if scene == 1001:
                options["event"]["caller"] = 4217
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
    if ((type(entrance) is not int and entrance != "event")
            or not any(r["id"] == entrance for r in options)):
        raise ValueError("Choose a listed start for this scene")
    return next(r for r in options if r["id"] == entrance)


def _source(name):
    path = saves().get(name) if isinstance(name, str) else None
    if not path:
        raise ValueError("Choose a local checkpoint for the player's equipment and progress")
    return path


def _load(path):
    from assets import saves as battery
    original = battery.read_sav(path)
    current = battery.current(original)
    if current is None:
        raise ValueError("Both copies of this save have invalid checksums")
    return original, {key: bytearray(current[key]) for key in battery.REGIONS}


def _event_plan(scene, regions):
    """Propose the two story events on a scratch copy, showing every changed field."""
    values = {k: bytearray(v) for k, v in regions.items()}
    changes = []

    def change(region, offset, fmt, name, after):
        data = values[region]
        pos = offset - 0x778 if region == "game2" else offset
        before, = struct.unpack_from("<" + fmt, data, pos)
        if before != after:
            storage = "r708" if region == "vars" else "gs"
            changes.append(dict(name=name, storage=f"{storage}:{offset:#x}", before=before, after=after))
            struct.pack_into("<" + fmt, data, pos, after)

    if scene == 1001:
        # 4217 → 872 → 871 → 982. The game repays first, so the debt must
        # exceed both the bank and the carried balance. Preserve the balances.
        v = values["vars"]
        change("vars", 0x6E, "B", "Clear mission and penalty lock bits", v[0x6E] & ~0x7C)
        change("vars", 0x99, "B", "Active loan", 2)
        change("vars", 0xBC, "H", "Loan year", 2005)
        change("vars", 0xBE, "H", "Loan month", 6)
        change("vars", 0xC0, "H", "Loan day", 3)
        change("vars", 0xC8, "B", "Suppress sunrise and sunset event", 4)
        change("game", 0x50C, "I", "Overdue balance", 35000)
    elif scene == 6360:
        # Script 6363 reads eleven prizes. Slot six is a tire, the others
        # are colors. Keep the actual last course and every unrelated bit.
        course = values["vars"][0x2B9]
        prizes = (1, 3, 6, 4, 5, 2, 1, 7, 8, 10, 9)
        if course >= len(prizes):
            raise ValueError("Choose a save with a valid last race for the prize check")
        prize = prizes[course]
        change("game2", 0x800 + 2 * course, "h", f"Course {course} rank S", 0)
        # GameState.unlockedBikeParts[BIKE_TIRE] is the second word at 7B8.
        offset, kind, fmt = (0x7BC, "tire", "I") if course == 6 else (0x7F8, "paint", "H")
        flags, = struct.unpack_from("<" + fmt, values["game2"], offset - 0x778)
        change("game2", offset, fmt, f"Mark {kind} {prize} unclaimed", flags & ~(1 << prize))
    else:
        raise ValueError("Unknown event")
    return values, dict(changes=changes, unresolved=[])


def _plan(regions, scene, entry):
    from .guards import plan
    if entry["via"] == "event":
        return _event_plan(scene, regions)
    proposed, info = plan(regions["vars"], entry)
    return dict(regions, vars=proposed), info


def prerequisites(name, scene, entrance):
    _, regions = _load(_source(name))
    _, result = _plan(regions, scene, select(scene, entrance))
    return result


def prepare(name, scene, entrance, assist=True):
    """Build both copies of a Continue battery without touching the save."""
    if type(assist) is not bool:
        raise ValueError("Choose whether to satisfy saved entrance conditions")
    path = _source(name)
    entry = select(scene, entrance)
    original, regions = _load(path)
    options = {}
    if entry["guards"] or entry["via"] == "event":
        proposed, options = _plan(regions, scene, entry)
        options["assist"] = assist
        if assist:
            regions = proposed
        else:
            options["suggested"] = options.pop("changes")
    if "caller" in entry:
        options["caller"] = entry["caller"]
    appearance = entry["id"]
    if entry["via"] in ("continue", "event"):
        options.update(via=entry["via"], source=entry["source"], label=entry["label"])
    if entry["via"] == "event":
        appearance = 7 if scene == 1001 else None
        options["appearance"] = appearance
    return _encode(path, entry.get("caller", scene), appearance, original, regions), options


def staging_save(name, scene, entrance, assist=True):
    return prepare(name, scene, entrance, assist)[0]


def continue_at(path, scene, entrance):
    """Encode a checked destination supplied by a room or course launcher."""
    return _encode(path, scene, entrance, *_load(path))


def _encode(path, scene, entrance, original, regions):
    from assets import saves as battery
    struct.pack_into("<I", regions["game"], 0x5a4, scene)
    if entrance is not None:
        struct.pack_into("<h", regions["vars"], 0x70, entrance)
    return battery.encode_sav(regions, header=original["header"], template=path)
