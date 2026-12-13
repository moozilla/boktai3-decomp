"""Editable GCL for U33J. IDs are one-based call IDs, zero selects main.

describe(id) returns source, binding evidence and statement locations.
locate(rom_address) maps a VM packet or operand back to the innermost statement.
rebuild({id: source}, rom=None) compiles a fresh bank and returns (bytes, report).
All ranges are half-open cartridge addresses. Nothing is written by these APIs.
"""
import base64
import bisect
import copy
import hashlib
import json
import os
import re
from pathlib import Path
import struct
import subprocess
import threading

from . import names, structure

gcx = names.gcx
import romlib  # noqa: E402  (gcx imports the shared tools path)

ROOT = names.ROOT
ROM = gcx.ROM_BASE
DIRECTORY = gcx.IMAGE + 4
TEXT = 0x08D6B1E4  # text_bank owns the GCX section offsets as well as text
TEXT_END = 0x08DD6B96
CODE = 0x08DD6B9C  # size, procedures, main size, main
END = 0x08E5FA6C   # immediately followed by the first equipment record
FREE = 0x08E88144
LIMIT = 0x09000000
MAX_SOURCE = 128 * 1024


def _check(ok, message):
    if not ok:
        raise ValueError(message)


def _read(rom, address):
    return struct.unpack_from("<I", rom, address - ROM)[0]


def _compile(units, slots, symbols, details=None, placement=None):
    request = dict(units=units, slots=slots, symbols=symbols, details=details, placement=placement)
    try:
        result = subprocess.run(["node", str(Path(__file__).with_name("bridge.js"))],
                                input=json.dumps(request, ensure_ascii=False).encode("utf-8"),
                                capture_output=True, cwd=ROOT, timeout=45)
    except FileNotFoundError as exc:
        raise ValueError("The GCL compiler needs Node with EUC-JP support") from exc
    except subprocess.TimeoutExpired as exc:
        raise ValueError("GCL compilation exceeded 45 seconds") from exc
    _check(result.returncode == 0, result.stderr.decode("utf-8", "replace").strip() or "GCL compiler failed")
    data = json.loads(result.stdout)
    return (base64.b64decode(data["directory"]), base64.b64decode(data["code"]),
            {row["id"]: row for row in data["records"]})


def _validate(records, defined, text_count, symbols):
    for pid, row in records.items():
        for target in row["targets"]:
            _check(target in defined and target != 0, f"proc {pid}: undefined procedure {target}")
        for target in row["texts"]:
            _check(0 <= target < text_count, f"proc {pid}: text {target} outside 0..{text_count-1}")
        # Trap selectors can be arbitrary instance IDs, including wildcard hashes.
        for p in row["packets"]:
            if p["kind"] in ("chara", "command") and "key" in p:
                _check(p["key"] in symbols["registry"],
                       f"proc {pid} line {p['line']}: unknown registry key {p['key']:04X}")


def _annotate(record, address, symbols):
    pid = record["id"]
    row = symbols["procs"].get(pid, {})
    record.update(address=address, slot=pid-1 if pid else None,
                  name=(row.get("name") or f"proc_{pid}") if pid else "main",
                  confidence=row.get("confidence"), evidence=row.get("evidence"),
                  frameEvidence=row.get("frameEvidence", {}))
    for packet in record["packets"]:
        packet["address"] = address + packet["offset"]
        for arg in packet["arguments"]:
            arg["operandAddress"] = address + arg["offset"]


def _read_base():
    path = Path(os.environ.get("BOKTAI3_ROM", ROOT / "baserom.gba"))
    try:
        rom = path.read_bytes()
    except OSError as exc:
        raise ValueError("Supply your U33J ROM as baserom.gba") from exc
    _check(hashlib.sha1(rom).hexdigest() == romlib.BASEROM_SHA1, "GCL needs the original U33J image")
    return rom


class _Bank:
    def __init__(self):
        self.rom = rom = _read_base()
        image = gcx.Image(rom)
        self.symbols = names.bindings()
        _check(image.base + ROM == TEXT and image.body + ROM == CODE + 4, "unexpected section layout")
        meta = structure.inspect(rom, gcx.IMAGE-ROM, image.base)
        _check(meta["textEnd"]+ROM == TEXT_END and meta["bodySizeAt"]+ROM == CODE,
               "unexpected GCX section boundaries")
        _check(structure.signature(structure.U33J_SIGNATURE_UTC) == rom[gcx.IMAGE-ROM:DIRECTORY-ROM],
               "save signature does not reassemble")
        self.text_count = (image.sections[2] - image.sections[1]) // 4
        self.slots = len(image.procs)
        self.main = image.body + image.body_size + 4 + ROM
        _check(self.main + _read(rom, self.main-4) == END, "unexpected main size")
        starts = sorted((image.proc_address(i) + ROM, i+1, word >> 24)
                        for i, word in enumerate(image.procs) if i == 0 or word)
        _check(starts[0] == (CODE+4, 1, 0), "expected procedure 1 at offset zero")
        starts.append((self.main, 0, 0))
        units = []
        for i, (address, pid, locals_) in enumerate(starts):
            payload, n = gcx.length(rom, address-ROM)
            end = (starts[i+1][0] if i+1 < len(starts) else END)
            if end == self.main:
                end -= 4
            _check(payload+n+ROM == end, f"proc {pid}: packet gap or overlapping directory entries")
            units.append(dict(id=pid, locals=locals_,
                              code=base64.b64encode(rom[address-ROM:end-ROM]).decode("ascii")))
        from . import rooms, stage_ids
        flow = rooms._index(units, self)
        self.stage_index, stage_info = stage_ids.resolve(
            rom, image, flow, self.symbols["procs"], rooms.KINDS)
        directory, code, records = _compile(units, self.slots, self.symbols)
        _check(directory == rom[DIRECTORY-ROM:TEXT-ROM], "directory does not reassemble")
        _check(code == rom[CODE-ROM:END-ROM], "body and main do not reassemble")
        _validate(records, records, self.text_count, self.symbols)
        for pid, proc in self.symbols["procs"].items():
            if "spawnKey" in proc:
                _check(pid in records and proc["spawnKey"] in records[pid]["keys"] and
                       len(proc["locals"]) == records[pid]["locals"], f"wrong spawn bindings in proc {pid}")
        for key, field in self.symbols["fields"].items():
            for context in field.get("contexts", ()):
                for pid in context["procedures"]:
                    _check(pid in records and key in records[pid]["fields"],
                           f"unused field alias for {key} in proc {pid}")
        self.records = records
        self.addresses = tuple(a for a, _, _ in starts)
        self.order = tuple(pid for _, pid, _ in starts)
        for address, pid, _ in starts:
            _annotate(records[pid], address, self.symbols)
        for pid, info in stage_info.items():
            records[pid].update(info)
        for info in self.stage_index.values():
            for edge in info["arrivals"]:
                owner = records[edge["id"]]
                packet = next(q for q in owner["packets"] if q["offset"] == edge["offset"])
                _check(packet.get("target") == edge["target"], "invalid room arrival source map")
                edge.update(address=packet["address"], line=packet["line"])
        self.aliases = self.slots + 1 - len(records)
        self.records[1]["aliases"] = self.aliases


_bank_lock = threading.Lock()
_loaded_bank = None


def _bank():
    # Studio can request art and source in parallel on a cold start. A
    # memoized function alone lets both misses run the entire compiler.
    global _loaded_bank
    with _bank_lock:
        if _loaded_bank is None:
            _loaded_bank = _Bank()
        return _loaded_bank


def _id(pid, bank, new=False):
    _check(type(pid) is int and 0 <= pid <= bank.slots, f"expected a call ID in 0..{bank.slots}")
    if not new and pid not in bank.records:
        raise ValueError(f"ID {pid} has no procedure, its zero slot aliases ID 1")


def describe(pid):
    """JSON-compatible source, addresses, packet map and naming blockers of one procedure."""
    bank = _bank()
    _id(pid, bank)
    return copy.deepcopy(bank.records[pid])


def locate(address, report=None):
    """Find the innermost statement in stock ROM or a rebuild report.

    Resolves active directory entries. Abandoned bytes of a moved procedure
    have no active source. A new report is required after any further edits.
    """
    bank = _bank()
    _check(type(address) is int, "expected integer ROM address")
    edits = report["changes"] if report else ()
    record = None
    if report and report.get("order"):
        # The linked image is contiguous, but any earlier edit may have
        # displaced a procedure that the user did not change.
        order = report["order"]
        index = bisect.bisect_right(order, [address, bank.slots+1]) - 1
        if index < 0:
            return None
        start, pid = order[index]
        record = next((r for r in edits if r["id"] == pid), bank.records.get(pid))
    else:
        for edit in edits:
            if edit["address"] <= address < edit["address"] + edit["size"]:
                record = edit
                start = edit["address"]
                break
        if record is None:
            index = bisect.bisect_right(bank.addresses, address) - 1
            if index < 0:
                return None
            record = bank.records[bank.order[index]]
            if any(edit["id"] == record["id"] for edit in edits):
                return None
            start = record["address"]
    return _location(record, address, start)


def _location(record, address, start):
    offset = address - start
    if not 0 <= offset < record["size"]:
        return None
    packet = dict(kind="block", offset=0, size=record["size"], line=1, column=1)
    for p in record["packets"]:
        if p["offset"] > offset:
            break
        if p["offset"] + p["size"] > offset:
            packet = p
    args = [{**arg, "operandAddress": start + arg["offset"]} for arg in packet.get("arguments", [])]
    return {**packet, "arguments": args, "address": start + packet["offset"], "id": record["id"],
            "slot": record["slot"], "name": record["name"]}


def arguments(pid, address, source=None, *, base=None):
    """Editable integer literals of the innermost statement covering address.

    Pass the procedure's live block address as base after relocation. Offsets
    [start,end) slice the supplied source in UTF-16 code units, with line and
    column one-based. Index starts at zero within a call or option. Only direct
    literal arguments are eligible. Unmapped positions return an empty list.
    """
    bank = _bank()
    _id(pid, bank)
    record = bank.records[pid]
    start = record["address"] if base is None else base
    _check(type(address) is int and type(start) is int and ROM <= start < LIMIT,
           "expected integer ROM address and procedure base")
    if source is not None and source != record["source"]:
        _check(isinstance(source, str) and 0 < len(source) <= MAX_SOURCE,
               f"proc {pid}: expected 1..{MAX_SOURCE} source characters")
        _, _, records = _compile([dict(id=pid, source=source)], None, bank.symbols)
        record = records[pid]
        _annotate(record, start, bank.symbols)
    packet = _location(record, address, start)
    return packet["arguments"] if packet else []


def compile_redirect(pid, source, start):
    """Compile one replacement for a running game without relinking the bank."""
    _check(type(pid) is int, "expected a procedure ID")
    return compile_redirects({pid: source}, start)[0]


def compile_redirects(edits, start, *, allow_new=False, text_count=None, context=None, limit=LIMIT):
    """Compile a group of procedures in one pass, in request order.

    Calls go through stable IDs. Check the resulting project, including
    unmodified live procedures supplied as context. Only allocate space
    for the changed bodies. This lets an existing caller keep its address
    when its new callee changes, and catches a dangling call on removal.
    Export independently rebuilds the complete image and its directory.
    """
    bank = _bank()
    if text_count is None:
        text_count = bank.text_count
    if context is None:
        context = {}
    _check(type(text_count) is int and bank.text_count <= text_count <= 32768,
           "invalid live text count")
    _check(isinstance(edits, dict) and isinstance(context, dict) and not edits.keys() & context.keys()
           and 0 < len(edits) + len(context) <= 128, "choose 1 to 128 procedures")
    _check(type(limit) is int and type(start) is int and FREE <= start < limit <= LIMIT and not start % 4,
           "replacement must start at an aligned address in the ROM tail")
    units = []
    for pid, source in {**edits, **context}.items():
        _id(pid, bank, new=allow_new)
        _check(pid > 1, "redirect does not permit main or ID 1")
        _check(isinstance(source, str) and 0 < len(source) <= MAX_SOURCE,
               f"proc {pid}: expected 1..{MAX_SOURCE} source characters")
        units.append(dict(id=pid, source=source))
    _, _, records = _compile(units, None, bank.symbols)
    _validate(records, bank.records.keys() | records.keys(), text_count, bank.symbols)
    result = []
    for pid in edits:
        row = records[pid]
        _annotate(row, start, bank.symbols)
        offset = start - (CODE + 4)
        _check(0 < offset < 1 << 24, "invalid procedure offset")
        _check(0 < row["size"] <= 65535 and start + row["size"] <= limit, "replacement too large")
        _check(not any(bank.rom[start-ROM:start-ROM+row["size"]]), "occupied cartridge space")
        result.append(dict(id=pid, name=row["name"], address=start, size=row["size"],
                           oldSize=bank.records.get(pid, {}).get("size", 0), entry=(row["locals"] << 24) | offset,
                           data=row["data"], targets=row["targets"], packets=row["packets"], variables=_descriptors(bank, row["fields"], pid)))
        start = (start + row["size"] + 3) & ~3
    return result


def place_player(pid, address, x, z, source=None, *, base=None, changed=()):
    """Return revised source for ONE constant player entrance in its caller.

    After installation use the new block address plus result["offset"] for
    further edits. Supply the exact current source and its live base address
    along with the IDs of any modified procedures in changed. Refuses dynamic
    sites, shared helpers and unsafe contexts. Coordinates are signed words.
    No files or ROM bytes are modified here.
    """
    bank = _bank()
    _id(pid, bank)
    _check(pid and not 909 <= pid <= 933 and pid != 961, "select an entrance in its caller")
    _check(all(type(n) is int and -32768 <= n <= 32767 for n in (x, z)),
           "x and z must be signed 16-bit integers")
    record = bank.records[pid]
    start = record["address"] if base is None else base
    _check(type(address) is int and type(start) is int and ROM <= start <= address < LIMIT,
           "expected a cartridge address in the given procedure")
    changed = list(changed)
    _check(all(type(n) is int for n in changed), "expected changed procedure IDs")
    if source is None:
        _check(pid not in changed, "supply current source for an edited procedure")
        source = record["source"]
    _check(isinstance(source, str) and 0 < len(source) <= MAX_SOURCE,
           f"proc {pid}: expected 1..{MAX_SOURCE} source characters")
    helpers = {i: bank.records[i]["source"] for i in range(909, 926) if i in bank.records}
    edit = dict(offset=address-start, x=x, z=z, helpers=helpers, changed=changed)
    _, _, records = _compile([dict(id=pid, source=source)], None, bank.symbols, placement=edit)
    _validate(records, bank.records, bank.text_count, bank.symbols)
    row = records[pid]
    _check(len(row["source"]) <= MAX_SOURCE, "revised source too large")
    return dict(source=row["source"], **row["placement"])


def catalog():
    """The source declarations in physical order, without the large source and packet fields."""
    bank = _bank()
    return copy.deepcopy([{k: v for k, v in bank.records[pid].items() if k not in ("source", "packets")}
                          for pid in bank.order])


def fields(pid=None):
    """Storage bindings for live inspectors. Dereference pointer each time.

    Script_DecodeVariableValue selects a runtime base address. Reads use the
    width and sign in Script_ReadTypedVariable. Arrays of bits pack across
    bytes and all other arrays advance by width per index. Unknown variables
    have a descriptor but no name. A count of one also covers scalars.
    """
    bank = _bank()
    if pid is not None:
        _id(pid, bank)
        keys = bank.records[pid]["fields"]
    else:
        keys = sorted({k for row in bank.records.values() for k in row["fields"]})
    return _descriptors(bank, keys, pid)


def _descriptors(bank, keys, pid=None):
    pointers = {"gs": 0x02000710, "r700": 0x02000700, "r708": 0x02000708}
    types = {"1": ("word", 2, True), "2": ("byte", 1, False), "4": ("bit", 1, False),
             "6": ("key", 2, True), "9": ("int", 4, True)}
    out = []
    for key in keys:
        match = re.fullmatch(r"(gs|r700|r708):(0x[0-9a-f]+)(?:\.([0-7]))?:t([12469])(?:\((\d+|\?)\))?", key)
        _check(match, f"invalid variable descriptor {key}")
        region, offset, bit, type_id, count = match.groups()
        kind, width, signed = types[type_id]
        row = bank.symbols["fields"].get(key, {})
        contexts = row.get("contexts")
        if contexts:
            row = next((r for r in contexts if pid in r["procedures"]), {})
        out.append(dict(storage=key, name=row.get("name"), verified=bool(row.get("verified")),
                        evidence=row.get("evidence"), region=region, pointer=pointers[region],
                        offset=int(offset, 16), type=kind, width=width, signed=signed,
                        bit=int(bit) if bit is not None else None,
                        count=None if count == "?" else int(count or 1)))
        if pid is None and contexts:
            out[-1]["contexts"] = copy.deepcopy(contexts)
    return out


def read_field(ewram, field, index=0):
    """Return (live address, script value) for one binding in a 256 KiB snapshot."""
    _check(len(ewram) == 0x40000, "expected 256 KiB of EWRAM")
    _check(type(index) is int and field["count"] and 0 <= index < field["count"], "index out of bounds")
    base = 0x02000000
    pointer = struct.unpack_from("<I", ewram, field["pointer"]-base)[0]
    width, bit = field["width"], field["bit"]
    address = pointer + field["offset"] + ((bit+index)//8 if bit is not None else width*index)
    _check(base <= pointer <= address < address+width <= base+len(ewram), "inactive script region")
    offset = address-base
    value = int.from_bytes(ewram[offset:offset+width], "little", signed=field["signed"])
    if bit is not None:
        value = value >> ((bit+index) % 8) & 1
    return address, value


def summary():
    """Strict naming and exact source coverage use separate numerators."""
    bank = _bank()
    rows = bank.records.values()
    return dict(slots=bank.slots, aliases=bank.aliases, procedures=len(bank.order)-1,
                packets=sum(len(row["packets"]) for row in rows),
                named=sum(1 for row in rows if row["id"] and row["status"] == "matched"),
                main=bank.records[0]["status"], mainBytes=bank.records[0]["size"],
                codeBytes=sum(row["size"] for row in rows),
                matchedBytes=sum(row["size"] for row in rows if row["status"] == "matched"),
                linkedBytes=TEXT-gcx.IMAGE+8+len(structure.alignment(TEXT_END)),
                saveSignatureUtc=structure.U33J_SIGNATURE_UTC, preservedBytes=0, unknownBytes=4,
                totalBytes=TEXT-gcx.IMAGE+END-TEXT_END)


def _sources(edits, bank, allow_new, text_count):
    _check(isinstance(edits, dict), "edits must map integer call IDs to source")
    for pid, source in edits.items():
        _id(pid, bank, new=allow_new)
        _check(isinstance(source, str) and 0 < len(source) <= MAX_SOURCE,
               f"proc {pid}: expected 1..{MAX_SOURCE} source characters")
    _check(sum(map(len, edits.values())) < 16 << 20, "GCL edits exceed 16 MiB")
    additions = sorted(edits.keys() - bank.records.keys())
    order = bank.order[:-1] + tuple(additions) + (0,)
    units = [dict(id=pid, source=edits[pid] if pid in edits else bank.records[pid]["source"])
             for pid in order]
    directory, code, records = _compile(units, bank.slots, bank.symbols, list(edits))
    _validate(records, set(order), text_count, bank.symbols)
    return directory, code, records, additions


def _verify_image(rom, bank, records, directory, code):
    """Follow the same base calculations as Script_LoadScript and Script_GetProcedure."""
    image = gcx.Image(rom)
    body = 4
    main = struct.unpack_from("<I", code)[0] + 8
    _check(len(image.procs) == bank.slots and image.procs[0] == 0, "changed ID 1 aliases")
    for i, word in enumerate(image.procs):
        expected = struct.unpack_from("<I", directory, 4*i)[0]
        if not expected:
            _check(not word, f"slot {i} no longer aliases offset zero")
        if i == 0 or expected:
            pid = i+1
            row = records.get(pid) or bank.records[pid]
            offset = body + (expected & 0xffffff)
            a = image.proc_address(i)
            _check(a is not None and word >> 24 == expected >> 24 and
                   rom[a:a+row["size"]] == code[offset:offset+row["size"]],
                   f"linked procedure {pid} differs from compiled source")
    a = image.body + image.body_size
    _check(rom[a:a+len(code)-main+4] == code[main-4:], "linked main differs from compiled source")


def rebuild(edits, rom=None, *, layout="auto", allow_new=False, free_start=FREE, text_count=None,
            save_signature_utc=structure.U33J_SIGNATURE_UTC):
    """Compile all sources, then apply in memory. Return (image bytes, JSON report).

    'overlay' keeps the original body base and unrelated addresses, redirecting
    growing procedures into zero tail space. 'redirect' always appends edits,
    leaving old procedure bytes intact. 'linked' emits a contiguous bank,
    moving it as a whole if it grows. 'auto' prefers overlay unless main or the
    shared offset-zero block changes size. A caller ROM may differ outside
    the script sections. Set free_start to reserve a prefix of the ROM tail.
    For new dialogue IDs, pass text_count from dialogue.rebuild. The additional
    table and payload extents are checked against the supplied image.
    Changing save_signature_utc makes the main save incompatible with U33J.
    Keep the default unless intentionally starting a separate save series.
    """
    bank = _bank()
    _check(layout in ("auto", "linked", "overlay", "redirect"), "expected auto, linked, overlay or redirect")
    signature = structure.signature(save_signature_utc)
    if layout == "redirect":
        _check(save_signature_utc == structure.U33J_SIGNATURE_UTC, "redirect cannot change the save signature")
        _check(isinstance(edits, dict) and 0 not in edits and 1 not in edits,
               "redirect does not permit main or ID 1")
    _check(type(free_start) is int and FREE <= free_start <= LIMIT and not free_start % 4,
           "free_start must be a word-aligned ROM address in the free tail")
    if rom is None:
        rom = bank.rom
    _check(isinstance(rom, (bytes, bytearray)) and len(rom) == LIMIT-ROM and rom[0xac:0xb0] == b"U33J",
           "expected 16 MiB U33J image")
    if text_count is None:
        text_count = bank.text_count
    protected = ((gcx.IMAGE, TEXT+16), (TEXT_END, END))
    if type(text_count) is not int or text_count != bank.text_count:
        from . import dialogue
        dialogue._verify_table(rom, text_count, free_start)
        # Only the word for stringOffsets may move in this header.
        protected = ((gcx.IMAGE, TEXT+4), (TEXT+8, TEXT+16), (TEXT_END, END))
    for a, b in protected:
        _check(rom[a-ROM:b-ROM] == bank.rom[a-ROM:b-ROM], "conflicting script or section edits")
    directory, code, records, additions = _sources(edits, bank, allow_new, text_count)
    requires_link = any(pid in records and records[pid]["size"] != bank.records[pid]["size"]
                        for pid in (0, 1))
    if layout == "auto":
        layout = "linked" if requires_link else "overlay"
    out = bytearray(rom)
    ranges = []
    free = free_start

    def write(address, data, label):
        nonlocal free
        end = address + len(data)
        _check(ROM <= address < end <= LIMIT, f"{label} would overflow the image")
        if address >= FREE:
            _check(not any(rom[address-ROM:end-ROM]), f"{label} overlaps occupied free space at {address:08X}")
            free = max(free, end)
        if rom[address-ROM:end-ROM] != data:
            ranges.append(dict(start=address, end=end, what=label))
        out[address-ROM:end-ROM] = data

    write(gcx.IMAGE, signature, "save signature")
    write(TEXT_END, structure.alignment(TEXT_END), "text alignment")

    def compiled(pid):
        if not pid:
            return struct.unpack_from("<I", code)[0] + 8
        return 4 + (struct.unpack_from("<I", directory, 4*(pid-1))[0] & 0xffffff)

    if layout == "linked":
        start = CODE if len(code) <= END-CODE else free_start
        write(DIRECTORY, directory, "procedure directory")
        if start == free_start:
            # The word before the body is section three. Keep its contents and
            # position relative to the bank for Script_GetSectionThreeData.
            write(start, rom[CODE-4-ROM:CODE-ROM], "section three")
            write(TEXT+12, struct.pack("<I", start-TEXT), "section three offset")
            start += 4
            write(TEXT, struct.pack("<I", start-TEXT), "body offset")
        write(start, code, "procedure body and main")
        for pid, row in records.items():
            _annotate(row, start + compiled(pid), bank.symbols)
    else:
        _check(not requires_link, "changing the size of main or ID 1 requires linked layout")
        start = CODE
        for pid, row in records.items():
            old = bank.records.get(pid)
            fits = old and row["size"] <= old["size"] and layout != "redirect"
            address = old["address"] if fits else (free+3) & ~3
            if pid:
                offset = address - (CODE+4)
                _check(0 <= offset < 1 << 24, f"proc {pid} exceeds the 24-bit body offset")
                word = row["locals"] << 24 | offset
                write(DIRECTORY+4*(pid-1), struct.pack("<I", word), f"slot {pid-1}")
            pos = compiled(pid)
            write(address, code[pos:pos+row["size"]], f"proc {pid}" if pid else "main")
            _annotate(row, address, bank.symbols)

    _verify_image(out, bank, records, directory, code)
    changes = []
    for pid, row in records.items():
        old = bank.records.get(pid, {})
        changes.append(dict(id=pid, slot=row["slot"], name=row["name"], address=row["address"],
                            size=row["size"], oldAddress=old.get("address"), oldSize=old.get("size", 0),
                            sourceSha256=hashlib.sha256(row["source"].encode()).hexdigest(),
                            packets=row["packets"], starts=row["starts"], choices=row["choices"],
                            targets=row["targets"], fields=row["fields"],
                            descriptors=_descriptors(bank, row["fields"], pid)))
    # Install moved bodies before publishing the new pointers. A caller can
    # apply the returned ranges in order with the emulator paused.
    ranges.sort(key=lambda r: (layout == "redirect" and r["start"] < FREE, r["start"]))
    report = dict(layout=layout, body=start+4, freeStart=free_start, freeUsed=free-free_start, added=additions,
                  aliases=bank.aliases-len(additions), ranges=ranges,
                  changes=changes, saveSignatureUtc=save_signature_utc)
    if layout == "linked" and (ranges or additions):
        ids = bank.order[:-1] + tuple(additions) + (0,)
        report["order"] = [[start + compiled(pid), pid] for pid in ids]
    return bytes(out), report
