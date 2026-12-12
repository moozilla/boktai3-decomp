#!/usr/bin/env python3
"""Verify which ROM data the project's tools can round-trip, and record it.

  build/venv/bin/python tools/data_roundtrip.py          check everything, write the manifest
  build/venv/bin/python tools/data_roundtrip.py --dry    check and summarize only

Reads the ROM (local only). For every block a codec supports it decodes the
bytes to an editable, meaningful form (PNG for pixels, JSON with named fields,
WAV for samples, CSV, text), serializes that form, parses it back, re-encodes
it and compares with the ROM. Blocks that come back byte-exact are written to
symbols/data_roundtrip.csv (ranges and tool names only, no ROM content), which
tools/romdata.py and tools/progress.py read without the ROM
(docs/DATA_TRACKING.md).

Levels:
  exact       uncompressed: the editable form re-encodes to the stored bytes
  lz-exact    LZ77: the decompressed content round-trips, and tools/lz77.py
              recompresses it to the stored bytes
  lz-content  LZ77: the decompressed content round-trips; recompression differs

Codecs (tool column): datafmt (text bank, actor registry, archive containers),
palette (92B3 palettes, the 9B1B pool), font (A635), tileset (the CEEF library),
map (C091 MP maps), sprite (CB05 packages, the 98F5 large sprites), animation
(922E anm sequences), m4a (PCM and wave samples, voicegroups, keysplit tables, the
player table, the song table); song headers and track streams are the datafmt
m4a_songs range; gclsubset/director (cutscene messages and all pointer levels);
romsource (registry date, common OBJ sheets, forging, items and runtime tables), objects
(compiler filenames, library references, newlib and orbit callbacks),
c (ROM data a C unit defines as .rodata, symbols/c_rodata.csv).
Unknown fields stay as raw named numbers in the
JSON, as in data/ (docs/DATA.md); a block whose bytes fall outside every known
section (nonzero gaps) is not counted.
"""
import argparse
import csv
import io
import json
import os
import struct
import sys
import tempfile
import wave

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
for p in ("tools", "tools/assets", "tools/studio"):
    sys.path.insert(0, os.path.join(ROOT, p))

import numpy as np  # noqa: E402
from PIL import Image  # noqa: E402

import archive  # noqa: E402
from assets.indexed_tiles import tiles_to_pixels, pixels_to_tiles  # noqa: E402
import lz77  # noqa: E402
import m4a  # noqa: E402
import romsource  # noqa: E402
from assets import object_data  # noqa: E402
from romlib import load_rom  # noqa: E402

ROM_BASE = 0x08000000
OUT = os.path.join(ROOT, "symbols", "data_roundtrip.csv")
GRAY = [v for i in range(16) for v in (i * 17,) * 3]


# ---------- editable forms ----------

def via_json(obj):
    return json.loads(json.dumps(obj))


def png_roundtrip(pixels):
    """2-D array of palette indices -> indexed PNG -> back."""
    img = Image.fromarray(np.asarray(pixels, dtype=np.uint8), "P")
    img.putpalette(GRAY + [0] * (768 - len(GRAY)))
    f = io.BytesIO()
    img.save(f, "PNG")
    f.seek(0)
    return np.array(Image.open(f))


def tiles_roundtrip(data, n, tw=1, th=1, cols=16):
    return pixels_to_tiles(png_roundtrip(tiles_to_pixels(data, n, tw, th, cols)), n, tw, th, cols)


def color(v):
    c = [v & 31, v >> 5 & 31, v >> 10 & 31]
    return c + [1] if v & 0x8000 else c


def uncolor(c):
    return c[0] | c[1] << 5 | c[2] << 10 | (0x8000 if len(c) > 3 and c[3] else 0)


def colors(b):
    return [color(v) for v in struct.unpack(f"<{len(b) // 2}H", b)]


def uncolors(cs):
    return struct.pack(f"<{len(cs)}H", *[uncolor(c) for c in cs])


def padded(content, size):
    """content then zero padding up to size, or None if content is longer."""
    return content + bytes(size - len(content)) if len(content) <= size else None


class Layout:
    """A byte buffer filled section by section; bytes no section wrote must be zero."""

    def __init__(self, size):
        self.b = bytearray(size)

    def put(self, at, data):
        self.b[at:at + len(data)] = data


# ---------- codecs: each returns the re-encoded bytes (or raises) ----------

def palette_92B3(raw):
    d = via_json({"header": list(struct.unpack_from("<10H", raw)), "colors": colors(raw[20:532])})
    return padded(struct.pack("<10H", *d["header"]) + uncolors(d["colors"]), len(raw))


def palette_pool(raw):
    count, unk = struct.unpack_from("<HH", raw)
    d = via_json({"unknown": unk, "palettes": [colors(raw[4 + 32 * i:36 + 32 * i]) for i in range(count)]})
    out = struct.pack("<HH", len(d["palettes"]), d["unknown"]) + b"".join(uncolors(p) for p in d["palettes"])
    return padded(out, len(raw))


def font(raw):
    count, b2, b3, o8, o16 = struct.unpack_from("<HBBII", raw)
    n16 = (len(raw) - o16) // 128
    d = via_json({"glyphs_8x16": count, "b2": b2, "b3": b3, "offset_8x16": o8, "offset_16x16": o16,
                  "glyphs_16x16": n16})
    small = tiles_roundtrip(raw[o8:o8 + count * 64], count, 1, 2)
    big = tiles_roundtrip(raw[o16:o16 + n16 * 128], n16, 2, 2)
    L = Layout(len(raw))
    L.put(0, struct.pack("<HBBII", d["glyphs_8x16"], d["b2"], d["b3"], d["offset_8x16"], d["offset_16x16"]))
    L.put(d["offset_8x16"], small)
    L.put(d["offset_16x16"], big)
    return bytes(L.b)


def tileset_library(raw):
    n, = struct.unpack_from("<H", raw)
    head = list(struct.unpack_from("<5H", raw, 2))
    T, I, D = struct.unpack_from("<III", raw, 0xC)
    sets = []
    for i in range(n):
        sid, k, o = struct.unpack_from("<HHI", raw, T + 8 * i)
        sets.append({"id": sid, "index_offset": o, "tiles": list(struct.unpack_from(f"<{k}H", raw, I + o))})
    ntiles = (len(raw) - D) // 32
    d = via_json({"header": head, "table": T, "index": I, "pool": D, "pool_tiles": ntiles, "tilesets": sets})
    L = Layout(len(raw))
    L.put(0, struct.pack("<H5HIII", len(d["tilesets"]), *d["header"], d["table"], d["index"], d["pool"]))
    for i, s in enumerate(d["tilesets"]):
        L.put(d["table"] + 8 * i, struct.pack("<HHI", s["id"], len(s["tiles"]), s["index_offset"]))
        L.put(d["index"] + s["index_offset"], struct.pack(f"<{len(s['tiles'])}H", *s["tiles"]))
    L.put(d["pool"], tiles_roundtrip(raw[D:D + 32 * ntiles], ntiles, cols=32))
    return bytes(L.b)


def grid_rows(b, at, w, h):
    g = np.frombuffer(b[at:at + 2 * w * h], dtype="<u2")
    if w % 16 == 0 and h % 16 == 0 and w and h:
        g = g.reshape(h // 16, w // 16, 16, 16).transpose(0, 2, 1, 3)
    return g.reshape(h, w).tolist()


def grid_bytes(rows, w, h):
    g = np.asarray(rows, dtype="<u2").reshape(h, w)
    if w % 16 == 0 and h % 16 == 0 and w and h:
        g = g.reshape(h // 16, 16, w // 16, 16).transpose(0, 2, 1, 3)
    return g.astype("<u2").tobytes()


def mp_map(b):
    """An MP map (decompressed): JSON with layers, metatiles and own tiles as PNG."""
    if b[:4] != b"MP\0\0":
        raise ValueError("not MP")
    nl, nt, nm, h0 = struct.unpack_from("<4H", b, 4)
    tab, tiles, defs = struct.unpack_from("<III", b, 0xC)
    layers = []
    for i in range(nl):
        w, h, name, off = struct.unpack_from("<HHII", b, tab + 12 * i)
        layers.append({"width": w, "height": h, "name": name, "offset": off, "grid": grid_rows(b, off, w, h)})
    metas = [[{"tile": e & 0x3FF, "hflip": e >> 10 & 1, "vflip": e >> 11 & 1, "bank": e >> 12}
              for e in struct.unpack_from("<4H", b, defs + 8 * i)] for i in range(nm)]
    d = via_json({"size": len(b), "tiles": nt, "h0": h0, "layer_table": tab, "tile_data": tiles,
                  "metatile_table": defs, "layers": layers, "metatiles": metas})
    L = Layout(d["size"])
    L.put(0, b"MP\0\0" + struct.pack("<4HIII", len(d["layers"]), d["tiles"], len(d["metatiles"]), d["h0"],
                                       d["layer_table"], d["tile_data"], d["metatile_table"]))
    for i, ly in enumerate(d["layers"]):
        L.put(d["layer_table"] + 12 * i, struct.pack("<HHII", ly["width"], ly["height"], ly["name"], ly["offset"]))
        L.put(ly["offset"], grid_bytes(ly["grid"], ly["width"], ly["height"]))
    if d["tile_data"]:
        L.put(d["tile_data"], tiles_roundtrip(b[tiles:tiles + 32 * nt], nt))
    L.put(d["metatile_table"], b"".join(struct.pack("<4H", *[e["tile"] | e["hflip"] << 10 | e["vflip"] << 11 | e["bank"] << 12
                                                              for e in m]) for m in d["metatiles"]))
    return bytes(L.b)


def sprite_package(raw):
    pal, nf, na, np_, nk, nt = struct.unpack_from("<6H", raw)
    of, oa, op, ok, ot = struct.unpack_from("<5I", raw, 0xC)
    frames = [dict(zip(("id", "parts", "unknown", "x", "y", "w", "h", "part_offset"),
                       struct.unpack_from("<HHIhhHHI", raw, of + 20 * i))) for i in range(nf)]
    anims = [dict(zip(("id", "keys", "key_offset"), struct.unpack_from("<HHI", raw, oa + 8 * i))) for i in range(na)]
    parts = []
    for i in range(np_):
        attr, x, y, t = struct.unpack_from("<HhhH", raw, op + 8 * i)
        parts.append({"attr": attr, "x": x, "y": y, "tile": t & 0xFFF, "bank": t >> 12})
    keys = [dict(zip(("frame", "duration"), struct.unpack_from("<HH", raw, ok + 4 * i))) for i in range(nk)]
    d = via_json({"palette": pal, "offsets": [of, oa, op, ok, ot], "frames": frames, "animations": anims,
                  "parts": parts, "keys": keys, "tiles": nt})
    of, oa, op, ok, ot = d["offsets"]
    L = Layout(len(raw))
    L.put(0, struct.pack("<6H5I", d["palette"], len(d["frames"]), len(d["animations"]), len(d["parts"]),
                         len(d["keys"]), d["tiles"], of, oa, op, ok, ot))
    for i, f in enumerate(d["frames"]):
        L.put(of + 20 * i, struct.pack("<HHIhhHHI", *[f[k] for k in ("id", "parts", "unknown", "x", "y", "w", "h", "part_offset")]))
    for i, a in enumerate(d["animations"]):
        L.put(oa + 8 * i, struct.pack("<HHI", a["id"], a["keys"], a["key_offset"]))
    for i, p in enumerate(d["parts"]):
        L.put(op + 8 * i, struct.pack("<HhhH", p["attr"], p["x"], p["y"], p["tile"] | p["bank"] << 12))
    for i, k in enumerate(d["keys"]):
        L.put(ok + 4 * i, struct.pack("<HH", k["frame"], k["duration"]))
    L.put(ot, tiles_roundtrip(raw[ot:ot + 32 * nt], nt))
    return bytes(L.b)


OBJ_SIZES = {0: [(8, 8), (16, 16), (32, 32), (64, 64)],   # GBA OBJ (width, height) by shape, size
             1: [(16, 8), (32, 8), (32, 16), (64, 32)],
             2: [(8, 16), (8, 32), (16, 32), (32, 64)]}


def large_sprites(raw):
    """The 98F5 large sprite resource (tools/assets/bigsprites.py): JSON with one
    record per sprite, its frames and each frame's OBJ parts, and one indexed
    PNG per sprite (a row per frame, the frame's parts side by side, each part
    a w x h image). Every offset and count is derived on re-encoding: records,
    frames, parts and tiles are stored in order without gaps."""
    h0, count, h8, pix, fra, par = struct.unpack_from("<6I", raw)
    nframes = (par - fra) // 12
    recs = [struct.unpack_from("<IBBBBI", raw, 0x18 + 12 * i) for i in range(count)]
    sprites, sheets = [], []
    for i, (name, w, h, cx, cy, fo) in enumerate(recs):
        fend = recs[i + 1][5] if i + 1 < count else 12 * nframes
        frames, rows = [], []
        for o in range(fo, fend, 12):
            nparts, ntiles, palette, po, pt = struct.unpack_from("<BBHII", raw, fra + o)
            parts, imgs, t = [], [], 0
            for k in range(nparts):
                attr, flags, x, y = struct.unpack_from("<BBbb", raw, par + pt + 4 * k)
                pw, ph = OBJ_SIZES[attr & 3][attr >> 2 & 3]
                n = pw * ph // 64
                imgs.append(tiles_to_pixels(raw[pix + po + 32 * t:], 1, pw // 8, ph // 8, 1))
                t += n
                parts.append({"shape": attr & 3, "size": attr >> 2 & 3, "attr_high": attr >> 4,
                              "flags": flags, "x": x, "y": y})
            if t != ntiles:
                raise ValueError(f"frame at {o:X}: {ntiles} tiles, parts use {t}")
            frames.append({"palette": palette, "parts": parts})
            rows.append(imgs)
        sprites.append({"name": f"{name:04X}" if name < 0x10000 else f"{name:08X}", "width": w, "height": h,
                        "center": [cx, cy], "frames": frames})
        sw = max([sum(m.shape[1] for m in r) for r in rows] + [8])
        sheet = np.zeros((max(8, sum(max([m.shape[0] for m in r] + [8]) for r in rows)), sw), np.uint8)
        y = 0
        for r in rows:
            x = 0
            for m in r:
                sheet[y:y + m.shape[0], x:x + m.shape[1]] = m
                x += m.shape[1]
            y += max([m.shape[0] for m in r] + [8])
        sheets.append(png_roundtrip(sheet))
    end = par + 4 * sum(len(f["parts"]) for s in sprites for f in s["frames"])
    d = via_json({"header": [h0, h8], "padding": len(raw) - end, "sprites": sprites})
    # re-encode from the JSON and the sheets
    recs, frames, parts, tiles = [], [], [], []
    for s, sheet in zip(d["sprites"], sheets):
        recs.append(struct.pack("<IBBBBI", int(s["name"], 16), s["width"], s["height"], *s["center"],
                                12 * len(frames)))
        y = 0
        for f in s["frames"]:
            x, rh, ft = 0, 8, []
            for p in f["parts"]:
                pw, ph = OBJ_SIZES[p["shape"]][p["size"]]
                ft.append(pixels_to_tiles(sheet[y:y + ph, x:x + pw], 1, pw // 8, ph // 8, 1))
                x, rh = x + pw, max(rh, ph)
            y += rh
            ft = b"".join(ft)
            frames.append(struct.pack("<BBHII", len(f["parts"]), len(ft) // 32, f["palette"],
                                      sum(map(len, tiles)), 4 * len(parts)))
            tiles.append(ft)
            parts += [struct.pack("<BBbb", p["shape"] | p["size"] << 2 | p["attr_high"] << 4, p["flags"], p["x"], p["y"])
                      for p in f["parts"]]
    pix = 0x18 + 12 * len(recs)
    fra = pix + sum(map(len, tiles))
    par = fra + 12 * len(frames)
    return (struct.pack("<6I", d["header"][0], len(recs), d["header"][1], pix, fra, par) + b"".join(recs)
            + b"".join(tiles) + b"".join(frames) + b"".join(parts) + bytes(d["padding"]))


def animation_script(raw):
    """An anm (922E) entry: sequences of u16 keys. JSON per sequence: the
    record's two bytes (low nibble flags, high nibble and second byte counts
    whose meaning is open) and its keys as frame (key >> 6) and duration (low
    six bits). Offsets and the key total are derived; the entry ends in four
    zero bytes, padded to a word."""
    n, nk = struct.unpack_from("<HH", raw)
    recs = [struct.unpack_from("<BBH", raw, 4 + 4 * i) for i in range(n)]
    offs = [o for *_, o in recs] + [(recs[0][2] if n else 4 + 4 * n) + 2 * nk]
    seqs = [{"flags": b0 & 15, "group": b0 >> 4, "count": b1,
             "keys": [{"frame": k >> 6, "duration": k & 63}
                      for k in struct.unpack_from(f"<{(offs[i + 1] - offs[i]) // 2}H", raw, offs[i])]}
            for i, (b0, b1, _) in enumerate(recs)]
    d = via_json({"sequences": seqs})
    head, keys = [], []
    at = 4 + 4 * len(d["sequences"])
    for s in d["sequences"]:
        head.append(struct.pack("<BBH", s["flags"] | s["group"] << 4, s["count"], at + 2 * len(keys)))
        keys += [k["frame"] << 6 | k["duration"] for k in s["keys"]]
    out = struct.pack("<HH", len(d["sequences"]), len(keys)) + b"".join(head) + struct.pack(f"<{len(keys)}H", *keys)
    return out + bytes(4 + -len(out) % 4)


def hp_terrain(b):
    """HP terrain (decompressed, from "HP"): grid, boxes, paths, nav meshes (tools/assets/hp.py)."""
    if b[:4] != b"HP\0\0":
        raise ValueError("not HP")
    go, bo, po, no = struct.unpack_from("<4I", b, 4)
    g0, w, h, ox, oy = struct.unpack_from("<IHHhh", b, go)
    cells = [dict(zip(("height", "tile", "flags"), struct.unpack_from("<BBH", b, go + 12 + 4 * i))) for i in range(w * h)]
    boxes = [dict(zip(("x0", "z0", "x1", "z1", "y0", "y1", "name"), struct.unpack_from("<4HBBH", b, bo + 4 + 12 * i)))
             for i in range(struct.unpack_from("<I", b, bo)[0])]
    paths = []
    for i in range(struct.unpack_from("<I", b, po)[0]):
        n, off = struct.unpack_from("<HH", b, po + 4 + 4 * i)
        paths.append({"offset": off, "points": [dict(zip(("x", "z", "wait", "dir", "flags"),
                                                          struct.unpack_from("<HHBBH", b, po + off + 8 * k))) for k in range(n)]})
    meshes = []
    if no:
        for i in range(struct.unpack_from("<I", b, no)[0]):
            mo, = struct.unpack_from("<I", b, no + 4 + 4 * i)
            o = no + mo
            nr, npo, nx, ro, pto, xo = struct.unpack_from("<HHIIII", b, o)
            meshes.append({"offset": mo, "rect_offset": ro, "portal_offset": pto, "extra_offset": xo,
                           "rects": [{"x0": r[0], "z0": r[1], "x1": r[2], "z1": r[3], "portals": list(r[4:])}
                                     for r in (b[o + ro + 16 * k:o + ro + 16 * k + 16] for k in range(nr))],
                           "portals": [dict(zip(("x", "z", "u", "rect_a", "rect_b", "unknown"),
                                                struct.unpack_from("<HHHBBI", b, o + pto + 12 * k))) for k in range(npo)],
                           "extra": list(struct.unpack_from(f"<{nx}H", b, o + xo))})
    d = via_json({"size": len(b), "offsets": [go, bo, po, no], "grid_word": g0, "width": w, "height": h,
                  "origin": [ox, oy], "cells": cells, "boxes": boxes, "paths": paths, "nav": meshes})
    go, bo, po, no = d["offsets"]
    L = Layout(d["size"])
    L.put(0, b"HP\0\0" + struct.pack("<4I", go, bo, po, no))
    L.put(go, struct.pack("<IHHhh", d["grid_word"], d["width"], d["height"], *d["origin"]))
    L.put(go + 12, b"".join(struct.pack("<BBH", c["height"], c["tile"], c["flags"]) for c in d["cells"]))
    L.put(bo, struct.pack("<I", len(d["boxes"])) + b"".join(
        struct.pack("<4HBBH", *[x[k] for k in ("x0", "z0", "x1", "z1", "y0", "y1", "name")]) for x in d["boxes"]))
    L.put(po, struct.pack("<I", len(d["paths"])))
    for i, pa in enumerate(d["paths"]):
        L.put(po + 4 + 4 * i, struct.pack("<HH", len(pa["points"]), pa["offset"]))
        L.put(po + pa["offset"], b"".join(struct.pack("<HHBBH", *[q[k] for k in ("x", "z", "wait", "dir", "flags")])
                                          for q in pa["points"]))
    if no:
        L.put(no, struct.pack("<I", len(d["nav"])))
        for i, m in enumerate(d["nav"]):
            o = no + m["offset"]
            L.put(no + 4 + 4 * i, struct.pack("<I", m["offset"]))
            L.put(o, struct.pack("<HHIIII", len(m["rects"]), len(m["portals"]), len(m["extra"]),
                                 m["rect_offset"], m["portal_offset"], m["extra_offset"]))
            L.put(o + m["rect_offset"], b"".join(bytes([r["x0"], r["z0"], r["x1"], r["z1"], *r["portals"]]) for r in m["rects"]))
            L.put(o + m["portal_offset"], b"".join(struct.pack("<HHHBBI", *[q[k] for k in ("x", "z", "u", "rect_a", "rect_b", "unknown")])
                                                   for q in m["portals"]))
            L.put(o + m["extra_offset"], struct.pack(f"<{len(m['extra'])}H", *m["extra"]))
    return bytes(L.b)


def pcm_sample(raw):
    typ, status, freq, loop, size = struct.unpack_from("<HHIII", raw)
    data = raw[16:]
    f = io.BytesIO()
    with wave.open(f, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(1)
        w.setframerate(max(1, round(freq / 1024)))
        w.writeframes(bytes(x ^ 0x80 for x in data))   # signed 8-bit -> WAV's unsigned
    meta = via_json({"type": typ, "status": status, "freq": freq, "loop_start": loop, "size": size})
    f.seek(0)
    with wave.open(f, "rb") as w:
        pcm = bytes(x ^ 0x80 for x in w.readframes(w.getnframes()))
    return struct.pack("<HHIII", meta["type"], meta["status"], meta["freq"], meta["loop_start"], meta["size"]) + pcm


def wave_sample(raw):
    d = via_json({"samples": [v for x in raw for v in (x >> 4, x & 15)]})
    s = d["samples"]
    return bytes(s[i] << 4 | s[i + 1] for i in range(0, len(s), 2))


VOICE = ("type", "key", "length", "pan_sweep", "pointer", "attack", "decay", "sustain", "release")


def voicegroup(raw):
    d = via_json([dict(zip(VOICE, struct.unpack_from("<BBBBIBBBB", raw, 12 * i))) for i in range(len(raw) // 12)])
    return b"".join(struct.pack("<BBBBIBBBB", *[v[k] for k in VOICE]) for v in d)


def empty_song(raw):
    """Zero-track MP2K header. The shared tone word belongs to the first PCM sample."""
    tracks, blocks, priority, reverb = struct.unpack("<4B", raw)
    if tracks:
        raise ValueError("song requires a track list")
    row = via_json(dict(tracks=[], blocks=blocks, priority=priority, reverb=reverb))
    return struct.pack("<4B", len(row["tracks"]), row["blocks"], row["priority"], row["reverb"])


def song_table(raw):
    rows = [f"song_{p:08X},{ms},{me}" for p, ms, me in struct.iter_unpack("<IHH", raw)]
    text = "song,player,unused\n" + "\n".join(rows) + "\n"
    out = b""
    for r in csv.DictReader(io.StringIO(text)):
        out += struct.pack("<IHH", int(r["song"][5:], 16), int(r["player"]), int(r["unused"]))
    return out


def lz_greedy(data, min_disp):
    """tools/lz77.py's greedy compressor (longest match, nearest first) with
    hash chains, for any minimum displacement (lz77.compress uses 2)."""
    out = bytearray([0x10, len(data) & 0xFF, len(data) >> 8 & 0xFF, len(data) >> 16 & 0xFF])
    chains, i, n = {}, 0, len(data)

    def index(k):
        if k + 3 <= n:
            chains.setdefault(data[k:k + 3], []).append(k)
    pos = 0  # positions below pos are indexed
    while i < n:
        flag_pos = len(out)
        out.append(0)
        flags = 0
        for bit in range(8):
            if i >= n:
                break
            while pos <= i - min_disp:
                index(pos)
                pos += 1
            best_len = best_disp = 0
            for j in reversed(chains.get(data[i:i + 3], ())):
                if i - j > 0x1000:
                    break
                ln = 3
                while ln < 18 and i + ln < n and data[j + ln] == data[i + ln]:
                    ln += 1
                if ln > best_len:
                    best_len, best_disp = ln, i - j
                    if ln == 18:
                        break
            if best_len >= 3:
                x = (best_len - 3) << 12 | (best_disp - 1)
                out += bytes([x >> 8, x & 0xFF])
                flags |= 0x80 >> bit
                i += best_len
            else:
                out.append(data[i])
                i += 1
        out[flag_pos] = flags
    return bytes(out)


# ---------- the checks ----------

class Results:
    def __init__(self):
        self.rows, self.failed = [], {}

    def check(self, start, raw, codec, what, tool, level="exact"):
        why = "differs"
        try:
            ok = codec(raw) == raw
        except Exception as e:  # a codec that cannot read a block does not count it
            ok, why = False, f"{type(e).__name__}: {e}"
        if ok:
            self.rows.append([start, start + len(raw), what, tool, level])
        else:
            self.failed.setdefault((what, tool), []).append(f"{start:08X} ({why})")
        return ok

    def add(self, start, end, what, tool, level):
        self.rows.append([start, end, what, tool, level])


def check_sources(rom, R):
    for u in romsource.SOURCES:
        R.check(u.start, u.raw(rom), lambda raw: u.codec.encode(u.codec.decode(raw)),
                u.description, f"romsource/{u.name}")


def check_datafmt(rom, R):
    import datafmt
    from symbolize import load_func_names
    names = load_func_names()
    for e in datafmt.load_manifest():
        mod = e.module()
        raw = rom[e.start - ROM_BASE:e.end - ROM_BASE]
        if e.format == "resource_archive":
            continue  # the containers are checked in check_archives, the entries per kind
        if hasattr(mod, "decode") and hasattr(mod, "encode"):
            got = datafmt.to_bytes(mod.encode(mod.decode(rom, e.start, e.end, names), e.start, e.end))
        else:
            with tempfile.TemporaryDirectory() as tmp:
                path = os.path.join(tmp, "src")
                mod.extract(rom, e.start, e.end, path)
                got = datafmt.to_bytes(mod.encode_path(path, e.start, e.end))
        R.check(e.start, raw, lambda _r, got=got: got, e.name, f"datafmt/{e.format}")


def check_archives(rom, R):
    """Container headers from the entry list, then each entry by its kind."""
    entry_codecs = {"t92B3": (palette_92B3, "palette"), "t9B1B": (palette_pool, "palette"),
                    "fnt": (font, "font"), "ptn": (tileset_library, "tileset"), "tCB05": (sprite_package, "sprite"),
                    "t98F5": (large_sprites, "sprite"), "anm": (animation_script, "animation")}
    for label, _, base, ents in archive.archives(rom):
        o = base - ROM_BASE
        count, ho, oo, do = struct.unpack_from("<4I", rom, o)
        hashes = [h for h, _, _ in ents]
        offs = [a - base for _, a, _ in ents]

        def container(raw, count=count, oo=oo, do=do, hashes=hashes, offs=offs):
            d = via_json({"entries": [{"name": h, "offset": x} for h, x in zip(hashes, offs)],
                          "hash_table": 0x10, "offset_table": oo, "data": do})
            L = Layout(d["data"])
            L.put(0, struct.pack("<4I", len(d["entries"]), d["hash_table"], d["offset_table"], d["data"]))
            L.put(d["hash_table"], struct.pack(f"<{count}H", *[e["name"] for e in d["entries"]]))
            L.put(d["offset_table"], struct.pack(f"<{count}I", *[e["offset"] for e in d["entries"]]))
            return bytes(L.b)
        R.check(base, rom[o:o + do], container, f"{label} container", "datafmt/resource_archive")
        for h, a, size in ents:
            raw = rom[a - ROM_BASE:a - ROM_BASE + size]
            if label in entry_codecs:
                codec, tool = entry_codecs[label]
                R.check(a, raw, codec, label, tool)
            elif label == "map":
                check_lz(a, raw, R, "map", mp_map, b"MP\0\0", struct_size)
            elif label == "tAE6C":
                check_lz(a, raw, R, "terrain", hp_terrain, b"HP\0\0")


def check_lz(a, raw, R, what, codec, magic, raw_size=None):
    """An archive entry that is LZ77 (content round-trips; recompression graded)
    or stored raw (bytes round-trip, the rest zero padding)."""
    fail = lambda r: None  # noqa: E731
    if raw[:1] == b"\x10":
        res = lz77.decompress(raw, 0, limit=0x800000)
        if not res:
            return R.check(a, raw, fail, what, what)
        content, clen = res
        i = content.find(magic)
        if i < 0 or i > 8:
            return R.check(a, raw, fail, what, what)
        prefix, body = content[:i], content[i:]  # the prefix stays as raw bytes in the JSON
        try:
            ok = codec(body) == body and not any(raw[clen:])
        except Exception:
            ok = False
        if not ok:
            return R.check(a, raw, fail, what, what)
        level = "lz-exact" if any(lz_greedy(prefix + body, d) == raw[:clen] for d in (2, 1)) else "lz-content"
        R.add(a, a + len(raw), what, what, level)
    elif raw_size:
        R.check(a, raw, lambda r: padded(codec(r[:raw_size(r)]), len(r)), f"{what} (raw)", what)
    else:
        R.check(a, raw, fail, f"{what} (raw)", what)


def struct_size(b):
    """End of the last section of a raw MP map (the rest is padding)."""
    nl, nt, nm, _ = struct.unpack_from("<4H", b, 4)
    tab, tiles, defs = struct.unpack_from("<III", b, 0xC)
    ends = [tab + 12 * nl, defs + 8 * nm, tiles + 32 * nt if tiles else 0]
    for i in range(nl):
        w, h, _, off = struct.unpack_from("<HHII", b, tab + 12 * i)
        ends.append(off + 2 * w * h)
    return max(ends)


def keysplit_tables(raw):
    """Keysplit tables (key -> voice index in the keysplit voicegroup), stored
    back to back; a table starts where the index drops back."""
    starts = [0] + [i for i in range(1, len(raw)) if raw[i] < raw[i - 1]] + [len(raw)]
    d = via_json({"tables": [{"voice_by_key": list(raw[a:b])} for a, b in zip(starts, starts[1:])]})
    return b"".join(bytes(t["voice_by_key"]) for t in d["tables"])


PLAYER = ("info", "tracks", "num_tracks", "unknown", "usage")


def player_table(raw):
    """gMPlayTable: {MusicPlayerInfo *, MusicPlayerTrack *, u8 count, u8, u16} per player."""
    d = via_json([dict(zip(PLAYER, struct.unpack_from("<IIBBH", raw, 12 * i))) for i in range(len(raw) // 12)])
    return b"".join(struct.pack("<IIBBH", *[p[k] for k in PLAYER]) for p in d)


VOICES = (0x082502B4, 0x08263E98)    # every voicegroup, 12-byte voices back to back
KEYSPLITS = (0x08263E98, 0x082641EC)
WAVES = (0x082641EC, 0x082643EC)     # 32 programmable waves, 16 bytes each
PLAYERS = (0x082643EC, 0x0826456C)   # 32 music players


def pcm_header(rom, a, limit):
    """End of a plausible PCM sample at a (header + size + 1 bytes), or None."""
    if a + 16 > limit:
        return None
    typ, status, freq, loop, size = struct.unpack_from("<HHIII", rom, a - ROM_BASE)
    end = a + 16 + size + 1
    ok = typ in (0, 1) and status in (0, 0x4000) and freq and loop <= size and end <= limit
    return end if ok else None


# ---------- code tables (docs/DATA_TRACKING.md "Tables") ----------

def screen_pages(raw):
    """BG screen entries in pages of 20 rows x 4 (TileRows_CopyPackedRows)."""
    pages = [[[dict(zip(("tile", "hflip", "vflip", "palette"), (e & 0x3FF, e >> 10 & 1, e >> 11 & 1, e >> 12)))
               for e in struct.unpack_from("<4H", raw, 160 * p + 8 * r)] for r in range(20)]
             for p in range(len(raw) // 160)]
    d = via_json(pages)
    return b"".join(struct.pack("<4H", *[c["tile"] | c["hflip"] << 10 | c["vflip"] << 11 | c["palette"] << 12 for c in row])
                    for page in d for row in page)


def terrain_columns(raw):
    """struct TerrainColumn { u16 cells[80]; }: 20 rows x 4 cells of height byte,
    shape (0x0F00, Terrain_GetCellShape) and flags (0xF000, Terrain_GetCellFlags)."""
    cols = [[[dict(zip(("height", "shape", "flags"), (c & 0xFF, c >> 8 & 15, c >> 12)))
              for c in struct.unpack_from("<4H", raw, 160 * p + 8 * r)] for r in range(20)]
            for p in range(len(raw) // 160)]
    d = via_json(cols)
    return b"".join(struct.pack("<4H", *[c["height"] | c["shape"] << 8 | c["flags"] << 12 for c in row])
                    for col in d for row in col)


DISPLAY = ("id", "frames", "kind", "unknown_6", "direction", "palette", "direction_index", "flags",
           "unknown_10", "offset_x", "offset_y", "unknown_1a")
DISPLAY_FMT = "<HHHHIHBB8sbb10s"


def palette_displays(raw):
    """struct PaletteDisplayEntry (monster book, PaletteTransition_StartDisplay), 36 bytes."""
    rows = []
    for i in range(len(raw) // 36):
        v = list(struct.unpack_from(DISPLAY_FMT, raw, 36 * i))
        v[8], v[11] = list(v[8]), list(v[11])
        rows.append(dict(zip(DISPLAY, v)))
    d = via_json(rows)
    return b"".join(struct.pack(DISPLAY_FMT, *[bytes(r[k]) if isinstance(r[k], list) else r[k] for k in DISPLAY])
                    for r in d)


# TilemapPanel_Initialize's two layouts: (screen pages, terrain columns, tiles, tile count)
SCENE_LAYOUTS = [(0x08606550, 0x08607DB0, 0x0860B2D0, 0x188), (0x08609610, 0x0860A470, 0x0860E3D0, 0x117)]
PALETTE_DISPLAYS = (0x086126E0, 104)


def check_director(rom, R):
    from gclsubset import director

    def scene_bank(raw):
        return director.encode(via_json(director.decode(raw)))

    R.check(director.START, rom[director.START-ROM_BASE:director.END-ROM_BASE], scene_bank,
            "cutscene director", "gclsubset/director")


def check_tables(rom, R):
    for pages, columns, tiles, ntiles in SCENE_LAYOUTS:
        n = columns - pages
        R.check(pages, rom[pages - ROM_BASE:pages + n - ROM_BASE], screen_pages, "scene screen pages", "tables")
        R.check(columns, rom[columns - ROM_BASE:columns + n - ROM_BASE], terrain_columns, "terrain columns", "tables")
        R.check(tiles, rom[tiles - ROM_BASE:tiles + 32 * ntiles - ROM_BASE],
                lambda r, n=ntiles: tiles_roundtrip(r, n), "scene tiles", "tables")
    a, n = PALETTE_DISPLAYS
    R.check(a, rom[a - ROM_BASE:a + 36 * n - ROM_BASE], palette_displays, "monster book displays", "tables")


def check_c_rodata(R):
    """ROM data a C unit defines as .rodata (symbols/c_rodata.csv): typed C is the
    editable form, and tools/check.py UNIT (and the ROM build) compare the unit's
    .rodata with the ROM, so the range is credited as listed."""
    from symbolize import load_c_rodata
    for a, b, unit in load_c_rodata():
        R.add(a, b, "C .rodata", "c", "exact")


def check_sound(rom, R):
    w = m4a.walk(rom)
    samples = dict(w.samples)
    # samples no voice names, between walked ones: a chain of headers filling the gap
    known = sorted(samples.items())
    for (_, e), (b, _) in zip(known, known[1:]):
        a = (e + 3) & ~3
        while a < b and not any(rom[e - ROM_BASE:a - ROM_BASE]):
            end = pcm_header(rom, a, b)
            if end is None:
                break
            samples[a] = end
            e, a = end, (end + 3) & ~3
    for a, e in sorted(samples.items()):
        raw = rom[a - ROM_BASE:e - ROM_BASE]
        if e - a > 16:
            # the zero bytes up to the next word are the sample's .align 2
            pad = (-e) % 4
            if pad and not any(rom[e - ROM_BASE:e + pad - ROM_BASE]) and not any(e <= x < e + pad for x in (e, e + 1, e + 2) if x in samples):
                raw = rom[a - ROM_BASE:e + pad - ROM_BASE]
            R.check(a, raw, lambda r, n=e - a: padded(pcm_sample(r[:n]), len(r)), "sample", "m4a")
        elif not WAVES[0] <= a < WAVES[1]:
            R.check(a, raw, wave_sample, "wave sample", "m4a")
    for a in range(*WAVES, 16):
        R.check(a, rom[a - ROM_BASE:a + 16 - ROM_BASE], wave_sample, "wave sample", "m4a")
    R.check(VOICES[0], rom[VOICES[0] - ROM_BASE:VOICES[1] - ROM_BASE], voicegroup, "voicegroup", "m4a")
    R.check(KEYSPLITS[0], rom[KEYSPLITS[0] - ROM_BASE:KEYSPLITS[1] - ROM_BASE], keysplit_tables,
            "keysplit tables", "m4a")
    R.check(PLAYERS[0], rom[PLAYERS[0] - ROM_BASE:PLAYERS[1] - ROM_BASE], player_table, "player table", "m4a")
    t = m4a.SONG_TABLE
    end = t + 8 * len(w.songs)
    R.check(t, rom[t - ROM_BASE:end - ROM_BASE], song_table, "song table", "m4a")
    if {addr for _, addr, count, _ in w.songs if count == 0} == {end} and end + 4 in samples:
        R.check(end, rom[end - ROM_BASE:end + 4 - ROM_BASE], empty_song, "zero-track header", "m4a")


def merged(rows):
    out = []
    for s, e, what, tool, level in sorted(rows):
        if out and out[-1][2:] == [what, tool, level] and s <= out[-1][1]:
            out[-1][1] = max(out[-1][1], e)
        else:
            out.append([s, e, what, tool, level])
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--dry", action="store_true")
    a = ap.parse_args()
    rom = load_rom()
    R = Results()
    check_datafmt(rom, R)
    check_archives(rom, R)
    check_sound(rom, R)
    check_tables(rom, R)
    check_sources(rom, R)
    object_data.check(rom, R)
    check_director(rom, R)
    check_c_rodata(R)
    rows = merged(R.rows)
    by = {}
    for s, e, what, tool, level in rows:
        by[(what, tool, level)] = by.get((what, tool, level), 0) + e - s
    for k, v in sorted(by.items(), key=lambda x: -x[1]):
        print(f"{v:>10,}  {k[0]:24} {k[1]:28} {k[2]}")
    for (what, tool), bad in sorted(R.failed.items()):
        print(f"not round-tripped: {what} ({tool}): {len(bad)} blocks, e.g. {', '.join(bad[:3])}")
    if not a.dry:
        with open(OUT, "w", newline="") as f:
            f.write("# generated by tools/data_roundtrip.py from a local ROM: ranges whose content a project\n"
                    "# tool decodes to an editable form and re-encodes byte-exact (docs/DATA_TRACKING.md)\n")
            wr = csv.writer(f, lineterminator="\n")
            wr.writerow(["start", "end", "what", "tool", "level"])
            for s, e, what, tool, level in rows:
                wr.writerow([f"{s:08X}", f"{e:08X}", what, tool, level])
        print(f"wrote {os.path.relpath(OUT, ROOT)}: {len(rows)} ranges")


if __name__ == "__main__":
    main()
