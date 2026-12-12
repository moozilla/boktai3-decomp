"""Compile screen-space blocking into ordinary GCL procedures.

The first procedure loads the set and casts the actors. The other has
one case per cue time, in game ticks. It schedules only the next cue.
A delayed script copies its arguments, so the track consumes no global
script variables. The source remains fully editable outside Studio.
"""
from collections import defaultdict
import hashlib
import re

from . import backdrops, sprites
from .project import _check

TAG = 0x71A0
CLOCK = 0x71B0


def _int(value, low, high, what):
    _check(type(value) is int and low <= value <= high, f"{what} must be {low}..{high}")
    return value


def _point(value):
    _check(isinstance(value, list) and len(value) == 2, "expected a point [x, y]")
    return (_int(value[0], -64, 303, "x"), _int(value[1], -64, 223, "y"))


def _tag(tag):
    return f"key({tag:#x})"


def _command(op, tag, suffix=""):
    return f"command ProjectedSprite_{op}() -tag({_tag(tag)}){suffix};"


def _assets(project):
    _check(isinstance(project, dict), "expected a project")
    items = project.get("sprites", [])
    _check(isinstance(items, list) and len(items) <= 32, "expected a sprite list")
    assets = {}
    for item in items:
        data = sprites.preset(item) if isinstance(item, str) else item
        _check(isinstance(data, dict) and isinstance(data.get("frames"), list), "expected a sprite")
        name = sprites._name(data.get("name"))
        _check(name not in assets, "duplicate sprite name")
        _int(data.get("id"), 1, 65535, "sprite ID")
        frames = {}
        for i, frame in enumerate(data["frames"]):
            _check(isinstance(frame, dict), "expected a sprite frame")
            key = sprites._name(frame.get("name"))
            _check(key not in frames, "duplicate pose name")
            frames[key] = i
        assets[name] = (data["id"], frames)
    return assets


def _pose(poses, name):
    _check(isinstance(name, str) and name in poses, f"Choose a pose from {', '.join(poses)}")
    return poses[name]


def _cast(rows, assets):
    _check(isinstance(rows, list) and 1 <= len(rows) <= 12, "cast 1 to 12 actors")
    people = {}
    start = [f"chara ProjectedSpriteManager(key(0x11c1)) -capacity({len(rows)});"]
    for index, row in enumerate(rows):
        _check(isinstance(row, dict) and row.keys() <= {"name", "sprite", "pose", "at", "hidden"},
               "actor fields are name, sprite, pose, at and hidden")
        name = sprites._name(row.get("name"))
        _check(name not in people, "use a different name for each actor")
        resource = sprites._name(row.get("sprite"))
        _check(resource in assets, f"the project has no sprite named {resource}")
        key, poses = assets[resource]
        tag = TAG + index
        people[name] = (tag, poses)
        x, y = _point(row.get("at"))
        frame = _pose(poses, row.get("pose"))
        start.append(f"# {name} as {resource}")
        start.append(_command("Add", tag, f" -resource({_tag(key)}) -frame({frame})"
                              f" -position({x}, {y}, 0) -priority(0) -screen_space(1)"))
        hidden = row.get("hidden", False)
        _check(type(hidden) is bool, "hidden must be true or false")
        if hidden:
            start.append(_command("Hide", tag))
    return people, start


def _cues(rows, people, calls):
    _check(isinstance(rows, list) and 1 <= len(rows) <= 256, "expected 1 to 256 cues")
    events = defaultdict(list)
    for row in rows:
        _check(isinstance(row, dict) and
               row.keys() <= {"at", "actor", "pose", "to", "over", "visible", "flip", "sound", "music", "call", "load"},
               "cue fields are at, actor, pose, to, over, visible, flip, sound, music, call and load")
        at = _int(row.get("at"), 0, 3600, "cue time")
        body = events[at]
        before = len(body)
        actor = row.get("actor")
        if "actor" in row or row.keys() & {"pose", "to", "over", "visible", "flip"}:
            _check(isinstance(actor, str) and actor in people, f"unknown actor {actor}")
            tag, poses = people[actor]
            if "pose" in row:
                body.append(_command("SetFrame", tag, f" -frame({_pose(poses, row['pose'])})"))
            if "visible" in row:
                _check(type(row["visible"]) is bool, "visible must be true or false")
                body.append(_command("Show" if row["visible"] else "Hide", tag))
            if "flip" in row:
                _check(type(row["flip"]) is bool, "flip must be true or false")
                body.append(_command("SetMirror", tag, f" -mirror({int(row['flip'])})"))
            if "to" in row or "over" in row:
                x, y = _point(row.get("to"))
                n = _int(row.get("over"), 1, 3600, "move duration")
                body.append(_command("MoveTo", tag, f" -position({x}, {y}, 0) -frames({n})"))
            _check(len(body) > before, "give the actor an action")
        if "sound" in row:
            n = _int(row["sound"], 0, 1482, "song ID")
            body.append(f"command Sound_StartSongDirect() -song({n});")
        if "music" in row:
            n = _int(row["music"], 0, 1482, "music ID")
            body.append(f"command Sound_StartTrackedSong() -song({n});")
        for op in ("call", "load"):
            if op in row:
                target = _int(row[op], 2, 16992, "procedure")
                _check(target not in calls, "a scene must not enter itself")
                body.append(f"@{target}();" if op == "call" else f"load(ref({target}));")
        _check(len(body) != before, "empty cue")
    times = sorted(events)
    _check(sum(map(len, events.values())) <= 256, "group the scene into 256 actions or fewer")
    _check(len(times) <= 128, "group the actions into at most 128 cue times")
    for t in times:
        for index, command in enumerate(events[t]):
            if command.startswith("load("):
                _check(t == times[-1] and index == len(events[t])-1, "a load must finish the scene")
    return events


def _unit(pid, statements):
    return f"proc {pid} {{\n" + "\n".join(f"  {s}" for s in statements) + "\n}"


def build(shot, project):
    """Return the two procedure sources keyed by ID. Pixel origins are actor feet."""
    _check(isinstance(shot, dict) and shot.keys() == {"entry", "track", "background", "cast", "cues"},
           "a scene needs entry, track, background, cast and cues")
    entry = _int(shot["entry"], 2, 16992, "entry")
    track = _int(shot["track"], 2, 16992, "track")
    _check(entry != track, "use a separate procedure for the track")
    key = _int(shot["background"], 1, 65535, "background")
    _check(isinstance(project, dict) and isinstance(project.get("backdrops"), list) and
           any(isinstance(b, dict) and b.get("id") == key for b in project["backdrops"]),
           "choose one of the project's backdrops")
    people, cast = _cast(shot["cast"], _assets(project))
    events = _cues(shot["cues"], people, (entry, track))
    events.setdefault(0, [])  # let the startup callback schedule the first nonzero cue
    opening = ["@create_title_windows();", *backdrops.scene(key).replace("\n  ", "\n").splitlines(),
               *cast, f"@{track}(0);"]
    code = ["switch (arg1) {"]
    times = sorted(events)
    for i, time in enumerate(times):
        code.append(f"  case {time} {{")
        for command in events[time]:
            code.append(f"    {command}")
        if i + 1 < len(times):
            nxt = times[i + 1]
            # A task created at entry gets its first tick on this frame.
            # Later ones are spawned by a task that already ran this frame.
            delay = nxt - time + (time == 0)
            code.append(f"    chara Script_ScheduleOnce({_tag(CLOCK)}) -delay({delay})"
                        f" -script(ref({track})) -arguments({nxt});")
        code.append("  }")
    code += ["}", "return(0);"]
    return {entry: _unit(entry, opening), track: _unit(track, code)}


def _number(line, field):
    match = re.search(r"-" + field + r"\((-?\d+)\)", line)
    _check(match, f"expected {field}")
    return int(match[1])


def _xy(line):
    match = re.search(r"-position\((-?\d+), (-?\d+), 0\)", line)
    _check(match, "expected position")
    return [int(match[1]), int(match[2])]


def _actor(row, assets, index):
    poses = list(assets[row["sprite"]][1])
    _check(0 <= index < len(poses), "unknown pose in track")
    return poses[index]


def read(project, entry):
    """Recover cues from our exact GCL subset. Reject any unrepresented change.

    No copy of the scene lives beside its GCL. The last comparison protects
    hand edits, including custom commands, callbacks and changed wait times.
    """
    _int(entry, 2, 16992, "entry")
    _check(isinstance(project, dict), "expected a project")
    sources = project.get("scripts")
    _check(isinstance(sources, list) and len(sources) <= 128, "expected the active procedures")
    edits = {}
    for item in sources:
        _check(isinstance(item, dict) and type(item.get("id")) is int and
               isinstance(item.get("source"), str) and item["id"] not in edits,
               "use one source string per procedure ID")
        edits[item["id"]] = item["source"]
    _check(entry in edits and isinstance(edits[entry], str), "open a project with that scene")
    assets = _assets(project)
    intro = edits[entry]
    bg = re.search(r"Background_LoadMaps\(\) -map\(key\((0x[0-9a-f]+)\)\)", intro)
    call = re.search(r"\n  @(\d+)\(0\);\n\}$", intro)
    _check(bg and call, "choose an entry that starts a screen-space track")
    track = int(call[1])
    _check(isinstance(edits.get(track), str), "missing track procedure")
    cast = []
    for match in re.finditer(r"  # ([\w-]+) as ([\w-]+)\n(  command ProjectedSprite_Add.*)\n"
                             r"(  command ProjectedSprite_Hide.*\n)?", intro):
        name, resource, line, hide = match.groups()
        _check(resource in assets, f"unknown sprite {resource}")
        role = dict(name=name, sprite=resource, at=_xy(line))
        role["pose"] = _actor(role, assets, _number(line, "frame"))
        if hide:
            role["hidden"] = True
        cast.append(role)
    cues = []
    at = None
    for raw in edits[track].splitlines():
        line = raw.strip()
        case = re.fullmatch(r"case (\d+) \{", line)
        if case:
            at = int(case[1])
            continue
        if at is None:
            continue
        row = dict(at=at)
        obj = re.match(r"command ProjectedSprite_(\w+)\(\) -tag\(key\((0x[0-9a-f]+)\)\)", line)
        action = re.fullmatch(r"@(\d+)\(\);", line)
        next_scene = re.fullmatch(r"load\(ref\((\d+)\)\);", line)
        if obj:
            op, tag = obj.groups()
            i = int(tag, 16) - TAG
            _check(0 <= i < len(cast), "unknown actor in track")
            row["actor"] = cast[i]["name"]
            if op == "SetFrame":
                row["pose"] = _actor(cast[i], assets, _number(line, "frame"))
            elif op == "MoveTo":
                row.update(to=_xy(line), over=_number(line, "frames"))
            elif op in ("Show", "Hide"):
                row["visible"] = op == "Show"
            elif op == "SetMirror":
                row["flip"] = bool(_number(line, "mirror"))
            else:
                raise ValueError("unrecognized sprite command in track")
        elif line.startswith("command Sound_StartSongDirect"):
            row["sound"] = _number(line, "song")
        elif line.startswith("command Sound_StartTrackedSong"):
            row["music"] = _number(line, "song")
        elif action:
            row["call"] = int(action[1])
        elif next_scene:
            row["load"] = int(next_scene[1])
        else:
            continue
        cues.append(row)
    shot = dict(entry=entry, track=track, background=int(bg[1], 16), cast=cast, cues=cues)
    generated = build(shot, project)
    _check(all(edits[k] == v for k, v in generated.items()),
           "this track has custom GCL. Edit it in Scripts to keep your changes")
    return shot


def revise(project, entry, changes):
    """Change specific actor cues while preserving unrelated motion and effects."""
    shot = read(project, entry)
    _check(isinstance(changes, list) and 1 <= len(changes) <= 128, "change 1 to 128 cues")
    cues = shot["cues"]
    for change in changes:
        _check(isinstance(change, dict) and "at" in change and "actor" in change and
               change.keys() <= {"at", "actor", "to", "over", "pose", "visible", "flip", "remove"},
               "change an actor's pose, move, visibility or facing")
        _check(not (("to" in change) ^ ("over" in change)), "give both destination and duration")
        fields = change.keys() - {"actor", "at", "over"}
        _check(fields and (fields == {"remove"} and change["remove"] is True or "remove" not in fields),
               "choose an action or remove=true")
        _int(change["at"], 0, 3600, "cue time")
        same = [q for q in cues if q.get("actor") == change["actor"] and q["at"] == change["at"]]
        _check(change["actor"] in [a["name"] for a in shot["cast"]], "unknown actor")
        if "remove" in change:
            _check(same, "no cue there")
            cues[:] = [q for q in cues if q not in same]
            continue
        for q in same:
            for key in ("to", "over", "pose", "visible", "flip"):
                if key in change:
                    q.pop(key, None)
        cues[:] = [q for q in cues if q.keys() != {"actor", "at"}]
        cues.append(dict(change))
    cues.sort(key=lambda q: q["at"])
    edits = build(shot, project)
    return edits, shot


def expand(project, edits):
    """Compile supplied scene definitions alongside a project's other scripts."""
    if "scenes" not in project:
        return edits
    shots = project["scenes"]
    _check(isinstance(shots, list) and 1 <= len(shots) <= 32, "provide 1 to 32 scenes")
    occupied = {e["id"] for e in edits}
    result = list(edits)
    for shot in shots:
        sources = build(shot, project)
        _check(not occupied.intersection(sources), "a scene would overwrite another procedure")
        occupied.update(sources)
        result.extend({"id": pid, "source": code} for pid, code in sources.items())
    return result


def _digest(sources):
    return hashlib.sha256("\0".join(sources.values()).encode()).hexdigest()[:20]


def direct(request):
    """Inspect or draft an edit. The regular live compiler installs the result."""
    project, entry = request["project"], request["entry"]
    shot = read(project, entry)
    original = build(shot, project)
    sources = original
    key = _digest(original)
    if "expect" in request:
        _check(request["expect"] == key, "this scene has changed. Read it again")
    edits = []
    if "changes" in request:
        sources, shot = revise(project, entry, request["changes"])
        edits = [{"id": k, "source": v} for k, v in sources.items() if original[k] != v]
        _check(edits, "the scene is unchanged")
    assets = _assets(project)
    poses = {r["name"]: list(assets[r["sprite"]][1]) for r in shot["cast"]}
    result = dict(scene=shot, poses=poses, revision=_digest(sources), edits=edits)
    if request.get("thumbnails"):
        result["thumbnails"] = {}
        for item in project["sprites"]:
            sprite = sprites.preset(item) if isinstance(item, str) else item
            for row in shot["cast"]:
                if row["sprite"] == sprite["name"]:
                    pose = assets[row["sprite"]][1][row["pose"]]
                    result["thumbnails"][row["name"]] = dict(
                        rows=sprite["frames"][pose]["rows"], colors=sprite["colors"])
    return result
