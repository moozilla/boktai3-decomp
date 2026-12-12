"""Ask what an accessory does and try four pieces in a temporary battery."""
import csv
from functools import lru_cache
import struct

from . import ROOT, saves
from assets import accessory_effects as effects, gear


@lru_cache(maxsize=1)
def _names():
    with (ROOT / "data/items.csv").open(newline="", encoding="utf8") as stream:
        return {int(row["id"], 16): row["en"].title() or row["jp"] for row in csv.DictReader(stream)
                if row["category"] == "accessory"}


def battery(save, ids):
    """The save stores four inventory indices, not four accessory IDs."""
    from assets import saves as storage
    effects.outfit(ids, gear.describe()["source"]["accessories"])
    path = saves()[save]
    original = storage.read_sav(path)
    region = storage.current(original)
    if region is None:
        raise ValueError("No valid battery copy in this checkpoint")
    game = bytearray(region["game"])
    for i, item in enumerate(ids):
        struct.pack_into("<h", game, 0x58 + 2*i, -1 if item is None else i)
        if item is not None:
            struct.pack_into("<h", game, 0x160 + 2*i, item)
    if game == region["game"]:
        return path.read_bytes()
    return storage.encode_sav(dict(region, game=bytes(game)), header=original["header"], template=path)


def trial(ids, edits):
    """An attack, a hit and two more attacks at a late-game checkpoint."""
    intro = [("", 942), ("a", 6), ("", 144), ("start", 6), ("", 144),
             ("a", 6), ("", 135), ("a", 6), ("", 300)]
    fight = [("up", 15), ("b", 3), ("", 15), ("b", 3), ("", 15), ("a", 3), ("", 72),
             ("b", 4), ("", 37), ("b", 4), ("", 100)]
    return dict(version=1, title="Equipment test", save="0070.sav", gear=edits,
                outfit=ids, stepsFrom="power-on", ready=sum(n for _, n in intro),
                steps=[dict(keys=k, frames=n) for k, n in intro+fight])


def inspect(data):
    """Use one effect model for the Atlas page and the paired agent."""
    query = data.get("search", "")
    if not isinstance(query, str):
        raise ValueError("Search by name, effect or number")
    query = query.strip().casefold()
    edits = data.get("gear", {})
    ids = data.get("outfit")
    source = gear.edited(edits)["accessories"]
    original = gear.describe()["source"]["accessories"]
    answer = {}
    if ids is not None:
        answer["current"] = effects.outfit(ids, source)
        if all(k is None or original[k]["slot"] == i for i, k in enumerate(ids)):
            answer["original"] = effects.outfit(ids, original)
        answer["project"] = trial(ids, edits)
    if query or ids is None:
        catalog = effects.catalog(original)
        kinds = {e["kind"] for e in catalog if query and (query in e["name"].casefold()
                 or query in e["note"].casefold() or str(e["kind"]) == query)}
        wanted = set(kinds)
        answers = []
        for r in source:
            k = r["id"]
            assigned = {op["kind"] for op in r["effects"] if op["kind"]}
            if not query or query in _names()[k].casefold() or str(k) == query or kinds & assigned:
                answers.append(dict(id=k, name=_names()[k], slot=r["slot"], effects=r["effects"]))
                wanted.update(assigned)
        answer.update(slots=effects.SLOTS, accessories=answers, sets=list(effects.SETS),
                      effects=[e for e in catalog if not query or e["kind"] in wanted])
    return answer
