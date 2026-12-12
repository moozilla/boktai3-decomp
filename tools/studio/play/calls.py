"""Find runnable examples of a C function in the local entrance survey."""
from array import array
from collections import defaultdict
from functools import lru_cache
import gzip
import hashlib
import json
import re
from threading import Lock

from . import TYPES, saves
from .arrivals import TEMPLATE, location, revision

# The current survey starts at 1,405 and ends at 1,783. Keeping a packed
# index makes a million entries cheap enough to hold in the Studio server.
SHIFT = 16
PLAY = 1 << (SHIFT - 1)
_LOCK = Lock()


def _sources():
    bank = revision() / "bank"
    local = saves()
    rooms = location() if TEMPLATE in local else None
    inputs = tuple((path, path.stat().st_mtime_ns if path.is_dir() else 0)
                   for path in (bank, rooms) if path)
    stamps = tuple((name, p, p.stat().st_mtime_ns) for name, p in local.items())
    return inputs, stamps


@lru_cache(maxsize=1)
def _read(inputs, stamps):
    digests = {name: hashlib.sha256(p.read_bytes()).hexdigest() for name, p, _ in stamps}
    db, index = [], defaultdict(lambda: array("I"))
    for directory, _ in inputs:
        bank = directory.name == "bank"
        for file in sorted(directory.glob("*.json")):
            try:
                row = json.loads(file.read_text())
                if row["status"] in ("timeout", "stopped"):
                    continue
                save, scene, entry = row["save"], row["scene"], row["entrance"]
                if bank and (file.stem != save or row["digest"] != digests.get(save) or entry is not None):
                    continue
                if not bank and (file.stem != f"{scene}-{entry}" or save != TEMPLATE):
                    continue
                key = file.stem
                calls = json.loads(gzip.decompress(file.with_suffix(".calls.gz").read_bytes()))
                if not all(0 <= frame < PLAY for phase in ("play", "load") for _, frame in calls[phase]):
                    continue
                record = dict(key=key, save=save, scene=scene, entrance=entry, status=row["status"],
                              actual=row["start"].get("scene"), actions=row["actions"], digest=row["digest"])
                if row.get("setup", {}).get("changes"):
                    record["changes"] = row["setup"]["changes"]
                if "check" in row:
                    c = row["check"]
                    record["checked"] = "error" not in c and c["first"] is None and c["pixels"] == 0
                high = len(db) << SHIFT
                if high > 0xffff0000:
                    raise OverflowError("Too many trials in one survey")
                db.append(record)
                for phase, flag in (("play", PLAY), ("load", 0)):
                    for addr, frame in calls[phase]:
                        index[addr].append(high | flag | frame)
            except (OSError, ValueError, KeyError, TypeError, EOFError, AttributeError):
                # A trial being replaced can be retried on the next query.
                continue
    symbols = json.loads(TYPES.read_text())["functions"]
    functions = {name: (a & ~1) for name, a in symbols.items()}
    # Coverage uses the ROM load address. Hooks and actors use the
    # execution address for functions copied to IWRAM.
    for addr in set(functions.values()):
        if 0x03000000 <= addr < 0x0300110c:
            hits = index.pop(addr - 0x03000000 + 0x08000350, None)
            if hits is not None:
                index[addr] = hits
    return functions, index, db


def read():
    with _LOCK:
        return _read(*_sources())


def _rows(hits, db, phase=None):
    for value in hits:
        kind = "play" if value & PLAY else "load"
        if not phase or phase == kind:
            row = db[value >> SHIFT]
            yield dict(row, phase=kind, frame=value & (PLAY - 1))


def _rank(row):
    return (row.get("checked") is False, row["phase"] != "play", row["entrance"] is not None,
            bool(row.get("changes")), row["status"] != "moved", not row.get("checked"), row["frame"])


def search(data):
    functions, index, db = read()
    query = str(data.get("search", "")).strip().lower()
    phase = data.get("phase")
    if phase not in ("load", "play", None):
        raise ValueError("Choose loading or playing")
    tokens = query.split()
    address = int(query, 16) & ~1 if re.fullmatch("(?:0x)?[0-9a-f]{7,8}", query) else None
    matched = [(name, a) for name, a in functions.items()
               if (address == a if address is not None else all(t in name.lower() for t in tokens))]
    matched.sort(key=lambda item: (item[0].lower() != query, not index.get(item[1]),
                                   not item[0].lower().startswith(query), len(item[0]), item[0]))
    result = dict(trials=len(db), indexed=len(index), matches=len(matched), options=[
        dict(name=name, address=addr, observed=bool(index.get(addr))) for name, addr in matched[:32]])
    if not matched or not query:
        return dict(result, examples=[], total=0)
    name, addr = matched[0]
    rows = list(_rows(index.get(addr, ()), db, phase))
    if data.get("scene") is not None:
        rows = [r for r in rows if data["scene"] in (r["scene"], r["actual"])]
    if data.get("save") is not None:
        rows = [r for r in rows if data["save"] == r["save"]]
    rows.sort(key=_rank)
    first = max(0, int(data.get("first", 0)))
    examples = [{k: v for k, v in row.items() if k not in ("digest", "actions")} for row in rows[first:first + 18]]
    return dict(result, name=name, address=addr, examples=examples, first=first, total=len(rows))


def resolve(name, key, phase, inside=()):
    functions, index, db = read()
    if not isinstance(name, str) or name not in functions or phase not in ("load", "play"):
        raise ValueError("Choose a function and a survey phase")
    if not isinstance(inside, (tuple, list)) or len(inside) > 11:
        raise ValueError("Choose up to eleven named child calls")
    for child in inside:
        if isinstance(child, str):
            child = {"name": child}
        if not isinstance(child, dict) or not isinstance(child.get("name"), str) or child["name"] not in functions:
            raise ValueError("Choose a named child call")
        nth = child.get("nth", 1)
        if type(nth) is not int or not 1 <= nth <= 1000000:
            raise ValueError("Choose a positive call number up to 1000000")
    for row in _rows(index.get(functions[name], ()), db, phase):
        if row["key"] == key:
            return row
    raise ValueError("This example is no longer in the local survey. Search again.")


def record(save):
    from .survey import run
    if not isinstance(save, str) or save not in saves():
        raise ValueError("Choose an existing save")
    # A single explicit recording. Never launch a bank-wide survey from HTTP.
    row, = run(bank=True, only=save, progress=lambda *args: None)
    if row["status"] in ("timeout", "stopped"):
        raise ValueError("The game did not finish recording")
    return dict(save=save, scene=row["scene"])
