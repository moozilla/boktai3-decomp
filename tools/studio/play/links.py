"""Find script references in a paused game, including relocated procedures."""
from functools import lru_cache

from .rooms import table, _snapshot


@lru_cache(maxsize=1)
def _items():
    return {(r["category"], int(r["id"], 16)): r for r in table("data/items.csv")}


def _label(view, ref):
    from gclsubset.usage import CATEGORIES
    kind = ref["kind"]
    if kind == "field":
        name = ref.get("field") or ref["storage"]
        if ref.get("index") is not None:
            return f'{name}[{ref["index"]}]'
        return name + ("[?]" if ref.get("dynamic") else "")
    if kind == "item":
        category = next((k for k, v in CATEGORIES.items() if v == ref["category"]), None)
        row = _items().get((category, ref["item"]))
        if row:
            ref.update(icon=row["icon"], atlas=f'{category}/{ref["item"]:02X}')
            return row["en"].title() or row["jp"]
        return f'Category {ref["category"]} · item {ref["item"]}'
    if kind == "procedure":
        pid = ref["target"]
        return view.records.get(pid, {}).get("name") or f"Script {pid}"
    if kind == "text":
        return f'Line of text {ref["text"]}'
    return f'{kind.title()} {ref["key"]:04X}'


def lookup(data):
    from gclsubset import usage, dialogue
    edits = data.get("edits", [])
    _snapshot(edits)
    q = data["query"]
    if not isinstance(q, dict):
        raise ValueError("Choose a script link")
    first = q.get("first", 0)
    if type(first) is not int or not 0 <= first <= 1000000:
        raise ValueError("Invalid start index")
    added = data.get("added", 0)
    if type(added) is not int or not 0 <= added <= 4096:
        raise ValueError("Invalid additional text count")
    view = usage.view(edits, text_count=dialogue.FIRST + added if added else None)
    kind = q["kind"]
    if kind == "script":
        if "line" in q and (type(q["line"]) is not int or q["line"] < 1):
            raise ValueError("Line numbers start at one")
        rows = view.references(q["id"])
        if "line" in q:
            rows = [r for r in rows if r["line"] == q["line"]]
        response = dict(kind=kind, id=q["id"], uses=rows, label=view.records[q["id"]]["name"])
    elif kind == "procedure":
        response = view.procedure(q["id"])
    elif kind == "field":
        response = view.field(q["field"], q.get("index"), pid=q.get("id"))
    elif kind == "text":
        response = view.text(q["text"])
    elif kind == "item":
        response = view.item(q["category"], q["item"])
    elif kind == "actor":
        response = view.actor(q["key"], scene=q.get("scene"))
    elif kind == "native":
        response = view.native(q["key"])
    else:
        raise ValueError("Unknown kind of script link")
    if kind != "script":
        response["label"] = _label(view, response)
    uses, possible = response.pop("uses"), response.pop("dynamicUses", [])
    rows = possible if q.get("dynamic") else uses
    page = rows[first:first+50]
    for row in page:
        row["label"] = _label(view, row)
        if row.get("via") in view.changed:
            row["reviewHelper"] = True
    return dict(**response, total=len(uses), dynamicTotal=len(possible), results=page,
                first=first, dynamic=bool(q.get("dynamic")), edited=sorted(view.changed))
