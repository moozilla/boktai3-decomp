"""Look up the strings that the running text engine requested.

No absolute address from the browser selects a byte to write. Only an
existing text ID may be redirected. Use the regular project compiler to
extend the table with new pages.
"""
import base64
from functools import lru_cache
import re
import sys

from . import ROOT, story
from gclsubset import dialogue, project


def _bank(english):
    return story.edition(english) if english is not None else project._bank().rom


@lru_cache(maxsize=2)
def _index(rom):
    if str(ROOT) not in sys.path:
        sys.path.append(str(ROOT))
    from tools.trans import strings
    return {k: strings.read(rom, k).text.replace("\\n", "\n")
            for k, word in enumerate(strings.WORDS.unpack_from(rom, strings.INDEX)) if word & strings.TEXT}


def _book(english):
    # Both loaders cache immutable bytes. Python caches the bytes hash too.
    # Editing the translation invalidates the ROM and thus this index.
    return _index(bytes(_bank(english)))


def _parsed(data):
    inputs = story.content(data)
    base = _book(inputs.get("english"))
    updated = {k: t.replace("\\n", "\n") for k, t in story.texts(inputs.get("texts", [])).items()}
    return base, updated


def lookup(data):
    base, updated = _parsed(data)
    jp = _book(None)
    query = data.get("search", "")
    ids = data.get("ids", [])
    if not isinstance(query, str) or not isinstance(ids, list) or len(ids) > 96 or any(type(x) is not int for x in ids):
        raise ValueError("Look up up to 96 text IDs or a phrase")
    query = query.casefold().strip()
    order = list(dict.fromkeys(ids))
    if query:
        order.extend(k for k in [*updated, *base] if k not in ids)
    result = []
    seen = set()
    for key in order:
        if key in seen:
            continue
        seen.add(key)
        if key < dialogue.FIRST and key not in base:
            continue
        value = updated.get(key, base.get(key))
        if value is None:
            continue
        if query and not any(query in s.casefold() for s in (str(key), value, jp.get(key, ""))):
            continue
        result.append(dict(id=key, text=value, japanese=jp.get(key), original=base.get(key),
                           edited=key in updated, columns=22 if key == 1298 else 28))
        if len(result) == 48:
            break
    return dict(lines=result, language=data.get("english", "Japanese"))


def compile_line(data):
    key = data.get("id")
    if type(key) is not int:
        raise ValueError("Choose a text ID")
    base, updated = _parsed(data)
    old = updated.get(key, base.get(key))
    if old is None or key < dialogue.FIRST and key not in base:
        raise ValueError("Choose an existing string, not a binary table")
    if data.get("expect", old) != old:
        raise ValueError("This line changed. Read the current wording and try again.")
    encoded, info = dialogue.encode(data.get("text"))
    if old == info["text"]:
        raise ValueError("That line is unchanged")
    if old.endswith("<END>") != info["complete"]:
        raise ValueError("Keep the message terminator")
    if old.count("<ALTER>") != len(info["choices"]):
        raise ValueError("Keep the same number of answers so the menu script still works")
    old_calls = [int(k) for k in re.findall(r"<PROC=(\d+)>", old)]
    if old_calls != info["procs"]:
        raise ValueError("Keep the original procedure calls")
    if key == 1298 and max(info["widths"]) > 22:
        raise ValueError("Sleep instructions fit 22 columns. Insert a line break.")
    if len(updated) >= 1024 and key not in updated:
        raise ValueError("Export this project before changing more text")
    return dict(id=key, text=info["text"], widths=info["widths"], before=old,
                data=base64.b64encode(encoded).decode(), bytes=len(encoded))
