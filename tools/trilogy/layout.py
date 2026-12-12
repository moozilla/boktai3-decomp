"""Locate two structures independently, before interpreting either timestamp.

All offsets here are file offsets. Use bus addresses only for display and
the values stored as function pointers. Never extract an archive to disk.
"""
from dataclasses import dataclass
from pathlib import Path
import re
import struct
from zipfile import ZipFile, BadZipFile

ROM = 0x08000000
CAPACITY = 0x1000000
GAMES = {"A3IJ": 1, "U3IJ": 1, "U3IE": 1, "U3IP": 1, "U32J": 2, "U32E": 2,
         "U32P": 2, "U33J": 3}
# The font and AF05 resource keys are stable. The middle key has a variable
# file name, but the same A8D9 type (gcx), across the three builds.
GCX = re.compile(rb"\x24\x6d\x05\xa7......\xd9\xa8....\x2c\xac\x05\xaf", re.S)
# High halves of three u32 keys, low bits of three Thumb pointers checked
# below, then the null key and null callback. Trace the sorted run backwards.
SENTINEL = re.compile(rb"\0\0...\x08..\0\0...\x08..\0\0...\x08\0{8}", re.S)


def require(ok, message):
    if not ok:
        raise ValueError(message)


def word(data, at):
    require(0 <= at <= len(data) - 4, "word outside the image")
    return struct.unpack_from("<I", data, at)[0]


def read(path):
    path = Path(path)
    if path.suffix.lower() == ".zip":
        try:
            with ZipFile(path) as archive:
                roms = [z for z in archive.infolist() if z.filename.lower().endswith(".gba")]
                require(len(roms) == 1 and roms[0].file_size == CAPACITY, "expected one 16 MiB GBA image")
                return archive.read(roms[0])
        except (BadZipFile, RuntimeError) as exc:
            raise ValueError("could not read the cartridge archive") from exc
    require(path.stat().st_size == CAPACITY, "expected a 16 MiB GBA image")
    return path.read_bytes()


def identity(data):
    require(len(data) == CAPACITY, "expected a 16 MiB GBA image")
    code = data[0xac:0xb0].decode("ascii", errors="replace")
    require(code in GAMES, "unrecognized game code")
    return code, data[0xbc]


@dataclass(frozen=True)
class Registry:
    offset: int
    handlers: dict
    stamp: int

    @property
    def at(self):
        return self.offset + 8 * (len(self.handlers) + 1)


def registry(data):
    """The table is unique by shape alone. No known addresses or dates."""
    found = []
    for match in SENTINEL.finditer(data):
        end = match.end() - 8
        if end % 4 or end + 12 > len(data):
            continue
        cursor, previous = end, 0x10000
        handlers = {}
        while cursor >= 8:
            key, fn = struct.unpack_from("<II", data, cursor - 8)
            if not (0 < key < previous and ROM < fn < ROM + CAPACITY and fn & 1):
                break
            handlers[key] = fn
            cursor -= 8
            previous = key
        if len(handlers) >= 256:
            found.append(Registry(cursor, dict(sorted(handlers.items())), word(data, end + 8)))
    require(len(found) == 1, "expected one large, sorted actor registry")
    return found[0]


def gcx_location(data):
    matches = [word(data, m.start() + 12) - ROM for m in GCX.finditer(data) if m.start() % 4 == 0]
    require(len(matches) == 1, "expected one gcx file in the resource directory")
    pos = matches[0]
    require(0 <= pos <= len(data) - 4 and pos % 4 == 0, "invalid gcx pointer")
    return pos


@dataclass(frozen=True)
class Unit:
    id: int
    locals: int
    start: int
    end: int


@dataclass(frozen=True)
class Bank:
    image: int
    stamp: int
    keyed: bool
    slots: int
    base: int
    sections: tuple
    units: tuple

    @property
    def text_count(self):
        return (self.sections[2] - self.sections[1]) // 4

    @property
    def size_header(self):
        return self.base + self.sections[0]

    @property
    def end(self):
        return self.units[-1].end


def scripts(data):
    """B1 uses sorted (key, descriptor) pairs with a null sentinel, then
    B2 and B3 use dense slots ending in -1. All three share block offsets
    relative to the body and one separately sized main block.
    """
    code, _ = identity(data)
    keyed = GAMES[code] == 1
    start = gcx_location(data)
    pos = start + 4
    slots, entries = 0, []
    limit = 65535 if keyed else 32767
    while slots <= limit:
        first = word(data, pos)
        pos += 4
        if keyed:
            descriptor = word(data, pos)
            pos += 4
            if not first:
                require(not descriptor, "invalid end of keyed directory")
                break
            require(0 < first <= limit and (not entries or entries[-1][1] < first),
                    "unsorted or repeated procedure key")
            entries.append((descriptor, first))
        else:
            if first == 0xffffffff:
                break
            if first or slots == 0:
                entries.append((first, slots + 1))
        slots += 1
    require(entries and slots <= limit, "missing procedure directory or sentinel")
    require(pos + 16 <= len(data), "truncated section table")
    sections = struct.unpack_from("<4I", data, pos)
    body, strings, text, fourth = sections
    require(16 <= strings <= text <= fourth <= body and (body | strings | text | fourth) % 4 == 0,
            "invalid script sections")
    header = pos + body
    length = word(data, header)
    require(0 < length <= 0xffffff, "invalid procedure segment size")
    main = header + 4 + length
    last = main + 4 + word(data, main)
    require(main + 4 < last <= len(data), "invalid main segment size")
    order = sorted((entry & 0xffffff, key, entry >> 24) for entry, key in entries)
    require(order[0][0] == 0 and (keyed or order[0][1:] == (1, 0)), "missing initial block")
    units = []
    for i, (offset, key, locals_) in enumerate(order):
        stop = order[i+1][0] if i+1 < len(order) else length
        require(offset < stop <= length and locals_ <= 15, "invalid procedure span or locals")
        units.append(Unit(key, locals_, header + 4 + offset, header + 4 + stop))
    units.append(Unit(0, 0, main + 4, last))
    return Bank(start, word(data, start), keyed, slots, pos, sections, tuple(units))
