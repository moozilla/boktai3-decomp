"""Dungeon pickup lists and random draws stored in the U33J text directory.

1131 walks an ordered list until 1126 reports a state below 3. 1132 reads
that row's (category, item, pickup flag) via 08056C14 mode 1. Items 250..246
delegate to 1128, which makes a random draw from a different, byte-wide
table. The flag stays with the original row. Edit values, never row counts,
flags or padding. A table edit affects *all* its callers.
"""
from functools import lru_cache
import struct

from . import project as p, table_data

# Counts from the 1131, 1132 and 1128 call bounds, checked against extents.
_LISTS = {210: 9, 211: 29, 9941: 21, 9942: 18, 9943: 20, 9944: 5,
          9945: 5, 9946: 5, 9947: 12, 9948: 4}
_POOLS = {5450: 4, 5451: 3, 5452: 3, 5453: 5, 5454: 5, 9834: 6, 9835: 6, 9836: 5, 9837: 6}
_DRAW = {250: 5450, 249: 5451, 248: 5452, 247: 5453, 246: 5454}
CATEGORIES = {0: "item", 1: "sword", 2: "accessory", 4: "lens", 5: "frame",
               8: "photo", 9: "bike_part", 10: "doll"}


def ids():
    return sorted(_LISTS.keys() | _POOLS.keys())


@lru_cache(maxsize=None)
def _stock(key):
    fmt, count = ("<hhh", _LISTS[key]) if key in _LISTS else ("BB", _POOLS[key])
    span = table_data.extent(key)
    data = table_data.read(key)
    size = struct.calcsize(fmt)
    p._check(count*size <= len(data) <= count*size+2, f"unexpected extent of pickup table {key}")
    rows = tuple(struct.iter_unpack(fmt, data[:count*size]))
    if key in _LISTS:
        p._check(all(0 <= flag < 246 for _, _, flag in rows), f"bad pickup flag in table {key}")
    return span["start"], size, rows


def _check_table(key):
    p._check(type(key) is int and (key in _LISTS or key in _POOLS), "unknown pickup table")


def _overrides(edits):
    p._check(isinstance(edits, (tuple, list)), "expected a list of pickup table edits")
    out = {}
    for edit in edits:
        p._check(isinstance(edit, dict) and edit.keys() == {"id", "row", "category", "item"}
                 and all(type(n) is int for n in edit.values()), "expected integer id, row, category and item")
        key, row, category, item = (edit[k] for k in ("id", "row", "category", "item"))
        _check_table(key)
        p._check(0 <= row < len(_stock(key)[2]), f"row out of range in table {key}")
        p._check((key, row) not in out, f"duplicate edit to table {key} row {row}")
        # 1128 always uses ordinary reward flags. Collection IDs there
        # would silently become the wrong kind of item in 1122.
        valid = 0 <= item < {0: 55, 1: 49, 2: 48}.get(category, 0)
        if key in _LISTS:
            valid |= category == 0 and item in _DRAW
            valid |= 0 <= item < {8: 27, 10: 10}.get(category, 0)
            if category in (4, 5, 9):
                # Preserve the stock sets for lenses, frames and packed bike parts.
                valid = any((category, item) == r[:2] for k in _LISTS for r in _stock(k)[2])
        p._check(valid, f"unsupported category/item for table {key} row {row}")
        out[key, row] = category, item
    return out


def _row(key, index, overrides):
    address, size, rows = _stock(key)
    raw = rows[index]
    category, item = overrides.get((key, index), raw[:2])
    out = dict(id=key, row=index, address=address+size*index, category=category, item=item,
               kind=CATEGORIES[category])
    if key in _LISTS:
        out["flag"] = raw[2]
        if item in _DRAW:
            out.update(kind="draw", pool=_DRAW[item])
        elif category == 9:
            out.update(partType=item >> 8, partIndex=item & 255)
    return out


def _valid_site(ref):
    key, start, count = ref["table"], ref["start"], ref["count"]
    sizes = _POOLS if ref["via"] == 1128 else _LISTS
    return (key in sizes and type(start) is int and type(count) is int and
            0 <= start and 1 <= count <= 8 and start+count <= sizes[key])


def carry_flags():
    """Flags kept on a new lap when placed and collected, per 550 and 10421."""
    from . import rooms

    unit = rooms._stock()[0][550]
    return sorted({ref["index"] for ref in unit["references"] if ref["role"] == "carry_if_collected"})


def describe(key, *, edits=()):
    """Return one table and the literal calls which use it, including conditional calls."""
    from . import rooms

    _check_table(key)
    overrides = _overrides(edits)
    start, width, rows = _stock(key)
    scripts, _, owners = rooms._stock()
    sites = []
    covered = set()
    for pid, unit in scripts.items():
        for ref in unit["references"]:
            if ref["kind"] != "reward" or ref["table"] != key or not _valid_site(ref):
                continue
            indices = list(range(ref["start"], ref["start"]+ref["count"]))
            covered.update(indices)
            # 1132 contains all five possible draw arms. It doesn't
            # select any of them until the row's item is 246..250.
            dispatch = pid == 1132 and ref["via"] == 1128
            sites.append(dict(id=pid, line=ref["line"], target=ref["via"], rows=indices,
                              dispatch=dispatch, scenes=[] if dispatch else sorted(owners.get(pid, ())),
                              address=p._bank().records[pid]["address"]+ref["offset"]))
    decoded = [_row(key, i, overrides) for i in range(len(rows))]
    if key in _LISTS:
        keep = set(carry_flags())
        for row in decoded:
            row["carryIfCollected"] = row["flag"] in keep
    return dict(id=key, address=start, width=width, count=len(rows), sites=sites,
                kind="ordered" if key in _LISTS else "draw",
                unreferenced=sorted(set(range(len(rows)))-covered), rows=decoded)


def preview(key, start, count, variables, *, spawn_mode=0, edits=()):
    """Evaluate 1131 and the pickup bits in 1120 for a single list.

    variables is the 0x400-byte vars region from tools.assets.saves or the
    running script VM, not GameState. A save can change during boot. Caller
    conditions, mission filters, terrain and inventory capacity are separate.
    Return all outcomes of a random draw without advancing the game's RNG.
    """
    _check_table(key)
    p._check(_valid_site(dict(via=1131, table=key, start=start, count=count)), "invalid ordered pickup range")
    p._check(isinstance(variables, (bytes, bytearray)) and len(variables) == 0x400,
             "expected 1024 bytes of game variables")
    p._check(type(spawn_mode) is int and spawn_mode in (0, 1, 2), "expected spawn_mode 0..2")
    overrides = _overrides(edits)
    checked = []
    for i in range(start, start+count):
        row = _row(key, i, overrides)
        flag = row["flag"]
        placed, collected, this_lap = (bool(variables[base+flag//8] & (1 << (flag % 8)))
                                       for base in (0x41, 0xec, 0x10c))
        # 1126's stray equality does not clear an orphaned collected bit.
        state = 0 if not placed else 1 if not collected else 2 if this_lap else 3
        checked.append(dict(row=i, flag=flag, placed=placed, collected=collected, thisLap=this_lap, state=state))
        if state == 3:
            continue
        # State 2 consumes the slot but cannot cause a second pickup.
        choices = [_row(row["pool"], n, overrides) for n in range(_POOLS[row["pool"]])] if "pool" in row else [row]
        return dict(checked=checked, selected=row, choices=choices,
                    allowed=not collected and (spawn_mode != 2 or placed))
    return dict(checked=checked, selected=None, choices=[], allowed=False)


def rebuild(edits, rom=None, *, layout="auto", free_start=p.FREE):
    """Rebuild selected rows over an existing image. Return (bytes, range report).

    Each edit has integer id, row (zero based), category and item. 246..250
    in category 0 select random pools in ordered lists. A live reloader can
    use layout='redirect' and apply the directory offsets after the payloads.
    """
    overrides = _overrides(edits)
    payloads = {k: bytearray(table_data.read(k)) for k in {key for key, _ in overrides}}
    for (key, row), value in overrides.items():
        fmt = "<hh" if key in _LISTS else "BB"
        struct.pack_into(fmt, payloads[key], row*_stock(key)[1], *value)
    records = {k: bytes(data) for k, data in payloads.items()}
    return table_data.patch(records, rom, layout=layout, free_start=free_start)


def trial(*, doll=True, save="0005.sav"):
    """Walk to the Prison Guardian chest on the original save at story 24.

    Swap the first photo for the Blues doll. Violet can display the doll
    for the wider Solar Smith timing window checked by 2123. This changes
    the reward, not the active doll or the pickup's persistence flag.
    """
    from . import cursor_scene

    p._check(type(doll) is bool, "expected a boolean doll option")
    steps = cursor_scene.inputs()[:7]
    steps.extend(dict(keys=k, frames=n) for k, n in [
        ("a", 6), ("", 100), ("up+right", 150), ("", 6), ("a", 5), ("", 125)])
    return dict(version=1, save=save, startAt="save", stepsFrom="power-on", steps=steps,
                ready=sum(s["frames"] for s in steps[:-4]),
                chapters=[dict(at=sum(s["frames"] for s in steps[:-2]), name="Open the chest")],
                rewards=[dict(id=210, row=4, category=10, item=8)] if doll else [])


def restore_edits():
    """Let a room reload check the same five Prison Guardian rows as the drop."""
    src = p.describe(2811)["source"]
    call = "table: text(210), count: 3, start: 4"
    p._check(src.count(call) == 1, "expected the three-row guardian restore call in 2811")
    return {2811: src.replace(call, call.replace("count: 3", "count: 5"))}


def restore_ips():
    """Repair 2811 in place. No trial or changes to item data."""
    from . import fixed

    return fixed.ips(restore_edits())


def restore_trial(completed=3, *, fixed=False, save="0005.sav"):
    """Stage one unclaimed drop in the Guardian room on a copy of save 0005.

    'completed' is the number of earlier laps whose drop was collected.
    Use 2 for the last photo, 3 or 4 for either potion. The setup writes
    persistent bits each time that room loads. Use restore_ips for play.
    """
    p._check(type(completed) is int and 0 <= completed <= 4, "expected 0..4 prior clears")
    p._check(type(fixed) is bool, "expected a boolean fixed option")
    photos = sum(1 << i for i in (3, 0, 11)[:completed])
    setup = [f"$playthrough_lap = {completed};", f"$photo_mask = {photos};"]
    for i in range(5):
        setup.extend((f"$item_placed[{6+i}] = {int(i <= completed)};",
                      f"$item_collected[{6+i}] = {int(i < completed)};",
                      f"$item_collected_this_lap[{6+i}] = 0;"))
    src = p.describe(2810)["source"]
    call = "@restore_prison_guardian_reward();"
    p._check(src.count(call) == 1, "expected the guardian room setup in 2810")
    changes = {2810: src.replace(call, "\n  ".join([*setup, call]))}
    if fixed:
        changes.update(restore_edits())
    project = trial(doll=False, save=save)
    del project["rewards"]
    project["chapters"][0]["name"] = "Check the Guardian's reward"
    project["scripts"] = [dict(id=pid, source=body) for pid, body in changes.items()]
    return project
