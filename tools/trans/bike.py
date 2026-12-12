"""Paint original English labels into the shared Bike and Results sprite bank.

Keep every frame ID, part count, palette index and bounding box. A changed
object may use a shorter shape or a different run of tiles. The allocator
reserves tiles read by even one unedited part. No archive relocation.
"""
import hashlib
import struct

from tools.assets import archive, sprites


# Five columns, seven rows, one base-32 digit per row. The RESULT panel
# keeps the original two softer ink colors along the right and bottom.
_FONT = {
    "A": "ehhvhhh", "B": "uhhuhhu", "C": "fgggggf", "D": "uhhhhhu", "E": "vgguggv",
    "F": "vgguggg", "G": "fggnhhf", "H": "hhhvhhh", "I": "e44444e", "J": "11111he",
    "K": "hikokih", "L": "ggggggv", "M": "hrllhhh", "N": "hppljjh", "O": "ehhhhhe",
    "P": "uhhuggg", "Q": "ehhhlid", "R": "uhhukih", "S": "fgge11u", "T": "v444444",
    "U": "hhhhhhe", "V": "hhhhha4", "W": "hhhlllh", "X": "hha4ahh", "Y": "hha4444",
    "Z": "v1248gv", "1": "4c4444e", "2": "eh1248v", "3": "u11e11u", "4": "26aiv22",
    " ": "0000000",
}
_SMALL = {
    "A": "25755", "B": "65656", "C": "34443", "D": "65556", "E": "74647", "F": "74644",
    "G": "34553", "H": "55755", "I": "72227", "J": "11152", "K": "55655", "L": "44447",
    "M": "57755", "N": "57775", "O": "25552", "P": "65644", "R": "65655", "S": "74317",
    "T": "72222", "U": "55557", "V": "55552", "W": "55775", "X": "55255", "Y": "55222",
    " ": "00000",
}


# (frame, first part, part limit, label). A missing limit selects all
# remaining parts. Layout derives from the old object rectangles.
_LABELS = [
    (0, 0, None, "BIKE"), (2, 0, 2, "PARTS"), (2, 2, 5, "OPTIONS"), (2, 5, 7, "COLOR"),
    (13, 0, None, "PARTS"), (14, 0, None, "OPTIONS"), (15, 0, None, "COLOR"),
    (19, 0, None, "FRONT"), (20, 0, None, "BODY"), (21, 0, None, "TIRES"),
    (22, 0, None, "SPECIAL"),
    *[(i, 0, None, f"OPTION {i-22}") for i in range(23, 27)],
    *[(i, 0, None, f"COLOR {i-26}") for i in range(27, 29)],
    (30, 5, None, "COURSES"), (31, 0, None, "SOLO COURSES"), (32, 0, None, "VS COURSES"),
    (39, 0, None, "BIKE BATTLE"), (52, 0, None, "RESULTS"),
    (57, 0, None, "TIME BONUS"), (58, 0, None, "DODGE BONUS"), (59, 0, None, "TOTAL POINTS"),
    (61, 0, None, "FINAL SCORE"), (93, 19, None, "RESULTS"),
    (80, 0, None, "SEALED PRISON"), (81, 0, None, "LIFELESS TOWN"),
    (82, 0, None, "ANCIENT TREE"), (83, 0, None, "WHITE FOREST"), (84, 0, None, "PIRATE ISLAND"),
]

# The stat panel places several captions inside a single 16px object.
# x, y, width, label exclude the diagonal markers on the right.
_STATS = {
    1: [(152, 0, 32, "TIME"), (152, 8, 32, "POINTS")],
    9: [(120, 32, 32, "ATTACK"), (96, 40, 56, "WEAPON COST")],
    10: [(120, 48, 32, "ACCEL"), (120, 56, 32, "SPEED"),
         (120, 64, 32, "HP"), (112, 72, 40, "OPTIONS")],
    11: [(120, 80, 32, "HANDLING"), (120, 88, 32, "BRAKES"), (96, 96, 56, "BOOST COST")],
    12: [(16, 104, 32, "ATTACK"), (8, 112, 40, "SP COST")],
}


def _raster(text, width, *, height, tiny=False, align="center", shift=0):
    font, stride = (_SMALL, 4) if tiny else (_FONT, 8 if height == 16 else 6)
    if len(text)*stride > width:
        raise ValueError(f"{text} exceeds {width} pixels")
    margin = width - len(text)*stride
    left = dict(left=0, center=margin//2, right=margin)[align] + shift
    if not 0 <= left <= margin:
        raise ValueError("Label exceeds available width")
    rows = [bytearray(width) for _ in range(height)]
    if height == 16:
        sy, sx, top = (0, 1, 1, 2, 3, 3, 4, 5, 5, 6), (0, 1, 2, 2, 3, 4), 3
    elif tiny:
        sy, sx, top = range(5), range(3), 1
    else:
        sy, sx, top = range(7), range(5), 0
    for i, char in enumerate(text):
        code = font[char]
        for y, yy in enumerate(sy, top):
            for x, xx in enumerate(sx, left + i*stride):
                if int(code[yy], 32) & (1 << ((2 if tiny else 4)-xx)):
                    rows[y][x] = 1
    if not tiny:
        for y in reversed(range(height-1)):
            for x in reversed(range(width-1)):
                if rows[y][x] == 1:
                    if not rows[y][x+1]:
                        rows[y][x+1] = 2
                    if not rows[y+1][x]:
                        rows[y+1][x] = 3
    return rows


def _tiles(rows, x0, y0, w, h):
    for y in range(y0, y0+h, 8):
        for x in range(x0, x0+w, 8):
            yield bytes(line[c] | (line[c+1] << 4)
                        for line in rows[y:y+8] for c in range(x, x+8, 2))


def _original_rows(pkg, part):
    w, h = part["w"], part["h"]
    rows = [bytearray(w) for _ in range(h)]
    for y in range(0, h, 8):
        for x in range(0, w, 8):
            tile = part["tile"] + y//8*16 + x//8
            for dy, row in enumerate(pkg.pixel_rows(tile)):
                rows[y+dy][x:x+8] = bytes(row)
    return rows


def _stats(pkg, part, labels):
    """Preserve the adjacent slash, the side of its box and overlapping parts."""
    x0, y0, w, h = (part[k] for k in ("x", "y", "w", "h"))
    rows = _original_rows(pkg, part)
    before = tuple(_tiles(rows, 0, 0, w, h))
    for x, y, width, text in labels:
        line = _raster(text, width, height=8, tiny=True, align="right")
        for yy in range(max(y, y0), min(y+8, y0+h)):
            for xx in range(max(x, x0), min(x+width, x0+w)):
                rows[yy-y0][xx-x0] = line[yy-y][xx-x] or 4
    tiles = tuple(_tiles(rows, 0, 0, w, h))
    if before != tiles:
        return w, h, tiles


def _patterns(pkg):
    parts = [list(pkg.parts(f)) for f in pkg.frames()]
    edits = {}
    for frame, start, stop, text in _LABELS:
        group = parts[frame][start:stop]
        x0 = min(a["x"] for a in group)
        w = max(a["x"]+a["w"] for a in group) - x0
        h = 16 if frame in (39, 52, 57, 58, 59, 61, 93) else 8
        # The numeric swatch parts are separated by a two-pixel gap.
        rows = _raster(text, w, height=h, tiny=80 <= frame <= 84,
                       align="left" if frame in (57, 58, 59) else "center",
                       shift=-2 if frame in (27, 28) else 0)
        for i, a in enumerate(group, start):
            edits[frame, i] = a["w"], h, tuple(_tiles(rows, a["x"]-x0, 0, a["w"], h))
    for frame, labels in _STATS.items():
        for i, part in enumerate(parts[frame]):
            data = _stats(pkg, part, labels)
            if data is not None:
                edits[frame, i] = data
    return edits


def _slots(w, h):
    return [16*y+x for y in range(h//8) for x in range(w//8)]


def _place(pkg, edits):
    """Lay out wide objects first, sharing identical tiles when possible."""
    owned, reserved = set(), set()
    for i, frame in enumerate(pkg.frames()):
        for j, a in enumerate(pkg.parts(frame)):
            slots = {a["tile"] + n for n in _slots(a["w"], a["h"])}
            if (i, j) not in edits:
                reserved.update(slots)
            else:
                owned.update(slots)
    # An orphan with nonzero pixels might have a direct reader elsewhere.
    for tile in range(pkg.ntiles):
        if tile not in owned and tile not in reserved and any(map(any, pkg.pixel_rows(tile))):
            reserved.add(tile)
    allocations, writes = {}, {}
    for w, h, tiles in sorted(set(edits.values()), key=lambda z: (-z[1], -z[0], z[2])):
        offsets = _slots(w, h)
        options = []
        for start in range(pkg.ntiles-offsets[-1]):
            if start % 16 + w//8 > 16:
                continue
            if all(start+n not in reserved and writes.get(start+n, t) == t
                   for n, t in zip(offsets, tiles)):
                options.append((sum(start+n not in writes for n in offsets), start))
        if not options:
            raise ValueError(f"Cannot fit a {w}x{h} label object into the bike sprite sheet")
        first = min(options)[1]
        allocations[w, h, tiles] = first
        for n, tile in zip(offsets, tiles):
            writes[first+n] = tile
    return allocations, writes


def _bank(stock):
    hits = [(a-0x08000000, size) for _, kind, _, entries in archive.archives(stock)
            if kind == 0xcb05 for key, a, size in entries if key == 0x1289]
    if len(hits) != 1:
        raise ValueError("Expected one CB05:1289 bike sprite bank")
    start, size = hits[0]
    data = stock[start:start+size]
    # Released English leaves this resource untouched. The part numbers
    # and label bounds above apply to this layout only.
    if hashlib.sha256(data).hexdigest() != "79cf96d36250ba1520ea039a72f12028bba57b6c808204c8039cc73ab36bf631":
        raise ValueError("Unexpected or already edited bike sprite bank")
    return start, sprites.Package(data)


def build(stock):
    """Return a new cartridge and a JSON-compatible report for the revised edition."""
    base, pkg = _bank(stock)
    edits = _patterns(pkg)
    allocations, writes = _place(pkg, edits)
    out = bytearray(stock)
    for tile, data in writes.items():
        at = base + pkg.offs[4] + 32*tile
        out[at:at+32] = data
    frames = list(pkg.frames())
    for (i, j), key in edits.items():
        w, h, _ = key
        at = base + pkg.offs[2] + frames[i]["part_offset"] + 8*j
        flags, x, y, tile = struct.unpack_from("<HhhH", out, at)
        if flags & 12:
            raise ValueError("Unexpected flipped bike label")
        if h != sprites.SIZES[flags >> 8 & 3][flags >> 10 & 3][1]:
            # The new menu strip is 8px high, centered in a 16px slot.
            flags = (flags & 0xff) | {8: 0, 16: 0x100, 32: 0x500}[w]
            y += 4
        struct.pack_into("<HhhH", out, at, flags, x, y, (tile & 0xf000) | allocations[key])
    return bytes(out), {"resource": "1289", "frames": sorted({i for i, _ in edits}),
                        "parts": len(edits), "tiles": len(writes)}
