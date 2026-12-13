"""Studio's private, read-only course browser and compiler preview.

All art is decoded on demand from the local image. Only serve fixed resource
IDs and static files. POST returns the edit plan, never the image or a path.
"""
import functools
import io
import json
from pathlib import Path
import re
import struct
import sys

HERE = Path(__file__).resolve().parent
STATIC = {
    "/bike": ("bike.html", "text/html; charset=utf-8"),
    "/bike.html": ("bike.html", "text/html; charset=utf-8"),
    "/static/bike.css": ("bike.css", "text/css"),
    "/static/bike.js": ("bike.js", "text/javascript"),
    "/static/bike-model.mjs": ("bike-model.mjs", "text/javascript"),
}


@functools.lru_cache(maxsize=1)
def _modules():
    # Loaded on first use, not when Studio serves unrelated pages.
    sys.path.insert(0, str(HERE.parents[1]))
    from tools.gclsubset import courses
    from tools.assets import bigsprites, indexed_tiles, tilesets
    return courses, bigsprites, indexed_tiles, tilesets


def _asset(label, key):
    courses, _, _, maps = _modules()
    rom = courses.p._bank().rom
    for name, addr, n in maps.entries(rom, label):
        if name == key:
            at = addr - courses.p.ROM
            return rom[at:at+n]
    raise ValueError(f"missing bike resource {key:04X}")


def _palette(data, offset, count):
    return [tuple(((v >> b) & 31)*255//31 for b in (0, 5, 10))
            for v in struct.unpack_from(f"<{count}H", data, offset)]


def _png(image):
    out = io.BytesIO()
    image.save(out, "PNG")
    return out.getvalue()


def _tiles(tiles, count, entries, colors, first=0):
    """Apply GBA screen entries to a 4bpp character sheet."""
    import numpy as np
    from PIL import Image
    _, _, indexed, _ = _modules()
    source = indexed.tiles_to_pixels(tiles, count, cols=1).reshape(count, 8, 8)
    h, w = entries.shape
    ix = ((entries & 1023) - first).astype(int)
    if np.any(ix < 0) or np.any(ix >= count):
        raise ValueError("tile outside the bike character bank")
    cell = source[ix]
    cell = np.where((entries & 0x400)[..., None, None], cell[..., ::-1], cell)
    cell = np.where((entries & 0x800)[..., None, None], cell[..., ::-1, :], cell)
    palettes = np.asarray([(*rgb, 255 if i % 16 else 0) for i, rgb in enumerate(colors)], dtype=np.uint8)
    pixels = palettes[cell + ((entries >> 12) * 16)[..., None, None]]
    return Image.fromarray(pixels.transpose(0, 2, 1, 3, 4).reshape(h*8, w*8, 4))


@functools.lru_cache(maxsize=24)
def art(key, light):
    """A 160px strip of pages with its static BG3 backdrop below."""
    import numpy as np
    from PIL import Image
    courses, _, _, maps = _modules()
    rom = courses.p._bank().rom
    info = courses.summary(key)
    if light not in ("day", "night") or info[light] is None:
        raise ValueError("no such palette for this ride")
    colors = _palette(_asset("t92B3", info[light]), 20, 256)
    bank = courses.BANKS[info["bank"]]
    start = bank["tiles"] - courses.p.ROM
    maps_at = bank["map"] - courses.p.ROM
    entries = np.frombuffer(rom, "<u2", 80*bank["pages"], maps_at)
    entries = entries.reshape(-1, 20, 4).transpose(1, 0, 2).reshape(20, -1)
    pages = _tiles(rom[start:start+bank["count"]*32], bank["count"], entries, colors)
    out = Image.new("RGBA", (pages.width, 320))
    out.paste(pages)
    # PaletteFade_SetupBackground uses layer zero of 752F or 2594.
    # Keep the static sky separate from the scrolling BG2. The animated
    # palette and scanline effects belong to the game, not the preview.
    raw, _ = maps.unpack_map(_asset("map", 0x752F if info["night"] else 0x2594))
    _, ntiles, nmeta, first, layer, data, defs = struct.unpack_from("<4H3I", raw, 4)
    w, h, _, at = struct.unpack_from("<2H2I", raw, layer)
    lookup = np.frombuffer(raw, "<u2", nmeta*4, defs).reshape(-1, 2, 2)
    cells = np.frombuffer(raw, "<u2", w*h, at).reshape(h, w)
    entries = lookup[cells].transpose(0, 2, 1, 3).reshape(h*2, w*2)
    sky = _tiles(raw[data:], ntiles, entries[:20], colors, first)
    out.paste(sky, (0, 160))
    return _png(out)


@functools.lru_cache(maxsize=1)
def object_art():
    """AE8E frame base + 87E6 sequence commands, in each frame's 9B1B palette."""
    from PIL import Image
    courses, sprites, _, _ = _modules()
    bank = sprites.BigSprites(courses.p._bank().rom)
    base = next(record[5] for record in bank.records if record[0] == 0xAE8E)
    palettes = _asset("t9B1B", 0xC5E9)
    sequences = _asset("anm", 0x87E6)
    out = Image.new("RGBA", (48*5, 64))
    # SceneEffect_ExecuteCommandList → Collectible_Spawn/SpriteDrop_Spawn.
    # The sequence frame index is relative to the start of AE8E. Some
    # commands reference frames shared with the following resource records.
    for kind, (sequence, variant) in enumerate(((0, 0), (3, 0), (2, 0), (2, 1), (0, 1))):
        count, offset = struct.unpack_from("<xBH", sequences, 4+4*sequence)
        command, = struct.unpack_from("<H", sequences, offset+2*count*variant)
        frame = struct.unpack_from("<BBHII", bank.d, bank.frames_at+base+12*(command >> 6))
        palette = _palette(palettes, 4+frame[2]*32, 16)
        parts = [struct.unpack_from("<BBbb", bank.d, bank.parts_at+frame[4]+i*4)
                 for i in range(frame[0])]
        x, y = min(part[2] for part in parts), min(part[3] for part in parts)
        out.paste(bank.render(frame, palette), (kind*48+24+x, 64+y))
    return _png(out)


def catalog():
    courses, *_ = _modules()
    presets = {k: dict(row, source=courses.preset(k)) for k, row in courses.rides.PRESETS.items()}
    return dict(courses=[courses.summary(i) for i in courses.ids()], kinds=courses.KINDS, presets=presets,
                minimum=courses.MIN_WIDTH, maximum=courses.MAX_WIDTH,
                finish=courses.FINISH, tail=courses.TAIL)


def detail(key):
    courses, *_ = _modules()
    return dict(courses.describe(key), scripts=courses.trial(key))


def preview(source):
    courses, *_ = _modules()
    courses.validate(source)
    return courses.rebuild({source["id"]: source})[1]


def route(handler, method):
    path = handler.path
    if path not in STATIC and path != "/api/bike" and not path.startswith("/api/bike/"):
        return False
    try:
        if method == "POST" and path == "/api/bike":
            size = int(handler.headers.get("Content-Length", 0))
            if not 0 < size <= 65536:
                raise ValueError("expected one course under 64 KiB")
            handler.send(200, preview(json.loads(handler.rfile.read(size))))
        elif method != "GET":
            handler.send(405, {"error": "unsupported bike request"})
        elif path in STATIC:
            filename, kind = STATIC[path]
            handler.send(200, (HERE / filename).read_bytes(), kind)
        elif path == "/api/bike":
            handler.send(200, catalog())
        elif path == "/api/bike/objects.png":
            handler.send(200, object_art(), "image/png")
        elif match := re.fullmatch(r"/api/bike/(\d{4})(?:/(day|night)\.png)?", path):
            key = int(match[1])
            if match[2]:
                handler.send(200, art(key, match[2]), "image/png")
            else:
                handler.send(200, detail(key))
        else:
            handler.send(404, {"error": "unknown bike route"})
    except (ValueError, RecursionError) as exc:
        handler.send(400, {"error": str(exc)})
    except (OSError, ImportError):
        handler.send(503, {"error": "Bike preview needs baserom.gba, Node and the project environment."})
    return True
