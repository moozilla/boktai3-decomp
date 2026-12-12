"""The five contiguous equipment and item tables after GCL main.

Descriptor 47 doubles as the alternate HUD equipment. The last four bytes
of descriptor 48 double as the unused-index view of gSpecialAttackTable.
Use exactly one owner for each byte. GameState_GetDefinitionEntry returns
a pointer into the sword row at +24, not a second table of descriptors.
"""
from functools import lru_cache
import json
import struct

if __package__:
    from . import accessory_effects
else:
    import accessory_effects

if not __package__ or __package__ == "assets":
    import romlib
else:
    from .. import romlib

START, END = 0x08E5FA6C, 0x08E615F0
# In physical order. The special-action ID in the row is one based.
TABLES = dict(combos=(0x08E5FA6C, 64, 59), swords=(0x08E6092C, 32, 49),
              specials=(0x08E60F4C, 4, 13), accessories=(0x08E60F80, 16, 48),
              items=(0x08E61280, 16, 55))
UPGRADE_SLOTS = (0, 1, 2, 3, 5)  # sUpgradeSlots in result_menu.c
PHASE = struct.Struct("<BB2xHHHH")
SWORD = struct.Struct("<4BHH4xB3xB3xB3B7Bx")
ACCESSORY = struct.Struct("<5B3xh3B3x")
ITEM = struct.Struct("<BBHHHH2xI")


def _check(ok, why):
    if not ok:
        raise ValueError(why)


def _row(table, index, raw):
    if table == "combos":
        phases = [dict(kind=k, forced=f, delay=d, speed=s, unknown08=u, releaseDuration=r)
                  for k, f, d, s, u, r in PHASE.iter_unpack(raw[4:])]
        return dict(id=index, speed=struct.unpack_from("<H", raw)[0], phases=phases)
    if table == "swords":
        kind, element, level, stat, u4, value, a, b, grade, c0, c1, c2, *slots = SWORD.unpack(raw)
        slots = [v if v != 255 else None for v in slots]
        return dict(id=kind, element=element, requiredLevel=level, actionStat=stat, unknown04=u4,
                    baseValue=value, modifiers=[a, b], initialGrade=grade, combos=[c0, c1, c2],
                    upgrades=[slots[i] for i in UPGRADE_SLOTS], lowRank=slots[4], broken=slots[6])
    if table == "specials":
        kind, power, cost, size = raw
        return dict(id=kind, basePower=power, cost=cost, sizeClass=size)
    if table == "accessories":
        kind, a, x, b, y, value, rank, element, slot = ACCESSORY.unpack(raw)
        return dict(id=kind, effects=[dict(kind=a, amount=x), dict(kind=b, amount=y)],
                    baseValue=value, forgeRank=rank, element=element, slot=slot)
    flags, u1, action, age, a, b, value = ITEM.unpack(raw)
    return dict(id=index, category=flags & 15, useCondition=flags >> 4, unknown01=u1, action=action,
                agingLimit=age, effectA=a, effectB=b, baseValue=value)


def _read(raw):
    _check(len(raw) == END-START, "incorrect equipment bank size")
    return {key: [_row(key, i, raw[a-START+i*n:a-START+(i+1)*n]) for i in range(count)]
            for key, (a, n, count) in TABLES.items()}


def _pack(table, r):
    if table == "combos":
        phases = r["phases"]
        _check(len(phases) == 5 and phases[0]["kind"] != 0, "expected five phases starting with an active cue")
        active = True
        out = bytearray(struct.pack("<H2x", r["speed"]))
        for phase in phases:
            kind = phase["kind"]
            _check(0 <= kind <= 3 and phase["forced"] in (0, 1), "invalid combo cue or forced flag")
            _check(not kind or active, "active combo phase after a terminator")
            active = bool(kind)
            out.extend(PHASE.pack(kind, phase["forced"], phase["delay"], phase["speed"],
                                  phase["unknown08"], phase["releaseDuration"]))
        return bytes(out)
    if table == "swords":
        _check(0 <= r["element"] <= 4 and 1 <= r["requiredLevel"] < 100, "invalid type or required level")
        _check(len(r["modifiers"]) == 2 and all(0 <= v <= 25 for v in r["modifiers"]), "invalid modifier")
        _check(0 <= r["initialGrade"] <= 2 and len(r["combos"]) == 3 and
               all(0 <= c < 59 for c in r["combos"]), "expected three combo IDs and grade 0, 1 or 2")
        _check(len(r["upgrades"]) == 5, "expected five ordered upgrade candidates")
        slots = r["upgrades"][:4] + [r["lowRank"], r["upgrades"][4], r["broken"]]
        _check(all(v is None or 0 <= v < 49 for v in slots), "expected a sword ID or null")
        _check(r["id"] != 48 or slots[4:] == [None]*3, "last slots overlap special-action index 0")
        return SWORD.pack(r["id"], r["element"], r["requiredLevel"], r["actionStat"], r["unknown04"],
                          r["baseValue"], *r["modifiers"], r["initialGrade"], *r["combos"],
                          *(v if v is not None else 255 for v in slots))
    if table == "specials":
        _check(0 <= r["sizeClass"] <= 3, "unsupported projectile size class")
        return bytes([r["id"], r["basePower"], r["cost"], r["sizeClass"]])
    if table == "accessories":
        a, b = r["effects"]
        _check(0 <= r["slot"] <= 3 and 0 <= r["element"] <= 4, "invalid type or equipment slot")
        _check(all(v["kind"] in accessory_effects.LABELS for v in (a, b)), "invalid accessory effect")
        _check(r["baseValue"] >= 0, "negative base value")
        return ACCESSORY.pack(r["id"], a["kind"], a["amount"], b["kind"], b["amount"],
                              r["baseValue"], r["forgeRank"], r["element"], r["slot"])
    _check(0 <= r["category"] < 16 and 0 <= r["useCondition"] <= 4, "invalid category or use condition")
    _check(r["action"] in (0, 1, 2, 3, 4, 5, 7, 8, 9, 16), "action absent from the U33J item table")
    _check(0 <= r["agingLimit"] <= 1023, "aging limit must fit the scaled item state")
    return ITEM.pack((r["useCondition"] << 4) | r["category"], r["unknown01"], r["action"],
                     r["agingLimit"], r["effectA"], r["effectB"], r["baseValue"])


def _integer_tree(v):
    if isinstance(v, list):
        return all(map(_integer_tree, v))
    if isinstance(v, dict):
        return all(map(_integer_tree, v.values()))
    return v is None or type(v) is int


def _encode(source):
    _check(isinstance(source, dict) and source.keys() == TABLES.keys(), "expected all five equipment tables")
    out = bytearray()
    for key, (address, stride, count) in TABLES.items():
        rows = source[key]
        _check(START+len(out) == address and isinstance(rows, list) and len(rows) == count,
               f"expected {count} {key} records")
        for index, r in enumerate(rows):
            try:
                _check(isinstance(r, dict) and _integer_tree(r) and r["id"] == index + (key == "specials"),
                       "expected integer fields and the original row ID")
                encoded = _pack(key, r)
                _check(len(encoded) == stride and _row(key, index, encoded) == r, "unexpected record shape")
                out.extend(encoded)
            except (ValueError, TypeError, KeyError, OverflowError, struct.error) as exc:
                raise ValueError(f"{key} row {index}: {exc}") from exc
    return bytes(out)


def decode(raw):
    """Private source files for tools/romsource.py."""
    return {k+".json": (json.dumps(v, indent=2)+"\n").encode() for k, v in _read(raw).items()}


def encode(files):
    _check(set(files) == {k+".json" for k in TABLES}, "expected all five equipment files")
    return _encode({k: json.loads(files[k+".json"]) for k in TABLES})


def describe():
    """JSON-friendly source and byte ownership, ordered by physical address."""
    raw = romlib.load_rom()[START-romlib.ROM_BASE:END-romlib.ROM_BASE]
    source = _read(raw)
    _check(_encode(source) == raw, "U33J equipment definitions do not reassemble")
    spans = [dict(table=k, start=a, stride=n, count=count, end=a+n*count)
             for k, (a, n, count) in TABLES.items()]
    return dict(source=source, spans=spans)


def rebuild(source, rom=None):
    """Patch complete changed rows. Protect edits in all other rows and refuse collisions."""
    data = _encode(source)
    base = romlib.load_rom()
    image = bytearray(rom if rom is not None else base)
    _check(len(image) == len(base) and image[:192] == base[:192], "expected a U33J image")
    ranges = []
    for key, (addr, size, count) in TABLES.items():
        for index in range(count):
            a = addr+size*index
            i = a-romlib.ROM_BASE
            old, new = base[i:i+size], data[a-START:a-START+size]
            if new == old:
                continue
            _check(image[i:i+size] == old, f"collision at {a:08X} in {key}")
            image[i:i+size] = new
            row = source[key][index]["id"]
            ranges.append(dict(table=key, id=row, start=a, end=a+size, what=f"{key} {row}"))
    return bytes(image), dict(ranges=ranges)


def evaluate(sword, accessory, grade=0, condition=1000, *, source=None, combo=None):
    """Preview Transformation_ComputeResultEquipment (0801B600) before score and modifier rolls.

    Pass a saved combo ID for an existing instance whose combo differs from its
    grade's current definition. By default, model the current grade's entry.
    """
    if source is None:
        source = describe()["source"]
    _check(all(type(n) is int for n in (sword, accessory, grade, condition)) and
           0 <= sword < 49 and 0 <= accessory < 48 and 0 <= grade <= 2 and 0 <= condition <= 1000,
           "expected valid sword, accessory, grade and condition")
    _check(combo is None or type(combo) is int and 0 <= combo < 59, "invalid current combo")
    swords = source["swords"]
    current = swords[sword]
    catalyst = source["accessories"][accessory]
    rank, element = catalyst["forgeRank"], catalyst["element"]
    same = current["element"] == element

    def matches(target):
        if target is None:
            return False
        row = swords[target]
        return row["element"] == element and row["requiredLevel"] <= rank

    def result(branch, reason, kind=sword, level=grade, slot=None, *, clear=False, keep=False):
        cue = combo if keep and combo is not None else swords[kind]["combos"][level]
        return dict(kind=kind, grade=level, combo=cue, branch=branch, reason=reason, slot=slot,
                    clearModifiers=clear, element=element, rank=rank)

    if not condition:
        target = current["broken"]
        if matches(target):
            return result("broken", "Broken equipment has a matching replacement.", target, 0, 6)
        if not same:
            return result("reset", "Broken equipment of another type loses grade and modifiers.",
                          level=0, clear=True)
        return result("keep", "Broken equipment of the same type keeps its grade.", keep=True)
    if current["requiredLevel"] > rank:
        if not same and current["lowRank"] is not None:
            return result("lowRank", "Low rank and a different type select the fallback.",
                          current["lowRank"], 0, 4)
        return result("keep", "Rank is too low and no fallback applies.", keep=True)
    for slot, target in zip(UPGRADE_SLOTS, current["upgrades"]):
        if matches(target):
            return result("upgrade", "First matching upgrade within the rank limit.", target, 0, slot)
    return result("grade", "No upgrade matched. Grade increases up to two.", level=min(grade+1, 2))


@lru_cache(maxsize=1)
def _samples():
    """gEffectRandomSamples, read by the result routine at 0801B700."""
    return struct.unpack_from("<1024H", romlib.load_rom(), 0x086141BC-romlib.ROM_BASE)


def modifier_roll(rank, wide=False):
    """How many of the 1024 possible next draws copy the new blade's modifiers."""
    _check(type(rank) is int and 0 <= rank <= 255 and type(wide) is bool, "invalid rank or window")
    threshold = {20: 0x1999, 30: 0x2666, 40: 0x3333, 50: 0x4000, 60: 0x8000,
                 255: 0x10000}.get(rank, 0xCCC) << wide
    return dict(threshold=threshold, copies=sum(x < threshold for x in _samples()), count=len(_samples()))


def score(tracking, presses):
    """Two (point total, sample count) pairs. Each sample contributes 5, 3 or 0."""
    def fixed(pair):
        total, count = pair
        _check(type(count) is int and 1 <= count <= 65535 and type(total) is int
               and 0 <= total <= min(5*count, 65535), "invalid points or sample count")
        return (total << 8) // count

    value = (fixed(tracking)*0x66 + fixed(presses)*0x99) >> 8
    # Strict greater-than. Close (3 points) in both groups scores 765.
    return dict(score=value, condition=250*(1 + (value > 512) + (value > 768) + (value > 1024)))


def finish(sword, accessory, grade=0, condition=1000, *, tracking, presses, cursor,
           wide=False, modifiers=(0, 0), source=None, combo=None):
    """Model Transformation_ApplyResult up to and including the equipment write.

    cursor is gEffectRandomTableIndex *before* the roll. Its value depends on
    earlier effects in the game. Use modifier_roll for all possible draws.
    This models the item, leaving inventory bookkeeping to the game.
    """
    if source is None:
        source = describe()["source"]
    _check(type(cursor) is int and 0 <= cursor < 1024, "invalid sample cursor")
    _check(len(modifiers) == 2 and all(type(v) is int and 0 <= v <= 255 for v in modifiers),
           "expected two modifier IDs")
    result = evaluate(sword, accessory, grade, condition, source=source, combo=combo)
    current, output = source["swords"][sword], source["swords"][result["kind"]]
    cursor = (cursor+1) & 1023
    sample = _samples()[cursor]
    copied = sample < modifier_roll(result["rank"], wide)["threshold"]
    if copied:
        final = output["modifiers"]
    elif result["clearModifiers"] or result["kind"] != sword:
        final = [0, 0]
    else:
        final = modifiers
    if not any(output["modifiers"]):
        outcome = 0
    elif result["kind"] == sword and any(modifiers):
        outcome = 2
    else:
        outcome = 3 if any(final) else 1
    result.update(score(tracking, presses), cursor=cursor, sample=sample, copied=copied,
                  modifiers=list(final), rankChange=output["requiredLevel"]-current["requiredLevel"],
                  gradeRaised=result["grade"] > grade, outcome=outcome)
    return result


def materials(*, source=None):
    """Definition filter in the two Solar Smith material menus (0801AB1C/0801ABA0).

    A blade normally needs a nonempty transformation slot. The Immortal Sword
    is a hard-coded exception. Accessory forge rank zero disables selection.
    Actual inputs must also be carried and unequipped. evaluate() deliberately
    allows all definition pairs so hacks of the selection menu remain testable.
    """
    if source is None:
        source = describe()["source"]
    return dict(swords=[s["id"] for s in source["swords"] if s["id"] == 46 or any(
                    value is not None for value in s["upgrades"]+[s["lowRank"], s["broken"]])],
                accessories=[a["id"] for a in source["accessories"] if a["forgeRank"]])


def material_slots(game_state, *, source=None):
    """The Solar Smith menu's selectable inventory slots and their definition IDs.

    Pass live GameState or an initial save payload. A saved snapshot cannot
    predict changes to the player's inventory after the save is loaded.
    """
    _check(len(game_state) >= 0x2C0, "expected a GameState payload")
    valid = materials(source=source)
    equipped = struct.unpack_from("<8h", game_state, 0x68)
    worn = struct.unpack_from("<4h", game_state, 0x58)
    accessories = struct.unpack_from("<16h", game_state, 0x160)
    swords = game_state[0x1C0:0x2C0:16]
    return dict(swords=[dict(slot=i, id=k) for i, k in enumerate(swords)
                        if i not in equipped and k in valid["swords"]],
                accessories=[dict(slot=i, id=k) for i, k in enumerate(accessories)
                             if i not in worn and k in valid["accessories"]])


def edited(edits):
    """Expand sparse JSON changes into a fresh, validated equipment source.

    Keys are table names then decimal strings for the row ID. Every supplied
    field replaces one whole field, including nested arrays like upgrades.
    The one-based special action IDs follow describe(), as in the cartridge.
    """
    _check(isinstance(edits, dict) and edits.keys() <= TABLES.keys(), "unknown equipment table")
    source = describe()["source"]
    for name, rows in edits.items():
        _check(isinstance(rows, dict), f"expected an object for {name}")
        by_id = {str(row["id"]): row for row in source[name]}
        for key, values in rows.items():
            _check(key in by_id and isinstance(values, dict), f"invalid row in {name}")
            row = by_id[key]
            _check(values.keys() <= row.keys() - {"id"}, f"unexpected field in {name} {key}")
            row.update(values)
    _encode(source)
    return source


def apply(edits, rom=None):
    """Apply a sparse project to a private image. See edited() for the schema."""
    return rebuild(edited(edits), rom)
