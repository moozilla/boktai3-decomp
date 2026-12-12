"""Typed edits to binary records in the U33J dialogue directory.

The offsets are relative to stringData, not the ROM or the start of the
directory. Text_LookupString (0821ADD4) masks bit 31. Only the original
ordered directory gives extents. Redirected records need their own terminator
or count, so only expose redirects through format-specific writers.
"""
import struct

from . import project as p

INDEX = p.TEXT + 20
DATA = p.TEXT + 39928
COUNT = (DATA - INDEX) // 4
MASK = (1 << 31) - 1


def _directory(rom):
    p._check(isinstance(rom, (bytes, bytearray)) and len(rom) == p.LIMIT-p.ROM
             and rom[0xac:0xb0] == b"U33J", "expected 16 MiB U33J image")
    p._check(rom[p.TEXT-p.ROM:INDEX-p.ROM] == p._bank().rom[p.TEXT-p.ROM:INDEX-p.ROM],
             "changed text directory header")
    return struct.unpack_from(f"<{COUNT}I", rom, INDEX - p.ROM)


def _extent(key, entries):
    p._check(type(key) is int and 0 <= key < COUNT-1, "expected a binary record ID")
    start = entries[key]
    end = entries[key+1] & MASK
    p._check(start < end <= p.TEXT_END-DATA, f"bad binary extent for entry {key}")
    return dict(id=key, slot=INDEX+key*4, start=DATA+start, end=DATA+end)


def extent(key):
    """Half-open ROM extent of a stock binary record, including any padding."""
    return _extent(key, _directory(p._bank().rom))


def read(key):
    span = extent(key)
    return p._bank().rom[span["start"]-p.ROM:span["end"]-p.ROM]


def patch(records, rom=None, *, layout="auto", free_start=p.FREE):
    """Write fully encoded, self-delimiting records and return (bytes, report).

    Resolve extents on the verified original. Accept unrelated edits but never
    replace an already redirected or edited input. A live client must finish
    writing the payloads before switching the offsets, then reload the scene.
    """
    original = p._bank().rom
    if rom is None:
        rom = original
    p._check(layout in ("auto", "redirect"), "expected auto or redirect")
    p._check(type(free_start) is int and not free_start % 4 and p.FREE <= free_start <= p.LIMIT,
             "free_start must be a word-aligned ROM address in the free tail")
    p._check(isinstance(records, dict) and all(type(k) is int for k in records),
             "expected integer binary record IDs")
    entries = _directory(rom)
    stock = _directory(original)
    free = free_start
    out = bytearray(rom)
    ranges, changes = [], []

    def check_aliases(start, end, owner):
        p._check(not any(start <= DATA+(word & MASK) < end for i, word in enumerate(entries)
                         if i != owner), f"another text entry aliases record {owner}")

    for key in sorted(records):
        data = records[key]
        p._check(isinstance(data, bytes) and data, f"empty or invalid payload for record {key}")
        span = _extent(key, stock)
        slot, start, end = span["slot"], span["start"], span["end"]
        old = original[start-p.ROM:end-p.ROM]
        p._check(entries[key] == stock[key] and rom[start-p.ROM:end-p.ROM] == old,
                 f"conflicting edit to record {key}")
        check_aliases(start, end, key)
        if old == data:
            continue
        redirected = layout == "redirect" or len(data) != len(old)
        if redirected:
            start, end = free, free+len(data)
            free = (end + 3) & ~3
            p._check(free <= p.LIMIT, f"record {key} would overflow the image")
            p._check(not any(rom[start-p.ROM:free-p.ROM]), f"record {key} overlaps occupied tail space")
            check_aliases(start, free, key)
            struct.pack_into("<I", out, slot-p.ROM, start-DATA)
            ranges.append(dict(start=slot, end=slot+4, what=f"text entry {key} offset"))
        out[start-p.ROM:end-p.ROM] = data
        ranges.append(dict(start=start, end=end, what=f"text entry {key} payload"))
        changes.append(dict(id=key, oldStart=span["start"], start=start, end=end,
                            oldSize=len(old), size=len(data), redirected=redirected))
    ranges.sort(key=lambda row: (row["start"] < DATA, row["start"]))
    return bytes(out), dict(layout=layout, freeStart=free_start, freeUsed=free-free_start,
                            ranges=ranges, changes=changes)
