"""Typed dialogue, original sprites and an optional local English edition.

The web API accepts no paths, patches, object files or executable code.
Project imports can select a known edition. Source modifications submitted
by an agent are validated again on export, independent of the live compiler.
"""
from functools import lru_cache
import base64
import sys

from . import ROOT

FIELDS = ("texts", "sprites", "backdrops", "songs", "rewards", "english")
# The first out-of-archive part list in the English release.
ART_START = 0x08EF0000


def content(value):
    if not isinstance(value, dict):
        raise ValueError("Expected a project")
    obj = {key: value[key] for key in FIELDS if value.get(key) is not None}
    for key, limit in (("texts", 1024), ("sprites", 32), ("backdrops", 8), ("songs", 16), ("rewards", 171)):
        if key in obj and (not isinstance(obj[key], list) or not 1 <= len(obj[key]) <= limit):
            raise ValueError(f"Expected between 1 and {limit} {key}")
    if "english" in obj and obj["english"] not in ("release", "revised"):
        raise ValueError("Choose the release or revised English edition")
    return obj


def texts(rows):
    result = {}
    for row in rows:
        if (not isinstance(row, dict) or row.keys() != {"id", "text"} or type(row["id"]) is not int
                or not isinstance(row["text"], str) or row["id"] in result):
            raise ValueError("Each text needs a unique integer id and a string")
        result[row["id"]] = row["text"]
    return result


def edition(which):
    if which not in ("release", "revised"):
        raise ValueError("Unknown English edition")
    if str(ROOT) not in sys.path:
        sys.path.append(str(ROOT))
    from tools.trans import project
    path = project.DEFAULT
    if not (path / "project.json").is_file():
        raise ValueError("Import your English patch with python -m tools.trans extract first")
    inputs = [path / "english.tsv", path / "project.json", path / "config/background.json",
              *(path / "art").glob("*.json"), *(project.HERE / "config").glob("*.c"),
              *(project.HERE / "revisions").glob("*.json"), ROOT / "build/boktai3.elf"]
    try:
        stamp = tuple((file.name, file.stat().st_mtime_ns) for file in inputs)
        return _english(which, stamp)
    except OSError as exc:
        raise ValueError("Build the game and check your local English project") from exc


@lru_cache(maxsize=2)
def _english(which, stamp):
    from tools.trans import project
    return project.build_project(revised=which == "revised", builtin_config=True)[0]


def pages(stock, image):
    """Pack nearby writes into one browser transfer. Call before applying other layers."""
    result = []
    start = end = None
    for i in range(0, len(stock), 512):
        if stock[i:i+512] == image[i:i+512]:
            continue
        if end != i:
            if start is not None:
                result.append((start, end))
            start = i
        end = i + 512
    if start is not None:
        result.append((start, end))
    return [dict(address=a + 0x08000000, data=base64.b64encode(image[a:b]).decode()) for a, b in result]


def finish(image, layout, inputs, reference):
    """Append packages, then the text directory and scripts in that order."""
    from gclsubset import project, dialogue, sprites, backdrops, score, rewards
    free = layout["free"]
    limit = ART_START if reference is not None else project.LIMIT
    layout.update(limit=limit, textCount=dialogue.FIRST)
    for key, module in (("songs", score), ("backdrops", backdrops), ("sprites", sprites), ("rewards", rewards),
                        ("texts", dialogue)):
        if key not in inputs:
            continue
        if key == "texts":
            changes = texts(inputs[key])
            image, section = dialogue.rebuild(changes, rom=image, free_start=free, reference=reference)
            layout["textCount"] = section["textCount"]
        else:
            image, section = module.rebuild(inputs[key], rom=image, free_start=free)
        free = section["freeStart"] + section["freeUsed"]
        for r in section["ranges"]:
            block = image[r["start"]-project.ROM:r["end"]-project.ROM]
            layout["patches"].append(dict(address=r["start"], data=base64.b64encode(block).decode()))
    if free > limit:
        raise ValueError("Assets reach the English map artwork")
    layout["free"] = free
    return image, layout
