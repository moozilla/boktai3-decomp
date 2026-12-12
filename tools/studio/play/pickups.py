"""Typed reward rows for the live editor. All offsets come from the known directory."""
import base64
from functools import lru_cache


# Short labels for acquisition pages 1488+2*i and 1508+2*i.
_SERIES = {
    8: ("Solar Boy A", "Solar Boy B", "Otenko", "Sabata A", "Sabata B", "Trinity", "Carmilla",
        "Lita", "Zazie", "Smith", "Violet", "Kuro", "Kid", "Cheyenne", "Lady", "Coffin Shopkeeper",
        "Coach", "Ennio", "Marcello", "Luis", "Count", "Hresvelgr", "Nidhoggr", "Ratatosk", "???",
        "Rockman", "GariGari-kun"),
    10: ("Otenko", "Okenko", "Kagenko", "Oganku", "Doronbo", "Otante", "Luxana & Doomy", "Rockman",
         "Blues", "Colonel"),
}


def label(category, item):
    from .links import _items
    from gclsubset.usage import CATEGORIES
    kind = next((k for k, v in CATEGORIES.items() if v == category), "category " + str(category))
    row = _items().get((kind, item))
    if row:
        return row["en"].title() or row["jp"]
    title = kind.replace("_", " ").title()
    if category in _SERIES and 0 <= item < len(_SERIES[category]):
        return f"{title} · {_SERIES[category][item]}"
    if category == 0 and 246 <= item <= 250:
        return f"Random draw · {5450+250-item}"
    if category == 9:
        return f"{title} {item >> 8} / {item & 255}"
    return f"{title} {item}"


@lru_cache(maxsize=2)
def _choices(ordered):
    from gclsubset import rewards
    pairs = [(k, i) for k, n in ((0, 55), (1, 49), (2, 48)) for i in range(n)]
    if ordered:
        pairs.extend((k, i) for k, rows in _SERIES.items() for i in range(len(rows)))
        pairs.extend((0, i) for i in range(246, 251))
        pairs.extend(sorted({r[:2] for key in rewards.ids() for r in rewards._stock(key)[2]
                             if r[0] in (4, 5, 9)}))
    return [dict(category=k, item=i, label=label(k, i), kind=rewards.CATEGORIES[k]) for k, i in pairs]


def _named(row):
    if row is not None:
        row["label"] = label(row["category"], row["item"])
    return row


def inspect(data):
    from gclsubset import rewards
    key = data.get("id")
    if key is None:
        return dict(categories=rewards.CATEGORIES, tables=[
            dict(id=i, rows=len(rewards._stock(i)[2]), kind="ordered" if i in rewards._LISTS else "draw")
            for i in rewards.ids()])
    edits = data.get("rewards", [])
    result = rewards.describe(key, edits=edits)
    result["stockCallers"] = result.pop("sites")
    for row in result["rows"]:
        _named(row)
    if data.get("choices"):
        result["choices"] = _choices(result["kind"] == "ordered")
    if "start" in data or "count" in data:
        block = data.get("variables")
        if not isinstance(block, str) or len(block) != 2048:
            raise ValueError("The game variables are unavailable at this frame")
        preview = rewards.preview(key, data.get("start"), data.get("count"), bytes.fromhex(block),
                                  spawn_mode=data.get("spawnMode", 0), edits=edits)
        _named(preview["selected"])
        for row in preview["choices"]:
            _named(row)
        result["preview"] = preview
    return result


def compile_swap(data):
    """Ship one validated binary record, including the other edits on the same table."""
    from gclsubset import rewards, table_data
    edit = {k: data.get(k) for k in ("id", "row", "category", "item")}
    rewards._overrides([edit])
    key, row = edit["id"], edit["row"]
    active = rewards._overrides(data.get("rewards", []))
    before = _named(rewards._row(key, row, active))
    current = {k: before[k] for k in ("category", "item")}
    if "expect" in data and data["expect"] != current:
        raise ValueError("This reward changed. Read the table again.")
    if current == {k: edit[k] for k in current}:
        raise ValueError("The reward is unchanged")
    changes = [dict(id=k, row=r, category=c, item=i) for (k, r), (c, i) in active.items() if k == key and r != row]
    changes.append(edit)
    image, _ = rewards.rebuild(changes)
    span = table_data.extent(key)
    contents = image[span["start"]-0x08000000:span["end"]-0x08000000]
    after = _named(rewards._row(key, row, rewards._overrides(changes)))
    return dict(before=before, after=after,
                item=dict(id=key, rows=changes, data=base64.b64encode(contents).decode()))
