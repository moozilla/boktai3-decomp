"""The MP2K (m4a) library's constant tables, as in pret's src/m4a_tables.c.

JSON object, one key per table in ROM order (names and types from pret):

    gMPlayJumpTableTemplate   36 code pointers (ply_* handlers, Thumb bit set)
    gScaleTable               180 u8
    gFreqTable                12 u32
    gPcmSamplesPerVBlankTable 12 u16
    gCgbScaleTable            132 u8
    gCgbFreqTable             12 s16
    gNoiseTable               60 u8
    gCgb3Vol                  16 u8
    gClockTable               49 u8, then 3 bytes of alignment ("pad")
    gXcmdTable                12 code pointers (xcmd handlers)

Code pointers are written as hex and emitted as relocations by
tools/symbolize.py. The extracted file is ROM-derived (build/, never committed).
"""
import json
import struct

SOURCE = "decoded"
ROM_BASE = 0x08000000
START, END = 0x0824FFDC, 0x082502B4
TABLES = [("gMPlayJumpTableTemplate", "ptr", 36), ("gScaleTable", "B", 180), ("gFreqTable", "I", 12),
          ("gPcmSamplesPerVBlankTable", "H", 12), ("gCgbScaleTable", "B", 132), ("gCgbFreqTable", "h", 12),
          ("gNoiseTable", "B", 60), ("gCgb3Vol", "B", 16), ("gClockTable", "B", 49), ("pad", "B", 3),
          ("gXcmdTable", "ptr", 12)]


def _check(start, end):
    if (start, end) != (START, END):
        raise ValueError("m4a_tables: unexpected range")


def decode(rom, start, end, names):
    _check(start, end)
    out, at = {}, start - ROM_BASE
    for name, code, n in TABLES:
        c = "I" if code == "ptr" else code
        vals = list(struct.unpack_from(f"<{n}{c}", rom, at))
        out[name] = [f"{v:08X}" for v in vals] if code == "ptr" else vals
        at += n * struct.calcsize(c)
    if at != end - ROM_BASE:
        raise ValueError("m4a_tables: tables do not fill the range")
    return json.dumps(out, indent=1) + "\n"


def encode(text, start, end):
    _check(start, end)
    d = json.loads(text)
    items = []
    for name, code, n in TABLES:
        vals = d[name]
        if len(vals) != n:
            raise ValueError(f"m4a_tables: {name} needs {n} entries")
        if code == "ptr":
            items += [(4, int(v, 16), True) for v in vals]
        else:
            items += [(struct.calcsize(code), v, False) for v in vals]
    return items
