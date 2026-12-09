"""Arrays of C structs (or scalars) from the code's constant data, one CSV per table.

Each table's element type comes from the C that reads it (see TABLES: the type,
its fields and the reader). CSV columns: index, then one column per field.
Fields of kind "ptr" hold a ROM address in hex (0 for none) that
tools/symbolize.py emits as a relocation; the others are decimal integers of
the field's C type (struct module codes: b/B s8/u8, h/H s16/u16, i/I s32/u32).
Arrays that are a C function's local initializer (memcpy'd into a local array)
say so: they belong in that function as `const` data once units carry .rodata
(docs/DATA_TRACKING.md 2.3).
"""
import csv
import io
import struct

SOURCE = "decoded"
ROM_BASE = 0x08000000

# start: (count, [(field, code)], C type and reader)
TABLES = {
    0x0824E920: (8 * 36, [("variant", "="), ("side", "="), ("keyframes", "H")],
                 "u16 [4][2][36]: ActorController_SetAnimation keyframe set by variant, side and index"),
    0x0824E6F8: (14, [("x", "H"), ("y", "H"), ("z", "H"), ("pad", "H")],
                 "u16 [2][7][4]: ActorMarker spark offsets, seven per facing row"),
    0x0824E778: (20, [("x", "H"), ("y", "H"), ("z", "H"), ("pad", "H")],
                 "u16 [2][10][4]: ActorMarker_EmitIndexedEffect offsets, ten per facing row"),
    0x0824ECCC: (8, [("x", "h"), ("y", "h"), ("z", "h"), ("pad", "h")],
                 "struct ContactPosition [8]: armor collider offset by frame (actor_controller_transitions.c)"),
    0x0824ED0C: (8, [("x", "h"), ("y", "h"), ("z", "h"), ("pad", "h")],
                 "struct ContactPosition [8]: armor collider bounds by frame (actor_controller_transitions.c)"),
    0x0824F2E4: (8, [("x", "h"), ("y", "h"), ("z", "h"), ("pad", "h")],
                 "struct SceneVec [8]: Nidhoggr large scene animation row offsets"),
    0x0824F504: (8, [("x", "h"), ("y", "h"), ("z", "h"), ("pad", "h")],
                 "struct ContactPosition [8]: Nidhoggr large scene animation positions"),
    0x0824F7A4: (15, [("song", "i")], "s32 [15]: the scenery prop's local song list"),
    0x0824FCCC: (12, [("x", "h"), ("y", "h"), ("z", "h"), ("pad", "h")], "struct ContactPosition [12]: the date menu's local positions"),
    0x0824FEB4: (30, [("sequence", "I")], "u32 [30]: CollectionMenu_InitGraphics's local sequences"),
    0x0824FF2C: (27, [("palette", "I")], "u32 [27]: CollectionMenu_InitGraphics's local palettes"),
    0x08605BC8: (80, [("kind", "b")], "s8 [10][8]: SceneGrid cell kinds, eight columns per row"),
    0x086062B0: (10, [("x", "H"), ("y", "H"), ("z", "H"), ("pad", "H")], "struct OctopusOffset [2][5]: capture offsets by facing"),
    0x08606384: (10, [("x", "H"), ("y", "H"), ("z", "H"), ("pad", "H")], "struct IvyOffset [2][5]: capture offsets by facing"),
    0x0824F7E8: (9, [("x", "h"), ("y", "h"), ("left", "h"), ("top", "h"), ("right", "h"), ("bottom", "h"),
                     ("previous", "B"), ("next", "B"), ("flags", "H")],
                 "struct MenuCursorEntry [9]: the world map cursor"),
    0x0824F878: (11, [("x", "h"), ("y", "h"), ("left", "h"), ("top", "h"), ("right", "h"), ("bottom", "h"),
                      ("previous", "B"), ("next", "B"), ("flags", "H")],
                 "struct MenuCursorEntry [11]: the town map cursor"),
    0x0824FA18: (40, [("model_id", "i")], "s32 [40]: SceneCharacter_GetModelId's local table"),
    0x0824FAB8: (40, [("palette_index", "i")], "s32 [40]: SceneCharacter_GetPaletteIndex's local table"),
    0x0824FB58: (40, [("resource_variant", "i")], "s32 [40]: SceneCharacter_GetResourceVariant's local table"),
    0x08605058: (223, [("kind", "B"), ("stride", "b"), ("animation", "H")],
                 "struct SceneActorAnimationEntry [223]: the 32 lists scene_actor_resources' data pointers start"),
    0x086053D4: (32, [("type", "H"), ("variant", "B"), ("sound", "B"), ("data", "ptr")],
                 "struct SceneActorResourceEntry [32]: payload.data variant (scene_actor_lifecycle.c)"),
    0x086054D4: (32, [("type", "H"), ("variant", "B"), ("sound", "B"), ("footstep_0", "b"), ("footstep_1", "b"),
                      ("footstep_2", "b"), ("footstep_3", "b")],
                 "struct SceneActorResourceEntry [32]: payload.footstepFrames variant (scene_actor_lifecycle.c)"),
    0x086055E4: (59, [("key", "H"), ("value", "H")], "struct Escape [59]: Text_DecodeGlyphEscape key to glyph"),
}


def _fmt(fields):
    return "<" + "".join("I" if c == "ptr" else c for _, c in fields if c != "=")


def _schema(start, end):
    if start not in TABLES:
        raise ValueError(f"struct_table: no schema for {start:08X}")
    count, fields, _ = TABLES[start]
    if end - start != count * struct.calcsize(_fmt(fields)):
        raise ValueError(f"struct_table: {start:08X} extent does not match its type")
    return count, fields


def _dims(start):
    """Index columns ("=") of a multi-dimensional scalar array: their sizes."""
    return {0x0824E920: (4, 2, 36)}.get(start)


def decode(rom, start, end, names):
    count, fields = _schema(start, end)
    fmt = _fmt(fields)
    size = struct.calcsize(fmt)
    dims = _dims(start)
    out = io.StringIO()
    w = csv.writer(out, lineterminator="\n")
    w.writerow(["index"] + [n for n, _ in fields])
    for i in range(count):
        vals = list(struct.unpack_from(fmt, rom, start - ROM_BASE + size * i))
        row = [i]
        if dims:
            row += [i // dims[2] // dims[1], i // dims[2] % dims[1]]
        for (n, c) in [f for f in fields if f[1] != "="]:
            v = vals.pop(0)
            row.append(f"{v:08X}" if c == "ptr" else v)
        w.writerow(row)
    return out.getvalue()


def encode(text, start, end):
    count, fields = _schema(start, end)
    rows = list(csv.DictReader(io.StringIO(text)))
    if len(rows) != count:
        raise ValueError(f"struct_table: {start:08X} needs {count} rows")
    items = []
    for i, r in enumerate(rows):
        if int(r["index"]) != i:
            raise ValueError(f"struct_table: {start:08X} rows out of order at {i}")
        for n, c in fields:
            if c == "=":
                continue
            if c == "ptr":
                v = int(r[n], 16)
                items.append((4, v, ROM_BASE <= v < 0x0A000000))
            else:
                items.append((struct.calcsize(c), int(r[n]), False))
    return items
