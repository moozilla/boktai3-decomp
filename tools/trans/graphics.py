"""Editable CB05 frames, 4bpp tiles and MP cells from the English release.

Menu frame 210 and map frame 53 point into their tile sheets. Map frame 30
points past the entire archive. Both offsets are relative to the start of
the package's part table, even when the destination lies outside it.
"""
import re
import struct
from tools.assets import archive, sprites

BASE = 0x08000000
ART = {"yes_no": (0x530D, (75, 76)),
       "menu_titles": (0x530D, (*range(81, 91), 160, 161, 162, 180, 210)),
       "map_names": (0xA2DB, (15, 16, 21, 22, *range(29, 38), *range(43, 54)))}
SIZES = {f"{w}x{h}": (shape << 8) | (size << 10)
         for shape, choices in sprites.SIZES.items() for size, (w, h) in enumerate(choices)}
EXTRA = 0xEF0000
# Eight records at +0 are for map frame 30. Each layer has its own
# allocation range for larger replacement lists.
APPEND = {"yes_no": 0xEF1000, "menu_titles": 0xEF2000, "map_names": 0xEF3000}


def _resource(rom, kind, key):
    matches = [addr - BASE for _, t, _, entries in archive.archives(rom)
               if t == kind for h, addr, _ in entries if h == key]
    if len(matches) != 1:
        raise ValueError(f"Expected a single resource {kind:04X}:{key:04X}")
    return matches[0]


def _part(rom, addr):
    flags, x, y, tile = struct.unpack_from("<HhhH", rom, addr)
    w, h = sprites.SIZES[flags >> 8 & 3][flags >> 10 & 3]
    return {"x": x, "y": y, "size": f"{w}x{h}", "tile": tile & 4095, "palette": tile >> 12,
            "flipX": bool(flags & 4), "flipY": bool(flags & 8)}


def _int(value, lo, hi, name):
    if type(value) is not int or not lo <= value <= hi:
        raise ValueError(f"{name} must be in {lo}..{hi}")
    return value


def _pack(part, count):
    flags = SIZES.get(part.get("size"))
    if flags is None or type(part.get("flipX")) is not bool or type(part.get("flipY")) is not bool:
        raise ValueError("Invalid sprite size or flip")
    w, h = map(int, part["size"].split("x"))
    tile = _int(part["tile"], 0, count - 1, "tile")
    if tile + (h // 8 - 1) * 16 + w // 8 > count:
        raise ValueError("Sprite extends beyond its tile sheet")
    palette = _int(part["palette"], 0, 15, "palette")
    flags |= 4 * part["flipX"] | 8 * part["flipY"]
    return struct.pack("<HhhH", flags, _int(part["x"], -32768, 32767, "x"),
                       _int(part["y"], -32768, 32767, "y"), (palette << 12) | tile)


def _sheet(layer, tile):
    if layer == "yes_no":
        return 304 <= tile < 368
    if layer == "menu_titles":
        return 512 <= tile < 767  # 767 is the part list for frame 210
    return layer == "map_names" and tile not in (158, 159)  # frame 53


def _source(pkg, off, layer, idx, frame):
    if layer == "map_names" and idx == 30:
        return EXTRA, 8
    if layer == "map_names" and idx == 53:
        return off + pkg.offs[4] + 158 * 32 + 8, 4
    if layer == "menu_titles" and idx == 210:
        return off + pkg.offs[4] + 767 * 32, 4
    # The released town map reuses some of the room formerly reserved for
    # frame 30 and shifts later entries. Keep those placements in the source.
    return off + pkg.offs[2] + frame["part_offset"], frame["parts"]


def extract(stock, translated, layer):
    key, ids = ART[layer]
    off = _resource(stock, 0xCB05, key)
    pkg = sprites.Package(memoryview(translated)[off:])
    frames = list(pkg.frames())
    records, tiles = {}, {}
    for i in ids:
        f = frames[i]
        at = off + pkg.offs[2] + f["part_offset"]
        home, capacity = _source(pkg, off, layer, i, f)
        if (at, f["parts"]) != (home, capacity):
            raise ValueError(f"Unexpected location for {layer} frame {i}")
        parts = [_part(translated, at + j * 8) for j in range(capacity)]
        records[str(i)] = {"first": f["part_offset"], "capacity": capacity, "parts": parts}
    for n in range(pkg.ntiles):
        at = off + pkg.offs[4] + n * 32
        if _sheet(layer, n) and translated[at:at + 32] != stock[at:at + 32]:
            tiles[str(n)] = ["".join(f"{v:X}" for v in row) for row in pkg.pixel_rows(n)]
    result = {"resource": f"{key:04X}", "frames": records, "tiles": tiles}
    if layer == "map_names":
        # Two abandoned parts still differ in the release. They are useful
        # when auditing the patch, but no frame in the finished game draws them.
        result["unusedParts"] = [_part(translated, off + pkg.offs[2] + i * 8) for i in (64, 65)]
    return result


def build(stock, layer, document):
    key, ids = ART[layer]
    off = _resource(stock, 0xCB05, key)
    pkg = sprites.Package(memoryview(stock)[off:])
    if document["resource"] != f"{key:04X}" or set(document["frames"]) != set(map(str, ids)):
        raise ValueError(f"Invalid {layer} frame directory")
    out = bytearray(stock)
    slots = set()
    extra = APPEND[layer]
    count = 0
    part_base = off + pkg.offs[2]
    for idx in ids:
        data = document["frames"][str(idx)]
        capacity = _int(data["capacity"], 1, 128, "part capacity")
        first = _int(data["first"], 0, len(stock), "part offset")
        home = part_base + first
        if layer == "map_names" and idx == 30:
            valid = home == EXTRA and capacity == 8
        elif layer == "map_names" and idx == 53:
            valid = home == off + pkg.offs[4] + 158 * 32 + 8 and capacity == 4
        elif layer == "menu_titles" and idx == 210:
            valid = home == off + pkg.offs[4] + 767 * 32 and capacity == 4
        else:
            valid = first % 8 == 0 and first + 8 * capacity <= pkg.nparts * 8
        if not valid:
            raise ValueError(f"Invalid part slot in frame {idx}")
        parts = data["parts"]
        _int(len(parts), 1, 128, "part count")
        packed = [_pack(part, pkg.ntiles) for part in parts]
        # Frames 49 and 50 share one part. An edit can make them disagree.
        separate = any(home + j * 8 in slots and
                       out[home + j * 8:home + j * 8 + 8] != data
                       for j, data in enumerate(packed))
        if len(parts) > capacity or separate:
            home = extra
            extra += len(parts) * 8
            if extra > APPEND[layer] + 4096 or any(stock[home:extra]):
                raise ValueError(f"No space to expand {layer} frame {idx}")
        count += len(parts)
        at = off + pkg.offs[0] + 20 * idx
        struct.pack_into("<H", out, at + 2, len(parts))
        struct.pack_into("<I", out, at + 16, home - part_base)
        for j, data in enumerate(packed):
            a = home + j * 8
            slots.add(a)
            out[a:a + 8] = data
    if layer == "map_names":
        if len(document["unusedParts"]) != 2:
            raise ValueError("Missing historical map records")
        for j, part in enumerate(document["unusedParts"]):
            at = part_base + (64 + j) * 8
            if at in slots:
                raise ValueError("Frame overlaps historical map records")
            out[at:at + 8] = _pack(part, pkg.ntiles)
    for key, rows in document["tiles"].items():
        tile = _int(int(key), 0, pkg.ntiles - 1, "tile")
        if (str(tile) != key or not _sheet(layer, tile) or len(rows) != 8 or
                any(not re.fullmatch("[a-fA-F0-9]{8}", r) for r in rows)):
            raise ValueError(f"Invalid {layer} tile {key}")
        start = off + pkg.offs[4] + tile * 32
        out[start:start + 32] = bytes(int(row[i + 1] + row[i], 16)
                                      for row in rows for i in range(0, 8, 2))
    return bytes(out), {"frames": len(ids), "parts": count, "tiles": len(document["tiles"]),
                        "expandedBytes": extra - APPEND[layer]}


def _cells(rom):
    off = _resource(rom, 0xC091, 0xA597)
    table, = struct.unpack_from("<I", rom, off + 12)
    width, height, _, data = struct.unpack_from("<HHII", rom, off + table + 10 * 12)
    if (width, height) != (16, 16):
        raise ValueError("Settings background dimensions changed")
    return off + data


def extract_settings(rom):
    start = _cells(rom)
    return [{"x": x, "y": y, "metatile": struct.unpack_from("<H", rom, start + 2 * (16 * y + x))[0]}
            for y in (1, 2) for x in (6, 8)]


def settings(stock, cells):
    start = _cells(stock)
    out = bytearray(stock)
    seen = set()
    for entry in cells:
        x = _int(entry["x"], 0, 15, "column")
        y = _int(entry["y"], 0, 15, "row")
        if (x, y) in seen:
            raise ValueError("Duplicate settings cell")
        seen.add((x, y))
        struct.pack_into("<H", out, start + 2 * (16 * y + x), _int(entry["metatile"], 0, 248, "metatile"))
    return bytes(out)
