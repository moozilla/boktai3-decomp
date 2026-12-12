"""Cutscene director source and relocation. The director is separate from GCL.

A scene is a list of steps. Each step enqueues messages to named receiver
classes. The compiler reconstructs message packets and three levels of
pointers from this ordering alone. No saved addresses appear in source.
"""
from collections import Counter
import copy
import functools
import struct

from . import project as p
import cutscenes  # noqa: E402  (tools/assets on the shared path)

START = 0x08E615F0
INDEX = 0x08E8755C
END = 0x08E8791C
COUNT = (END-INDEX)//4
SHARED = 0x08E6290C  # gLinkPlayerDefaultActionState, eight bytes in scene 5
HEADER = struct.Struct("<HBBHBB")
KINDS = {k: v[0].lower().replace(" ", "_") for k, v in cutscenes.KINDS.items()}
KIND_IDS = {name: k for k, name in KINDS.items()}
COMMANDS = cutscenes.COMMANDS
OPCODES = {k: {v: i for i, v in entries.items()} for k, entries in COMMANDS.items()}
FIXED = {1: 0x4E69, 6: 0xFF40, 7: 0x730A, 8: 0xD3A9}

# Only name arguments read by the dispatcher. Additional s16 values are explicit
# in "args". An odd number of named parameters has one alignment halfword.
XYZ = ("x", "y", "z")
PARAMETERS = {
    (1, 1): ("frames",),
    (2, 1): XYZ, (2, 2): ("direction",), (2, 3): ("direction",),
    (2, 4): ("direction",), (2, 7): XYZ,
    (5, 1): ("direction",), (5, 3): ("direction",), (5, 4): XYZ, (5, 5): XYZ,
    (5, 64): XYZ,
    (6, 1): XYZ, (6, 2): (*XYZ, "frames"), (6, 3): ("frames",), (6, 5): ("frames",),
    (7, 0): (*XYZ, "radius", "duration", "count", "effect"),
    (7, 3): ("out", "speed", "red", "green", "blue", "backgrounds", "objects", "others"),
    (7, 5): ("out", "speed", "red", "green", "blue", "palette", "object"),
    (7, 6): ("frames", "strength"), (7, 8): ("level", "mask", "bright"),
    (8, 0): ("song",), (8, 1): ("song",), (8, 2): ("song",), (8, 6): ("song",),
    (11, 3): ("emitter_kind", "emitter_type"), (11, 4): ("attachment",),
    (12, 4): ("attachment",),
}


def _require(test, message):
    if not test:
        raise ValueError(message)


def _uint(n, bits):
    _require(type(n) is int and 0 <= n < 1 << bits, f"expected u{bits}, got {n!r}")
    return n


def _key(s):
    _require(isinstance(s, str) and s.startswith("0x"), "expected a hexadecimal receiver or binding")
    return _uint(int(s, 16), 16)


def _hex(n):
    return f"0x{n & 0xffff:04X}"


def _message(receiver, kind, trigger, unknown4, op, args):
    _require(kind in KINDS and trigger in (0, 1), "invalid receiver kind or trigger")
    item = dict(kind=KINDS[kind], command=COMMANDS.get(kind, {}).get(op, op))
    if FIXED.get(kind) != receiver:
        item["receiver"] = _hex(receiver)
    if trigger:
        item["advance"] = True
    if unknown4:
        item["unknown4"] = unknown4
    fields = PARAMETERS.get((kind, op), ())
    _require(len(args) >= len(fields), "short command")
    item.update(zip(fields, args))
    tail = args[len(fields):]
    if kind == 1 and op == 0:
        _require(2 <= len(tail) <= 9, "director run requires a binding and up to eight arguments")
        item["binding"] = _hex(tail[0])
        tail = tail[1:]
    if tail and not (len(fields) % 2 and tail == [0]):
        item["args"] = tail
    return item


def _pack_message(item):
    _require(isinstance(item, dict), "expected a message object")
    m = item.copy()
    name = m.pop("kind", None)
    _require(isinstance(name, str) and name in KIND_IDS, f"unknown receiver class {name}")
    kind = KIND_IDS[name]
    command = m.pop("command", None)
    op = OPCODES.get(kind, {}).get(command) if isinstance(command, str) else command
    _uint(op, 8)
    receiver = _key(m.pop("receiver")) if "receiver" in m else FIXED.get(kind)
    _require(receiver is not None, f"{name} requires a receiver")
    trigger = m.pop("advance", False)
    _require(type(trigger) is bool, "advance must be true or false")
    unknown4 = _uint(m.pop("unknown4", 0), 16)
    args = []
    for field in PARAMETERS.get((kind, op), ()):
        _require(field in m, f"{name}.{command} needs {field}")
        args.append(m.pop(field))
    if kind == 1 and op == 0:
        key = _key(m.pop("binding", None))
        args.append(key if key < 0x8000 else key - 0x10000)
    extra = m.pop("args", [])
    _require(isinstance(extra, list), "expected an argument list")
    if not extra and len(args) % 2:
        extra = [0]
    args.extend(extra)
    _require(not m, f"unknown message fields {', '.join(m)}")
    _require(len(args) <= 254 and len(args) % 2 == 0, "expected an even number of signed halfwords")
    _require(all(type(v) is int and -32768 <= v <= 32767 for v in args), "expected s16 arguments")
    if kind == 1 and op == 0:
        _require(len(args) <= 9, "director run exceeds eight script arguments")
    if kind == 1 and op == 1:
        _require(args[0] >= 0, "negative director delay")
    raw = HEADER.pack(receiver, kind, trigger, unknown4, op, len(args))
    return raw + struct.pack(f"<{len(args)}h", *args)


class _Reader:
    def __init__(self, data, base):
        self.data = data
        self.base = base
        self.spans = {}

    def at(self, address, size):
        start = address - self.base
        _require(not address % 4 and 0 <= start <= len(self.data)-size, f"bad director pointer {address:08X}")
        return start

    def word(self, address):
        return struct.unpack_from("<I", self.data, self.at(address, 4))[0]

    def claim(self, start, end):
        _require(start not in self.spans, f"duplicate director pointer {start:08X}")
        self.spans[start] = end

    def pointers(self, start):
        links = []
        at = start
        while ptr := self.word(at):
            links.append(ptr)
            at += 4
        self.claim(start, at+4)
        _require(links, "empty scene or step")
        return links

    def scene(self, scene_id):
        entry = self.word(INDEX+4*scene_id)
        steps, packets = [], []
        for step, address in enumerate(self.pointers(entry)):
            row = []
            for i, a in enumerate(self.pointers(address)):
                head = HEADER.unpack_from(self.data, self.at(a, HEADER.size))
                size = HEADER.size+2*head[-1]
                _require(not size % 4, "unaligned director message")
                pos = self.at(a, size)
                self.claim(a, a+size)
                args = list(struct.unpack_from(f"<{head[-1]}h", self.data, pos+HEADER.size))
                row.append(_message(*head[:-1], args))
                packets.append(dict(step=step, message=i, address=a, size=size))
            steps.append(row)
        return dict(id=scene_id, steps=steps), dict(address=entry, packets=packets)


def _decode(raw):
    _require(len(raw) == END-START, "unexpected director bank size")
    reader = _Reader(raw, START)
    scenes, index = zip(*(reader.scene(i) for i in range(COUNT)))
    cursor = START
    for start, end in sorted(reader.spans.items()):
        _require(start == cursor, f"director gap or overlap at {cursor:08X}")
        cursor = end
    _require(cursor == INDEX, "director data does not meet scene index")
    return list(scenes), list(index)


def decode(raw):
    """Recover editable scene objects without retaining sizes or pointer values."""
    return _decode(raw)[0]


def _links(offsets):
    return struct.pack(f"<{len(offsets)}I", *offsets)


def _link(scenes, base):
    """Lay out messages, then step lists, then scene lists, all in source order."""
    blob = bytearray()
    steps = []
    for scene in scenes:
        _require(isinstance(scene, dict) and set(scene) == {"id", "steps"}, "expected id and steps")
        _require(isinstance(scene["steps"], list) and 0 < len(scene["steps"]) <= 32767, "bad step count")
        lists = []
        for j, step in enumerate(scene["steps"]):
            _require(isinstance(step, list) and 0 < len(step) <= 65535, f"empty or oversized step {j}")
            queue, pointers = Counter(), []
            for i, item in enumerate(step):
                try:
                    data = _pack_message(item)
                except ValueError as exc:
                    raise ValueError(f"scene {scene['id']} step {j} message {i}: {exc}") from exc
                receiver, kind, *_ = HEADER.unpack_from(data)
                queue[receiver, kind] += 1
                _require(queue[receiver, kind] <= 4, f"step {j} exceeds the receiver's four-message queue")
                pointers.append(base+len(blob))
                blob.extend(data)
            lists.append(pointers)
        steps.append(lists)
    scene_ptrs = []
    for lists in steps:
        step_ptrs = []
        for ptrs in lists:
            step_ptrs.append(base+len(blob))
            blob.extend(_links([*ptrs, 0]))
        scene_ptrs.append(step_ptrs)
    index = []
    for ptrs in scene_ptrs:
        index.append(base+len(blob))
        blob.extend(_links([*ptrs, 0]))
    return bytes(blob), index


def encode(scenes):
    """Rebuild the complete fixed bank and index from scene source alone."""
    _require(len(scenes) == COUNT and all(r.get("id") == i for i, r in enumerate(scenes)),
             "expected all 240 cutscenes in order")
    blob, index = _link(scenes, START)
    _require(len(blob) == INDEX-START, "changed bank size, use rebuild to redirect edited scenes")
    return blob + _links(index)


def _id(scene_id):
    _require(type(scene_id) is int and 0 <= scene_id < COUNT, "expected a scene ID in 0..239")


def _packet_key(data):
    receiver, kind, _, _, op, n = HEADER.unpack_from(data)
    return receiver, kind, op, n


class _Bank:
    def __init__(self):
        bank = p._bank()
        raw = bank.rom[START-p.ROM:END-p.ROM]
        self.scenes, self.index = _decode(raw)
        _require(encode(self.scenes) == raw, "noncanonical scene bank")
        self.receivers, self.shapes = set(), set()
        self.bind(bank.records)
        for i, source in enumerate(self.scenes):
            for m in self.index[i]["packets"]:
                data = raw[m["address"]-START:m["address"]-START+m["size"]]
                receiver, kind, op, n = _packet_key(data)
                self.receivers.add((receiver, kind))
                self.shapes.add((kind, op, n))
        for scene in self.scenes:
            self.validate(scene)

    def bind(self, records):
        self.starts = [[] for _ in self.scenes]
        self.choices = [[] for _ in self.scenes]
        for pid, record in records.items():
            for start in record["starts"]:
                if start["scene"] is not None:
                    _id(start["scene"])
                    self.starts[start["scene"]].append(dict(proc=pid, name=record["name"], **start))
            for branch in record["choices"]:
                resume = records[branch["resume"]]
                for start in resume["starts"]:
                    if start["stepField"] == "r700:0x2b0:t1" and pid in resume["targets"]:
                        self.choices[start["scene"]].append(dict(proc=pid, **branch))

    def targets(self, i, key):
        targets = set()
        for start in self.starts[i]:
            for tag, pid in zip(start["ids"], start["scripts"]):
                if tag == key:
                    targets.add(pid)
                    break
        return sorted(targets)

    def validate(self, scene):
        i = scene["id"]
        for row in self.starts[i] + self.choices[i]:
            if row["step"] is not None:
                _require(0 <= row["step"] < len(scene["steps"]), f"scene {i} is missing entry step {row['step']}")
        old = self.scenes[i]["steps"]
        if self.choices[i]:
            _require(len(scene["steps"]) == len(old), f"scene {i} has scripted resume points, keep step count")
        short_fade = False
        for j, row in enumerate(scene["steps"]):
            gates = []
            for k, item in enumerate(row):
                path = f"scene {i} step {j} message {k}"
                data = _pack_message(item)
                receiver, kind, op, n = _packet_key(data)
                _require((receiver, kind) in self.receivers, f"{path}: unknown receiver for this kind")
                _require((kind, op, n) in self.shapes, f"{path}: unobserved command or argument count")
                # SceneCommands_Fade reads a ninth s16 even on the three
                # 8-argument fades in scene 126. It aliases the next receiver.
                _require(not short_fade or receiver == FIXED[1], f"{path}: short fade shares next receiver")
                short_fade = (kind, op, n) == (7, 3, 8)
                if item.get("advance"):
                    gates.append("trigger")
                if kind == 1 and op == 2:
                    gates.append("signal")
                if kind == 1 and op == 0:
                    targets = self.targets(i, _key(item["binding"]))
                    if self.starts[i]:
                        _require(targets, f"{path}: unbound script ID")
                    if 1665 in targets:
                        gates.append("stop")
            _require(len(gates) == 1, f"scene {i} step {j} needs exactly one trigger, signal or stop")
        _require(not short_fade, f"scene {i} cannot end on a short fade")


@functools.lru_cache(maxsize=1)
def _bank():
    return _Bank()


def describe(scene_id):
    """Source plus address, GCL binding and choice metadata. The source alone is editable."""
    _id(scene_id)
    bank = _bank()
    source = bank.scenes[scene_id]
    info = copy.deepcopy(bank.index[scene_id])
    for packet in info["packets"]:
        msg = source["steps"][packet["step"]][packet["message"]]
        if "binding" in msg:
            packet["targets"] = bank.targets(scene_id, _key(msg["binding"]))
    return dict(id=scene_id, source=copy.deepcopy(source), starts=copy.deepcopy(bank.starts[scene_id]),
                choices=copy.deepcopy(bank.choices[scene_id]), **info)


def summary():
    bank = _bank()
    steps = [step for scene in bank.scenes for step in scene["steps"]]
    messages = [m for step in steps for m in step]
    return dict(scenes=len(bank.scenes), steps=len(steps), messages=len(messages),
                namedCommands=sum(isinstance(m["command"], str) for m in messages),
                starts=sum(map(len, bank.starts)), startedScenes=sum(map(bool, bank.starts)),
                resumedScenes=sum(map(bool, bank.choices)), choices=sum(map(len, bank.choices)),
                bytes=END-START)


def rebuild(edits, rom=None, *, layout="auto", free_start=p.FREE, script_report=None):
    """Replace fitting messages in place or redirect complete scenes to new space.

    The optional caller image may already contain script or other edits but must
    have the stock scene bank. Use a fresh aligned free_start after prior patches.
    """
    _require(isinstance(edits, dict), "expected a mapping from scene IDs to source")
    _require(layout in ("auto", "inline", "redirect"), "expected auto, inline or redirect")
    _require(type(free_start) is int and p.FREE <= free_start <= p.LIMIT and not free_start % 4,
             "expected a word-aligned free tail address")
    bank = _bank()
    if script_report:
        bank = copy.copy(bank)
        records = dict(p._bank().records)
        records.update((r["id"], r) for r in script_report["changes"])
        bank.bind(records)
        if free_start == p.FREE:
            free_start = (script_report["freeStart"]+script_report["freeUsed"]+3) & ~3
    _require(free_start <= p.LIMIT, "no space after GCL")
    original = p._bank().rom
    if rom is None:
        rom = original
    _require(isinstance(rom, (bytes, bytearray)) and len(rom) == len(original) and rom[0xac:0xb0] == b"U33J",
             "expected a 16 MiB U33J image")
    _require(rom[START-p.ROM:END-p.ROM] == original[START-p.ROM:END-p.ROM], "conflicting director edits")
    out = bytearray(rom)
    free, ranges, changes = free_start, [], []

    def write(address, data, what):
        end = address+len(data)
        _require(end <= p.LIMIT, f"{what} exceeds free space")
        if address >= p.FREE:
            _require(not any(rom[address-p.ROM:end-p.ROM]), f"{what} overlaps occupied space")
        out[address-p.ROM:end-p.ROM] = data
        ranges.append(dict(start=address, end=end, what=what))

    for i, source in edits.items():
        _id(i)
        _require(isinstance(source, dict) and type(source.get("id")) is int and source["id"] == i,
                 f"expected source for scene {i}")
        blob, pointers = _link([source], free)
        bank.validate(source)
        inline = []
        old = bank.scenes[i]
        can_fit = (layout != "redirect" and list(map(len, source["steps"])) == list(map(len, old["steps"])))
        if can_fit:
            for packet in bank.index[i]["packets"]:
                j, k, address = packet["step"], packet["message"], packet["address"]
                data = _pack_message(source["steps"][j][k])
                if len(data) != packet["size"]:
                    can_fit = False
                    break
                if original[address-p.ROM:address-p.ROM+len(data)] != data:
                    if address < SHARED+8 and SHARED < address+len(data):
                        can_fit = False
                        break
                    inline.append((address, data, f"scene {i} step {j} message {k}"))
        if can_fit:
            for change in inline:
                write(*change)
        else:
            _require(layout != "inline", f"scene {i} needs relocation (shape or shared data)")
            write(free, blob, f"scene {i}")
            write(INDEX+4*i, _links(pointers), f"scene {i} index")
            free += len(blob)
        recovered, info = _Reader(out, p.ROM).scene(i)
        _require(_link([recovered], free) == _link([source], free), f"scene {i} failed readback")
        changes.append(dict(id=i, layout="inline" if can_fit else "redirect", **info))
    a = SHARED-p.ROM
    _require(out[a:a+8] == original[a:a+8], "modified link player defaults")
    ranges.sort(key=lambda r: INDEX <= r["start"] < END)
    return bytes(out), dict(freeStart=free_start, freeUsed=free-free_start, ranges=ranges, changes=changes)
