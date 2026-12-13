"""Engine tables between the end of the cutscene index and newlib.

The link dispatchers read through each other's physical boundaries. Store
each word once and protect the null slots and callback families on edits.
"""
import csv
from functools import lru_cache
import json
from pathlib import Path
import struct

ROOT = Path(__file__).resolve().parents[2]
START, END = 0x08E8791C, 0x08E87E54
# Row counts from the consuming functions and the next anchored symbol.
# Two split tables (highlight, solar) place all the first fields before the
# second. All the other records are interleaved.
CALLBACKS = {
    "effectPrimary": (0x08E879A8, 3),
    "effectSecondary": (0x08E879B4, 3),
    "effectTertiary": (0x08E879C0, 3),
    "colliderStates": (0x08E879CC, 2),
    "linkActions": (0x08E879D8, 5),
    "linkFull": (0x08E87A10, 32),
    "linkHalf": (0x08E87A90, 31),
    "linkPhases": (0x08E87B0C, 27),
}


def _require(ok, why):
    if not ok:
        raise ValueError(why)


@lru_cache(maxsize=1)
def functions():
    """Address including the instruction set bit to unambiguous source symbol."""
    with (ROOT / "symbols/functions.csv").open(encoding="utf-8") as f:
        by_address = {int(row["addr"], 16) | 1: row["name"]
                      for row in csv.DictReader(f) if row["mode"] == "thumb"}
    _require(len(set(by_address.values())) == len(by_address), "ambiguous function names")
    return by_address


@lru_cache(maxsize=1)
def _commands():
    with (ROOT / "gcl/names/command.csv").open(encoding="utf-8") as f:
        return {int(row["key"], 16): row["name"] for row in csv.DictReader(f)
                if row["confidence"] == "high"}


def _callbacks(raw, count):
    return [functions()[address] if address else None for address in struct.unpack(f"<{count}I", raw)]


def _read(raw):
    _require(len(raw) == END-START, "wrong length for runtime tables")
    commands = [dict(keyword=_commands().get(key, key), callback=functions()[func])
                for key, func in struct.iter_unpack("<II", raw[:64])]
    blends = [dict(start=a, end=b) for a, b in struct.iter_unpack("<BB", raw[64:76])]
    steps = [dict(ticks=a, color=b) for a, b in zip(raw[76:82], raw[82:88])]
    bounds = struct.unpack_from("<22H", raw, 88)
    levels = [dict(lower=a, upper=b) for a, b in zip(bounds[11:], bounds[:11])]
    rows = dict(commands=commands, sunBlends=blends, highlight=steps, solar=levels,
                effectSequences=list(struct.unpack_from("<4H", raw, 0x08E879A0-START)),
                linkStatusTicks=list(raw[0x08E879D4-START:0x08E879D8-START]),
                linkAbilityCosts=list(struct.unpack_from("<18H", raw, 0x08E879EC-START)))
    for name, (addr, count) in CALLBACKS.items():
        rows[name] = _callbacks(raw[addr-START:addr-START+4*count], count)
    rows["paletteSlots"] = [dict(key=k, slot=v) for k, v in struct.iter_unpack("<HH", raw[0x08E87B78-START:])]
    return rows


def _source(rows):
    return (json.dumps(rows, indent=2, sort_keys=True)+"\n").encode()


def decode(raw):
    return {"runtime.json": _source(_read(raw))}


def _encode(rows):
    ids = {name: addr for addr, name in functions().items()}
    keys = {keyword: key for key, keyword in _commands().items()}
    out = bytearray()
    for row in rows["commands"]:
        keyword = row["keyword"]
        out.extend(struct.pack("<II", keys.get(keyword, keyword), ids[row["callback"]]))
    for blend in rows["sunBlends"]:
        out.extend(struct.pack("<BB", blend["start"], blend["end"]))
    for key in ("ticks", "color"):
        out.extend(struct.pack("<6B", *(step[key] for step in rows["highlight"])))
    for key in ("upper", "lower"):
        out.extend(struct.pack("<11H", *(level[key] for level in rows["solar"])))
    out.extend(struct.pack("<4H", *rows["effectSequences"]))
    for name, (address, count) in CALLBACKS.items():
        if name == "linkActions":
            out.extend(struct.pack("<4B", *rows["linkStatusTicks"]))
        elif name == "linkFull":
            out.extend(struct.pack("<18H", *rows["linkAbilityCosts"]))
        _require(START+len(out) == address, f"layout drift at {name}")
        out.extend(struct.pack(f"<{count}I", *(ids[k] if k is not None else 0 for k in rows[name])))
    for row in rows["paletteSlots"]:
        out.extend(struct.pack("<HH", row["key"], row["slot"]))
    return bytes(out)


def encode(files):
    try:
        rows = json.loads(files["runtime.json"])
        data = _encode(rows)
        _require(_source(_read(data)) == _source(rows), "unexpected runtime table fields or types")
        keys = [row["key"] for row in rows["paletteSlots"]]
        _require(keys == sorted(set(keys)), "palette IDs must be unique and sorted")
        _require(all(row["slot"] < 955 for row in rows["paletteSlots"]), "invalid 9B1B palette slot")
        _require(all(row["lower"] <= row["upper"] for row in rows["solar"]), "inverted solar bounds")
        return data
    except (KeyError, TypeError, OverflowError, struct.error) as exc:
        raise ValueError(f"invalid runtime table: {exc}") from exc


def validate_edit(before, after):
    """Allow changes within one callback family. Protect null slots and command identities."""
    old, new = _read(before), _read(after)
    _require(old["commands"] == new["commands"], "engine command remapping requires a source change")
    for name in CALLBACKS:
        family = set(old[name])
        _require(all(b in family and (a is None) == (b is None) for a, b in zip(old[name], new[name])),
                 f"keep original null slots and callback family in {name}")


def movement_handler(rows, half, mode):
    """Resolve a link-mode dispatch, including the reads beyond the next symbol."""
    _require(type(half) is bool and type(mode) is int and 0 <= mode <= 33, "invalid link mode")
    table = "linkHalf" if half else "linkFull"
    address = CALLBACKS[table][0] + 4*mode
    for name in ("linkFull", "linkHalf", "linkPhases"):
        start, count = CALLBACKS[name]
        if start <= address < start+4*count:
            index = (address-start)//4
            return dict(table=name, index=index, address=address, callback=rows[name][index])


def highlight_limits(rows):
    """Inclusive endpoints in ChoiceMenu_GetHighlightColor. The first ticks value is used twice."""
    steps = rows["highlight"]
    limit = steps[0]["ticks"]
    result = []
    for step in steps:
        result.append(dict(limit=limit, color=step["color"]))
        limit += step["ticks"]
    return result
