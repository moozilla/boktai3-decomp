"""Replace the pause screen kana in MP A597 without shifting the map.

Nine labels occupy the eighteen former kana tiles. Each tile fits two
three-pixel capitals and a gap after each. STATION and STR share ST.
SPR and STR share the last R. Only the map definition and tile bytes of
those labels may change. Digit slots updated by C are left alone.
"""
from collections import Counter
import struct
from tools.live_translation.tilemap import TileMap
from .graphics import _resource

# Five three-bit rows, top to bottom. The palette is the original cream
# background and red ink used by the Japanese glyphs.
FONT = {
    " ": "00000", "A": "25755", "B": "65656", "E": "74647", "I": "72227",
    "K": "55655", "L": "44447", "M": "57755", "N": "57775", "O": "75557",
    "P": "65644", "R": "65655", "S": "74317", "T": "72222", "V": "55552",
    "X": "55255",
}
KANAS = {*range(176, 193), 208}
WORDS = {
    (189, 177, 187): "  TIME",
    (181, 182, 187, 191): "STATION ",
    (177, 185, 190): "  VIT ",
    (180, 180, 186): "  SPR ",
    (183, 177, 185): "  STR ",
    (179, 176, 179, 187): "EXP     ",
    (184, 188): "NEXT",
    (192, 187, 178): "BANK  ",
    (186, 208, 187): "LOAN  ",
}


def _tile(pair):
    data = bytearray([0x44] * 32)
    for n, letter in enumerate(pair):
        for y, row in enumerate(FONT[letter], 1):
            for x in range(3):
                if int(row) & (4 >> x):
                    i = y * 4 + n * 2 + x // 2
                    data[i] ^= (4 ^ 1) << (4 * (x % 2))
    return bytes(data)


def build(stock):
    start = _resource(stock, 0xC091, 0xA597)
    original = stock[start:start + 18988]
    mp = TileMap(original)
    if mp.pack() != original:
        raise ValueError("Unexpected pause map layout")
    pairs = sorted({s[i:i + 2] for s in WORDS.values() for i in range(0, len(s), 2)} - {"  "})
    if len(pairs) > len(KANAS) or mp.tiles[1] != _tile("  "):
        raise ValueError("Pause labels exceed the existing type space")
    ids = dict(zip(pairs, sorted(KANAS)))
    ids["  "] = 1
    reads = {}
    labels = Counter()
    for w, h, _, grid in mp.layers:
        for y in range(2 * h):
            cells = [(grid[(y // 2) * w + x // 2], (y % 2) * 2 + x % 2) for x in range(w * 2)]
            row = [mp.metas[m][q] & 1023 for m, q in cells]
            x = 0
            while x < len(row):
                if row[x] not in KANAS:
                    x += 1
                    continue
                matched = next((key for key in WORDS if tuple(row[x:x+len(key)]) == key), None)
                if matched is None:
                    raise ValueError("Unrecognized pause label, refusing a shared-tile edit")
                text = WORDS[matched]
                labels[text.strip()] += 1
                for i in range(len(matched)):
                    cell = cells[x + i]
                    pair = text[2*i:2*i+2]
                    if reads.setdefault(cell, pair) != pair:
                        raise ValueError("Conflicting labels share a metatile")
                x += len(matched)

    for (m, q), pair in reads.items():
        tiles = list(mp.metas[m])
        # Discard the Japanese tile's flip bits, keep its palette bank.
        tiles[q] = (tiles[q] & 0xF000) | ids[pair]
        mp.metas[m] = tuple(tiles)
    for pair, tile in ids.items():
        mp.tiles[tile] = _tile(pair)
    data = mp.pack()
    if len(data) != len(original):
        raise ValueError("Pause map would resize its archive")
    result = bytearray(stock)
    result[start:start + len(data)] = data
    return bytes(result), {"labels": dict(labels), "tiles": len(pairs), "metatileCells": len(reads)}
# The on-screen button hints are sprites (530D), independent of the
# text and background banks. Keep the original button circles and reuse
# their ink color. Six rows of four pixels, except the narrower SELL.
HINT_FONT = {
    "A": "699f99", "B": "e9e99e", "C": "788887", "D": "e9999e", "E": "f8e88f",
    "F": "f8e888", "G": "788b97", "H": "99f999", "I": "e4444e", "J": "111196",
    "K": "9aca99", "L": "88888f", "M": "9ff999", "N": "9ddbb9", "O": "699996",
    "P": "e99e88", "Q": "6999a5", "R": "e99ea9", "S": "78611e", "T": "f44444",
    "U": "999996", "V": "999966", "W": "999ff9", "X": "996699", "Y": "996444",
    "Z": "f1248f",
}
# tile: (number of tiles, caption). The two contexts of かう have
# different translations. Frame 135 keeps the original suffix, and 129
# takes four unused tiles in the same sheet.
HINTS = {
    368: (4, "END"), 372: (5, "SWAP"), 377: (5, "SORT"), 384: (2, "SELL"),
    387: (3, "BUY"), 390: (4, "EQUIP"), 394: (4, "REMOVE"), 401: (5, "CONFIRM"),
    406: (5, "PLAY"), 411: (4, "STOP"), 417: (3, "BACK"), 420: (5, "ASSIGN"),
    425: (4, "USE"),
}


def _hint(count, text):
    narrow = 5 * len(text) > 8 * count
    bits, font = (3, FONT) if narrow else (4, HINT_FONT)
    if len(text) * (bits + 1) > 8 * count:
        raise ValueError(f"Button hint too wide: {text}")
    buf = bytearray(count * 32)
    for i, letter in enumerate(text):
        for y, row in enumerate(font[letter], 1):
            for dx in range(bits):
                if int(row, 16) & (1 << (bits - 1 - dx)):
                    x = 1 + i * (bits + 1) + dx
                    buf[x // 8 * 32 + 4 * y + x % 8 // 2] |= 1 << (4 * (x % 2))
    return buf


def hints(stock):
    from tools.assets.sprites import Package
    start = _resource(stock, 0xCB05, 0x530D)
    pkg = Package(memoryview(stock)[start:])
    frames = list(pkg.frames())
    at = start + pkg.offs[2] + frames[129]["part_offset"] + 8 + 6
    sheet = start + pkg.offs[4]
    if struct.unpack_from("<H", stock, at)[0] != 386 or any(stock[sheet + 425 * 32:sheet + 429 * 32]):
        raise ValueError("Unexpected button strip")
    out = bytearray(stock)
    struct.pack_into("<H", out, at, 425)
    for tile, (count, text) in HINTS.items():
        offset = sheet + tile * 32
        out[offset:offset + count * 32] = _hint(count, text)
    return bytes(out), {"labels": [s for _, s in HINTS.values()], "movedFrames": [129]}
