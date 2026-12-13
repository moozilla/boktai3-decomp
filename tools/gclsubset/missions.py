"""Typed views of three GCL data entries. These bytes still belong to text_bank.

ReadIndexed (08056C14) mode 1 loads signed halfwords. See 1246 for time,
1248 for the five reward columns and 1218 for the statue permutations.
"""
import struct

from . import project as p

DUNGEONS = ("sealed_prison", "lifeless_town", "ancient_tree", "white_forest", "pirate_island")
MODES = ("eradication", "escape", "search")  # 1202, distinct from the menu's display order
STATUES = ("fate", "existence", "necessity")  # 1219 items 50, 51, 52
RANKS = ("5", "4", "3", "2", "1")
TABLES = {1567: (1246, 15*4), 1568: (1248, 15*25), 1569: (1218, 5*6*3)}


def _spans(rom):
    base = p.TEXT - p.ROM
    offsets, data = struct.unpack_from("<II", rom, base+4)
    p._check((offsets, data) == (20, 39928), "moved text directory")
    entries = struct.unpack_from(f"<{(data-offsets)//4}I", rom, base + offsets)
    data += base
    out = {}
    for entry, (pid, count) in TABLES.items():
        start = entries[entry]
        # The tag bit selects dialogue decoding. None of these are strings.
        p._check(start < 1 << 31 and (entries[entry+1] & 0x7fffffff) == start + ((2*count+3) & ~3),
                 f"unexpected extent of data entry {entry}")
        end = start + 2*count
        p._check(not any(i != entry and start <= (w & 0x7fffffff) < end for i, w in enumerate(entries)),
                 f"another text entry aliases mission data {entry}")
        out[entry] = dict(id=entry, reader=pid, start=data+start+p.ROM, end=data+end+p.ROM)
    return out


def _read(rom, spans):
    def values(entry):
        return struct.unpack_from(f"<{TABLES[entry][1]}h", rom, spans[entry]["start"] - p.ROM)

    times, rewards, stages = map(values, TABLES)
    result = {}
    for d, dungeon in enumerate(DUNGEONS):
        group = {}
        for m, mode in enumerate(MODES):
            record = 3*d + m
            by_rank = {}
            for j, rank in enumerate(RANKS):
                i = 25*record + j
                standard = dict(category=rewards[i], item=rewards[i+5])
                first = dict(flag=rewards[i+10], category=rewards[i+15], item=rewards[i+20])
                by_rank[rank] = dict(standard=standard, first=first if any(first.values()) else None)
                if rank != "1":
                    by_rank[rank]["minimum_seconds_left"] = times[record*4+j]
            group[mode] = by_rank
        group["statue_layouts"] = [dict(zip(STATUES, stages[18*d+3*j:18*d+3*j+3])) for j in range(6)]
        result[dungeon] = group
    return result


def _keys(obj, keys, where):
    p._check(isinstance(obj, dict) and set(obj) == set(keys),
             f"{where} needs exactly {', '.join(keys)}")


def _encode(source, stock):
    _keys(source, DUNGEONS, "mission file")
    times, rewards, stages = [], [], []
    seen = set()
    specials = {(item["first"]["category"], item["first"]["item"])
                for group in stock.values() for mode in MODES for item in group[mode].values()
                if item["first"]}

    def reward(item, where, first=False):
        _keys(item, ("flag", "category", "item") if first else ("category", "item"), where)
        kind, value = item["category"], item["item"]
        # Ordinary items and accessories use the ID ranges in assets/items.py.
        # Special unlock categories also change the flags passed to place_item.
        p._check(type(kind) is int and type(value) is int and
                 (0 <= value < {0: 55, 2: 48}.get(kind, 0) or (kind, value) in specials),
                 f"{where} needs a known item or special reward")
        return kind, value

    for dungeon in DUNGEONS:
        group = source[dungeon]
        _keys(group, (*MODES, "statue_layouts"), dungeon)
        for mode in MODES:
            by_rank = group[mode]
            _keys(by_rank, RANKS, f"{dungeon} {mode}")
            row = [0] * 25
            previous = 32767
            for j, rank in enumerate(RANKS):
                where = f"{dungeon} {mode} rank {rank}"
                record = by_rank[rank]
                fields = ["standard", "first"]
                if rank != "1":
                    fields.append("minimum_seconds_left")
                _keys(record, fields, where)
                if rank != "1":
                    seconds = record["minimum_seconds_left"]
                    p._check(type(seconds) is int and 0 <= seconds <= previous,
                             f"{where} needs descending nonnegative seconds")
                    times.append(seconds)
                    previous = seconds
                row[j], row[j+5] = reward(record["standard"], where)
                first = record["first"]
                if first is not None:
                    row[j+15], row[j+20] = reward(first, where + " first", first=True)
                    flag = first["flag"]
                    p._check(type(flag) is int and 216 <= flag < 231 and flag not in seen,
                             f"{where} needs a unique first reward flag in 216..230")
                    seen.add(flag)
                    row[j+10] = flag
            rewards.extend(row)
        layouts = group["statue_layouts"]
        p._check(isinstance(layouts, list) and len(layouts) == 6, f"{dungeon} needs six layouts")
        known = {v for row in stock[dungeon]["statue_layouts"] for v in row.values()}
        for layout in layouts:
            _keys(layout, STATUES, dungeon + " statue layout")
            ids = [layout[key] for key in STATUES]
            # 1219 uses an if/elif chain. Duplicates would hide a required statue.
            p._check(all(type(v) is int and v in known for v in ids) and len(set(ids)) == 3,
                     f"{dungeon} needs three distinct known statue stages")
            stages.extend(ids)
    return {entry: struct.pack(f"<{TABLES[entry][1]}h", *values)
            for entry, values in zip(TABLES, (times, rewards, stages))}


def describe():
    """Return editable mission source with addresses and consuming GCL procedures."""
    rom = p._bank().rom
    spans = _spans(rom)
    source = _read(rom, spans)
    for key, data in _encode(source, source).items():
        span = spans[key]
        p._check(data == rom[span["start"]-p.ROM:span["end"]-p.ROM], f"entry {key} did not reassemble")
    return dict(source=source, spans=list(spans.values()))


def rebuild(source, rom=None):
    """Apply fixed-size table edits to a U33J image, preserving unrelated edits."""
    stock = p._bank().rom
    if rom is None:
        rom = stock
    p._check(isinstance(rom, (bytes, bytearray)) and len(rom) == len(stock) and rom[0xac:0xb0] == b"U33J",
             "expected 16 MiB U33J image")
    spans = _spans(stock)
    p._check(_spans(rom) == spans, "mission tables moved")
    original = _read(stock, spans)
    changes = []
    out = bytearray(rom)
    for key, data in _encode(source, original).items():
        span = spans[key]
        start, end = span["start"] - p.ROM, span["end"] - p.ROM
        p._check(rom[start:end] == stock[start:end], f"conflicting mission table {key}")
        if data != stock[start:end]:
            out[start:end] = data
            changes.append(dict(start=span["start"], end=span["end"], what=f"mission data {key}"))
    p._check(_read(out, spans) == source, "mission source failed verification")
    return bytes(out), dict(spans=list(spans.values()), ranges=changes)
