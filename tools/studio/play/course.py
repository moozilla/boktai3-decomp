"""Run a course in a throwaway game. Edits and the launch shortcut are separable."""
import base64

from . import saves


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
