"""Compile live GCL replacements using the same linker as the offline project."""
import base64
import hashlib
import json
import threading

from . import CACHE, ROM

_compile = threading.Lock()
_replay = threading.Lock()
MAX_EDITS = 128


def source(pid, address=None):
    from gclsubset import project
    details = project.describe(pid)
    record = {key: details[key] for key in ("id", "address", "name", "size", "source", "targets", "packets")}
    record["variables"] = project.fields(pid)
    if address is not None:
        record["statement"] = project.locate(address)
        if record["statement"] and record["statement"]["id"] != pid:
            record["statement"] = None
    return record


def compile_one(pid, text, start):
    from gclsubset import project
    return project.compile_redirect(pid, text, start)


def placement(data):
    from gclsubset import project
    for key in ("id", "address", "x", "z", "base"):
        if type(data.get(key)) is not int:
            raise ValueError("Choose a traced entrance and integer coordinates")
    if not all(-32768 <= data[axis] <= 32767 for axis in ("x", "z")):
        raise ValueError("Entrance coordinates must fit a signed 16-bit word")
    source = data.get("source")
    if source is not None and not isinstance(source, str):
        raise ValueError("Missing edited script")
    plan = project.place_player(data["id"], data["address"], data["x"], data["z"],
                                source=source, base=data["base"], changed=data.get("changed", ()))
    if type(data.get("scene")) is int:
        from gclsubset import rooms
        sites = rooms.scene(data["scene"])["sites"]
        plan["owners"] = sorted({owner for s in sites if s["id"] == data["id"] for owner in s["owners"]})
    return plan


def sources_for(edits):
    if not isinstance(edits, list) or not 1 <= len(edits) <= MAX_EDITS:
        raise ValueError("Apply a script before exporting")
    sources = {}
    for item in edits:
        pid, text = item["id"], item["source"]
        if type(pid) is not int or pid < 2 or not isinstance(text, str) or pid in sources:
            raise ValueError("Invalid script list")
        sources[pid] = text
    return sources


def compile_many(edits, start=None):
    from gclsubset import project
    sources = sources_for(edits)
    compiled = project.compile_redirects(sources, project.FREE if start is None else start)
    return [dict(row, source=sources[row["id"]]) for row in compiled]


def stage(data):
    from .staging import prepare, select
    from . import saves

    example = None
    if "key" in data:
        from .calls import resolve
        example = resolve(data["name"], data["key"], data["phase"], data.get("inside", ()))
        name, scene, entry = example["save"], example["scene"], example["entrance"]
    else:
        name, scene, entry = data["save"], data["scene"], data.get("entrance")
    if example and entry is None:
        body = saves()[name].read_bytes()
        setup = None
    else:
        chosen = select(scene, entry)
        body, options = prepare(name, scene, chosen["id"], True if example else data.get("assist", True))
        setup = dict(scene=scene, entrance=chosen["id"], digest=hashlib.sha256(body).hexdigest(), **options)
    if example and hashlib.sha256(body).hexdigest() != example["digest"]:
        raise ValueError("The checkpoint changed. Refresh the survey.")
    edits = data.get("edits", [])
    return dict(setup=setup, example=example, battery=base64.b64encode(body).decode(),
                scripts=compile_many(edits) if edits else [])


def export(edits, courses=None, gear=None):
    from gclsubset import project
    import forge
    base = image = ROM.read_bytes()
    from .projects import compile_assets
    image, layout = compile_assets(base, courses, gear)
    free = layout["free"]
    if edits or courses is None and gear is None:
        image, _ = project.rebuild(sources_for(edits), rom=image, layout="redirect", free_start=free)
    patch = forge.ips_patch(base, image)
    key = hashlib.sha256(patch).hexdigest()
    path = CACHE / "exports" / key
    path.mkdir(parents=True, exist_ok=True)
    (path / "changes.ips").write_bytes(patch)
    (path / "scripts.json").write_text(json.dumps(edits, indent=2, ensure_ascii=False) + "\n", encoding="utf8")
    if courses is not None or gear is not None:
        source = dict(version=1, scripts=edits)
        if courses is not None:
            source["courses"] = courses
        if gear is not None:
            source["gear"] = gear
        (path / "project.json").write_text(json.dumps(source, indent=2, ensure_ascii=False) + "\n", encoding="utf8")
    return {"bytes": len(patch), "sha256": key,
            "directory": "build/studio/play/exports/" + key,
            "patch": base64.b64encode(patch).decode()}


def route(h, local_page):
    if not local_page(h):
        return h.send(403, {"error": "Use a local Studio page"})
    try:
        length = int(h.headers.get("Content-Length", 0))
        # The complete three-minute poll log adds 576,000 bytes to an edit request.
        limit = 2 if h.path.endswith("/compare") else 1
        if not 0 < length <= limit * 1024 * 1024:
            raise ValueError("Invalid request length")
        data = json.loads(h.rfile.read(length))
        action = h.path.rsplit("/", 1)[-1]
        if action in ("examples", "record"):
            from . import calls
            return h.send(200, calls.search(data) if action == "examples" else calls.record(data["save"]))
        if action == "equipment":
            from . import outfits
            return h.send(200, outfits.inspect(data))
        if action == "prerequisites":
            from .staging import prerequisites
            return h.send(200, prerequisites(data["save"], data["scene"], data["entrance"]))
        if action == "compare":
            # A ROM replay lasts seconds. Allow source browsing and compilation
            # to proceed while the harness works on its private copy.
            from .compare import replay
            with _replay:
                result = replay(data["tape"], data.get("save"), data.get("edits", []), data.get("setup"),
                                courses=data.get("courses"), gear=data.get("gear"),
                                equipment_sample=data.get("equipmentSample"))
            return h.send(200, result)
        with _compile:
            if action == "source":
                result = source(data["id"], data.get("address"))
            elif action == "placement":
                result = placement(data)
            elif action in ("rooms", "room", "revise"):
                from . import rooms
                if action == "rooms":
                    result = rooms.directory()
                elif action == "room":
                    result = rooms.load(data)
                else:
                    result = rooms.revise(data)
            elif action in ("course", "project"):
                from .projects import launch
                result = launch(data)
            elif action == "stage":
                result = stage(data)
            elif action == "compile_many":
                result = dict(scripts=compile_many(data["edits"], data["free"]))
            elif action == "compile":
                result = compile_one(data["id"], data["source"], data["free"])
            elif action == "export":
                result = export(data["edits"], data.get("courses"), data.get("gear"))
            else:
                raise ValueError("Unknown script action")
        h.send(200, result)
    except (KeyError, TypeError, ValueError, IndexError) as exc:
        h.send(400, {"error": str(exc)[:1200]})
    except OSError:
        h.send(500, {"error": "Could not open the local game project or run its compiler"})
