#!/usr/bin/env python3
"""What a room asks of the player, read from the game's own scene script.

  room.py SCENE [--story N] [--json]

For one scene: its doors with their open conditions, the shutters and gates on
them (closed or open at placement, and every script that raises or lowers
them), floor switches and what their press and release handlers do (with the
mechanism this implies: held only while weighted, latches on a tap, several
switches together, a hold timer), blocks, area triggers, arrival scripts,
enemies with their attack kinds, the story values set and tested here, the
next story beat and the door toward it, and the hint lines the room's
cutscenes show. Everything comes from the readable GCL view
(tools/assets/gclfiles.py scene_N), build/assets/stages.json and
build/autopilot/story.json; nothing runs the game. With --story, branches on
`story` that do not hold are marked inactive and doors are filtered.

The pilot (tools/pilot/story.mjs) and the next worker read this before
probing a room: a blocked room is a puzzle in the script, not a search.
Mechanism notes cite the C that decides them (see MECHANISMS below).
"""
import argparse
import json
import os
import re
import subprocess
import sys
from collections import deque

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools", "assets"))
sys.path.insert(0, os.path.join(ROOT, "tools"))

# Attack kinds per enemy family, from the monsters' C (src/monsters/...).
ATTACKS = {
    "ghoul": [
        "melee swing (contact attack collider, about 5 per hit)",
        "aimed disc throw (Ghoul_UpdateAimedDiscThrow, control 0x23): the disc spawns at "
        "throw-animation frame 5 and flies 30 frames; it aims at Django only if he is within "
        "45 degrees of the thrower's facing (snapped to 4 directions) at that frame, otherwise "
        "it lands one cell ahead of the thrower. Stay off its four facing axes during 0x23, "
        "or strike before frame 5.",
    ],
    "skeleton": ["lunge and swing; a struck skeleton replies about 55 frames later; downed at life 1 "
                 "(control 0x39) until it revives"],
    "ghost": ["contact; reacts to movement, not sight or sound; stays out of sight while the solar gauge is above 1 (text 8972-8975); afterimages"],
    "hooded figure": ["the ghost family (spawn_ghost_by_kind): contact; reacts to movement; stays out of sight while the solar gauge is above 1"],
    "spider": ["contact bite"],
    "golem": ["slam"],
    "bat": ["swoop contact"],
    "mummy": ["grab and swing (src/monsters/mummy)"],
    "vorn": ["calls its group, tongue steals an item (get it back by defeating that Vorn)"],
}

MECHANISMS = {
    "release": "released handler lowers it: the door is open only while something heavy is on "
               "the switch (FloorSwitch_UpdateOccupancy: any scene body without flag 2 in the "
               "256-unit square; Django counts unless actionMode 3)",
    "hold": "option d={d}: stays pressed {d} ticks after the occupant leaves",
    "latch": "LATCH BY TAP: the press handler only schedules the activate (Script_ScheduleOnce, "
             "{delay} frames, then a camera event); SlidingDoors_ScriptDeactivate ignores a lift "
             "that has not started rising (variant 1), so a release before the activate step is "
             "lost and the shutter stays up. begin_event freezes Django on the switch two frames "
             "after the press: step on and off within one frame (tools/pilot/tactics/"
             "switch-latch.mjs). Works on the first press only (guard {guard}).",
    "together": "needs other switches pressed at the same time (handler sets {mine} and tests {other})",
}


def readable(scene):
    out = subprocess.run([sys.executable, os.path.join(ROOT, "tools/assets/gclfiles.py"), f"scene_{scene}"],
                         capture_output=True, text=True, check=False).stdout
    return out.splitlines()


def kwargs(text):
    """Top-level key=value pairs of a call's argument text."""
    out, depth, cur, key = {}, 0, "", None
    for ch in text + ",":
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth -= 1
        if ch == "," and depth == 0:
            if "=" in cur:
                k, v = cur.split("=", 1)
                out[k.strip()] = v.strip()
            cur = ""
            continue
        cur += ch
    return out


def num(v):
    try:
        return int(v, 0)
    except (TypeError, ValueError):
        return v


def story_holds(cond, story):
    """True/False for a condition made only of story comparisons, else None."""
    if story is None:
        return None
    expr = cond
    if not re.fullmatch(r"[\sstory<>=!0-9()andornt]+", expr.replace("and", "&").replace("or", "|")
                        .replace("&", "and").replace("|", "or")):
        return None
    try:
        return bool(eval(expr, {"__builtins__": {}}, {"story": story}))  # noqa: S307 (story-only expression)
    except Exception:
        return None


def parse(lines, story=None):
    """Procedures as {name: {"id", "lines": [(indent, text, conds, scheduled)]}}."""
    procs, cur = {}, None
    stack = []  # (indent, cond text, active)
    sched = []  # indents of `spawn Script_ScheduleOnce` blocks
    for raw in lines:
        if not raw.strip():
            continue
        m = re.match(r"def (\w+)\(.*\):\s+# proc (\d+)", raw)
        if m:
            cur = procs.setdefault(m.group(1), {"id": int(m.group(2)), "lines": []})
            stack, sched = [], []
            continue
        if cur is None:
            continue
        ind = len(raw) - len(raw.lstrip())
        text = raw.strip()
        while stack and stack[-1][0] >= ind:
            stack.pop()
        while sched and sched[-1] >= ind:
            sched.pop()
        m = re.match(r"(if|elif) (.*):$", text)
        if text == "else:" or m:
            prev = stack[-1] if stack and stack[-1][0] == ind else None
            if m and m.group(1) == "if":
                c = m.group(2)
            elif m:
                c = m.group(2)
            else:
                c = f"not ({cur['lines'][-1][4]})" if cur["lines"] and cur["lines"][-1][4] else "else"
            # find the matching if at this indent to negate
            if text == "else:":
                last_if = next((l for l in reversed(cur["lines"]) if l[0] == ind and l[3] == "cond"), None)
                c = f"not ({last_if[4]})" if last_if else "else"
            cur["lines"].append((ind, text, [s[1] for s in stack], "cond", c, bool(sched)))
            stack.append((ind, c, story_holds(c, story)))
            continue
        if text.startswith("spawn Script_ScheduleOnce"):
            sched.append(ind)
            delay = kwargs(text[text.index("(") + 1:text.rindex(")")]).get("delay")
            cur["lines"].append((ind, text, [s[1] for s in stack], "schedule", delay, True))
            continue
        cur["lines"].append((ind, text, [s[1] for s in stack], "stmt", None, bool(sched)))
    return procs


def active(conds, story):
    for c in conds:
        if story_holds(c, story) is False:
            return False
    return True


def calls(procs, pattern):
    """[(proc, line tuple, match)] for statements matching a regex."""
    out = []
    for name, p in procs.items():
        for ln in p["lines"]:
            m = re.search(pattern, ln[1])
            if m:
                out.append((name, ln, m))
    return out


def body_summary(procs, name):
    p = procs.get(name)
    if not p:
        return [f"(shared proc {name})"]
    return [("  " * (ln[0] // 4 - 1)) + ln[1] for ln in p["lines"]]


def analyze(scene, story=None):
    import story as storymod  # noqa: F401  (tools/assets/story.py is the source of story.json)
    stages = {s["scene"]: s for s in json.load(open(os.path.join(ROOT, "build/assets/stages.json")))}
    story_path = os.path.join(ROOT, "build/autopilot/story.json")
    if not os.path.exists(story_path):
        os.makedirs(os.path.dirname(story_path), exist_ok=True)
        with open(story_path, "w") as f:
            f.write(subprocess.run([sys.executable, os.path.join(ROOT, "tools/assets/story.py"), "--json"],
                                   capture_output=True, text=True, check=True).stdout)
    STORY = sorted(json.load(open(story_path)), key=lambda v: v["value"])
    st = stages.get(scene, {"doors": [], "enemies": [], "items": [], "entrances": []})
    lines = readable(scene)
    procs = parse(lines, story)
    # Handlers the scene file calls by number (proc_N outside the file): read them too.
    missing = sorted({int(n) for n in re.findall(r"\bproc_(\d+)\b", "\n".join(lines))} -
                     {p["id"] for p in procs.values()})
    if missing:
        view = subprocess.run([sys.executable, os.path.join(ROOT, "tools/assets/gclview.py"), *map(str, missing)],
                              capture_output=True, text=True, check=False).stdout.splitlines()
        extra = []
        for ln in view:
            m = re.match(r"# proc (\d+)$", ln)
            extra.append(f"def proc_{m.group(1)}():  # proc {m.group(1)}" if m else "    " + ln)
        for name, p in parse(extra, story).items():
            procs.setdefault(name, p)
    rep = {"scene": scene, "story": story, "doors": [], "shutters": [], "switches": [], "blocks": [],
           "triggers": [], "arrivals": [], "enemies": [], "story_values": [], "hints": [], "next": None}

    # Doors (stages.json conditions; the GCL branch shows which entrance).
    def cond_ok(d):
        res = [story_holds(c.replace("progress", "story"), story) for c in d.get("cond", [])]
        return False if False in res else (True if all(r is True for r in res) else None)
    for d in st["doors"]:
        ok = cond_ok(d) if story is not None else None
        rep["doors"].append({"box": d["box"], "to": d["scene"], "entrance": d.get("entrance"), "cond": d.get("cond", []),
                             "holds": ok, "rect": d.get("rect")})

    # Shutters and gates placed on boxes.
    for name, ln, m in calls(procs, r"place_scene_object_at_box\((.*)\)"):
        a = kwargs(m.group(1))
        var = num(a.get("variant"))
        rep["shutters"].append({"id": a.get("id"), "box": "CD" + a.get("box", "")[-2:].upper() if a.get("box") else None,
                                "type": num(a.get("type")), "placed": {0: "closed", 1: "open"}.get(var, var),
                                "when": ln[2], "active": active(ln[2], story), "proc": name,
                                "note": "placed open instead when Django arrives inside this box with r708[0x6e.1] set "
                                        "(proc 1098, proc 973)", "actions": []})
    for name, ln, m in calls(procs, r"place_numbered_object_at_box\((.*)\)"):
        a = kwargs(m.group(1))
        rep["shutters"].append({"id": None, "box": "CD" + a.get("box", "")[-2:].upper(), "type": "numbered",
                                "placed": a.get("variant"), "when": ln[2], "active": active(ln[2], story), "proc": name,
                                "note": "numbered object: seals the box until its count (usually the room's enemy count) is met",
                                "actions": []})
    for name, ln, m in calls(procs, r"place_scene_object_at_box_default\((.*)\)"):
        a = kwargs(m.group(1))
        rep["shutters"].append({"id": a.get("id"), "box": "CD" + a.get("box", "")[-2:].upper(), "type": "key door",
                                "placed": "locked", "when": ln[2], "active": active(ln[2], story), "proc": name,
                                "note": f"lock bit r708[0x62] bit {a.get('id')} (tools/autopilot/lib/locks.js); "
                                        "opened with A at the door holding its key", "actions": []})
    # Floor traps (proc 1079 -> 1080: FloorTrap at the cell, runs its script when stepped on;
    # a script that calls door_transition_* drops Django to another scene).
    for name, ln, m in calls(procs, r"(?:proc_1079|place_floor_trap)\((?:sequence=)?(\w+), "
                             r"(?:x=)?(\d+), (?:z=)?(\d+), (?:with_body=)?\w+, (?:on_trigger=)?(\w+)"):
        x, z, script = int(m.group(2)), int(m.group(3)), m.group(4)
        drops = [l[1] for l in procs.get(script, {"lines": []})["lines"] if "door_transition" in l[1]]
        rep.setdefault("floor_traps", []).append({"cell": [x // 256, z // 256], "runs": script,
                                                  "drops_to": drops[0] if drops else None, "when": ln[2],
                                                  "active": active(ln[2], story)})
    # Timed challenges: proc 1221 shows "Open the treasure chest!" and proc 1229 starts a
    # CountdownTimer from r708[0xd4] (frames).
    for name, ln, m in calls(procs, r"proc_1221\(|(?:proc_1229|start_hidden_countdown)\(|CountdownTimer\(|r708\[0xd4\] = (\d+)"):
        rep.setdefault("timers", []).append({"proc": name, "line": ln[1], "when": ln[2]})
    # Containers and the scripts they run when opened.
    for name, ln, m in calls(procs, r"\b(place_item|floor_item)\((.*)\)"):
        a = kwargs(m.group(2))
        rep.setdefault("items", []).append({"kind": "container", "spawn_mode": num(a.get("spawn_mode", "0")),
                                            "hidden": num(a.get("hidden", "0")),
                                            "item": num(a.get("item")), "at": [num(a.get("x")), num(a.get("z"))],
                                            "runs": a.get("proc"), "when": ln[2], "active": active(ln[2], story)})
    by_id = {}
    for s in rep["shutters"]:
        if s["id"]:
            by_id.setdefault(s["id"], []).append(s)
    for name, ln, m in calls(procs, r"SlidingDoors_Script(Activate|Deactivate|Raise|Lower)\((.*)\)"):
        args = kwargs(m.group(2))
        group = by_id.get(args.get("name", args.get("id")), [])
        act = {"Activate": "raise (open)", "Raise": "raise (open)", "Deactivate": "lower (close)", "Lower": "lower (close)"}[m.group(1)]
        entry = {"proc": name, "does": act, "when": ln[2], "scheduled": ln[5]}
        for s in group:
            s["actions"].append(entry)

    # Floor switches.
    handler_of = {}
    for name, ln, m in calls(procs, r"spawn_floor_switch\((.*)\)"):
        a = kwargs(m.group(1))
        x, y, z = num(a.get("x")), num(a.get("y")), num(a.get("z"))
        sw = {"name": a.get("name"), "cell": [x // 256, z // 256] if isinstance(x, int) and isinstance(z, int) else None,
              "origin": [x, y, z], "press": a.get("pressed_handler"), "release": a.get("released_handler"),
              "d": num(a.get("d")), "when": ln[2], "active": active(ln[2], story), "mechanism": []}
        for h in ("press", "release"):
            handler_of[sw[h]] = sw
        rep["switches"].append(sw)
    for sw in rep["switches"]:
        press, rel = procs.get(sw["press"], {"lines": []}), procs.get(sw["release"], {"lines": []})
        p_act = [ln for ln in press["lines"] if "SlidingDoors_ScriptActivate" in ln[1] or "SlidingDoors_ScriptRaise" in ln[1]]
        r_low = [ln for ln in rel["lines"] if "SlidingDoors_ScriptDeactivate" in ln[1] or "SlidingDoors_ScriptLower" in ln[1]]
        sw["press_does"] = body_summary(procs, sw["press"])
        sw["release_does"] = body_summary(procs, sw["release"])
        if r_low:
            sw["mechanism"].append(MECHANISMS["release"])
        if isinstance(sw["d"], int) and sw["d"] > 0:
            sw["mechanism"].append(MECHANISMS["hold"].format(d=sw["d"]))
        sched = [ln for ln in press["lines"] if ln[3] == "schedule"]
        if r_low and any(ln[5] for ln in p_act) and sched:
            guard = next((c for ln in press["lines"] for c in ln[2]), "?")
            sw["mechanism"].append(MECHANISMS["latch"].format(delay=sched[0][4], guard=guard))
            sw["latch"] = "tap"
        # Several switches together: the press handler sets a variable and the
        # activate is conditional on another switch's variable.
        sets = [re.match(r"(r\d+\[[^\]]+\]) = 1$", ln[1]) for ln in press["lines"]]
        sets = [m.group(1) for m in sets if m]
        tests = [c for ln in p_act for c in ln[2]]
        if sets and tests and any(s not in " ".join(tests) for s in sets) and not sched:
            sw["mechanism"].append(MECHANISMS["together"].format(mine=", ".join(sets), other=" and ".join(tests)))
            sw["together"] = True
        # A counter: each switch counts once toward a total that runs a script.
        texts = [ln[1] for ln in press["lines"]]
        inc = next((re.match(r"(r\d+\[\w+\]) = \1 \+ 1$", t) for t in texts if re.match(r"(r\d+\[\w+\]) = \1 \+ 1$", t)), None)
        if inc:
            limit = next((re.search(re.escape(inc.group(1)) + r" > (\d+)", t) for t in texts
                          if re.search(re.escape(inc.group(1)) + r" > (\d+)", t)), None)
            then = next((t for i, t in enumerate(texts) if limit and limit.group(0) in t and i + 1 < len(texts)), None)
            body = texts[texts.index(then) + 1] if then else "?"
            sw["mechanism"].append(f"counter {inc.group(1)}: each switch counts once; above "
                                   f"{limit.group(1) if limit else '?'} runs {body}")
            sw["counter"] = inc.group(1)
        # A trap: the press drops a falling object (proc_1231 -> proc_1232 ->
        # FallingObject, "Look out above!") at a fixed point, usually on the
        # switch itself. proc_1231(n, x, y, z, power).
        for t in texts:
            named = re.search(r"\bplace_falling_object\((.*)\)", t)
            if named:
                args = kwargs(named.group(1))
                fx, fz, power = (num(args.get(k)) for k in ("x", "z", "power"))
            else:
                fall = re.search(r"\bproc_1231\(\s*\w+,\s*(-?\d+),\s*-?\d+,\s*(-?\d+),\s*(\d+)\)", t)
                if not fall:
                    continue
                fx, fz, power = map(int, fall.groups())
            if all(isinstance(v, int) for v in (fx, fz, power)):
                sw["falls"] = {"x": fx, "z": fz, "cell": [fx // 256, fz // 256], "power": power}
                sw["mechanism"].append(f"TRAP: the press drops a falling object on cell [{fx // 256}, {fz // 256}] "
                                       f"({power} damage); step off at once or keep off the switch")
        if not sw["mechanism"]:
            sw["mechanism"].append("press runs the handler once; release " +
                                   ("runs " + sw["release"] if sw["release"] not in (None, "0", "no_callback") else "does nothing"))

    # Blocks.
    for name, ln, m in calls(procs, r"PuzzleBlock_CreateTask\((.*)\)|proc_1061\((.*)\)"):
        rep["blocks"].append({"proc": name, "line": ln[1], "when": ln[2], "active": active(ln[2], story)})

    # Triggers and arrivals.
    for name, ln, m in calls(procs, r"\btrap\((.*)"):
        if "area_trap" in ln[1]:
            continue
        rep["triggers"].append({"proc": name, "line": ln[1][:200], "when": ln[2], "active": active(ln[2], story)})
    for name, ln, m in calls(procs, r"entrance_at_box\((.*proc=(\w+).*)\)"):
        a = kwargs(m.group(1))
        rep["arrivals"].append({"box": "CD" + a.get("box", "")[-2:].upper(), "entrance": num(a.get("entrance")),
                                "runs": a.get("proc"), "does": body_summary(procs, a.get("proc"))[:6]})

    # The saved tether mode (gs[0x85c], gPlayers[0].tetherMode kept across a
    # door): 6 while Django pulls the coffin. A script that tests it wants the
    # coffin brought in (3254's CD22 trap, 3192's arrival from 3199).
    rep["carry"] = [{"proc": name, "line": ln[1], "when": ln[2]}
                    for name, ln, m in calls(procs, r"gs\[0x85c\]\s*==\s*6")]

    # Enemies.
    kinds = {}
    for name, ln, m in calls(procs, r"spawn_(\w+?)_by_kind\(name=(\w+), kind=(\w+)"):
        kinds[m.group(2)] = {"family": m.group(1), "kind": num(m.group(3)), "when": ln[2], "active": active(ln[2], story)}
    for e in st.get("enemies", []):
        fam = (e.get("families") or ["?"])[0]
        k = kinds.get(e.get("name"), {})
        rep["enemies"].append({"name": e.get("name"), "family": fam, "kind": k.get("kind"),
                               "route": e.get("route"), "when": k.get("when", e.get("cond", [])),
                               "active": k.get("active", True), "attacks": ATTACKS.get(fam, ["(no table entry: read src/monsters)"])})

    # Story.
    for v in STORY:
        for s in v["setters"]:
            if s.get("scene") == scene:
                rep["story_values"].append({"sets": v["value"], "proc": s["proc"], "cutscene": s.get("cutscene"),
                                            "text": s.get("excerpt")})
        for t in v["tests"]:
            if t.get("scene") == scene:
                rep["story_values"].append({"tests": v["value"], "proc": t["proc"], "test": t["test"]})
    if story is not None:
        nxt = next((v for v in STORY if v["value"] > story and v["setters"]), None)
        if nxt:
            target = nxt["setters"][0].get("scene")
            rep["next"] = {"value": nxt["value"], "scene": target, "text": nxt["setters"][0].get("excerpt"),
                           "route": route(stages, scene, target, story)}

    # Hints: the text the room's scripts show.
    for raw in lines:
        m = re.search(r'text\((\d+)\)\)\s+#\s+"(.*)"$', raw)
        if m:
            rep["hints"].append({"text": int(m.group(1)), "line": m.group(2)})
    return rep


def route(stages, start, goal, story):
    """Shortest door path start -> goal over doors whose story conditions hold."""
    if goal is None:
        return None
    seen, q = {start: None}, deque([start])
    while q:
        a = q.popleft()
        if a == goal:
            break
        for d in stages.get(a, {}).get("doors", []):
            res = [story_holds(c.replace("progress", "story"), story) for c in d.get("cond", [])]
            if False in res or d["scene"] in seen:
                continue
            seen[d["scene"]] = (a, d["box"])
            q.append(d["scene"])
    if goal not in seen:
        return None
    path, x = [], goal
    while seen[x]:
        path.append(f"{seen[x][0]}:{seen[x][1]}")
        x = seen[x][0]
    return list(reversed(path)) + [str(goal)]


def show(rep):
    out = [f"scene {rep['scene']}" + (f"  (story {rep['story']})" if rep["story"] is not None else "")]
    if rep["next"]:
        n = rep["next"]
        out.append(f"next beat: story {n['value']} in {n['scene']} ({n['text']}); route {' -> '.join(n['route'] or ['none'])}")
    out.append("doors:")
    for d in rep["doors"]:
        mark = {True: "", False: "  [condition fails]", None: ""}[d["holds"]]
        out.append(f"  {d['box']} -> {d['to']} entrance {d['entrance']}  {' and '.join(d['cond']) or 'always'}{mark}")
    for s in rep["shutters"]:
        if not s["active"]:
            continue
        out.append(f"  {s['box']}: gate {s['id']} type {s['type']} placed {s['placed']}"
                   + (f" when {' and '.join(s['when'])}" if s["when"] else ""))
        for a in s["actions"]:
            out.append(f"     {a['does']} by {a['proc']}" + (" (scheduled)" if a["scheduled"] else "")
                       + (f" if {' and '.join(a['when'])}" if a["when"] else ""))
    if rep["switches"]:
        out.append("floor switches:")
    for sw in rep["switches"]:
        out.append(f"  {sw['name']} cell {sw['cell']} origin {sw['origin']}  press {sw['press']}  release {sw['release']}")
        for m in sw["mechanism"]:
            out.append(f"     * {m}")
    for b in rep["blocks"]:
        if b["active"]:
            out.append(f"block: {b['line']}")
    for t in rep["triggers"]:
        if t["active"]:
            out.append(f"trigger ({t['proc']}): {t['line']}")
    for a in rep["arrivals"]:
        out.append(f"arrival {a['box']} entrance {a['entrance']}: {a['runs']}")
    for c in rep.get("carry", []):
        out.append(f"carry: {c['proc']} tests the saved tether mode ({c['line']}): bring the coffin, pulled (mode 6)")
    if rep["enemies"]:
        out.append("enemies:")
    for e in rep["enemies"]:
        if not e["active"]:
            continue
        out.append(f"  {e['name']} {e['family']} kind {e['kind']} route {e['route']}" + (f" when {' and '.join(e['when'])}" if e['when'] else ""))
        for a in e["attacks"]:
            out.append(f"     - {a}")
    for v in rep["story_values"]:
        out.append(f"story: " + (f"sets {v['sets']} (proc {v['proc']}, cutscene {v['cutscene']}: {v['text']})" if "sets" in v
                                 else f"tests {v['tests']} (proc {v['proc']}: {v['test']})"))
    for t in rep.get("floor_traps", []):
        if t["active"]:
            out.append(f"floor trap cell {t['cell']}: runs {t['runs']}" + (f", drops: {t['drops_to']}" if t["drops_to"] else ""))
    for t in rep.get("timers", []):
        out.append(f"timed challenge ({t['proc']}): {t['line']}")
    for it in rep.get("items", []):
        if it["active"]:
            out.append(f"item: {it['kind']} item {it['item']} at {it['at']}" + (f" runs {it['runs']}" if it["runs"] else "") + (f" when {' and '.join(it['when'])}" if it["when"] else ""))
    for h in rep["hints"]:
        out.append(f"hint {h['text']}: {h['line']}")
    return "\n".join(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("scene", type=int)
    ap.add_argument("--story", type=int)
    ap.add_argument("--json", action="store_true")
    a = ap.parse_args()
    rep = analyze(a.scene, a.story)
    print(json.dumps(rep, indent=1) if a.json else show(rep))


if __name__ == "__main__":
    main()
