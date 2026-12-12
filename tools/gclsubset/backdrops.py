"""Build a full-screen background from indexed art for a GCL scene.

A panel has 240 x 160 pixels in 30 x 20 tiles. Each tile selects one
of thirteen color banks. Rows use . for transparent and 1..F for colors
within that bank. A single-bank panel can omit the bank selectors.

This builds native MP maps and palette resources. The same GCL that
draws the game's backgrounds scrolls the panel. No player or camera is
required. Use on a new scene before loading a world map or terrain.
"""
import struct

from . import project as p, sprites
import archive  # project installs the shared tools path

MAPS = 0xC091
COLORS = 0x92B3
WIDTH = 240
HEIGHT = 160
BANKS = 13  # PaletteController reserves the final three for the UI.
DIGITS = ".123456789ABCDEF"


def _art(panel):
    p._check(isinstance(panel, dict) and panel.keys() - {"banks"} == {"name", "id", "colors", "rows"},
             "a backdrop needs a name, id, colors and rows")
    sprites._name(panel["name"])
    key = panel["id"]
    p._check(type(key) is int and 0 < key <= 65535, "expected a nonzero 16-bit map ID")
    colors = panel["colors"]
    p._check(isinstance(colors, list) and 1 <= len(colors) <= 15 * BANKS,
             "expected between 1 and 195 colors")
    data = b"".join(sprites._palette(colors[i:i + 15]) for i in range(0, len(colors), 15))
    # One colormap, sixteen hardware banks. FF ends the list of bank offsets.
    palette = bytes([1, 0, 1, 15, 0]) + b"\xff" * 15 + data.ljust(512, b"\0")
    rows = panel["rows"]
    p._check(isinstance(rows, list) and len(rows) == HEIGHT and
             all(isinstance(row, str) and len(row) == WIDTH for row in rows),
             "a panel is 240 by 160 pixels")
    banks = panel.get("banks", ["0" * 30] * 20)
    p._check(isinstance(banks, list) and len(banks) == 20 and
             all(isinstance(row, str) and len(row) == 30 and set(row) <= set("0123456789ABC")
                 for row in banks), "expected 30 by 20 bank numbers from 0 to C")
    return palette, rows, banks


def _flips(tile):
    """Generate each hardware reflection with its orientation bits."""
    rows = [tile[i:i + 8] for i in range(0, 64, 8)]
    yield tile, 0
    yield "".join(row[::-1] for row in rows), 1024
    yield "".join(reversed(rows)), 2048
    yield tile[::-1], 3072


def _encode(panel):
    palette, rows, banks = _art(panel)
    patterns = bytearray(32)
    known = {"." * 64: 0}

    def pattern(x, y):
        if x >= WIDTH or y >= HEIGHT:
            return 0
        bank = int(banks[y // 8][x // 8], 16)
        tile = "".join(row[x:x + 8] for row in rows[y:y + 8])
        available = min(len(panel["colors"]) - 15 * bank, 15)
        p._check(available > 0 and set(tile) <= set(DIGITS[:available + 1]),
                 f"unknown color in tile at {x}, {y} of {panel['name']}")
        if tile not in known:
            index = len(patterns) // 32
            for flipped, flags in _flips(tile):
                known.setdefault(flipped, index | flags)
            patterns.extend(DIGITS.index(left) | (DIGITS.index(right) << 4)
                            for left, right in zip(tile[::2], tile[1::2]))
        return known[tile] | (bank << 12)

    blocks = {(0, 0, 0, 0): 0}
    grid = []
    # The engine addresses 16x16 pages of 16-pixel metatiles.
    for y in range(0, 256, 16):
        for x in range(0, 256, 16):
            quad = tuple(pattern(x + dx, y + dy) for dy in (0, 8) for dx in (0, 8))
            grid.append(blocks.setdefault(quad, len(blocks)))
    table = b"".join(struct.pack("<4H", *quad) for quad in blocks)
    n = len(patterns) // 32
    # One layer in character block zero. Leave the text layer at 0x8000 alone.
    desc = struct.pack("<4s4H3I", b"MP", 1, n, len(blocks), 0, 24, 36, 36 + len(patterns))
    layer = struct.pack("<HHII", 16, 16, panel["id"], 36 + len(patterns) + len(table))
    resource = desc + layer + patterns + table + struct.pack("<256H", *grid)
    return resource, palette, dict(tiles=n, blocks=len(blocks))


def scene(key):
    """GCL for a static BG2 layer at the top left of the display."""
    p._check(type(key) is int and 0 < key <= 65535, "expected a nonzero 16-bit map ID")
    return f"""command Background_LoadMaps() -map(key({key:#x})) -target(1) -count(1) -indices(0);
  @888(key({key:#x}), 0, 0);
  chara Background(key({key:#x})) -flags(0) -layer(2) -map(key({key:#x})) -priority(3) -scroll(0, 0);"""


def rebuild(panels, rom=None, *, free_start=p.FREE):
    """Add MP and palette entries as pairs while retaining all original keys."""
    p._check(isinstance(panels, list) and 1 <= len(panels) <= 8, "expected 1 to 8 backdrops")
    stock = p._bank().rom
    rom = stock if rom is None else rom
    p._check(type(free_start) is int and p.FREE <= free_start < p.LIMIT and not free_start % 4,
             "expected an aligned free start in the cartridge tail")
    p._check(isinstance(rom, (bytes, bytearray)) and len(rom) == len(stock) and rom[172:176] == b"U33J",
             "expected a U33J cartridge")
    entries = {}
    directory = {k: archive.DIRECTORY + i*8 + 4 for i, (k, _) in enumerate(archive.directory(stock))}
    for _, kind, start, items in archive.archives(stock):
        if kind in (MAPS, COLORS):
            a, b = start - p.ROM, items[0][1] - p.ROM
            p._check(rom[a:b] == stock[a:b], "map or palette index already edited")
            entries[kind] = {key: addr for key, addr, _ in items}
    result = bytearray(rom)
    free = free_start
    changes = []
    summary = {}

    def write(at, data):
        start, end = at - p.ROM, at - p.ROM + len(data)
        result[start:end] = data
        changes.append(dict(start=at, end=at + len(data)))

    def append(data):
        nonlocal free
        start = free
        free = (free + len(data) + 3) & ~3
        p._check(free <= p.LIMIT and not any(rom[start - p.ROM:free - p.ROM]),
                 "background resources exceed the available cartridge space")
        write(start, data)
        return start

    for panel in panels:
        data, palette, details = _encode(panel)
        key = panel["id"]
        p._check(panel["name"] not in summary, "use unique names for the backdrops")
        p._check(all(key not in table for table in entries.values()), f"map or palette ID {key:04X} exists")
        entries[MAPS][key] = append(data)
        entries[COLORS][key] = append(palette)
        summary[panel["name"]] = dict(id=key, **details)
    for kind in (MAPS, COLORS):
        slot = directory[archive.TYPE_KEYS[kind]]
        p._check(p._read(rom, slot) == p._read(stock, slot), "map or palette archive already redirected")
        table = append(sprites._index(entries[kind], free))
        write(slot, struct.pack("<I", table))
    return bytes(result), dict(freeStart=free_start, freeUsed=free - free_start, ranges=changes, maps=summary)


def from_pixels(key, name, pixels):
    """Pack a 240x160 matrix of #rrggbb colors into a native backdrop source.

    None selects transparent ink. A deterministic best-fit assignment keeps
    sets of colors together without approximating them, apart from RGB555.
    Artists can supply their own bank layout directly for harder cases.
    """
    p._check(len(pixels) == HEIGHT and all(len(row) == WIDTH for row in pixels),
             "need one color for each of the 240 by 160 pixels")
    inks = {}
    for row in pixels:
        for ink in row:
            if ink is None or ink in inks:
                continue
            sprites._palette([ink])
            inks[ink] = "#" + "".join(f"{int(ink[i:i+2], 16) & 248:02X}" for i in (1, 3, 5))
    grid = [[inks.get(c) for c in row] for row in pixels]
    tiles = []
    for y in range(0, HEIGHT, 8):
        for x in range(0, WIDTH, 8):
            colors = {c for row in grid[y:y+8] for c in row[x:x+8] if c}
            p._check(len(colors) <= 15, f"more than 15 colors in tile {x}, {y}")
            tiles.append((x, y, colors))
    banks = []
    rows = [list("." * WIDTH) for _ in range(HEIGHT)]
    ids = [list("0" * (WIDTH // 8)) for _ in range(HEIGHT // 8)]
    for x, y, colors in sorted(tiles, key=lambda t: -len(t[2])):
        candidates = [(len(colors - b.keys()), i) for i, b in enumerate(banks)
                      if len(colors | b.keys()) <= 15]
        if not candidates:
            p._check(len(banks) < BANKS, "art requires more than 13 background palettes")
            index = len(banks)
            banks.append({})
        else:
            _, index = min(candidates)
        ids[y // 8][x // 8] = f"{index:X}"
        bank = banks[index]
        for c in sorted(colors - bank.keys()):
            bank[c] = DIGITS[len(bank) + 1]
        for j in range(y, y + 8):
            for i in range(x, x + 8):
                rows[j][i] = bank.get(grid[j][i], ".")
    colors = []
    for b in banks:
        colors.extend(b)
        colors.extend(["#000000"] * (15 - len(b)))
    return dict(id=key, name=name, colors=colors, banks=["".join(r) for r in ids],
                rows=["".join(r) for r in rows])
