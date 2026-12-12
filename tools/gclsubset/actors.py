"""Evidence for enemy spawns from scene actor records and the live registry.

Keep the preboot table separate from the active state. Actor records expire
when A2E4 executes under the tracking flag, independently of wall-clock time.
"""
from collections import defaultdict
import struct

from .project import _check

# These helpers pass the first argument to the native -N name through every
# dispatch and variant path. An enemy call with several instance names needs
# its own analysis before it is suitable for automatic instance edits.
ROUTED = frozenset((*range(1495, 1531), 9737))
NAMED = ROUTED | {1581}
# The first hop of each dispatch switch. A dungeon roll can still substitute
# a different variant inside the selected procedure.
DISPATCH = {
    1495: {1: 1496, 2: 1497, 3: 1498, 10: 1499, 11: 1500},
    1501: {0: 1502, 1: 1503, 2: 1504},
    1505: {0: 1506, 1: 1507, 3: 1508, 11: 9737},
    1509: {5: 1510, 6: 1513, 7: 1516, 1285: 1511, 1286: 1514, 1287: 1517,
           3077: 1512, 3078: 1515, 3079: 1518},
    1521: {0: 1522, 3: 1523, 1: 1524, 2: 1525},
    1526: {0: 1529, 2: 1530},
    1527: {0: 1529, 2: 1530},
    1528: {0: 1529, 2: 1530},
}
MAX_ACTORS = 20
RECORDS = 0x670


def actor_records(game):
    """Occupied (scene, name, ticks) slots from the first GameState save region.

    Pass saves.current(saves.read_sav(path))["game"] or a GameState slice from
    RAM. Slot order is preserved. Only the live state carries flags868.
    """
    end = RECORDS + MAX_ACTORS*6
    _check(isinstance(game, (bytes, bytearray, memoryview)) and len(game) >= end,
           "expected the GameState region including actor records")
    return [dict(slot=slot, scene=scene, name=name, ticks=ticks)
            for slot, (scene, name, ticks) in enumerate(struct.iter_unpack("<HHH", game[RECORDS:end]))
            if name]


def actor_state(ewram):
    """Read an instantaneous actor registry and defeat timers from a 256 KiB snapshot.

    The registry is a linked list ending in a zero-actor sentinel. Refuse
    stale or cyclic pointers. An absent manager can occur between rooms.
    """
    _check(len(ewram) == 0x40000, "expected 256 KiB of EWRAM")
    base = 0x02000000

    def read(address, fmt="I"):
        offset = address - base
        _check(0 <= offset <= len(ewram) - struct.calcsize("<" + fmt), "inactive actor state")
        return struct.unpack_from("<" + fmt, ewram, offset)[0]

    game = read(0x02000710)
    tracking = bool(read(game+0x868) & 4)
    records = actor_records(ewram[game-base:game-base+0x6E8])
    manager = read(0x020004A8)
    count = read(manager+0x32, "H") if manager else None
    node = read(0x020004AC) if manager else 0
    seen, actors = set(), []
    while node:
        _check(node not in seen and len(seen) <= MAX_ACTORS, "broken actor list")
        seen.add(node)
        ptr = read(node+4)
        if not ptr:
            break
        actors.append(dict(address=ptr, name=read(ptr+0x50), category=read(ptr+0x98, "B"),
                           x=read(ptr+0x5C, "h"), y=read(ptr+0x5E, "h"), z=read(ptr+0x60, "h"),
                           label=read(ptr+0x9A, "H"), health=read(ptr+0x9C, "h"),
                           experience=read(ptr+0xAC)))
        node = read(node)
    _check(len(actors) <= MAX_ACTORS, "broken actor list")
    return dict(records=records, tracking=tracking, free=MAX_ACTORS-len(records),
                count=count, actors=actors)


def _index(state):
    """Validate the narrow JSON state accepted from a live inspector."""
    if state is None:
        return {}, None, None, set(), False
    _check(isinstance(state, dict), "expected actor state")
    tracking, count = state.get("tracking"), state.get("count")
    _check(tracking is None or type(tracking) is bool, "tracking must be a boolean")
    _check(count is None or type(count) is int and 0 <= count <= 65535, "invalid registry count")
    rows = state.get("records", [])
    actors = state.get("actors", [])
    _check(isinstance(rows, list) and len(rows) <= MAX_ACTORS and
           isinstance(actors, list) and len(actors) <= MAX_ACTORS, "expected up to 20 records and actors")
    records = {}
    for row in rows:
        _check(isinstance(row, dict) and all(type(row.get(k)) is int and 0 <= row[k] <= 65535
                                             for k in ("scene", "name", "ticks")), "invalid actor record")
        if row["name"]:
            records[row["scene"], row["name"]] = row["ticks"]
    _check(all(isinstance(a, dict) and type(a.get("name")) is int for a in actors), "invalid live actor")
    full = sum(bool(row["name"]) for row in rows) == MAX_ACTORS
    return records, tracking, count, {a["name"] for a in actors}, full


def annotate(scene, sites, state):
    """Attach conservative warnings. A static guard need not pass during this visit."""
    records, tracking, count, live, full = _index(state)
    names = defaultdict(dict)
    for site in sites:
        name = site["args"].get("name")
        if site["kind"] == "enemy" and type(name) is int:
            names[name][site["address"]] = dict(id=site["id"], line=site["line"], address=site["address"])
    for site in sites:
        if site["target"] not in NAMED:
            continue
        name = site["args"].get("name")
        if type(name) is not int:
            continue
        warnings = site["warnings"] = []
        conflicts = site["nameConflicts"] = [entry for a, entry in names[name].items() if a != site["address"]]
        if conflicts:
            locations = ", ".join(f"proc {c['id']} line {c['line']}" for c in conflicts)
            warnings.append(f"Name 0x{name:04X} also occurs at {locations}. Check alternate branches.")
        if tracking is not False:
            ticks = records.get((scene, name & 0xFFFF))
            if ticks is not None:
                site["record"] = dict(scene=scene, name=name & 0xFFFF, ticks=ticks)
                if tracking:
                    warnings.append(f"Recorded enemy 0x{name:04X} is blocked here while its record remains "
                                    f"(timer {ticks}).")
                else:
                    warnings.append(f"Enemy 0x{name:04X} is in the save (timer {ticks}). "
                                    "Room setup may expire this record before spawning.")
            elif full:
                warnings.append("The actor record table is full. New tracked actors require a free slot.")
        if count is not None and count >= MAX_ACTORS:
            warnings.append("The live registry already contains 20 actors.")
        if name in live:
            warnings.append(f"Actor 0x{name:04X} is already live. Duplicate instances cannot register.")
