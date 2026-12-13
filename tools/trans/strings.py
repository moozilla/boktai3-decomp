"""Source and linker for the text part of the U33J English patch.

The original directory bounds 82 binary tables. The patch leaves them in
place and packs text across and around them. In the English directory a
text pointer may precede a prior *binary* pointer. Never delimit a binary
table with the next *English* pointer.
"""
from dataclasses import dataclass
from functools import lru_cache
import json
from pathlib import Path
import re
import struct

from tools.gclsubset import project as gcl, table_data as tables
from datafmt import text_bank

INDEX = tables.INDEX - gcl.ROM
DATA = tables.DATA - gcl.ROM
END = gcl.TEXT_END - gcl.ROM
TEXT = 1 << 31
WORDS = struct.Struct(f"<{tables.COUNT}I")
# Let other patches use the first free blocks for their own data.
OVERFLOW = 0xF10000


@dataclass(frozen=True)
class Entry:
    offset: int
    size: int
    text: str


@lru_cache(None)
def alphabet():
    glyphs = text_bank.charmap()
    return glyphs, {v: k for k, v in glyphs.items()}


def encode(text):
    data = text_bank.encode_string(text, alphabet()[1])
    if b"\0" in data or re.search(r"[\x00-\x1f]", text):
        raise ValueError(r"Use escaped control codes such as \n, never a literal line break or NUL")
    if text_bank.decode_string(data, alphabet()[0]) != text:
        raise ValueError(r"Ambiguous spelling or incomplete escape. Escape backslashes as \\")
    return data + b"\0"


def read(rom, key):
    if type(key) is not int or not 0 <= key < tables.COUNT:
        raise ValueError(f"Unknown text ID {key}")
    word, = struct.unpack_from("<I", rom, INDEX + 4 * key)
    if not word & TEXT:
        raise ValueError(f"{key} is binary data")
    offset = word & tables.MASK
    start = DATA + offset
    end = rom.find(b"\0", start)
    if end == -1:
        raise ValueError(f"Missing terminator for text {key}")
    return Entry(offset, end + 1 - start, text_bank.decode_string(rom[start:end], alphabet()[0]))


def fixed_blocks(stock):
    words = WORDS.unpack_from(stock, INDEX)
    offsets = [w & tables.MASK for w in words] + [END - DATA]
    return {k: (offsets[k], offsets[k + 1]) for k, w in enumerate(words) if not w & TEXT}


def extract(stock, shipped, path):
    base = WORDS.unpack_from(stock, INDEX)
    words = WORDS.unpack_from(shipped, INDEX)
    protected = fixed_blocks(stock)
    en, jp = ["# id\tbank offset (hex)\tbytes including NUL\tEnglish"], ["# id\tJapanese"]
    scratch = bytearray(stock[DATA:END])
    for key, (old, word) in enumerate(zip(base, words)):
        if key in protected:
            a, b = protected[key]
            if old != word or scratch[a:b] != shipped[DATA + a:DATA + b]:
                raise ValueError(f"Shipped archive changed table {key}")
            continue
        row = read(shipped, key)
        raw = encode(row.text)
        if raw != shipped[DATA + row.offset:DATA + row.offset + row.size]:
            raise ValueError(f"Text codec lost data at {key}")
        scratch[row.offset:row.offset + row.size] = raw
        en.append(f"{key}\t{row.offset:05X}\t{row.size}\t{row.text}")
        jp.append(f"{key}\t{read(stock, key).text}")
    padding = []
    for offset, (a, b) in enumerate(zip(scratch, shipped[DATA:END])):
        if a != b:
            if b:
                raise ValueError(f"Unknown byte outside text at {DATA + offset:#x}")
            padding.append(offset)
    (path / "english.tsv").write_text("\n".join(en) + "\n", encoding="utf-8")
    (path / "japanese.tsv").write_text("\n".join(jp) + "\n", encoding="utf-8")
    return {"strings": len(en) - 1, "fixedTables": len(protected), "zeroPadding": padding}


def load(path):
    lines = (Path(path) / "english.tsv").read_text(encoding="utf-8").splitlines()
    entries = {}
    for line, raw in enumerate(lines, 1):
        if not raw or raw.startswith("#"):
            continue
        try:
            key, offset, size, text = raw.split("\t")
            key = int(key)
            if key in entries:
                raise ValueError(f"Duplicate text ID {key}")
            entries[key] = Entry(int(offset, 16), int(size), text)
        except ValueError as exc:
            raise ValueError(f"english.tsv line {line}: {exc}") from exc
    return entries


def edits_from_file(file):
    rows = json.loads(Path(file).read_text(encoding="utf-8"))
    if not isinstance(rows, list):
        raise ValueError("Expected a list of replacements")
    edits = {}
    for r in rows:
        if not isinstance(r, dict) or type(r.get("id")) is not int or not isinstance(r.get("text"), str):
            raise ValueError("Each replacement needs an integer id and string text")
        if r["id"] in edits:
            raise ValueError(f"Duplicate replacement for {r['id']}")
        edits[r["id"]] = r["text"]
    return edits


def _holes(occupied):
    prev = 0
    holes = []
    for a, b in sorted(occupied):
        if a < prev or b <= a or b > END - DATA:
            raise ValueError(f"Text or table overlap, or invalid span at {a:#x}..{b:#x}")
        if prev < a:
            holes.append((prev, a))
        prev = b
    if prev < END - DATA:
        holes.append((prev, END - DATA))
    return holes


def build(stock, entries, padding, edits=None):
    """Keep stable locations where possible. Only larger rows need a new home."""
    edits = edits or {}
    fixed = fixed_blocks(stock)
    ids = set(range(tables.COUNT)) - fixed.keys()
    if ids != entries.keys():
        raise ValueError(f"Missing text or unexpected binary ID {min(ids ^ entries.keys())}")
    if any(type(k) is not int or k not in ids or not isinstance(v, str) for k, v in edits.items()):
        raise ValueError("Every edit must name a string in the original directory")
    image = bytearray(stock)
    occupied = list(fixed.values())
    for i in padding:
        if type(i) is not int or not 0 <= i < END - DATA:
            raise ValueError("Invalid text padding")
        occupied.append((i, i + 1))
        image[DATA + i] = 0
    occupied.extend((e.offset, e.offset + e.size) for e in entries.values())
    holes = _holes(occupied)
    words = list(WORDS.unpack_from(stock, INDEX))
    moved, growing = [], []
    overflow = OVERFLOW
    written = 0
    for key, e in sorted(entries.items()):
        try:
            data = encode(edits.get(key, e.text))
        except (UnicodeError, ValueError) as exc:
            raise ValueError(f"Text {key}: {exc}") from exc
        if len(data) > e.size:
            growing.append((key, data))
            holes.append((e.offset, e.offset + e.size))
            continue
        words[key] = TEXT | e.offset
        start = DATA + e.offset
        image[start:start + e.size] = data.ljust(e.size, b"\0")
        written += len(data)

    # Fit large pages first, choosing the smallest applicable gap and breaking
    # ties in address order. Spill only to unused space above the old hooks.
    for key, data in sorted(growing, key=lambda pair: (-len(pair[1]), pair[0])):
        fit = min(((b - a, a, b) for a, b in holes if b - a >= len(data)), default=None)
        if fit:
            _, a, b = fit
            holes.remove((a, b))
            if a + len(data) < b:
                holes.append((a + len(data), b))
            start = DATA + a
        else:
            start = overflow
            overflow += len(data)
            if overflow > len(stock) or any(stock[start:overflow]):
                raise ValueError(f"No space for text {key}")
        written += len(data)
        words[key] = TEXT | (start - DATA)
        image[start:start + len(data)] = data
        moved.append({"id": key, "to": start + gcl.ROM, "bytes": len(data)})
    WORDS.pack_into(image, INDEX, *words)
    return bytes(image), {"strings": len(entries), "fixedTables": len(fixed), "bytes": written,
                          "moved": moved, "overflow": overflow - OVERFLOW}
