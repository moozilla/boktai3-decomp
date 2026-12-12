"""Interpret the room walker's saved-variable predicates, without running GCL.

Only known predicates can propose a temporary start. A story stage is a
signed halfword. An area flag shares its byte with seven other flags.
Local r700 state, callbacks and commands need the running game.
"""
import csv
from functools import lru_cache
import re
import struct

from . import ROOT


@lru_cache(maxsize=1)
def _labels():
    path = ROOT / "gcl/names/var.csv"
    with path.open(encoding="utf8", newline="") as f:
        return {r["storage"]: r["english"] for r in csv.DictReader(f)
                if r["confidence"] == "high" and r["english"] and not r["conflict"]}


def _mission(bits):
    # Procedure 1200 reads the first set bit of mission_active[4].
    return next((i for i in range(4) if bits & (4 << i)), -1)


def _satisfy(guard, values, entrance, edits):
    """Return False when we cannot justify all conditions from the battery."""
    def change(offset, before, after, name, storage, fmt="B", bit=None):
        if before != after:
            if bit is not None:
                after_byte = (values[offset] & ~(1 << bit)) | (after << bit)
            else:
                after_byte = after
            struct.pack_into("<" + fmt, values, offset, after_byte)
            edits.append(dict(name=name, storage=storage, before=before, after=after))
        return True

    if guard.startswith("(entrance"):
        # The walker supplied the door ID (including the default arm).
        return guard in (f"(entrance == {entrance})", f"(entrance) == {entrance}", "(entrance) default")
    if guard == "(((progress >= 93) && (r708[0x6f]:t2 >= 2)))":
        return all(_satisfy(g, values, entrance, edits) for g in ("(progress >= 93)", "(r708[0x6f]:t2 >= 2)"))
    if guard == "not (((r708[0x156]:t2 < 1) && (r708[0x1ba]:t2 == 3)))":
        if values[0x156] >= 1 or values[0x1ba] != 3:
            return True
        return _satisfy("(r708[0x156]:t2 >= 1)", values, entrance, edits)
    if guard in ("({ proc_1200 } < 0)", "not ({ proc_1200 } == 0)", "({ proc_1200 } == 1)"):
        flags = values[0x6e]
        which = _mission(flags)
        if guard.startswith("not ") and which != 0:
            return True
        desired = 1 if guard.endswith("== 1)") else -1
        if which != desired:
            # Preserve the Continue latch and all non-mission bits.
            values[0x6e] = (flags & ~0x3c) | (8 if desired == 1 else 0)
            edits.append(dict(name="Active mission", storage="r708:0x6e.2:t4(4)",
                              before=which, after=desired))
        return True

    progress = re.fullmatch(r"(not )?\(progress (<|>=) ([0-9]+)\)", guard)
    if progress:
        negative, op, n = progress.groups()
        current = struct.unpack_from("<h", values, 0x3c)[0]
        at_least = (op == ">=") != bool(negative)
        target = max(current, int(n)) if at_least else min(current, int(n) - 1)
        return -32768 <= target <= 32767 and change(0x3c, current, target, "Story", "r708:0x3c:t1", "h")

    atom = re.fullmatch(r"\(r708\[(0x[0-9a-f]+)(?:\.([0-7]))?\]:t([24]) (==|<|>=) ([0-9]+)\)", guard)
    if not atom:
        return False
    address, index, typ, op, n = atom.groups()
    offset = int(address, 16)
    if offset >= len(values) or (typ == "4") != (index is not None):
        return False
    bit = None if index is None else int(index)
    suffix = "" if bit is None else "." + index
    key = f"r708:{address}{suffix}:t{typ}"
    current = values[offset] if bit is None else (values[offset] >> bit) & 1
    target = {"==": int(n), "<": min(current, int(n) - 1), ">=": max(current, int(n))}[op]
    if not 0 <= target <= (255 if bit is None else 1):
        return False
    name = _labels().get(key) or ("Room variable " if bit is None else "Flag ") + address + suffix
    return change(offset, current, target, name, key, bit=bit)


def plan(values, entry):
    """Propose edits on a copy, or leave the entire setup untouched."""
    edits, pending = [], []
    scratch = bytearray(values)
    for guard in entry["guards"]:
        if not _satisfy(guard, scratch, entry["id"], edits):
            pending.append(guard)
    if pending:
        return values, dict(changes=[], unresolved=pending)
    # A future scene may have contradictory conditions. Do not claim a
    # successful setup unless every predicate holds after all changes.
    for guard in entry["guards"]:
        again = []
        if not _satisfy(guard, scratch, entry["id"], again) or again:
            return values, dict(changes=[], unresolved=entry["guards"])
    return scratch, dict(changes=edits, unresolved=[])
