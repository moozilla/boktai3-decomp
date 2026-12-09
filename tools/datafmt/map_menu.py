"""The pause menu's area maps: per area (gGameState->savedX, six areas) its
navigation pages, floor locations and marker list, then two map icon tables.

MapScreen_InitAreaView picks each area's three tables from the pointer tables
at 08611BA8 (pages), 08611BC0 (floors) and 08611BD8 (markers); in ROM each area's
tables follow one another (pages, floors, markers). The source is a directory
of CSV files, one per record type (fields from include/ui/pause/scene_hud_display.h):

    pages.csv    struct SceneHudNavigationPage (16 bytes)
    floors.csv   struct MapFloorLocation (4 bytes)
    markers.csv  struct MapMenuMarker (4 bytes); each area's list ends with an all-zero row
    icons.csv    struct MapIconEntry (4 bytes, MapMenu_DrawLocationIcons): table
                 08611B1C (25 entries, no reference found yet) and 08611B80 (10 entries)

Rows are grouped by `area` (or `table` for icons) and kept in `index` order.
"""
import csv
import io
import os
import struct

SOURCE = "decoded"
ROM_BASE = 0x08000000
START, END = 0x08610E98, 0x08611BA8
POINTERS = {"pages": 0x08611BA8, "floors": 0x08611BC0, "markers": 0x08611BD8}
AREAS = 6
ICONS = [(0x08611B1C, 25), (0x08611B80, 10)]
FIELDS = {
    "pages": (16, ["map", "layer_screen", "focus_x", "focus_y", "width_tiles", "height_tiles",
                   "neighbor_0", "neighbor_1", "neighbor_2", "neighbor_3", "solid_links",
                   "alternate_0", "alternate_1", "alternate_2", "alternate_3", "message"],
              "<6B4bB4bB"),
    "floors": (4, ["page", "x", "y", "pad"], "<4B"),
    "markers": (4, ["type", "page", "x", "y"], "<4B"),
    "icons": (4, ["x", "y", "big", "flag"], "<4B"),
}


def _check(start, end):
    if (start, end) != (START, END):
        raise ValueError("map_menu: unexpected range")


def layout(rom):
    """[(kind, area, address, count)] in ROM order, from the three pointer tables."""
    ptr = {k: struct.unpack_from(f"<{AREAS}I", rom, a - ROM_BASE) for k, a in POINTERS.items()}
    out = []
    for area in range(AREAS):
        p, f, m = ptr["pages"][area], ptr["floors"][area], ptr["markers"][area]
        nxt = ptr["pages"][area + 1] if area + 1 < AREAS else ICONS[0][0]
        if not p < f < m < nxt:
            raise ValueError("map_menu: tables are not in pages, floors, markers order")
        out += [("pages", area, p, (f - p) // 16), ("floors", area, f, (m - f) // 4),
                ("markers", area, m, (nxt - m) // 4)]
    if out[0][2] != START:
        raise ValueError("map_menu: first table is not at the range start")
    out += [("icons", t, a, n) for t, (a, n) in enumerate(ICONS)]
    return out


def extract(rom, start, end, path):
    _check(start, end)
    os.makedirs(path, exist_ok=True)
    rows = {k: [] for k in FIELDS}
    for kind, group, addr, n in layout(rom):
        size, names, fmt = FIELDS[kind]
        for i in range(n):
            rows[kind].append([group, i, *struct.unpack_from(fmt, rom, addr - ROM_BASE + size * i)])
    for kind, (_, names, _) in FIELDS.items():
        with open(os.path.join(path, f"{kind}.csv"), "w", newline="") as f:
            w = csv.writer(f, lineterminator="\n")
            w.writerow(["table" if kind == "icons" else "area", "index", *names])
            w.writerows(rows[kind])


def encode_path(path, start, end):
    _check(start, end)
    tables = {}
    for kind, (_, names, fmt) in FIELDS.items():
        with open(os.path.join(path, f"{kind}.csv"), newline="") as f:
            reader = csv.DictReader(f)
            for r in reader:
                group = int(r["table" if kind == "icons" else "area"])
                rows = tables.setdefault((kind, group), [])
                if int(r["index"]) != len(rows):
                    raise ValueError(f"map_menu: {kind}.csv rows out of order at {group}/{r['index']}")
                rows.append(struct.pack(fmt, *[int(r[n]) for n in names]))
    order = [(k, a) for a in range(AREAS) for k in ("pages", "floors", "markers")] + \
            [("icons", t) for t in range(len(ICONS))]
    data = b"".join(b"".join(tables.get(key, [])) for key in order)
    return [(1, b, False) for b in data]

