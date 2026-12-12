"""Locally recorded entrance trials for the room picker."""
from functools import lru_cache
import hashlib
import json
import re

from . import CACHE, HERE, ROM, ROOT, TYPES, WASM, saves

TEMPLATE = "ShinBok2.sav"


@lru_cache(maxsize=4)
def _location(inputs):
    rev = hashlib.sha256()
    for path, _, _ in inputs:
        rev.update(path.read_bytes())
    return CACHE / "rooms" / rev.hexdigest()[:20]


def revision():
    inputs = [WASM, ROM, TYPES, HERE / "trial.mjs", HERE / "staging.py",
              HERE / "guards.py", ROOT / "tools/assets/areas.py",
              HERE / "trial-check.mjs", ROOT / "tools/autopilot/lib/tick-samples.mjs",
              ROOT / "tools/autopilot/lib/rom.mjs", ROOT / "port/agent/session.mjs",
              ROOT / "port/agent/gameapi.mjs", ROOT / "port/agent/lib/core.js",
              ROOT / "tools/assets/saves.py"]
    stamps = []
    for path in inputs:
        stat = path.stat()
        stamps.append((path, stat.st_size, stat.st_mtime_ns))
    return _location(tuple(stamps))


def location(save=TEMPLATE):
    digest = hashlib.sha256(saves()[save].read_bytes()).hexdigest()[:20]
    return revision() / digest


def preview(filename):
    if re.fullmatch(r"[0-9]{1,5}-(?:[0-9]{1,5}|event)\.png", filename):
        try:
            file = location() / filename
            if not file.is_symlink():
                return file
        except (KeyError, OSError):
            pass
    return None


def catalog():
    if not (CACHE / "rooms").is_dir():
        return {}
    try:
        directory = location()
    except (KeyError, OSError):
        return {}
    result = {}
    for path in directory.glob("*.json"):
        try:
            r = json.loads(path.read_text())
            scene, entry = r["scene"], r["entrance"]
            if type(scene) is not int or (type(entry) is not int and entry != "event") or path.stem != f"{scene}-{entry}":
                continue
            status = r["status"]
            if status not in ("moved", "player", "scene", "redirect", "caller", "stopped", "timeout"):
                continue
            example = dict(status=status, save=TEMPLATE, image=r.get("colors", 0) > 1)
            if r.get("setup", {}).get("changes"):
                example["changes"] = r["setup"]["changes"]
            if status == "caller":
                example["caller"] = r["caller"]
            if status in ("redirect", "caller"):
                example["to"] = r["start"].get("scene")
            if status == "moved":
                example["direction"] = r["input"]["direction"]
            if r.get("check"):
                c = r["check"]
                example["compared"] = "error" not in c and c["first"] is None and c["pixels"] == 0
            result.setdefault(scene, {})[entry] = example
        except (OSError, KeyError, ValueError, TypeError, AttributeError):
            continue
    return result
