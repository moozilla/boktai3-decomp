"""Editable Coffin Bike layouts and placements for U33J.

SceneTilemap_CreateFromScript reads two self-terminating GCL streams from the
text directory. -s is a byte per 32px column and -g places objects in cells
of 8px. -c chooses both art and terrain, so a column number is bank-specific.
These records remain owned by text_bank in data accounting.
"""
import struct

from . import project as p, rides, table_data

# ID: setup, entry, link entry, story entry, day palette, night palette
# 1274 selects the light phase. 6292, 6324 and 6325 set the palette directly.
COURSES = {
    2193: (6271, 6269, 6270, None, 0x222A, 0x0ED5),
    2195: (6275, 6272, 6273, 6274, 0x6458, 0x0ED5),
    2197: (6279, 6276, 6277, 6278, 0x1A2A, 0x0ED5),
    2199: (6283, 6280, 6281, 6282, 0x6C58, 0x0ED7),
    2201: (6289, 6286, 6287, 6288, 0x122A, 0x0ED5),
    2203: (6292, 6290, 6291, None, 0xB499, None),
    2205: (6295, 6293, 6294, None, 0x2A2A, 0x0ED5),
    2207: (6298, 6296, 6297, None, 0x322A, 0x0ED5),
    2209: (6301, 6299, 6300, None, 0x3A2A, 0x0ED5),
    2211: (6304, 6302, 6303, None, 0x422A, 0x0ED7),
    2213: (6307, 6305, 6306, None, 0x4A2A, 0x0ED5),
    2218: (6324, 6322, 6291, 6323, 0xB499, None),
}
# gTilemapPanelTileData, gTilemapPanelColumns, gTilemapPanelTiles (4bpp)
BANKS = {
    'A': dict(map=0x08606550, terrain=0x08607DB0, tiles=0x0860B2D0, pages=39, count=392),
    'B': dict(map=0x08609610, terrain=0x0860A470, tiles=0x0860E3D0, pages=23, count=279),
}
# All retail tracks put page 22 six columns from the end. A stripe missed
# during startup can send Terrain_GetCellClearance past the allocated map.
# Keep the tested short-track margin and signed 16-bit pixel coordinates.
MIN_WIDTH = 60
MAX_WIDTH = 1023
FINISH = 22
TAIL = 6
# SceneEffect_ExecuteCommandList → Collectible_Spawn or SpriteDrop_Spawn.
# Contact values are base parameters. 081162D8 applies ModifierStats_ApplyKind15
# to damage categories 3 and 4 before passing the increment to the rider.
KINDS = (
    dict(name="Wooden crate", hp=30, contact=40),
    dict(name="Rock", hp=80, contact=240),
    dict(name="Energy orb", contact=600, restores="EN"),
    dict(name="Health orb", contact=200, restores="HP"),
    dict(name="Reinforced crate", hp=60, contact=80),
)


def ids():
    return sorted(COURSES)


def _bank(key):
    p._check(type(key) is int and key in COURSES, "unknown course ID")
    return 'B' if key == 2218 else 'A'


def _decode(raw, sentinels):
    """The engine stops at the first negative. Preserve the complete suffix."""
    suffix = b'\xc0' * sentinels + b'\0'
    p._check(raw.endswith(suffix), "missing course terminator")
    data = iter(raw[:-len(suffix)])
    result = []
    for tag in data:
        if tag > 0xc0:
            value = tag - 0xc1
        elif tag in (1, 2):
            lo = next(data, None)
            hi = next(data, None) if tag == 1 else 0
            p._check(lo is not None and hi is not None and hi < 0x80, "invalid course literal")
            value = (hi << 8) + lo
        else:
            raise ValueError(f"unexpected course tag {tag:02X}")
        result.append(value)
    return result


def _encode(values, sentinels):
    out = bytearray()
    for v in values:
        if v < 63:
            out.append(0xc1 + v)
        elif v < 256:
            out.extend((2, v))
        else:
            out.extend(struct.pack('<Bh', 1, v))
    return bytes(out) + b'\xc0' * sentinels + b'\0'


def _slot(key):
    # 6359 dispatches on gs+890. Slot 5 takes 6290 → 6292, which
    # creates 2218 before attempting 2203. Both share the result slot.
    return 5 if key == 2218 else (key - 2193) // 2


def targets():
    """Time baselines for the 11 slots read by MessagePanel_ConfigureFromScript."""
    values = _decode(table_data.read(2370), 0)
    p._check(len(values) == 11, "unexpected course score table")
    return values


def score(target, active_ticks, recoveries=0):
    """StageResults_UpdateScoreSummary uses signed division truncated towards zero."""
    p._check(type(target) is int and 0 <= target <= 32767, "expected target in 0..32767")
    p._check(type(active_ticks) is int and active_ticks >= 0, "expected nonnegative active ticks")
    p._check(type(recoveries) is int and recoveries >= 0, "expected nonnegative recovery count")
    elapsed = min(60000, active_ticks)
    delta = target - elapsed
    seconds = abs(delta) // 60
    time = max(0, min(80, 25 + (-seconds if delta < 0 else seconds)))
    bonus = 20 // (min(999, recoveries) + 1)
    total = time + bonus
    index = sum(total < threshold for threshold in (75, 55, 45, 25))
    # StageResults_ShowTimeDigits multiplies the remainder by 16.9. It
    # does not format seconds as a simple floating-point quotient.
    display = "999.999" if elapsed == 60000 else f"{elapsed // 60}.{elapsed % 60 * 169 // 10:03d}"
    return dict(time=time, bonus=bonus, total=total, rank="SABCD"[index], display=display)


def preset(name):
    """Create a fresh editable course from the named Studio challenge."""
    p._check(isinstance(name, str) and name in rides.PRESETS, "unknown course preset")
    src = getattr(rides, name)()
    validate(src)
    return src


def _source(key):
    columns = _decode(table_data.read(key), 5)
    values = _decode(table_data.read(key-1), 3)
    p._check(not len(values) % 3, f"incomplete placements for {key}")
    events = [dict(x=values[i], y=values[i+1], kind=values[i+2]) for i in range(0, len(values), 3)]
    return dict(id=key, columns=columns, events=events, target=targets()[_slot(key)])


def summary(key):
    bank = _bank(key)
    setup, entry, link, story, day, night = COURSES[key]
    callers = [entry, link]
    if story:
        callers.append(story)
    if key == 2218:
        callers.append(6290)
    stock = _source(key)
    # 6357 supplies the first name and description. SelectionPanel uses
    # column + page*6 as the index, just as 6359 does for the entry point.
    slot = _slot(key)
    texts = p._bank().symbols["texts"]
    return dict(name=texts.get(2357+slot, ""), description=texts.get(9952+slot, ""),
                nameText=2357+slot, descriptionText=9952+slot, id=key, bank=bank, setup=setup, entry=entry, link=link, story=story,
                callers=sorted(callers), active=key != 2203, day=day, night=night,
                width=len(stock["columns"]), count=len(stock["events"]),
                slot=slot, target=stock["target"])


def describe(key):
    """Return editable source, physical extents, GCL cross-references and terrain."""
    info = summary(key)
    bank = BANKS[info["bank"]]
    info["source"] = _source(key)
    info["records"] = [table_data.extent(k) for k in (key, key-1)]
    # Terrain_GetCellClearance and Terrain_GetCellHighByte use only rows 12..19.
    info["terrain"] = [list(struct.unpack_from("<32H", p._bank().rom,
                       bank["terrain"]-p.ROM + 160*i + 96)) for i in range(bank["pages"])]
    info["timing"] = table_data.extent(2370)
    return info


def validate(source):
    """Check engine bounds and return non-fatal gameplay cautions for the editor."""
    p._check(isinstance(source, dict) and set(source) - {"target"} == {"id", "columns", "events"},
             "expected id, columns, events and an optional timing target")
    key = source["id"]
    bank = BANKS[_bank(key)]
    cols, events = source["columns"], source["events"]
    p._check(isinstance(cols, list) and MIN_WIDTH <= len(cols) <= MAX_WIDTH,
             f"supported widths are {MIN_WIDTH}..{MAX_WIDTH} columns")
    if key == 2218:
        # 6324/6325 run the scripted chase before the ride can end. At 60
        # columns, 6326 still advances dialogue well beyond the last page.
        p._check(len(cols) == 999, "keep 999 columns for the scripted chase")
    p._check(all(type(i) is int and 0 <= i < bank["pages"] for i in cols),
             f"course {key} needs pages 0..{bank['pages']-1}")
    p._check(cols[-TAIL] == FINISH and cols.count(FINISH) == 1,
             "keep exactly one finish stripe, six columns from the end")
    p._check(isinstance(events, list) and len(events) <= 64, "expected at most 64 placements")
    target = source.get("target", targets()[_slot(key)])
    p._check(type(target) is int and 0 <= target <= 32767, "expected target in 0..32767")
    drops = 0
    points = set()
    notes = []
    for i, e in enumerate(events, 1):
        p._check(isinstance(e, dict) and set(e) == {"x", "y", "kind"} and
                 all(type(v) is int for v in e.values()), f"placement {i} needs integer x, y and kind")
        x, y, kind = e["x"], e["y"], e["kind"]
        p._check(0 <= x < len(cols)*4 and 12 <= y <= 20,
                 f"placement {i} outside x 0..{len(cols)*4-1}, y 12..20")
        p._check(0 <= kind < len(KINDS), f"placement {i} needs kind 0..4")
        drops += kind in (2, 3)
        points.add((x, y))
    # CollectiblePool and SpriteDropPool limits are stricter than the temporary
    # list in TilemapPanel_LoadScriptTileList (255 integers plus terminator).
    p._check(drops <= 16, "at most 16 orbs per course")
    p._check(len(events)-drops <= 48, "at most 48 obstacles per course")
    if target <= 1800:
        notes.append("The timing target leaves no positive time for rank S.")
    if key in (2203, 2218) and target != targets()[5]:
        notes.append("Both layouts share the score for route 06.")
    if len(events) != len(points):
        notes.append("Multiple objects occupy the same cell.")
    if any(x >= (len(cols)-TAIL)*4 for x, _ in points):
        notes.append("Objects at or past the finish may be unreachable.")
    if key == 2203:
        notes.append("6292 creates 2218 first. Loading 2203 requires a script override.")
    if len(cols) != summary(key)["width"] and key != 2193:
        notes.append("Scripted actors and callbacks keep their original positions and timing.")
    return notes


def trial(key):
    """Optional launch overrides for a save that would start procedure 6322."""
    info = summary(key)
    if key == 2218:
        return []
    entry = info["entry"]
    slot = info["slot"]
    edits = [dict(id=6322, source=f"proc 6322 {{ gs.word[0x890] = {slot}; @{entry}(); }}\n")]
    if key == 2203:
        # SceneTilemap_CreateFromScript keeps the first camera. Remove the
        # entire 2218 statement for this trial only, leaving the second intact.
        setup = p.describe(6292)
        lines = setup["source"].splitlines(keepends=True)
        starts = [q["line"]-1 for q in setup["packets"] if q.get("key") == 0xC52A]
        p._check(len(starts) == 2, "expected both tilemaps in 6292")
        first, second = starts
        old = "".join(lines[first:second])
        p._check(old.count(";") == 1 and "text(2218)" in old and "text(2217)" in old,
                 "unexpected 6292 setup")
        del lines[first:second]
        edits.append(dict(id=6292, source="".join(lines)))
    return edits


def rebuild(edits, rom=None, *, layout="auto", free_start=p.FREE):
    """Compile {course ID: source} onto a copy of a U33J image, returning bytes and report."""
    p._check(isinstance(edits, dict) and all(type(k) is int for k in edits), "expected integer course IDs")
    records, notes, timing = {}, {}, {}
    for key, source in edits.items():
        notes[key] = validate(source)
        p._check(key == source["id"], "mismatched course ID")
        events = (e[f] for e in source["events"] for f in ("x", "y", "kind"))
        records[key-1] = _encode(events, 3)
        records[key] = _encode(source["columns"], 5)
        if "target" in source:
            slot = _slot(key)
            p._check(slot not in timing or timing[slot] == source["target"],
                     "2203 and 2218 must agree on the target for slot 5")
            timing[slot] = source["target"]
    if timing:
        table = targets()
        for index, target in timing.items():
            table[index] = target
        records[2370] = _encode(table, 0)
    image, report = table_data.patch(records, rom, layout=layout, free_start=free_start)
    report["warnings"] = notes
    return image, report
