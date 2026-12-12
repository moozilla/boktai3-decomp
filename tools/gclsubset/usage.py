"""Line-level uses in the original U33J GCL bank.

Use references(pid) to find links on a line, then field(storage, index),
procedure(target), text(text), actor(key), native(key) or item(category, item)
to find other occurrences. All results are JSON-ready. A row's address is the
statement packet, even when an operand is on a subsequent source line. Both
line and column start at 1. Scene ownership includes stored procedure references
and inactive branches. It expresses possible reachability, not observed execution.

Identity is typed. A native key is not an instance, a string number is not a
procedure, and an unresolved subscript is not a reference to element zero.
For a specific index, dynamicUses lists possible uses separately. 'via' marks
links inferred from a reviewed helper contract, never a direct access. This
does not emulate the VM or infer values of dynamic operands.
"""
from collections import defaultdict
from functools import lru_cache

from . import project as p, rooms


CATEGORIES = {"item": 0, "sword": 1, "accessory": 2}
# 1120, 1122 set or test the first two bits. The lap bit is set in 1122.
# 1125, 1126 read all corresponding bits, sometimes in different branches.
_PICKUP = {
    1: ("temporary_item_placed", "temporary_item_collected"),
    2: ("item_placed", "item_collected", "item_collected_this_lap"),
}


def _identity(row):
    kind = row["kind"]
    if kind == "item":
        return kind, row["category"], row["item"]
    return kind, row[{"field": "storage", "procedure": "target", "text": "text"}.get(kind, "key")]


def _expand(raw, fields):
    if raw["kind"] == "pickup":
        for name in _PICKUP[raw["mode"]]:
            ref = dict(raw, storage=fields[name], kind="field", dynamic=False)
            del ref["mode"]
            yield ref
    else:
        yield raw


class _Index:
    def __init__(self):
        self.bank = p._bank()
        rows, self.roots, self.owners = rooms._stock()
        self.descriptors = {d["storage"]: d for d in p.fields()}
        self.aliases = {}
        self.alias_scopes = {}
        for storage, field in self.descriptors.items():
            if field["name"]:
                self.aliases[field["name"]] = storage
            for entry in field.get("contexts", ()):
                alias = entry["name"]
                self.aliases[alias] = storage
                self.alias_scopes[alias] = set(entry["procedures"])

        self.stages = {}
        self.lines = {}
        self.by_key = defaultdict(list)
        self.by_pid = defaultdict(list)
        for pid, row in sorted(rows.items()):
            record = self.bank.records[pid]
            # A stored callback can belong to a single room even before
            # its role is known. Retain all owners for a shared callback.
            self.stages[pid] = record.get("stageIds") or sorted({
                n for scene in self.owners.get(pid, ()) for n in self.bank.records[scene].get("stageIds", ())})
            self.lines[pid] = record["source"].split("\n")
            offsets = {q["offset"] for q in record["packets"]}
            for raw in row["references"]:
                p._check(raw["offset"] in offsets, f"proc {pid} reference outside the packet map")
                for ref in _expand(raw, self.aliases):
                    self.by_pid[pid].append(ref)
                    self.by_key[_identity(ref)].append((pid, ref))

    def field_name(self, storage, pid):
        entry = self.descriptors[storage]
        if not entry.get("contexts"):
            return entry["name"]
        return next((v["name"] for v in entry["contexts"] if pid in v["procedures"]), None)

    def row(self, pid, ref):
        record = self.bank.records[pid]
        out = dict(ref, id=pid, name=record["name"], source=self.lines[pid][ref["line"]-1],
                   address=record["address"]+ref["offset"], scenes=list(self.owners.get(pid, ())),
                   stageIds=list(self.stages[pid]))
        if ref["kind"] == "field":
            out["field"] = self.field_name(ref["storage"], pid)
        return out

    def uses(self, key, scene=None):
        return [self.row(pid, ref) for pid, ref in self.by_key.get(key, ())
                if scene is None or scene in self.owners.get(pid, ())]


@lru_cache(maxsize=1)
def _index():
    return _Index()


def references(pid):
    """Operand and call links in source order. A pid of 0 selects main."""
    p._id(pid, p._bank())
    index = _index()
    return [index.row(pid, ref) for ref in index.by_pid.get(pid, ())]


def field(name_or_storage, index=None, *, pid=None):
    """By storage or name. A scoped name finds its own uses only.

    A raw storage string without pid shows *all* aliases of those bytes.
    With pid, bind it as it appears in that procedure. A pid need not be
    the sole user of the alias. For arrays, omit index to see all subscripts.
    """
    db = _index()
    p._check(isinstance(name_or_storage, str), "expected a field name or storage descriptor")
    name = name_or_storage.removeprefix("$")
    storage = db.aliases.get(name, name)
    p._check(storage in db.descriptors, "unknown GCL field")
    d = db.descriptors[storage]
    alias = name if name in db.aliases else d["name"]
    if pid is not None:
        p._id(pid, db.bank)
        local = db.field_name(storage, pid)
        p._check(alias is None or alias == local, "field name outside its procedure scope")
        alias = local
    count = d["count"]
    p._check(index is None or (type(index) is int and "(" in storage and index >= 0 and
                               (count is None or index < count)), "field index outside its array")
    uses, dynamic = [], []
    for caller, ref in db.by_key.get(("field", storage), ()):
        if alias in db.alias_scopes and caller not in db.alias_scopes[alias]:
            continue
        if index is None or ref["index"] == index:
            uses.append(db.row(caller, ref))
        elif ref["dynamic"]:
            dynamic.append(db.row(caller, ref))
        elif ref.get("count") and ref["index"] is not None and ref["index"] < index < ref["index"] + ref["count"]:
            uses.append(dict(db.row(caller, ref), matchedIndex=index))
    return dict(kind="field", storage=storage, field=alias, index=index, uses=uses, dynamicUses=dynamic)


def procedure(pid):
    """Calls, loads and stored procedure references to a call ID."""
    p._id(pid, p._bank())
    return dict(kind="procedure", target=pid, uses=_index().uses(("procedure", pid)))


def text(text):
    """Literal text IDs. Dynamic offsets into a message table remain unresolved."""
    p._check(type(text) is int and 0 <= text < p._bank().text_count, "text ID outside the bank")
    return dict(kind="text", text=text, uses=_index().uses(("text", text)))


def actor(key, *, scene=None):
    """Named instance uses. Keys can be reused in different rooms."""
    p._check(type(key) is int and 0 <= key <= 0xffff, "expected a 16-bit instance key")
    db = _index()
    p._check(scene is None or (type(scene) is int and scene in db.roots), "expected a room ID")
    return dict(kind="actor", key=key, scene=scene, uses=db.uses(("actor", key), scene))


def native(key):
    """Native command, character factory and trap filter uses by registry key."""
    p._check(type(key) is int and 0 <= key <= 0xffff, "expected a 16-bit native key")
    return dict(kind="native", key=key, uses=_index().uses(("native", key)))


def item(category, item):
    """Literal category and integer item ID. Atlas category spellings also work.

    Numeric categories beyond 2 are the literal script category, before the
    reward-type dispatch in 1122. Random tables and calculated IDs are excluded.
    """
    if isinstance(category, str):
        category = CATEGORIES.get(category)
    p._check(type(category) is int and category >= 0, "unknown item category")
    p._check(type(item) is int and item >= 0, "expected a nonnegative item ID")
    return dict(kind="item", category=category, item=item, uses=_index().uses(("item", category, item)))
