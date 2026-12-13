"""Compile typed Studio edits on the same cartridge before linking GCL."""
import base64
import hashlib
import json
import re

from . import BUILD, ROM, saves
from . import course, story


LIBRARY = BUILD / "studio/projects"


def local_project(key):
    """Only serve versioned projects placed directly on this machine's project shelf."""
    if not isinstance(key, str) or not re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_-]{0,71}", key):
        return None
    file = LIBRARY / (key + ".json")
    if LIBRARY.is_symlink() or file.is_symlink() or not file.is_file():
        return None
    try:
        if file.stat().st_size > 1024 * 1024:
            return None
        value = json.loads(file.read_text(encoding="utf-8"))
        if not isinstance(value, dict) or type(value.get("version")) is not int or value["version"] != 1:
            return None
        if not isinstance(value.get("title"), str) or not 0 < len(value["title"]) <= 48:
            return None
        if not any(value.get(k) for k in ("scripts", "scenes", "edits", "english", "courses", "gear", "texts", "rewards", "steps")):
            return None
        playback(value)
        return value
    except (OSError, ValueError, RecursionError):
        return None


def library():
    for file in sorted(LIBRARY.glob("*.json")):
        project = local_project(file.stem)
        if project is not None:
            from .movie import available
            item = dict(key=file.stem, title=project["title"], chapters=project.get("chapters", []))
            movie = available(file.stem, project)
            if movie:
                item["movie"] = movie["stamp"]
            yield item


def compile_assets(rom, courses=None, gear=None, content=None):
    """Apply fixed tables, relocate variable data and reserve space for scripts."""
    from gclsubset import project
    inputs = story.content(content if content is not None else {})
    reference = story.edition(inputs["english"]) if "english" in inputs else None
    image = reference or rom
    patches = story.pages(rom, image) if reference is not None else []
    warnings = []
    free = project.FREE
    if gear is not None:
        from assets import gear as equipment
        image, result = equipment.apply(gear, rom=image)
        for row in result["ranges"]:
            start, end = row["start"], row["end"]
            body = image[start - project.ROM:end - project.ROM]
            patches.append(dict(address=start, data=base64.b64encode(body).decode()))
    if courses is not None:
        image, layout = course.compile_data(courses, image)
        free = layout["free"]
        patches.extend(layout["patches"])
        warnings.extend(layout["warnings"])
    return story.finish(image, dict(patches=patches, free=free, warnings=warnings), inputs, reference)


def playback(value):
    steps = value.get("steps")
    if not steps:
        if "chapters" in value or "timing" in value:
            raise ValueError("Add recorded inputs before setting chapter marks")
        return {}
    start = value.get("stepsFrom", "ready")
    if start not in ("power-on", "ready"):
        raise ValueError("Start recorded inputs at power-on or ready")
    if not isinstance(steps, list) or len(steps) > 4096:
        raise ValueError("Invalid project input sequence")
    total = 0
    for step in steps:
        if (not isinstance(step, dict) or step.keys() - {"keys", "frames", "solar"} or
                type(step.get("frames")) is not int or step["frames"] < 1):
            raise ValueError("Each step needs a positive input count")
        if "solar" in step and (type(step["solar"]) is not int or not 0 <= step["solar"] <= 255):
            raise ValueError("Use a raw solar level between 0 and 255")
        keys = step.get("keys", "")
        valid = {"a", "b", "l", "r", "left", "right", "up", "down", "start", "select"}
        if not isinstance(keys, str) or keys and not set(keys.lower().split("+")) <= valid:
            raise ValueError("Use GBA buttons separated by +")
        total += step["frames"]
    if total > 10800 or start == "ready" and total > 9000:
        raise ValueError("Keep the entire recording under three minutes, including startup")
    result = dict(steps=steps, stepsFrom=start)
    if "timing" in value:
        if value["timing"] != "cartridge" or start != "power-on" or "solar" not in steps[0]:
            raise ValueError("For cartridge timing start at power-on with an initial solar value")
        result["timing"] = "cartridge"
    if start == "power-on":
        ready = value.get("ready", min(total - 1, 1480))
        if type(ready) is not int or not 0 < ready < total:
            raise ValueError("Choose a ready point inside the project recording")
        result["ready"] = ready
    if "chapters" in value:
        rows = value["chapters"]
        if not isinstance(rows, list) or not 1 <= len(rows) <= 32:
            raise ValueError("Use 1 to 32 chapters")
        last = result.get("ready", 0)
        for row in rows:
            if (not isinstance(row, dict) or row.keys() != {"at", "name"}
                    or not isinstance(row["name"], str) or not 0 < len(row["name"].strip()) <= 48
                    or type(row["at"]) is not int or not last < row["at"] <= total):
                raise ValueError("Give each chapter a name and an increasing input count after the start")
            last = row["at"]
        result["chapters"] = rows
    return result


def launch(data):
    from gclsubset import courses, stage
    from .scripts import compile_many
    name = data["save"]
    value = data["project"]
    if not isinstance(value, dict) or type(value.get("version")) is not int or value["version"] != 1:
        raise ValueError("Expected a version 1 project")
    if not isinstance(name, str) or name not in saves():
        raise ValueError("Choose a local checkpoint")
    rows, gear = value.get("courses"), value.get("gear")
    inputs = story.content(value)
    recording = playback(value)
    if rows is None and gear is None and not inputs and not (value.get("scripts") or value.get("edits") or recording):
        raise ValueError("Choose a project with a recording, scripts, art, text, equipment or a course")
    image, layout = compile_assets(ROM.read_bytes(), rows, gear, inputs)
    first = rows[0]["id"] if rows else None
    # A story can visit a course much later. Only the trial shortcut
    # should substitute its launcher and change the Continue destination.
    launch = value.get("startAt", "course" if first is not None else "save")
    if launch not in ("course", "save") or launch == "course" and first is None:
        raise ValueError("Choose save or supply a racing course for a course start")
    # The editor reads these as edits. Saved files use scripts.
    # An explicitly supplied list always wins over a trial shortcut.
    edits = value.get("scripts", value.get("edits"))
    if edits is None:
        edits = courses.trial(first) if launch == "course" else []
    if not isinstance(edits, list):
        raise ValueError("Expected a list of procedure edits")
    edits = stage.expand(value, edits)
    scripts = compile_many(edits, layout["free"], additions=True, text_count=layout["textCount"],
                           limit=layout["limit"]) if edits else []
    outfit = value.get("outfit")
    if outfit is not None and (first is not None or gear is None):
        raise ValueError("An outfit requires an equipment project without a course")
    if launch == "course":
        body, staged = course.battery(name)
        setup = dict(scene=6322, entrance=130, course=first, staged=staged)
    elif outfit is not None:
        from .outfits import battery
        from assets import gear as equipment, accessory_effects
        accessory_effects.outfit(outfit, equipment.edited(gear)["accessories"])
        body = battery(name, outfit)
        setup = dict(gear=True, outfit=outfit, staged=True)
    else:
        body = saves()[name].read_bytes()
        setup = dict(staged=False)
        if gear is not None:
            setup["gear"] = True
    if inputs or (launch == "save" and (first is not None or gear is None)):
        setup["story"] = True
    setup["digest"] = hashlib.sha256(body).hexdigest()
    recipe = dict(version=1, save=name, **recording, **inputs)
    if isinstance(value.get("title"), str) and 0 < len(value["title"]) <= 48:
        recipe["title"] = value["title"]
    if gear is not None:
        recipe["gear"] = gear
    if outfit is not None:
        recipe["outfit"] = outfit
    if rows is not None:
        recipe["courses"] = rows
        if launch == "save":
            recipe["startAt"] = launch
    back = value.get("back")
    if isinstance(back, str) and re.fullmatch(r"/atlas#[a-zA-Z0-9:/_-]{1,96}", back):
        recipe["back"] = back
    if recording.get("timing"):
        from . import timer
        from gclsubset import project
        from .scripts import sources_for
        if edits:
            image, _ = project.rebuild(sources_for(edits), rom=image, layout="redirect",
                                       free_start=layout["free"], allow_new=True, text_count=layout["textCount"])
        layout["timer"] = timer.schedule(image, body, recording["steps"])
    return dict(setup=setup, battery=base64.b64encode(body).decode(), scripts=scripts,
                courses=rows, project=recipe, **layout)
