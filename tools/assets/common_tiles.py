"""CEAA/3002. Three static OBJ frame sheets uploaded once at boot.

SpriteTiles_LoadResource (08215148) consumes the 12-byte header and exactly
tileCount * 32 bytes. AnimData_FindEntry (08215184) selects the 8-byte
records. SpriteDrawable_SelectTileFrame (08217EEC) computes the tile index
using gObjShapeSizes. As with 98F5, a
zero word follows the last frame. It lies outside the DMA and tile count.
"""
from io import BytesIO
import json
import struct

import numpy as np
from PIL import Image

from .indexed_tiles import tiles_to_pixels, pixels_to_tiles

START, END = 0x08A2AF9C, 0x08A2D944
HEADER = struct.Struct("<IHHI")
ENTRY = struct.Struct("<HBBHH")
# Changes to IDs, OBJ dimensions or frame counts would affect all consumers.
# Keep the U33J frame layout and allow pixel and palette-bank edits.
GROUPS = ((0x1C1A, 4, 59), (0x1C1C, 0, 77), (0x1C1E, 0, 19))
PALETTES = 955
COLUMNS = 8


def _layout():
    base = 0
    for key, shape, count in GROUPS:
        # The two square shapes in CEAA use size codes 1 and 0.
        side = 1 << (shape >> 2)
        yield dict(id=key, shape=shape, tileBase=base, frames=count,
                   frameSize=8*side, file=f"{key:04X}.png")
        base += count*side*side


def decode(raw):
    """Files for an editable representation. Each PNG carries palette indices."""
    zero, count, groups, data = HEADER.unpack_from(raw)
    if zero or groups != len(GROUPS) or data != HEADER.size + groups*ENTRY.size or data+count*32 + 4 != len(raw) or any(raw[-4:]):
        raise ValueError("unexpected common OBJ extent")
    files, entries = {}, []
    for i, row in enumerate(_layout()):
        key, flags, shape, base, bank = ENTRY.unpack_from(raw, HEADER.size + i*ENTRY.size)
        if (key, flags, shape, base) != (row["id"], 0, row["shape"], row["tileBase"]) or bank >= PALETTES:
            raise ValueError(f"unexpected common OBJ group {i}")
        entries.append(dict(row, paletteBank=bank))
        side = row["frameSize"]//8
        pixels = tiles_to_pixels(raw[data+32*base:], row["frames"], side, side, COLUMNS)
        image = Image.fromarray(pixels, "P")
        # Preview ramp only. The OBJ palette is selected at run time and can
        # differ between users of the same frame.
        image.putpalette([i * 17 for i in range(16) for _ in range(3)])
        dest = BytesIO()
        image.save(dest, format="PNG", bits=4, transparency=0)
        files[row["file"]] = dest.getvalue()
    files["common.json"] = (json.dumps(entries, indent=2) + "\n").encode()
    return files


def encode(files):
    entries = json.loads(files["common.json"])
    if not isinstance(entries, list) or len(entries) != len(GROUPS):
        raise ValueError("expected all three common OBJ groups")
    records, tiles = bytearray(), bytearray()
    for row, entry in zip(_layout(), entries):
        if not isinstance(entry, dict) or set(entry) != set(row) | {"paletteBank"}:
            raise ValueError("invalid common OBJ entry")
        bank = entry["paletteBank"]
        if type(bank) is not int or not 0 <= bank < PALETTES or entry != dict(row, paletteBank=bank):
            raise ValueError("expected original frame layout and a valid 9B1B palette bank")
        records.extend(ENTRY.pack(row["id"], 0, row["shape"], len(tiles)//32, bank))
        size, count = row["frameSize"], row["frames"]
        extent = COLUMNS*size, (-(-count//COLUMNS))*size
        with Image.open(BytesIO(files[row["file"]])) as image:
            if image.format != "PNG" or image.mode != "P" or image.size != extent:
                raise ValueError(f"{row['file']} must be an indexed PNG of size {extent}")
            pixels = np.array(image)
        if pixels.max() > 15:
            raise ValueError("expected 4 bpp palette indices 0 through 15")
        raw = pixels_to_tiles(pixels, count, size//8, size//8, COLUMNS)
        if not np.array_equal(pixels, tiles_to_pixels(raw, count, size//8, size//8, COLUMNS)):
            raise ValueError("leave unused cells at the end of each sheet transparent (index 0)")
        tiles.extend(raw)
    return HEADER.pack(0, len(tiles)//32, len(entries), HEADER.size+len(records)) + records + tiles + bytes(4)
