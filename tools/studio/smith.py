"""Local recipe changes and disposable Solar Smith trials for Studio.

Only table edits go in the exported mod. The separate trial initializes two
temporary slots before entering script 2128 with the original score rules.
"""
import copy
from functools import lru_cache
import re


def _gear():
    if __package__:
        from ..assets import gear
    else:
        from assets import gear
    return gear


def _require(ok, message):
    if not ok:
        raise ValueError(message)


def _choice(source, sword, accessory, broken):
    allowed = _gear().materials(source=source)
    _require(type(sword) is int and sword in allowed["swords"]
             and type(accessory) is int and accessory in allowed["accessories"]
             and type(broken) is bool, "Select a sword and accessory the smith can use.")


def _diff(base, modified):
    """Store sparse edits, dropping rows which have returned to their original values."""
    edits = {}
    for name in base:
        for a, b in zip(base[name], modified[name]):
            fields = {key: v for key, v in b.items() if a[key] != v}
            if fields:
                edits.setdefault(name, {})[str(b["id"])] = fields
    return edits


@lru_cache(maxsize=256)
def _threshold(rank):
    return _gear().modifier_roll(rank)["threshold"]


def _result(source, s, a, b):
    """Recipe, rank behavior and the separate SP roll. Include kept SP on old swords."""
    gear = _gear()
    r = gear.evaluate(s, a, 0, 0 if b else 1000, source=source)
    return (r["kind"], r["branch"], r["clearModifiers"], _threshold(r["rank"]))


def _impact(before, after):
    """Show every pair affected by changing a sword or its catalyst.

    A catalyst's type or level limit is shared by all recipes using it. Changing
    a transformation slot likewise affects other catalysts using that sword.
    Rank and score are separate, so a branch change can matter even if the
    resulting sword ID is the same. Ignore slot-only moves.
    """
    available = _gear().materials(source=before)
    swords = {s for s in available["swords"] if before["swords"][s] != after["swords"][s]}
    accessories = {a for a in available["accessories"] if before["accessories"][a] != after["accessories"][a]}
    changes = []
    for s in available["swords"]:
        for a in available["accessories"]:
            if s not in swords and a not in accessories:
                continue
            for b in (False, True):
                old, new = _result(before, s, a, b), _result(after, s, a, b)
                if old != new:
                    changes.append(dict(s=s, a=a, broken=b, old=old[0], new=new[0],
                                        branch=new[1], previous=old[1], roll=old[3] != new[3]))
    return changes


def _insertions(slots, target):
    """Try preserving all branches. Replace one slot only if all five are used."""
    if target in slots:
        yield list(slots)
    for i in range(len(slots)):
        trial = list(slots)
        if target in slots:
            trial.remove(target)
        elif None in slots:
            trial.remove(None)
        else:
            trial.pop(i)
        trial.insert(i, target)
        yield trial


def design(source, sword, accessory, broken, target, guarantee=False):
    """Route the selected recipe to another existing blade. Return a fresh source.

    Prefer a reachable existing target. For a new recipe choose the upgrade
    position that disturbs the fewest other results, then fewest slot edits.
    """
    gear = _gear()
    _choice(source, sword, accessory, broken)
    allowed = gear.materials(source=source)["swords"]
    _require(type(target) is int and target in allowed and target != sword,
             "Choose a different result blade.")
    _require(type(guarantee) is bool, "Expected an SP toggle.")
    result = source["swords"][target]
    _require(not guarantee or any(result["modifiers"]), "This blade has no SP effects to copy.")
    modified = copy.deepcopy(source)
    blade, item = modified["swords"][sword], modified["accessories"][accessory]
    if guarantee:
        # Transformation_ApplyResult interprets 255 as a threshold of 65536.
        item["forgeRank"] = 255
    if _result(modified, sword, accessory, broken)[0] == target:
        return modified
    item["element"] = result["element"]
    item["forgeRank"] = max(item["forgeRank"], result["requiredLevel"],
                            0 if broken else blade["requiredLevel"])
    if _result(modified, sword, accessory, broken)[0] == target:
        return modified
    if broken:
        blade["broken"] = target
        return modified
    original = blade["upgrades"]
    candidates = []
    for slots in _insertions(original, target):
        blade["upgrades"] = slots
        if _result(modified, sword, accessory, False)[0] == target:
            changed = sum(a != b for a, b in zip(original, slots))
            candidates.append((len(_impact(source, modified)), changed, slots))
    _require(candidates, "No reachable upgrade slot.")
    blade["upgrades"] = min(candidates, key=lambda v: v[:2])[2]
    return modified


def _heat_polls():
    """Level 0, difficulty 0, measured from ResultGame_TrackTarget.

    The mark starts at 24 * 176, descends 8 units per tick, waits at 104px,
    then cycles between 104px and 128px. Tap A when the predicted marker
    would be more than 62 units below it. One pixel is 32 units.
    """
    position = target = 24 * 176
    speed, delay = 0, 0
    sweep = [-8]*112 + ([0]*10 + [8]*96 + [0]*30 + [-8]*96)*5
    for tick, delta in enumerate(sweep[:1199]):
        target += delta
        if speed > 0:
            speed, delay = 0, 0
        elif delay < 1:
            speed, delay = 0, 1
        else:
            speed = max(-22, speed-10)
        if position + speed < target-62:
            speed = 112
            yield tick
        position += speed


def replay():
    """A perfect run at the 08219B24 keypad read, using the stock 0000 menu."""
    polls = [(950, "a", 6), (1100, "start", 6), (1250, "a", 6), (1400, "a", 6)]
    for start, strikes in ((1579, 9), (3734, 2)):
        polls.extend((start+i, "a", 1) for i in _heat_polls())
        # Hammer falls 64 units per tick from 5632 to the 1536 mark.
        polls.extend((start+1353+94*i, "a", 1) for i in range(strikes))
    polls.extend([(5710, "a", 2), (5812, "a", 2)])
    steps, cursor = [], 0
    for start, key, duration in polls:
        if start > cursor:
            steps.append(dict(keys="", frames=start-cursor))
        steps.append(dict(keys=key, frames=duration))
        cursor = start+duration
    steps.append(dict(keys="", frames=5914-cursor))
    return steps


def trial(source, sword, accessory, broken, grade, wide, back):
    """Pick the two materials in a private session only. No save writes."""
    _choice(source, sword, accessory, broken)
    _require(type(grade) is int and 0 <= grade <= 2 and type(wide) is bool,
             "Expected current rank and doll setting.")
    _require(isinstance(back, str) and re.fullmatch(r"/atlas#item:(sword|accessory)/[0-9A-F]{2}", back),
             "Unexpected return link.")
    combo = source["swords"][sword]["combos"][grade]
    text = f"""proc 2201 {{
  gs.byte[0x1c0] = {sword};
  gs.word[0x1c2] = {0 if broken else 1000};
  gs.int[0x1c4] = 0;
  gs.int[0x1c8] = 0;
  gs.byte[0x1cc] = {grade};
  gs.byte[0x1cd] = {combo};
  gs.word[0x160] = {accessory};
  r708.byte[0x171] = {8 if wide else 0};
  r708.word[0x2ac] = 0;
  r708.word[0x2ae] = 0;
  @2128();
}}
"""
    return dict(version=1, title="Solar Smith", scripts=[dict(id=2201, source=text)], save="0000.sav", back=back,
                stepsFrom="power-on", steps=replay())



def request(payload):
    """Read-only local endpoint. Return a preview or project and never touch a save."""
    if __package__:
        from . import atlas
    else:
        import atlas

    _require(isinstance(payload, dict), "Expected a Solar Smith request.")
    action, edits = payload.get("action"), payload.get("edits", {})
    _require(action in ("inspect", "plan", "trial"), "Unknown Solar Smith request.")
    gear = _gear()
    original = gear.describe()["source"]
    source = gear.edited(edits)
    allowed = {"swords": {"upgrades", "broken"}, "accessories": {"element", "forgeRank", "effects"}}
    for name, rows in edits.items():
        for values in rows.values():
            _require(name in allowed and values.keys() <= allowed[name], "Expected recipes or accessory effects.")
    _require(gear.materials(source=source) == gear.materials(source=original),
             "The recipe editor cannot add or remove materials.")
    if action == "inspect":
        modified = source
    else:
        s, a, broken = payload.get("sword"), payload.get("accessory"), payload.get("broken")
        if action == "trial":
            result = trial(source, s, a, broken, payload.get("grade"), payload.get("wide"), payload.get("back"))
            result["gear"] = _diff(original, source)
            return result
        modified = design(source, s, a, broken, payload.get("target"), payload.get("guarantee", False))
    changes = _diff(original, modified)
    report = gear.rebuild(modified)[1]
    index = atlas.gear_index(source=modified)
    del index["modifiers"]  # keep localized labels from the initial Atlas index
    return dict(index=index, edits=changes, ranges=report["ranges"], impact=_impact(original, modified),
                affected=_impact(source, modified), delta=_diff(source, modified))
