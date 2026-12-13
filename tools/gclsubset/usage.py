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

from . import missions, project as p, rewards, rooms


CATEGORIES = {name: category for category, name in rewards.CATEGORIES.items()}
CATEGORIES["bike_course"] = 11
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


@lru_cache(maxsize=1)
def _mission_data():
    info = missions.describe()
    address = next(s["start"] for s in info["spans"] if s["id"] == 1568)
    return info["source"], address


def _mission_links(raw, fields, overrides):
    # 1248 indexes 25 halfwords per record. The first three columns
    # contain repeat category, repeat item and first-claim pickup flag.
    source, address = _mission_data()
    record = raw["record"]
    dungeon, mode = missions.DUNGEONS[record//3], missions.MODES[record % 3]
    site = dict(raw, table=1568, dungeon=dungeon, mission=mode)
    yield dict(site, kind="field", storage=fields["mission_reward_rank"], index=record, dynamic=False)
    repeat = 231 + record
    yield from _expand(dict(site, kind="pickup", mode=2, index=repeat), fields, overrides)
    for j, rank in enumerate(missions.RANKS):
        entry = source[dungeon][mode][rank]
        pos = address + (25*record + j)*2
        for kind, delta in (("first", 30), ("standard", 0)):
            value = entry[kind]
            if value is None:
                continue
            role = "mission_first" if kind == "first" else "mission_repeat"
            flag = value.get("flag", repeat)
            if kind == "first":
                yield from _expand(dict(site, kind="pickup", role=role, mode=2, index=flag,
                                        rank=int(rank)), fields, overrides)
            yield dict(site, kind="item", role=role, rank=int(rank), flag=flag, category=value["category"],
                       item=value["item"], categoryAddress=pos+delta, itemAddress=pos+delta+10)



def _table_links(raw, fields, overrides):
    if not rewards._valid_site(raw):
        return
    key = raw["table"]
    for index in range(raw["start"], raw["start"]+raw["count"]):
        row = rewards._row(key, index, overrides)
        flag = row.get("flag", raw["flag"])
        site = dict(raw, row=index, rowAddress=row["address"], flag=flag,
                    rolled=raw["via"] == 1128, rewardEdited=(key, index) in overrides)
        # "count" on a field describes consecutive writes to its array.
        # A slice of reward rows need not have consecutive pickup flags.
        site["rowCount"] = site.pop("count")
        site["rowStart"] = site.pop("start")
        if flag is not None and 0 <= flag < 246:
            yield from _expand(dict(site, kind="pickup", mode=2, index=flag), fields, overrides)
        if raw["via"] == 1130:
            continue
        category, item = row["category"], row["item"]
        if "pool" in row:
            pool = row["pool"]
            for n in range(rewards._POOLS[pool]):
                choice = rewards._row(pool, n, overrides)
                yield dict(site, kind="item", role="draw", rolled=True, pool=pool, poolRow=n,
                           poolAddress=choice["address"], category=choice["category"], item=choice["item"],
                           rewardEdited=site["rewardEdited"] or (pool, n) in overrides)
        else:
            yield dict(site, kind="item", role="draw" if site["rolled"] else "table_item",
                       category=category, item=item)
            if category in (8, 10):
                book = "photo" if category == 8 else "doll"
                yield dict(site, kind="field", role="place_"+book, storage=fields[book+"_mask"],
                           bit=item, index=None, dynamic=False)


def _expand(raw, fields, overrides):
    if raw["kind"] == "mission":
        yield from _mission_links(raw, fields, overrides)
        return
    if raw["kind"] == "reward":
        yield from _table_links(raw, fields, overrides)
        return
    if raw["kind"] == "pickup":
        names = _PICKUP[raw["mode"]]
        # The lap bit is always reset separately by 550.
        if raw["role"] == "carry_if_collected":
            names = names[:2]
        for name in names:
            ref = dict(raw, storage=fields[name], kind="field", dynamic=False)
            del ref["mode"]
            yield ref
    else:
        yield raw


class _Index:
    def __init__(self, changes=(), text_count=None, reward_edits=()):
        overrides = dict(reward_edits)
        self.bank = p._bank()
        rows, self.roots, self.owners = rooms._stock()
        self.records = self.bank.records
        self.changed = {pid for pid, *_ in changes}
        self.text_count = self.bank.text_count if text_count is None else text_count
        if changes:
            units = [dict(id=pid, source=source, references=True) for pid, _, _, source in changes]
            updates = rooms._index(units, self.bank)
            rows = {**rows, **updates}
            self.records = self.records.copy()
            self.roots = self.roots.copy()
            for pid, address, size, source in changes:
                p._check(rows[pid]["size"] == size, "live script size changed")
                prev = self.records.get(pid, {"name": f"proc_{pid}"})
                self.records[pid] = dict(prev, source=source, address=address)
                if rows[pid]["room"]:
                    self.roots.add(pid)
                else:
                    self.roots.discard(pid)
            self.owners = rooms._owners(rows, self.roots)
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
            record = self.records[pid]
            # A stored callback can belong to a single room even before
            # its role is known. Retain all owners for a shared callback.
            # A private helper may have moved between scenes. Only the stage
            # identities of stock room entry points are stable across edits.
            self.stages[pid] = (record.get("stageIds") if not changes or pid in self.roots else None) or sorted({
                n for scene in self.owners.get(pid, ()) for n in self.records[scene].get("stageIds", ())})
            self.lines[pid] = record["source"].split("\n")
            offsets = None if pid in self.changed else {q["offset"] for q in record["packets"]}
            for raw in row["references"]:
                # 1132's five dispatch arms are resolved at each actual
                # table row. Giving them all its owners would make every
                # dungeon appear to drop every random item.
                if pid == 1132 and raw["kind"] == "reward" and raw["via"] == 1128:
                    continue
                p._check(offsets is None or raw["offset"] in offsets, f"proc {pid} reference outside the packet map")
                for ref in _expand(raw, self.aliases, overrides):
                    self.by_pid[pid].append(ref)
                    self.by_key[_identity(ref)].append((pid, ref))

    def field_name(self, storage, pid):
        if storage not in self.descriptors:
            return None
        entry = self.descriptors[storage]
        if not entry.get("contexts"):
            return entry["name"]
        return next((v["name"] for v in entry["contexts"] if pid in v["procedures"]), None)

    def row(self, pid, ref):
        record = self.records[pid]
        out = dict(ref, id=pid, name=record["name"], source=self.lines[pid][ref["line"]-1],
                   address=record["address"]+ref["offset"], scenes=list(self.owners.get(pid, ())),
                   stageIds=list(self.stages[pid]))
        if pid in self.changed:
            out["edited"] = True
        if ref["kind"] == "field":
            out["field"] = self.field_name(ref["storage"], pid)
        return out

    def uses(self, key, scene=None):
        return [self.row(pid, ref) for pid, ref in self.by_key.get(key, ())
                if scene is None or scene in self.owners.get(pid, ())]

    def check_pid(self, pid):
        p._id(pid, self.bank, new=type(pid) is int and pid in self.changed)

    def references(self, pid):
        """Operand and call links in source order. A pid of 0 selects main."""
        self.check_pid(pid)
        return [self.row(pid, ref) for ref in self.by_pid.get(pid, ())]

    def field(self, name_or_storage, index=None, *, pid=None):
        """By storage or name. A scoped name finds its own uses only.

        A raw storage string without pid shows *all* aliases of those bytes.
        With pid, bind it as it appears in that procedure. A pid need not be
        the sole user of the alias. For arrays, omit index to see all subscripts.
        """
        p._check(isinstance(name_or_storage, str), "expected a field name or storage descriptor")
        name = name_or_storage.removeprefix("$")
        storage = self.aliases.get(name, name)
        p._check(storage in self.descriptors, "unknown GCL field")
        d = self.descriptors[storage]
        alias = name if name in self.aliases else d["name"]
        if pid is not None:
            self.check_pid(pid)
            local = self.field_name(storage, pid)
            p._check(alias is None or alias == local, "field name outside its procedure scope")
            alias = local
        count = d["count"]
        p._check(index is None or (type(index) is int and "(" in storage and index >= 0 and
                                   (count is None or index < count)), "field index outside its array")
        uses, dynamic = [], []
        for caller, ref in self.by_key.get(("field", storage), ()):
            if alias in self.alias_scopes and caller not in self.alias_scopes[alias]:
                continue
            if index is None or ref["index"] == index:
                uses.append(self.row(caller, ref))
            elif ref["dynamic"]:
                dynamic.append(self.row(caller, ref))
            elif ref.get("count") and ref["index"] is not None and ref["index"] < index < ref["index"] + ref["count"]:
                uses.append(dict(self.row(caller, ref), matchedIndex=index))
        return dict(kind="field", storage=storage, field=alias, index=index, uses=uses, dynamicUses=dynamic)

    def procedure(self, pid):
        """Calls, loads and stored procedure references to a call ID."""
        self.check_pid(pid)
        return dict(kind="procedure", target=pid, uses=self.uses(("procedure", pid)))

    def text(self, text):
        """Literal text IDs. Dynamic offsets into a message table remain unresolved."""
        p._check(type(text) is int and 0 <= text < self.text_count, "text ID outside the bank")
        return dict(kind="text", text=text, uses=self.uses(("text", text)))

    def actor(self, key, *, scene=None):
        """Named instance uses. Keys can be reused in different rooms."""
        p._check(type(key) is int and 0 <= key <= 0xffff, "expected a 16-bit instance key")
        p._check(scene is None or (type(scene) is int and scene in self.roots), "expected a room ID")
        return dict(kind="actor", key=key, scene=scene, uses=self.uses(("actor", key), scene))

    def native(self, key):
        """Native command, character factory and trap filter uses by registry key."""
        p._check(type(key) is int and 0 <= key <= 0xffff, "expected a 16-bit native key")
        return dict(kind="native", key=key, uses=self.uses(("native", key)))

    def item(self, category, item):
        """Item ID from a literal operand or a resolved table row.

        Table links retain their row address and pickup flag. A draw is a
        possible outcome of 1128, never a guaranteed award. The category 6
        special rewards also link to their collection IDs through 1122.
        """
        if isinstance(category, str):
            category = CATEGORIES.get(category)
        p._check(type(category) is int and category >= 0, "unknown item category")
        p._check(type(item) is int and item >= 0, "expected a nonnegative item ID")
        return dict(kind="item", category=category, item=item, uses=self.uses(("item", category, item)))


@lru_cache(maxsize=1)
def _index():
    return _Index()


@lru_cache(maxsize=1)
def _edited(changes, text_count, reward_edits):
    return _Index(changes, text_count, reward_edits)


def view(edits=(), *, text_count=None, reward_edits=()):
    """Look up links in the scripts currently installed by a live editor.

    Each edit has id, source, address and size from the live linker. Source
    lines, addresses and room ownership follow replacements. The contracts
    behind inferred fields and stock stage keys still describe the original.
    Optional reward_edits use rewards.rebuild's schema. rowAddress always
    identifies the record in the original table, even after a redirect.
    """
    bank = p._bank()
    p._check(text_count is None or (type(text_count) is int and bank.text_count <= text_count <= 65536),
             "invalid live string count")
    changes = []
    seen = set()
    for e in edits:
        pid, address, size, source = e["id"], e["address"], e["size"], e["source"]
        p._id(pid, bank, new=True)
        p._check(pid > 1 and pid not in seen and type(address) is int and type(size) is int and
                 0 < size < 65536 and p.FREE <= address <= p.LIMIT-size and address % 4 == 0 and
                 isinstance(source, str) and 0 < len(source) <= p.MAX_SOURCE, "invalid live script")
        seen.add(pid)
        changes.append((pid, address, size, source))
    overrides = rewards._overrides(reward_edits)
    if not changes and not overrides and text_count in (None, bank.text_count):
        return _index()
    return _edited(tuple(sorted(changes)), text_count, tuple(sorted(overrides.items())))


def references(pid):
    return _index().references(pid)


def field(name_or_storage, index=None, *, pid=None):
    return _index().field(name_or_storage, index, pid=pid)


def procedure(pid):
    return _index().procedure(pid)


def text(text):
    return _index().text(text)


def actor(key, *, scene=None):
    return _index().actor(key, scene=scene)


def native(key):
    return _index().native(key)


def item(category, item):
    return _index().item(category, item)
