#!/usr/bin/env python3
"""Per-scene stage metadata from the scripts: doors, entrances, items, enemies.

  stages.py show SCENE...          readable summary of scenes
  stages.py json [OUT]             every scene (default build/assets/stages.json)

A scene is a script procedure (tools/mgba/scenes.py; call IDs, as the
headers `gcx.py dis` prints). Its setup calls scene-local procedures that
use library procedures, decoded here by argument position:

  stage     proc_884(map, tileset, hp) (also proc_885 and the loader they
            wrap, proc_876(map, tileset, hp, ...)), proc_888(palette, 0, 0)
  entrance  library procedures that start `if (r708[0x70] == argK)` (the
            entrance requested by the door that led here) and place the player
            with proc_932(x, z, facing) or at a named HP box with
            proc_931(box, facing) (proc_909/910/911/... and 914-920)
  door      proc_934/935/936/937/938/949/950(box, scene, entrance, ...): a trap
            on the HP box that loads `scene` at `entrance` (proc_953 sets
            r708[0x70] = entrance, proc_952 starts the transition actor);
            proc_940-945/951(scene, entrance, ...) do the same without a box
            and are found inside `trap box` event blocks; proc_946(..., box,
            scene, entrance) is a door behind a lock
  item      proc_1118(category, item, x, z, facing, flags, flag),
            proc_1131 (random from a table at x, z, category -1), and
            proc_1119(category, item, x, z, facing, spawn_mode, hidden, flags,
            flag, proc) all create containers via 1120 and native DDCF.
            The legacy chest bool indicates the delayed appearance (mode 1).
            Procedure 1127 shifts the center away from higher neighbors.
            Category 0 items are named by strings 988 + item (回復薬, 大地の実,
            ...; 太陽の実 = 13); other categories are not mapped yet.
  switch    proc_1087(track, box, flag, value, tile, priority, proc): a floor switch on an
            HP box; stepping on it (the player or a pushed block) runs proc once, whose
            items are listed with the condition `floor switch BOX` (2759: the sword chest)
  hub       a town map (registry key 3F74): its entry scripts' transitions are doors
            with "hub": entry index and no box (2553, San Miguel)
  talk      people and talk points: place_character (proc 8796; 1155, 1677 wrap it) and
            place_directional_controller (1030; 1771 disabled), id, x, z (San Miguel's
            facilities count who was talked to before the story goes on: proc 2566)
  hittable  proc_1172/1173: a Breakable whose script runs when it breaks; and
            proc_1225/1226: a WoodenCrate-family object (a crate, or a lever switch
            with crateflags 9/10) at (x + 128, z + 128); attacking it runs its script
            (2782: the lever that opens the shutter on CD23)
  enemy     spawner procedures 1490-1700 that create an actor family by
            registry key (cmd 0xB745 KEY `N: name r: path ...`); the path is an
            index into the HP patrol paths (tentative)

Each record keeps the script conditions it sits under (`r708[0x3c]` is the
story progress, `r708[0x70]` the entrance used). Positions are world units
(see tools/assets/hp.py for the map projection); box records are resolved
against the stage's HP data. Output is ROM-derived; keep it under build/.
"""
import collections
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "mgba"))
from romlib import ROOT, load_rom  # noqa: E402
import gcx  # noqa: E402
import hp as hpmod  # noqa: E402
import text  # noqa: E402

# door procedures: (box, scene, entrance) argument positions (1-based; None = no box)
DOORS = {934: (1, 2, 3), 935: (1, 2, 3), 936: (1, 2, 3), 937: (1, 2, 3), 938: (1, 2, 3), 949: (1, 2, 3),
         950: (1, 2, 3), 946: (4, 5, 6), 940: (None, 1, 2), 941: (None, 1, 2), 942: (None, 1, 2),
         943: (None, 1, 2), 944: (None, 2, 3), 945: (None, 1, 2), 951: (None, 1, 2)}
ENEMY_PROCS = range(1490, 1700)
# enemy families by registry key (docs/ASSETS.md, "Enemy families"; names tentative)
FAMILIES = {0xF8BE: "bat", 0x05A5: "ghoul", 0xC3BC: "slime", 0xE131: "bee", 0xCCD3: "hooded figure",
            0x680E: "flame", 0x9E8D: "crow", 0x87E4: "spider", 0x0AC7: "tentacle body", 0x98EC: "golem",
            0x6913: "mummy", 0xF836: "hound", 0xBEF5: "mimic", 0x3F99: "flame worm", 0x1744: "chloro worm",
            0x2D30: "living sword", 0xDFDC: "black wings", 0xAD03: "skeleton"}
CONSUMABLE_NAMES = 988
# readable names for condition variables (r708 is the script work area)
PRETTY = [(" <end>", ""), ("r708[0x3c]:t1", "progress"), ("r708[0x70]:t1", "entrance")]


def num(t):
    """int of a literal operand text, else None."""
    try:
        return int(t, 0)
    except (TypeError, ValueError):
        return None


class Walker:
    def __init__(self, rom):
        self.img = gcx.Image(rom)
        self.b = rom
        self.lines = {}
        self.callers = collections.defaultdict(set)
        for idx in range(len(self.img.procs)):
            for d, t in gcx.disassemble(self.img, idx):
                for m in re.finditer(r"\bproc_(\d+)", t):
                    self.callers[int(m.group(1))].add(idx + 1)
        self.entrance_cache = {}

    def body(self, pid):
        """(start, end) of a procedure's block (call ID, 1-based)."""
        a = self.img.proc_address(pid - 1) if 0 < pid <= len(self.img.procs) else None
        if a is None:
            return None
        s, n = gcx.length(self.b, a)
        return s, s + n

    def text(self, pid):
        if pid not in self.lines:
            self.lines[pid] = gcx.disassemble(self.img, pid - 1) if 0 < pid <= len(self.img.procs) else []
        return self.lines[pid]

    def local(self, pid):
        return len(self.callers.get(pid, ())) <= 3 and pid not in DOORS

    def entrance_proc(self, pid):
        """Argument roles of an entrance procedure, or None."""
        if pid in self.entrance_cache:
            return self.entrance_cache[pid]
        info = None
        lines = self.text(pid)
        for d, t in lines[:3]:
            m = re.match(r"if \(r708\[0x70\]:t1 == arg(\d+)\) \{", t)
            if m:
                info = {"id": int(m.group(1))}
                break
        if info:
            box961 = None
            for d, t in lines:
                f = t.split()
                if f[0] == "proc_961" and len(f) > 2 and f[2].startswith("arg"):
                    box961 = int(f[2][3:])
                if f[0] == "proc_932" and len(f) > 3:
                    if f[1].startswith("arg") and f[2].startswith("arg"):
                        info.update(x=int(f[1][3:]), z=int(f[2][3:]))
                    elif f[1].startswith("r700[0x72]") and box961:
                        info["box"] = box961
                    if f[3].startswith("arg"):
                        info["facing"] = int(f[3][3:])
                    break
                if f[0] == "proc_931" and len(f) > 2 and f[1].startswith("arg"):
                    info["box"] = int(f[1][3:])
                    if f[2].startswith("arg"):
                        info["facing"] = int(f[2][3:])
                    break
        self.entrance_cache[pid] = info
        return info

    # ---- the walk ------------------------------------------------------------
    def scene(self, pid):
        self.out = {"scene": pid, "stage": None, "palette": None, "entrances": [], "doors": [], "items": [],
                    "enemies": [], "switches": [], "hittables": [], "talk": [], "calls": []}
        self.visited = set()
        self.call(pid, [], [], None, 0, None)
        return self.out

    def subst(self, t, args):
        if args is None:
            return t
        return re.sub(r"\barg(\d+)\b", lambda m: args[int(m.group(1)) - 1]
                      if 0 < int(m.group(1)) <= len(args) else m.group(0), t)

    def call(self, pid, ops, conds, trap, depth, spawner):
        o, a = self.out, lambda k: ops[k - 1] if k and k <= len(ops) else None
        rec = {"proc": pid, "args": ops, "cond": list(conds)}
        if pid in (876, 884, 885) and len(ops) >= 3 and o["stage"] is None:
            o["stage"] = {"map": a(1), "tileset": a(2), "hp": a(3)}
            return
        if pid == 888 and o["palette"] is None:
            o["palette"] = a(1)
            return
        if pid in DOORS:
            bx, sc, en = DOORS[pid]
            door = dict(rec, box=a(bx) if bx else trap, scene=num(a(sc)), entrance=num(a(en)))
            if getattr(self, "hub_index", None) is not None:
                door["hub"] = self.hub_index
                door["hubMenu"] = f"{self.hub_key:04X}"
            o["doors"].append(door)
            return
        if pid in (1118, 1119):
            mode, hidden = (num(a(6)), num(a(7))) if pid == 1119 else (0, 0)
            flags, flag = (a(6), a(7)) if pid == 1118 else (a(8), a(9))
            o["items"].append(dict(rec, category=num(a(1)), item=num(a(2)), x=num(a(3)), z=num(a(4)),
                                   facing=num(a(5)), spawn_mode=mode, hidden=hidden,
                                   chest=mode == 1, flags=flags, flag=num(flag)))
            return
        if pid == 1131 and len(ops) >= 9:
            # place_random_items(table, count, start, x, z, facing, mode, hidden, proc): one item
            # rolled from a text-bank table (proc_1132), not yet taken, at (x, z); its pickup
            # runs proc (2999: the Flame lens and Otenko's lesson)
            o["items"].append(dict(rec, category=-1, item=-1, x=num(a(4)), z=num(a(5)),
                                   facing=num(a(6)), spawn_mode=num(a(7)), hidden=num(a(8)),
                                   chest=num(a(7)) == 1, random=True, table=a(1), run=num(a(9))))
            return
        if pid in (8796, 1155, 1677, 1030, 1771) and len(ops) >= 3:
            # people to talk to: place_character (8796; 1155 and 1677 wrap it) and talk
            # points (place_directional_controller 1030, disabled 1771): id, x, z, ...
            o["talk"].append(dict(rec, id=num(a(1)), x=num(a(2)), z=num(a(3)),
                                  kind="point" if pid in (1030, 1771) else "character", disabled=pid == 1771))
            return
        if pid in (1172, 1173) and len(ops) >= 7:
            # a Breakable (proc_1173: Breakable(id, (x + 128, y, z + 128), script=arg4)): breaking
            # it runs its script (2984: the shutter on CD23 opens)
            o["hittables"].append(dict(rec, name=a(1), x=num(a(5)), z=num(a(7)), flags=9, script=num(a(4)), breakable=True))
            return
        if pid in (1225, 1226):
            # a hittable object (the WoodenCrate family: crates and lever switches):
            # proc_1225(name, x, z, flags, sequence, script) wraps proc_1226(name, x, y, z,
            # sequence, flags, palette, priority, script, ...); hitting it runs script
            x, z, flags, script = (a(2), a(3), a(5), a(6)) if pid == 1225 else (a(2), a(4), a(6), a(9))
            o["hittables"].append(dict(rec, name=a(1), x=num(x), z=num(z), flags=num(flags), script=num(script)))
            return
        if pid == 1087 and len(ops) >= 7:
            # floor switch: proc_1087(track, box, flag, value, tile, priority, proc); a trap on
            # the box (stepped on by anyone, the player or a block) runs proc once
            o["switches"].append(dict(rec, box=a(2), flag=num(a(3)), run=num(a(7))))
            target = num(a(7))
            if target is not None:
                self.call(target, [], conds + [f"floor switch {a(2)}"], a(2), depth + 1, spawner)
            return
        ent = self.entrance_proc(pid)
        if ent:
            e = dict(rec, id=num(a(ent["id"])), facing=num(a(ent.get("facing"))))
            if "x" in ent:
                e.update(x=num(a(ent["x"])), z=num(a(ent["z"])))
            if "box" in ent:
                e["box"] = a(ent["box"])
            o["entrances"].append(e)
            return
        if pid in ENEMY_PROCS and spawner is None:
            spawner = dict(rec, families=[], name=None, path=None)
            o["enemies"].append(spawner)
        elif not self.local(pid) and spawner is None and depth > 1:  # the scene's own calls are walked
            o["calls"].append(rec)
            return
        if depth > 8 or (pid, tuple(ops)) in self.visited:
            return
        self.visited.add((pid, tuple(ops)))
        span = self.body(pid)
        if span:
            self.block(span[0], span[1], ops, conds, trap, depth + 1, spawner)

    def block(self, p, end, args, conds, trap, depth, spawner):
        b = self.b
        while p < end:
            op = b[p]
            if op == 0:
                break
            start, n = gcx.length(b, p)
            kind = op >> 4
            if kind == 7:
                pid = b[start] | b[start + 1] << 8
                ops = [self.subst(t, args) for t in gcx.operands(b, start + 2, start + n) if t != "<end>"]
                self.call(pid, ops, conds, trap, depth, spawner)
            elif kind == 6:
                self.command(start, n, args, conds, trap, depth, spawner)
            p = start + n

    def command(self, start, n, args, conds, trap, depth, spawner):
        b = self.b
        cid = b[start] | b[start + 1] << 8
        q, alen = gcx.arglist(b, start + 2)
        aend, ops, blocks = q + alen, [], []
        while q < aend:
            if b[q] & 0xF0 == 0x80:
                s2, n2 = gcx.length(b, q)
                blocks.append((s2, s2 + n2))
                q = s2 + n2
                continue
            t, q = gcx.operand(b, q)
            ops.append(self.subst(t, args))
        kw = []  # (key, operand texts, block span or None)
        while q < start + n and b[q] & 0xF0 == 0x50:
            s2, n2 = gcx.length(b, q)
            key, r, vals, blk = chr(b[s2]), s2 + 1, [], None
            while r < s2 + n2:
                if b[r] & 0xF0 == 0x80:
                    s3, n3 = gcx.length(b, r)
                    blk = (s3, s3 + n3)
                    r = s3 + n3
                    continue
                t, r = gcx.operand(b, r)
                vals.append(self.subst(t, args))
            kw.append((key, vals, blk))
            q = s2 + n2
        name = gcx.COMMANDS.get(cid)
        if name == "if":
            cond = ops[0] if ops else "?"
            for s, e in blocks:
                self.block(s, e, args, conds + [cond], trap, depth, spawner)
            prev = [cond]
            for key, vals, blk in kw:
                if not blk:
                    continue
                if key == "i":
                    c = vals[0] if vals else "?"
                    self.block(*blk, args, conds + [f"not {x}" for x in prev] + [c], trap, depth, spawner)
                    prev.append(c)
                elif key == "e":
                    self.block(*blk, args, conds + [f"not {x}" for x in prev], trap, depth, spawner)
            return
        if name == "switch":
            v = ops[0] if ops else "?"
            for key, vals, blk in kw:
                if blk:
                    c = f"{v} == {vals[0]}" if key == "c" and vals else f"{v} default"
                    self.block(*blk, args, conds + [c], trap, depth, spawner)
            return
        if name == "trap":
            box = ops[0] if ops else None
            for key, vals, blk in kw:
                if blk and key == "e":  # the event: its arguments come from the trap, not from here
                    self.block(*blk, None, conds, box, depth, spawner)
            return
        key = num(ops[0]) if ops and (cid == 0xB745 or name == "chara") else None
        if key is not None and len(dict((x, v) for x, v, _ in kw).get("p") or []) >= 5:
            # (also RegistrySelection, San Miguel's gate 2569: 9 entries, f = enabled flags)
            self.hub_key = key
        if key is not None and getattr(self, 'hub_key', None) == key:
            # a town map (Registry3F74, src/ui/town/town_map.c): keyword p lists the
            # script each of its 11 cursor entries runs; their transitions are doors with
            # hub = the entry index (no box)
            k = dict((x, v) for x, v, _ in kw)
            for i, v in enumerate(k.get("p") or []):
                if num(v) is not None and not any(d.get("hub") == i for d in self.out["doors"]):
                    self.hub_index = i
                    self.call(num(v), [], conds, None, depth + 1, spawner)
                    self.hub_index = None
        if spawner is not None and key in FAMILIES:
            if FAMILIES[key] not in spawner["families"]:
                spawner["families"].append(FAMILIES[key])
            k = dict((x, v) for x, v, _ in kw)
            spawner["name"] = spawner["name"] or (k.get("N") or [None])[0]
            if spawner["path"] is None and k.get("r"):
                spawner["path"] = num(k["r"][0])
        for s, e in blocks:
            self.block(s, e, args, conds, trap, depth, spawner)


def resolve(scene, hps, names):
    """Attach stage data: box rectangles, item names, enemy path starts."""
    st = scene["stage"]
    hpd = None
    if st and num(st["hp"]) is not None:
        hpd = hps.get(num(st["hp"]))
        st.update({k: f"{num(st[k]):04X}" for k in ("map", "tileset", "hp") if num(st[k]) is not None})
    if scene["palette"] is not None and num(scene["palette"]) is not None:
        scene["palette"] = f"{num(scene['palette']):04X}"
    boxes = {int(x["name"], 16): x for x in hpd["boxes"]} if hpd else {}

    def box(rec):
        k = num(rec.get("box"))
        if k is None:
            return
        rec["box"] = f"{k:04X}"
        if k in boxes:
            bx = boxes[k]
            rec["rect"] = [bx["x0"], bx["z0"], bx["x1"], bx["z1"]]
            rec.setdefault("x", (bx["x0"] + bx["x1"]) // 2)
            rec.setdefault("z", (bx["z0"] + bx["z1"]) // 2)
            rec.setdefault("y", bx["y0"])
    for e in scene["entrances"] + scene["doors"] + scene["switches"]:
        box(e)
    for h in scene["hittables"]:
        if h["x"] is not None and h["z"] is not None:
            h["x"] += 128
            h["z"] += 128
    for it in scene["items"]:
        if it["category"] == 0 and it["item"] is not None:
            it["name"] = names.get(CONSUMABLE_NAMES + it["item"])
        if it["x"] is not None and it["z"] is not None:
            if hpd:
                it.update(hpmod.item_position(hpd, it["x"], it["z"], it["facing"] if it["facing"] is not None else 2))
                if it["facing"] is None:
                    it.pop("flip")
            else:
                it["x"] += 128
                it["z"] += 128
    for en in scene["enemies"]:
        p = en.get("path")
        if hpd and p is not None and 0 <= p < len(hpd["paths"]):
            en["route"] = [[q["x"], q["z"]] for q in hpd["paths"][p]]
            en["x"], en["z"] = en["route"][0]
    scene["enemies"] = [en for en in scene["enemies"] if en["families"]]
    for rec in scene["entrances"] + scene["doors"] + scene["items"] + scene["enemies"] + scene["switches"] + scene["hittables"] + scene["talk"]:
        conds = []
        for c in rec["cond"]:
            for raw, nice in PRETTY:
                c = c.replace(raw, nice)
            if c not in conds and c != "({ proc_872 } == 0)":
                conds.append(c)
        rec["cond"] = conds
        if hpd and rec.get("x") is not None and rec.get("z") is not None and "y" not in rec:
            cx, cz = rec["x"] // 256, rec["z"] // 256
            if 0 <= cx < hpd["width"] and 0 <= cz < hpd["height"]:
                rec["y"] = hpd["cells"][cz * hpd["width"] + cx][0] * 256
    del scene["calls"]
    return scene


def build(only=None):
    rom = load_rom()
    import scenes as scenes_mod
    sc = scenes_mod.scenes()
    w = Walker(rom)
    hps = {}
    for h, raw in hpmod.entries(rom).items():
        hps[h] = hpmod.decode(raw)
    names = dict(text.strings(rom))
    todo = [s["scene"] for s in sc if not only or s["scene"] in only]
    if not only:
        # every procedure whose first statement calls scene_start (proc_861) is a scene,
        # including ones only reached by a transition without a box (2537 after the
        # first dungeon, from a continue procedure)
        known = set(todo)
        for pid in range(1, 4096):
            span = w.body(pid)
            if pid in known or not span:
                continue
            # the call is the first statement, or the first one inside a leading `if`
            b, p, end = w.b, span[0], min(span[1], span[0] + 48)
            while p < end:
                if b[p] >> 4 == 7:
                    start, _ = gcx.length(b, p)
                    if (b[start] | b[start + 1] << 8) == 861:
                        todo.append(pid)
                    break
                p += 1
    out, seen = [], set(todo)
    while todo:  # door destinations that scenes.py does not list are scenes too
        s = resolve(w.scene(todo.pop(0)), hps, names)
        out.append(s)
        for d in s["doors"]:
            if not only and d["scene"] and d["scene"] not in seen and w.body(d["scene"]):
                seen.add(d["scene"])
                todo.append(d["scene"])
    return sorted(out, key=lambda s: s["scene"])


def summary(s):
    st = s["stage"] or {}
    print(f"scene {s['scene']}: map {st.get('map')} tileset {st.get('tileset')} hp {st.get('hp')} "
          f"palette {s['palette']}")
    cond = lambda r: f"  [if {' and '.join(r['cond'])}]" if r["cond"] else ""  # noqa: E731
    for e in s["entrances"]:
        where = f"box {e['box']}" if e.get("box") else ""
        print(f"  entrance {e['id']}: ({e.get('x')}, {e.get('y')}, {e.get('z')}) {where} facing {e['facing']}"
              f" via proc_{e['proc']}{cond(e)}")
    for d in s["doors"]:
        print(f"  door box {d['box']} ({d.get('x')}, {d.get('z')}) -> scene {d['scene']} entrance {d['entrance']}"
              f" via proc_{d['proc']}{cond(d)}")
    for it in s["items"]:
        print(f"  container {it['category']}:{it['item']} {it.get('name') or ''} at ({it['x']}, {it['z']}) "
              f"mode {it['spawn_mode']} flag {it.get('flags')}/{it.get('flag')}{cond(it)}")
    for en in s["enemies"]:
        print(f"  enemy {'/'.join(en['families']) or '?'} name {en['name']} path {en['path']} "
              f"at ({en.get('x')}, {en.get('z')}) via proc_{en['proc']} {' '.join(en['args'])}{cond(en)}")


def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "json"
    if cmd == "show":
        for s in build({int(x) for x in sys.argv[2:]}):
            summary(s)
    elif cmd == "json":
        path = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, "build", "assets", "stages.json")
        res = build()
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as f:
            json.dump(res, f, ensure_ascii=False)
        n = lambda k: sum(len(s[k]) for s in res)  # noqa: E731
        print(f"{len(res)} scenes: {n('doors')} doors, {n('entrances')} entrances, {n('items')} items, "
              f"{n('enemies')} enemy spawners -> {os.path.relpath(path, ROOT)}")
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
