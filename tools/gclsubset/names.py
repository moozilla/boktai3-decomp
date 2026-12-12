"""Project spellings for the GCL front end. Evidence stays in the source catalogs."""
from collections import Counter
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/assets"))
import gcx  # noqa: E402
import gclnames  # noqa: E402
import gclview  # noqa: E402


def verified(row):
    return (row["confidence"] in ("high", "medium") and bool(row["evidence"].strip())
            and not row.get("conflict")
            and not re.match(r"^(?:proc_?\d+|sub_[0-9a-f]+|unk.*)$", row["name"], re.I))


def procedures():
    """Manually reviewed procedure table, augmented by debug-print frame names."""
    out = {}
    for r in gclnames.rows("proc"):
        pid = int(r["proc"])
        if pid in out:
            raise ValueError(f"two procedure names for {pid}")
        out[pid] = dict(name=r["name"], confidence=r["confidence"], evidence=r["evidence"],
                        verified=verified(r) and not r["name"].endswith(f"_{pid}"),
                        args={i: n for i, n in enumerate(r["params"].split(","), 1) if n}, locals={})
    for (pid, slot), r in gclnames.param_names().items():
        name = gclview.ident(r["english"])
        if not name or not verified(r):
            continue
        kind, index = re.fullmatch(r"(arg|local)(\d+)", slot).groups()
        proc = out.setdefault(pid, dict(name="", verified=False, args={}, locals={}))
        proc[kind + "s"].setdefault(int(index), name)
    for r in gclnames.rows("frame"):
        pid = int(r["proc"])
        kind, index = re.fullmatch(r"(arg|local)([1-9][0-9]*)", r["storage"]).groups()
        proc = out.setdefault(pid, dict(name="", verified=False, args={}, locals={}))
        slots = proc[kind + "s"]
        if int(index) in slots or not verified(r):
            raise ValueError(f"duplicate or unsupported frame alias in {pid} {r['storage']}")
        slots[int(index)] = r["name"]
        proc.setdefault("frameEvidence", {})[r["storage"]] = r["evidence"]
    for r in gclnames.rows("spawns"):
        for pid in map(int, r["procedures"].split()):
            proc = out[pid]
            if proc["locals"] or not r["evidence"]:
                raise ValueError(f"duplicate or unsupported actor bindings in {pid}")
            proc["locals"] = dict(enumerate(r["locals"].split(","), 1))
            proc["spawnKey"] = int(r["registry"], 16)
            proc["frameEvidence"] = {"locals": r["evidence"]}
    return out


def registry():
    """Bindings for C callbacks are always useful. Require independent key evidence for credit."""
    keys = {}
    for key, callback in gcx.callback_names().items():
        r = gclnames.best("chara").get(key)
        if r and r["english"] and verified(r):
            if gclnames.strhash(r["name"]) != key:
                raise ValueError(f"incorrect registry hash in chara.csv for {key:04X}")
            keys[key] = dict(name=gclview.pascal(r["english"]), verified=True,
                             evidence=r["evidence"], callback=callback)
        else:
            keys[key] = dict(name=callback, verified=False, callback=callback)
    for r in gclnames.rows("native"):
        key = int(r["key"], 16)
        entry = keys[key]
        if r["callback"] != entry["callback"]:
            raise ValueError(f"{key:04X} no longer maps to {r['callback']}, check native.csv")
        entry.update(name=r["name"], verified=verified(r), evidence=r["evidence"])
    return keys


def fields():
    out = {}
    for storage, r in gclnames.var_names().items():
        name = gclview.ident(r["english"])
        if name and verified(r):
            out[storage] = dict(name=name, verified=True, evidence=r["evidence"])
    for r in gclnames.rows("storage"):
        if r["storage"] in out:
            raise ValueError(f"duplicate field binding for {r['storage']}")
        out[r["storage"]] = dict(name=r["name"], verified=verified(r), evidence=r["evidence"])
    for r in gclnames.rows("scoped"):
        key = r["storage"]
        entry = out.setdefault(key, dict(contexts=[]))
        if "contexts" not in entry or not verified(r):
            raise ValueError(f"conflicting or unsupported scoped binding for {key}")
        ids = [int(x) for x in r["procedures"].split()]
        if not ids or ids != sorted(set(ids)):
            raise ValueError(f"expected unique sorted procedure IDs for {key}")
        entry["contexts"].append(dict(procedures=ids, name=r["name"], verified=True, evidence=r["evidence"]))
    return out


def options():
    """Use reviewed keyword bindings. The VM records case-sensitive letters in source order."""
    out = {}
    for row in gclnames.rows("option"):
        name = gclview.ident(row["english"] or row["name"])
        if len(name) > 1:
            out.setdefault(row["owner"], {})[row["letter"]] = name
    for owner, entries in out.items():
        duplicate = [k for k, count in Counter(entries.values()).items() if count > 1]
        if duplicate:
            raise ValueError(f"{owner}: ambiguous keyword names {duplicate}")
    return out


def vectors(keys, aliases):
    """Shared native operand positions. Keep holes where only some roles are known."""
    out = {}
    for row in gclnames.rows("vectors"):
        letter, name = row["letter"], row["name"]
        owners = row["owners"].split()
        if not owners or not row["evidence"].strip():
            raise ValueError(f"missing source for -{letter}")
        for owner in owners:
            group = out.setdefault(owner, {})
            if (int(owner, 16) not in keys or letter in group or
                    aliases.setdefault(owner, {}).setdefault(letter, name) != name):
                raise ValueError(f"invalid vector binding {owner} -{letter}")
            group[letter] = {i: n for i, n in enumerate(row["params"].split(","), 1) if n}
    return out


def bindings():
    keys, aliases = registry(), options()
    positions = vectors(keys, aliases)
    return dict(procs=procedures(), registry=keys, fields=fields(), options=aliases, vectors=positions,
                texts=gcx.text_excerpts(), prints=gclnames.prints())
