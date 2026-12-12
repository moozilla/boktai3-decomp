"""New U33J dialogue pages and choices, using the game's narrow and wide glyphs.

Build course and other binary table edits first. Call rebuild once with all
text changes, then pass text_count and the next free address to project.rebuild.
The old directory remains usable until the new one is complete. All addresses
are cartridge addresses except the explicit live RAM pointer in the report.
"""
from functools import lru_cache
import re
import struct

from . import project as p, table_data
from datafmt import text_bank  # project installs the shared tools path

FIRST = table_data.COUNT  # 9,977 directory entries, including binary tables
MAX_COUNT = 1 << 15  # Script_ParseStringRef reads the ID as a signed halfword
END = "<PROC=0>\n<END>"
POINTER = p.TEXT + 4
LIVE_POINTER = 0x0200044C  # gScriptSectionBases.stringOffsets, cached at load
_INDEX, _DATA = table_data.INDEX, table_data.DATA
_TEXT = 1 << 31
_TAG = re.compile(r"<(/?)([A-Z]+)(?:=([A-Z_0-9]+))?>")
_STYLES = {"LABEL", "ALTER", "WEIGHT", "NONSEL", "UVMOJI"}
_SPEAKER = re.compile(r"[A-Z_]{1,16}")


@lru_cache(maxsize=1)
def _glyphs():
    return {c: glyph for glyph, c in text_bank.charmap().items()
            if len(c) == 1 and 0 <= glyph < 1537 and glyph & 255}


def _encode(text):
    """Checked, printable dialogue subset. No arbitrary bytes or table escapes."""
    p._check(isinstance(text, str) and 0 < len(text) <= 4096, "expected a nonempty text page")
    buf = bytearray()
    for c in text:
        if c == "\n" or " " <= c <= "~":
            buf.append(ord(c))
        else:
            g = _glyphs().get(c)
            p._check(g is not None, f"unavailable text glyph {c!r}")
            buf.extend((128 + (g >> 8), g & 255))
    return bytes(buf) + b"\0"


def _inspect(text):
    """Check tags against TextState_ProcessTag before handing them to the VM."""
    p._check(isinstance(text, str), "expected text")
    text = text.replace("\\n", "\n")
    data = _encode(text)
    styles, choices, procs, visible = [], [], [], []
    i = 0
    while i < len(text):
        if text[i] != "<":
            visible.append(text[i])
            i += 1
            continue
        tag = _TAG.match(text, i)
        p._check(tag is not None, f"invalid text tag at character {i}")
        closing, name, value = tag.groups()
        i = tag.end()
        if closing:
            p._check(not value and styles and styles[-1][0] == name, f"unexpected </{name}>")
            _, first = styles.pop()
            if name == "ALTER":
                label = "".join(visible[first:])
                p._check(label.strip() and "\n" not in label, "choice needs a single nonempty line")
                choices.append(label)
                p._check(len(choices) <= 16, "too many choices")
        elif name in _STYLES:
            p._check(not value or (name == "LABEL" and _SPEAKER.fullmatch(value)),
                     f"invalid {name} value")
            p._check(len(styles) < 7 and all(n != name for n, _ in styles), "invalid style nesting")
            styles.append((name, len(visible)))
        elif name == "END":
            p._check(not value and i == len(text) and not styles, "END must finish a page")
        elif name in ("PROC", "WAIT"):
            p._check(value and value.isdigit() and len(value) <= 3 and int(value) <= 255,
                     f"{name} requires a byte")
            if name == "PROC":
                procs.append(int(value))
                p._check(len(procs) <= 16, "too many PROC tags")
        elif name in ("NAME", "BIKE") and not value:
            visible.append(" " * 8)  # budget eight narrow cells for the inserted name
        else:
            raise ValueError(f"unsupported text tag {tag.group()}")
    p._check(not styles, "unclosed text tag")
    widths = [sum(1 if ord(c) < 128 else 2 for c in line)
              for line in "".join(visible).split("\n")]
    # The stock dialogue box is 28 tiles wide and six tiles (three rows)
    # high. A choice menu also reserves its outer columns for the cursor.
    p._check(len(widths) <= 3 and max(widths) <= (26 if choices else 28),
             f"page exceeds the message window (line widths {widths})")
    return data, dict(text=text, widths=widths, choices=choices, procs=procs, complete=text.endswith("<END>"))


def encode(text):
    """Return a checked page including its terminator and a layout description."""
    return _inspect(text)


def inspect(text):
    """Validate one page. Return normalized line breaks, widths and parsed choices."""
    return _inspect(text)[1]


class Book:
    """Allocate consecutive IDs for the pages read by MessageWindow_GetStringAtOffset."""

    def __init__(self):
        self.texts = {}

    def message(self, *pages):
        """Add one or more pages and a completion record. Return the first text ID."""
        p._check(pages, "a message needs at least one page")
        records = [inspect(page) for page in pages]
        p._check(all(not t["complete"] and not t["procs"] for t in records),
                 "message() adds its own PROC and END tags")
        p._check(not any(t["choices"] for t in records) or len(records) == 1,
                 "a choice must fit one page")
        first = FIRST + len(self.texts)
        p._check(first + len(pages) < MAX_COUNT, "out of string IDs")
        for i, record in enumerate(records):
            self.texts[first + i] = record["text"]
        self.texts[first + len(records)] = END
        return first

    def choice(self, prompt, *labels):
        """Lay out two or more options inside the default 28 by 6 menu."""
        p._check(isinstance(prompt, str) and 2 <= len(labels) <= 16, "expected prompt and choices")
        lines = []
        width = 0
        for label in labels:
            p._check(isinstance(label, str) and "<" not in label, "expected a plain choice label")
            widths = inspect(label)["widths"]
            p._check(len(widths) == 1 and widths[0] <= 25, "choice label is too wide")
            token = f"<ALTER>{label}</ALTER>"
            if not width or width + 2 + widths[0] > 26:
                lines.append(" " + token)
                width = 1 + widths[0]
            else:
                lines[-1] += "  " + token
                width += 2 + widths[0]
        return self.message("\n".join([prompt, *lines]))

    def rows(self):
        """JSON-compatible text entries for a Studio project."""
        return [dict(id=key, text=value) for key, value in self.texts.items()]


def _original(key, entries, stock, rom, reference):
    """Reject binary data and edits to another patch's text or pointer."""
    word = stock[key]
    p._check(word & _TEXT, f"entry {key} is binary")
    start = _DATA + (word & table_data.MASK)
    # A translated directory can be unsorted. A string ends at its
    # terminator. The next pointer may belong to a fixed binary table.
    start -= p.ROM
    stop = reference.find(b"\0", start)
    p._check(_DATA-p.ROM <= start <= stop, f"unterminated original text {key}")
    end = stop + 1
    if reference is p._bank().rom:
        end = ((_DATA + (stock[key+1] & table_data.MASK)) if key+1 < FIRST else p.TEXT_END) - p.ROM
        p._check(stop < end, f"unterminated text {key}")
    p._check(entries[key] == word and reference[start:end] == rom[start:end],
             f"conflicting edit to text {key}")
    return reference[start:stop+1]


def _verify_table(rom, count, free_start):
    """Prove the table used by the GCL linker can address all appended text.

    The first new payload immediately follows the directory. This independently
    checks the supplied count and keeps script allocation beyond every page.
    """
    p._check(type(count) is int and FIRST < count <= MAX_COUNT, "invalid extended text count")
    table = p.TEXT + p._read(rom, POINTER)
    end = table + count * 4
    p._check(p.FREE <= table < end < free_start <= p.LIMIT and not table % 4,
             "reserve the relocated text directory before allocating scripts")
    expected = end
    original = struct.unpack_from(f"<{FIRST}I", rom, _INDEX-p.ROM)
    words = struct.unpack_from(f"<{count}I", rom, table-p.ROM)
    changed = [i for i, old in enumerate(original) if words[i] != old]
    for key in [*range(FIRST, count), *changed]:
        word = words[key]
        p._check(key >= FIRST or original[key] & _TEXT, f"binary entry {key} replaced by text")
        p._check(word == _TEXT | (expected-_DATA), f"invalid relocated text pointer {key}")
        pos = rom.find(b"\0", expected-p.ROM, free_start-p.ROM)
        p._check(pos >= 0, f"unterminated text {key}")
        expected = p.ROM + pos + 1
    return table


def rebuild(edits, rom=None, *, free_start=p.FREE, reference=None):
    """Redirect existing text IDs or append consecutive IDs from FIRST.

    With an explicit reference (a translated base cartridge), expect the
    original text and pointer from that base. Binary IDs always come from U33J.
    Append a completion record if a new sequence lacks one. Pass the report's
    textCount and freeStart + freeUsed to project.rebuild. The image and ordered
    ROM write ranges are suitable for a fresh boot. For a paused live session,
    update LIVE_POINTER to report['table'] last if the directory was moved.
    """
    p._check(isinstance(edits, dict) and all(type(k) is int and 0 <= k < MAX_COUNT for k in edits),
             "expected integer text IDs from zero to 32767")
    p._check(type(free_start) is int and p.FREE <= free_start <= p.LIMIT and not free_start % 4,
             "free_start must be word aligned in the ROM tail")
    original = p._bank().rom
    if rom is None:
        rom = original
    stock = table_data._directory(original)
    if reference is None:
        reference = original
        base = stock
    else:
        base = table_data._directory(reference)
        p._check(all((a ^ b) & _TEXT == 0 for a, b in zip(stock, base)), "changed binary/text types")
    entries = table_data._directory(rom)
    existing = sorted(k for k in edits if k < FIRST)
    added = sorted(k for k in edits if k >= FIRST)
    p._check(added == list(range(FIRST, FIRST+len(added))), f"append consecutive IDs from {FIRST}")
    encoded, notes = {}, {}
    for key in added + existing:
        data, info = _inspect(edits[key])
        if key < FIRST:
            old = _original(key, entries, base, rom, reference)
            if data == old:
                continue
            p._check(old.endswith(b"<END>\0") == info["complete"], f"text {key} changes END")
        encoded[key], notes[key] = data, info
    if added and not notes[added[-1]]["complete"]:
        key = added[-1] + 1
        p._check(key < MAX_COUNT, "out of string IDs for final END record")
        added.append(key)
        encoded[key], notes[key] = _inspect(END)

    count = FIRST + len(added)
    table = free_start if added else _INDEX
    cursor = table + 4*count if added else free_start
    changes, ranges = [], []
    offsets = list(entries) + [0] * len(added)
    payload = bytearray()
    for key in added + existing:
        if key not in encoded:
            continue
        data = encoded[key]
        start = cursor + len(payload)
        offsets[key] = _TEXT | (start - _DATA)
        payload.extend(data)
        changes.append(dict(id=key, added=key >= FIRST, start=start,
                            end=start+len(data), **notes[key]))
    free = (cursor + len(payload) + 3) & ~3
    p._check(free <= p.LIMIT, "text changes overflow the ROM tail")
    p._check(not any(rom[free_start-p.ROM:free-p.ROM]), "text overlaps occupied ROM tail")
    for i, word in enumerate(entries):
        p._check(not (free_start <= _DATA + (word & table_data.MASK) < free),
                 f"text allocation aliases directory entry {i}")
    out = bytearray(rom)

    def write(start, data, what):
        out[start-p.ROM:start-p.ROM+len(data)] = data
        ranges.append(dict(start=start, end=start+len(data), what=what))

    if payload:
        write(cursor, payload, "dialogue pages")
    if added:
        write(table, struct.pack(f"<{count}I", *offsets), "expanded text directory")
        write(POINTER, struct.pack("<I", table - p.TEXT), "script text directory offset")
        _verify_table(out, count, free)
    else:
        for key in encoded:
            write(table+4*key, struct.pack("<I", offsets[key]), f"text {key} offset")
    for row in changes:
        addr = _DATA + (p._read(out, table + row["id"]*4) & table_data.MASK)
        p._check(out[addr-p.ROM:row["end"]-p.ROM] == encoded[row["id"]],
                 f"text {row['id']} did not verify")
    return bytes(out), dict(table=table, textCount=count, freeStart=free_start,
                            freeUsed=free-free_start, ranges=ranges, changes=changes)
