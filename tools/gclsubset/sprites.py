"""Build new projected GCL sprites from original indexed pixel art.

Use rebuild(["cursor", ...], rom=..., free_start=...) before dialogue and
project.rebuild. The relocated CB05 directory preserves every original
resource ID. The extended 9B1B/C5E9 table preserves the original palettes.
ROM ranges are half open and in the order they should be written.
"""
import re
import struct

from . import cursor, project as p

import archive  # noqa: E402  (project imports the shared tools path)

LIVE_COUNT = 0x030042E0  # u16 gPaletteBankCount
LIVE_DATA = 0x030042E4   # pointer gPaletteBankData
_PIXELS = ".123456789ABCDEF"
# Width, height, shape and size bits. One OBJ per frame.
_SHAPES = ((8, 8, 0, 0), (16, 8, 1, 0), (8, 16, 2, 0), (16, 16, 0, 1),
           (32, 8, 1, 1), (8, 32, 2, 1), (32, 16, 1, 2), (16, 32, 2, 2),
           (32, 32, 0, 2))


def preset(name):
    """Return a fresh JSON-friendly description of a built-in sprite."""
    p._check(name == "cursor", "unknown sprite preset")
    return cursor.preset()


def _name(value):
    p._check(isinstance(value, str) and re.fullmatch(r"[A-Za-z_][A-Za-z0-9_-]*", value),
             "expected a sprite or frame name")
    return value


def _palette(colors):
    p._check(isinstance(colors, list) and 1 <= len(colors) <= 15, "expected 1 to 15 colors")
    values = [0] * 16
    for i, color in enumerate(colors, 1):
        p._check(isinstance(color, str) and re.fullmatch("#[0-9a-fA-F]{6}", color),
                 "expected a #RRGGBB color")
        r, g, b = bytes.fromhex(color[1:])
        values[i] = (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)
    return struct.pack("<16H", *values)


def _package(sprite, pool):
    frames = sprite["frames"]
    p._check(isinstance(frames, list) and frames, "expected sprite frames")
    n = len(frames)
    labels = {}
    allowed = set(_PIXELS[:len(sprite["colors"])+1])
    for i, frame in enumerate(frames):
        p._check(isinstance(frame, dict) and frame.keys() == {"name", "rows"},
                 "frame requires a name and pixel rows")
        name = _name(frame["name"])
        p._check(name not in labels, f"duplicate frame name {name}")
        labels[name] = i
        rows = frame["rows"]
        p._check(isinstance(rows, list) and 1 <= len(rows) <= 32 and isinstance(rows[0], str),
                 f"expected 1 to 32 pixel rows in {name}")
        if i == 0:
            width, height = len(rows[0]), len(rows)
        p._check(1 <= width <= 32 and len(rows) == height and
                 all(isinstance(row, str) and len(row) == width for row in rows),
                 "all frames must have equal dimensions up to 32 x 32")
        p._check(all(set(row) <= allowed for row in rows), f"unknown color index in {name}")

    origin = sprite["origin"]
    p._check(isinstance(origin, list) and len(origin) == 2 and
             all(type(v) is int and 0 <= v <= bound for v, bound in zip(origin, (width, height))),
             "expected origin [x, y] within the frame")
    ox, oy = origin
    w, h, shape, size = next(s for s in _SHAPES if s[0] >= width and s[1] >= height)
    # A 16-tile-wide sheet with a 12-bit tile index. Each part's rows are
    # 16 tiles apart, regardless of the width of the corresponding OBJ.
    across = 128 // w
    tile_count = ((n + across - 1) // across) * (h // 8) * 16
    p._check(tile_count <= 4096, "too many frames for one 4,096-tile sprite sheet")
    sheet = bytearray(tile_count * 32)
    descriptions = bytearray()
    parts = bytearray()
    keys = bytearray()
    for i, frame in enumerate(frames):
        t = (i // across) * (h // 8) * 16 + (i % across) * (w // 8)
        for y, row in enumerate(frame["rows"]):
            for x, c in enumerate(row):
                tile = t + (y // 8) * 16 + x // 8
                at = 32 * tile + (y % 8) * 4 + (x % 8) // 2
                sheet[at] |= _PIXELS.index(c) << (4 * (x & 1))
        descriptions.extend(struct.pack("<HHIhhHHI", i, 1, 0, -ox, -oy, width, height, len(parts)))
        parts.extend(struct.pack("<HhhH", size << 10 | shape << 8, -ox, -oy, t))
        keys.extend(struct.pack("<HH", i, 30))

    # The frame number is also the key index accepted by ProjectedSprite_SetFrame.
    tables = (descriptions, struct.pack("<HHI", 0, n, 0), parts, keys, sheet)
    data = bytearray(32)
    offsets = []
    for table in tables:
        offsets.append(len(data))
        data.extend(table)
    struct.pack_into("<6H5I", data, 0, pool, n, 1, n, n, tile_count, *offsets)
    return data, dict(palette=pool, frames=labels, width=width, height=height, origin=[ox, oy])


def _stock(rom, original):
    """Use the stock index layout. Honor edits to existing package and palette data."""
    p._check(isinstance(rom, (bytes, bytearray)) and len(rom) == len(original) and
             rom[0xAC:0xB0] == b"U33J", "expected a U33J ROM")
    records = {}
    for i, (key, _) in enumerate(archive.directory(original)):
        if key in (archive.TYPE_KEYS[0xCB05], archive.TYPE_KEYS[0x9B1B]):
            at = archive.DIRECTORY - p.ROM + i * 8
            p._check(rom[at:at+8] == original[at:at+8], "sprite archive already redirected")
            records[key] = p.ROM + at + 4
    for _, kind, base, entries in archive.archives(original):
        if kind not in (0xCB05, 0x9B1B):
            continue
        start, end = base-p.ROM, entries[0][1]-p.ROM
        p._check(rom[start:end] == original[start:end], "sprite index already edited")
        if kind == 0xCB05:
            packages = {key: a for key, a, _ in entries}
        else:
            (key, pool, length), = entries
            count, = struct.unpack_from("<H", rom, pool-p.ROM)
            p._check(key == 0xC5E9 and length == 4+32*count, "unexpected palette pool")
            offset_slot = base + p._read(original, base+8)
            palette_base = base
    return packages, records[archive.TYPE_KEYS[0xCB05]], palette_base, offset_slot, pool, count


def _index(addresses, base):
    """Binary search uses sorted unsigned hashes and 32-bit relative offsets."""
    n = len(addresses)
    offsets = (16 + n*2 + 3) & ~3
    table = bytearray(offsets + n*4)
    struct.pack_into("<4I", table, 0, n, 16, offsets, 0)
    for i, (key, addr) in enumerate(sorted(addresses.items())):
        struct.pack_into("<H", table, 16+2*i, key)
        struct.pack_into("<I", table, offsets+4*i, (addr-base) & 0xFFFFFFFF)
    return table


def rebuild(sprites, rom=None, *, free_start=p.FREE):
    """Add new CB05 packages. Each entry is a preset name or a description.

    Return (image, report). Reserve freeStart + freeUsed before the next edit.
    Cold boot initializes the palette cache. For installation in a paused live
    game also set LIVE_COUNT and LIVE_DATA to paletteCount and paletteData.
    Already instantiated actors retain references to their original resources.
    """
    p._check(isinstance(sprites, list), "expected a list of sprites")
    p._check(type(free_start) is int and p.FREE <= free_start <= p.LIMIT and not free_start % 4,
             "free_start must be word aligned in the ROM tail")
    original = p._bank().rom
    if rom is None:
        rom = original
    packages, record, palette_base, slot, pool, count = _stock(rom, original)
    p._check(count + len(sprites) <= 65535, "palette bank count overflows u16")
    ranges, changes = [], []
    report = dict(freeStart=free_start, freeUsed=0, paletteCount=count, paletteData=pool+4,
                  ranges=ranges, changes=changes)
    if not sprites:
        return bytes(rom), report

    out = bytearray(rom)
    free = free_start
    names = set()
    palettes = bytearray(rom[pool-p.ROM:pool-p.ROM+4+count*32])

    def write(at, data, what):
        out[at-p.ROM:at-p.ROM+len(data)] = data
        ranges.append(dict(start=at, end=at+len(data), what=what))

    def append(data, what):
        nonlocal free
        at = free
        free += len(data)
        p._check(free <= p.LIMIT, "sprite changes overflow the ROM tail")
        p._check(not any(rom[at-p.ROM:free-p.ROM]), "sprites overlap occupied ROM tail")
        write(at, data, what)
        return at

    for item in sprites:
        sprite = preset(item) if isinstance(item, str) else item
        p._check(isinstance(sprite, dict) and
                 sprite.keys() == {"name", "id", "colors", "frames", "origin"},
                 "sprite requires name, id, colors, frames and origin")
        key = sprite["id"]
        p._check(type(key) is int and 0 <= key <= 65535, "expected a 16-bit CB05 resource ID")
        p._check(key not in packages, f"CB05 resource {key:04X} already exists")
        name = _name(sprite["name"])
        p._check(name not in names, f"duplicate sprite name {name}")
        names.add(name)
        palettes.extend(_palette(sprite["colors"]))
        data, info = _package(sprite, count)
        count += 1
        packages[key] = start = append(data, f"sprite {name}")
        changes.append(dict(id=key, name=name, start=start, end=free, **info))

    struct.pack_into("<H", palettes, 0, count)
    pool = append(palettes, "extended sprite palette pool")
    index = append(_index(packages, free), "extended CB05 index")
    write(slot, struct.pack("<I", pool-palette_base), "9B1B/C5E9 palette pool offset")
    write(record, struct.pack("<I", index), "CB05 archive pointer")
    report.update(freeUsed=free-free_start, paletteCount=count, paletteData=pool+4)
    return bytes(out), report
