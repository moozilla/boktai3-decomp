"""Join the Wanted encounter, defeat, hint, Lady dialogue and pickup scripts.

The two high-end pools also serve dungeon treasure, so a bounty edit specializes
only the two reward calls. Both still roll on every execution, as in proc 1128.
No byte in the text bank is repurposed or counted as an additional script.
"""
import struct

from . import project as p

# Indexed by status slot (1243/1244), not story order. The reward callbacks
# are contiguous, while the pickup flags, hint and message IDs are not.
# Each variant lists the normal procedure, 1640 kind and replacement.
_TARGETS = {
    "ghoul": (0, 30, 0, 4976, 3555, 209, 9834, 6, "Light phase 0, 4 or 5",
              [(1496, 0, 1498), (1497, 1, 1498), (1499, 0, 1498)]),
    "mummy": (1, 64, 1, 4978, 3559, 210, 9835, 6, "Carrying item 22 or active actor scene mode 0",
              [(1502, 4, 1504), (1503, 5, 1504)]),
    "golem": (2, 93, 2, 4980, 3563, 211, 9836, 5, "Light phase outside 0, 4 and 5",
              [(1506, 7, 1508), (1507, 8, 1508)]),
    # Even the guard and armed rolls call 1511. The other two special
    # Skeleton procedures are separate direct selectors in 1509.
    "skeleton": (3, 150, 4, 4986, 3575, 214, 5453, 5, "No items with IDs 0 through 37",
                 [(1510, 10, 1511), (1513, 14, 1511), (1516, 17, 1511)]),
    "hound": (4, 117, 3, 4982, 3567, 212, 9837, 6, "Carrying item 3 or 4",
              [(1522, 20, 1525), (1523, 21, 1525), (1524, 22, 1525)]),
    "vorn": (5, 174, 5, 4984, 3571, 213, 5454, 5, "Weather type 1 or sunlight level 0",
             [(1529, 24, 1530)]),
}
_ROLLS = {pid: (name, kind, replacement) for name, spec in _TARGETS.items()
          for pid, kind, replacement in spec[-1]}


def _base(species):
    slot, story, dungeon, hint, message, flag, table, count, condition, _ = _TARGETS[species]
    return dict(species=species, slot=slot, story=story, dungeon=dungeon, condition=condition,
                hint=hint, message=message, reward=2214+slot, flag=flag, table=table, count=count)


def encounter(pid):
    """Stock eligibility for a concrete monster helper. The roll can still fail."""
    if pid not in _ROLLS:
        return None
    name, kind, replacement = _ROLLS[pid]
    return dict(_base(name), normal=pid, kind=kind, replacement=replacement)


def describe():
    """Stock encounter evidence and editable chance threshold and reward pools."""
    bank = p._bank()
    base = p.TEXT - p.ROM
    offsets, data = struct.unpack_from("<II", bank.rom, base+4)
    p._check((offsets, data) == (20, 39928), "moved text directory")
    targets, pools = {}, {}
    for name, spec in _TARGETS.items():
        target = targets[name] = _base(name)
        target["variants"] = [dict(normal=pid, kind=k, replacement=r) for pid, k, r in spec[-1]]
        text = bank.symbols["texts"]
        target.update(hintText=text.get(target["hint"]), messageText=text.get(target["message"]+1))
        start, end = struct.unpack_from("<II", bank.rom, base+offsets+4*target["table"])
        end &= 0x7fffffff
        p._check(start < 1 << 31 and end-start == 2*target["count"], f"unexpected {name} reward table")
        target.update(start=p.TEXT+data+start, end=p.TEXT+data+end)
        raw = bank.rom[base+data+start:base+data+end]
        pools[name] = [dict(category=cat, item=item) for cat, item in struct.iter_unpack("BB", raw)]
    return dict(source=dict(chance=None, rewards=pools), targets=targets)


def _replace(edits, pid, before, after):
    source = edits.get(pid) or p.describe(pid)["source"]
    p._check(source.count(before) == 1, f"expected one reward or chance site in {pid}")
    edits[pid] = source.replace(before, after)


def _specialize(out, target, pool, mode):
    """Inline the two fixed columns of 1128. Keep 1119 and its persistence flags."""
    n = len(pool)
    tail = f"x: 1280, z: 512, facing: 1, spawn_mode: {mode}, hidden: 0, "
    end = f"flag: {target['flag']}, proc: 0);"
    call = (f"@place_random_table_item(table: text({target['table']}), count: {target['count']}, "
            + tail + end)
    lines = [f"switch ((Random(bound: {n} << 4) >> 4) % {n}) {{"]
    for i, row in enumerate(pool):
        lines.extend([f"case {i} {{",
                      f"  @place_item(category: {row['category']}, item: {row['item']}, "
                      + tail + "flags: 16777474, " + end, "}"])
    switch = lines[0] + "\n    " + "\n    ".join(lines[1:]) + "\n  }"
    _replace(out, target["reward"] if mode == 1 else 2269, call, switch)


def edits(source):
    """Return changes for project.rebuild. Null keeps 1 + completed endings.

    A chance of 100 forces the random gate only. All other conditions including
    the mission check and the already-rolled flag still apply. Repeated reward
    entries give that item more slots in the draw.
    """
    info = describe()
    stock = info["source"]["rewards"]
    p._check(isinstance(source, dict) and source.keys() == {"chance", "rewards"} and
             isinstance(source["rewards"], dict) and source["rewards"].keys() == stock.keys(),
             "expected chance and six Wanted reward pools")
    changes = {}
    chance = source["chance"]
    if chance is not None:
        p._check(type(chance) is int and 0 <= chance <= 100, "chance must be null or an integer from 0 to 100")
        _replace(changes, 1640, "local.chance = 1 + @count_seen_endings();", f"local.chance = {chance};")
    for name, original in stock.items():
        pool = source["rewards"][name]
        p._check(isinstance(pool, list) and 1 <= len(pool) <= 16, f"expected 1 to 16 prizes for {name}")
        for row in pool:
            p._check(isinstance(row, dict) and row.keys() == {"category", "item"} and
                     all(type(v) is int for v in row.values()) and
                     0 <= row["item"] < {0: 55, 2: 48}.get(row["category"], 0),
                     f"expected a known item or accessory for {name}")
        if pool != original:
            for mode in (1, 2):
                _specialize(changes, info["targets"][name], pool, mode)
    return changes
