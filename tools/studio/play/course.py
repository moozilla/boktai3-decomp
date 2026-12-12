"""Run a course in a throwaway game. Edits and the launch shortcut are separable."""
import base64
import hashlib

from . import ROM, saves


def compile_data(rows, rom):
    from gclsubset import courses, project
    if not isinstance(rows, list) or not 1 <= len(rows) <= len(courses.ids()):
        raise ValueError("Choose one or more Coffin Bike courses")
    sources = {}
    for row in rows:
        courses.validate(row)
        if row["id"] in sources:
            raise ValueError("Supply each course only once")
        sources[row["id"]] = row
    image, report = courses.rebuild(sources, rom=rom, layout="redirect")
    limit = report["freeStart"] + report["freeUsed"]
    patches = [dict(address=r["start"], data=base64.b64encode(
        image[r["start"] - project.ROM:r["end"] - project.ROM]).decode()) for r in report["ranges"]]
    return image, dict(patches=patches, free=limit, warnings=report["warnings"])


def battery(name):
    """Continue into the trial entry. Keep a real race checkpoint intact when present."""
    from assets import saves as storage
    from .staging import continue_at
    path = saves().get(name)
    if not path:
        raise ValueError("Choose a local save for the course")
    snapshot = storage.current(storage.read_sav(path))
    if snapshot and storage.fields(snapshot)["scene"] == 6322:
        return path.read_bytes(), False
    return continue_at(path, 6322, 130), True


def launch(data):
    from gclsubset import courses
    from .scripts import compile_many

    name = data["save"]
    value = data["project"]
    if not isinstance(value, dict) or type(value.get("version")) is not int or value["version"] != 1:
        raise ValueError("Expected a version 1 course project")
    rows = value.get("courses")
    _, layout = compile_data(rows, ROM.read_bytes())
    first = rows[0]["id"]
    # A course-only file still needs a launch script for a test ride.
    # Export accepts an explicit choice of data alone or the complete trial.
    edits = value.get("scripts")
    if edits is None:
        edits = courses.trial(first)
    if not isinstance(edits, list):
        raise ValueError("Expected a list of procedure edits")
    scripts = compile_many(edits, layout["free"]) if edits else []
    body, staged = battery(name)
    setup = dict(scene=6322, entrance=130, course=first, staged=staged,
                 digest=hashlib.sha256(body).hexdigest())
    return dict(setup=setup, battery=base64.b64encode(body).decode(), scripts=scripts,
                courses=rows, **layout)
