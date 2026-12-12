"""Accessory effects in PlayerAction_RefreshFlagState (0813EDDC).

IDs in the accessory table are *operations*, distinct from the resulting bit
indices in include/player/equipment_flags.h. A fresh normal player starts
with six neutral defenses. The level, active ability and blade are separate.
Test each operation in both effect positions against the cartridge.
"""

SLOTS = ("Head", "Body", "Arms", "Feet")
STATS = ("VIT", "SPR", "STR")
ELEMENTS = ("Flame", "Frost", "Cloud", "Earth")
SETS = {
    (9, 25, 36, 46): "Wolf Fang",
    (8, 24, 35, 45): "Worn clothes",
    (10, 26, 37, 47): "Crossover",
}
# The label says what is known. A flag with no confirmed consumer keeps
# its number. The editor distinguishes those from the original effects.
FLAGS = {
    7: ("SPR reduces damage", 51),
    8: ("Daytime defense", 52),
    9: ("Nighttime defense", 53),
    10: ("Solar defense", 54),
    11: ("Take less damage", 50),
    12: ("Spike Mail counter", 26),
    13: ("Halve damage", 30),
    14: ("Walk on lava", 33),
    15: ("SPR raises attack", 59),
    16: ("Stronger vertical cuts", 60),
    17: ("Stronger thrusts", 61),
    18: ("Tomahawk attack and colors", 62, 32),
    19: ("Daytime attack", 63),
    20: ("Nighttime attack", 64),
    21: ("Solar attack", 65),
    27: ("Boost Solar Gauge", 18),
    28: ("Earn extra EXP", 15),
    29: ("Boost Solar Fruit", 17),
    30: ("Boost Spirit Bugs", 12),
    31: ("Use less sword durability", 9),
    32: ("Build Trance faster", 45),
    33: ("Lower energy cost", 44),
    34: ("Resist poison", 8),
    35: ("Resist status ailments", 29),
    36: ("Rain protection", 11),
    37: ("Silent steps", 34),
    38: ("Invisibility", 35),
    39: ("Reveal hidden objects", 36),
    40: ("Blues dash and colors", 37, 31),
    41: ("Boost movement speed", 38),
    42: ("Recover life while moving", 40),
    43: ("Recover energy while moving", 41),
    44: ("Resist wind", 7),
    45: ("Golden Mask drop bonus", 21, 22),
    46: ("Crossover set bonus", 28),
    50: ("Flag 55", 55),
    51: ("Take more damage in sunlight", 56),
    52: ("Take more damage by day", 57),
    53: ("Take more damage by night", 58),
    54: ("Weaker attacks by day", 66),
    55: ("Weaker attacks by night", 67),
    60: ("Halve earned EXP", 16),
    61: ("Use more sword durability", 10),
    62: ("Build Trance slower", 46),
    63: ("Lose energy while moving", 42),
    64: ("Walk slowly", 39),
    65: ("Higher energy cost", 43),
    66: ("Food spoils faster", 20),
    67: ("Circlet drop penalty", 23, 24),
    68: ("Squeaky steps", 49),
    72: ("Collision mode 1 and flag 19", 19),
    75: ("Boost Solar Fruit", 17),
    76: ("Rain protection", 11),
    77: ("Boost Solar Gauge", 18),
    78: ("Flag 14", 14),
    79: ("Flag 13", 13),
    80: ("Golden Mask flag 21", 21),
    81: ("Golden Mask flag 22", 22),
    82: ("Circlet flag 23", 23),
    83: ("Circlet flag 24", 24),
    84: ("Flag 25", 25),
    86: ("Trade life for initial power", 27),
}
BONUS = {1: (0, 1, 0), 2: (0, 0, 1), 3: (1, 0, 1),
         4: (1, 0, 0), 5: (1, 0, 0), 6: (1, 0, 0), 49: (0, 0, -1), 71: (0, 0, 1)}
RESISTANCE = {**{22+i: (1, (i+2,)) for i in range(4)},
              **{56+i: (-1, (i+2,)) for i in range(4)}, 26: (-1, (2, 3, 4, 5))}
COLLISION = {72: 1, 73: 2, 74: 64}
LABELS = {
    0: "Empty", 1: "Raise SPR", 2: "Raise STR", 3: "Raise VIT and STR",
    4: "Raise VIT", 5: "Raise VIT", 6: "Raise VIT", 49: "Lower STR",
    26: "Weaken all four elements", 71: "Raise STR by the first amount",
    73: "Collision mode 2", 74: "Collision mode 64",
    **{22+i: f"{name} resistance" for i, name in enumerate(ELEMENTS)},
    **{56+i: f"{name} weakness" for i, name in enumerate(ELEMENTS)},
    **{k: row[0] for k, row in FLAGS.items()},
}
NOTES = {
    31: "Halve sword wear on contact, rounded down with a minimum cost of 1. Player life is unaffected.",
    61: "Double sword wear on contact. This does not double damage to the player.",
    71: "Both positions use the first amount. The second amount has no effect.",
    86: ("Add up to 20 initial power in proportion to remaining life. A moving attack may replace it. "
         "Pay 1 life every 15 active damage updates. Hit reactions pause the drain."),
}
SET_NOTES = {
    "Wolf Fang": ("The set replaces half EXP with extra EXP, turns elemental penalties into protection, "
                  "reduces energy cost and restores energy while moving."),
    "Worn clothes": "The four pieces together enable flag 48.",
    "Crossover": "The complete set enables flag 28 and takes priority over individual colors.",
}


def catalog(original):
    """Metadata for the editor. Omit inert switch cases, except the empty slot."""
    holders = {}
    for row in original:
        for k in {e["kind"] for e in row["effects"]}:
            if k:
                holders.setdefault(k, []).append(row["id"])
    return [dict(kind=k, name=LABELS[k], flags=list(FLAGS.get(k, ())[1:]),
                 amount="first" if k == 71 else "own" if k in BONUS or k in RESISTANCE else None,
                 stock=holders.get(k, []), note=NOTES.get(k, ""))
            for k in sorted(LABELS)]


def calculate(rows):
    """Resolve equipment load order, clipping and set overrides for a normal player."""
    stats = [0, 0, 0]
    defenses = [4] * 6
    flags = set()
    collision = 0
    for row in rows:
        for effect in row["effects"]:
            k, amount = effect["kind"], effect["amount"]
            if k == 71:
                amount = row["effects"][0]["amount"]
            if k in BONUS:
                for i, factor in enumerate(BONUS[k]):
                    stats[i] += amount * factor
            if k in RESISTANCE:
                sign, indices = RESISTANCE[k]
                for i in indices:
                    defenses[i] = max(0, min(10, defenses[i] + sign * amount))
            if k in COLLISION:
                collision = COLLISION[k]
            if k in FLAGS:
                flags.update(FLAGS[k][1:])
    ids = frozenset(row["id"] for row in rows)
    name = next((title for pieces, title in SETS.items() if ids == frozenset(pieces)), None)
    if name == "Wolf Fang":
        flags.difference_update([16, 43, 42])
        flags.update([15, 44, 41, 47])
        for i in range(2, 6):
            defenses[i] = 4 + abs(defenses[i] - 4)
    elif name == "Worn clothes":
        flags.add(48)
    elif name == "Crossover":
        flags.add(28)
    colors = [v for k, v in ((30, 376), (32, 375), (29, 374), (31, 373)) if k in flags]
    palette = 377 if 28 in flags else colors[0] if len(colors) == 1 else 42
    return dict(stats=stats, defenses=defenses, flags=sorted(flags), collision=collision,
                palette=palette, outfit=name, note=SET_NOTES.get(name, ""))


def outfit(ids, source):
    """IDs in head/body/arms/feet order. Null leaves a slot empty."""
    if not isinstance(ids, list) or len(ids) != 4:
        raise ValueError("Choose head, body, arms and feet in that order.")
    rows = []
    for i, item in enumerate(ids):
        if item is None:
            continue
        if type(item) is not int or not 0 <= item < len(source) or source[item]["slot"] != i:
            raise ValueError(f"Choose an accessory for {SLOTS[i].lower()} or leave it empty.")
        rows.append(source[item])
    return calculate(rows)
