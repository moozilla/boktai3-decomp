"""Compile live GCL replacements using the same linker as the offline project."""
import base64
import hashlib
import json
import threading

from . import CACHE, ROM

_compile = threading.Lock()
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
    if type(pid) is not int or pid < 2 or type(start) is not int or not isinstance(text, str):
        raise ValueError("Choose a procedure and provide its complete source")
    if start < project.FREE or start >= project.LIMIT or start % 4:
        raise ValueError("Invalid space for a replacement")
    image, report = project.rebuild({pid: text}, layout="redirect", free_start=start)
    change = report["changes"][0]
    pos = change["address"] - project.ROM
    data = image[pos:pos + change["size"]]
    if len(data) > 65535:
        raise ValueError("That procedure exceeds the live editor's size limit")
    slot = project.DIRECTORY + 4 * (pid - 1) - project.ROM
    entry = int.from_bytes(image[slot:slot+4], "little")
    return {"id": pid, "name": change["name"], "address": change["address"],
            "size": len(data), "oldSize": change["oldSize"], "entry": entry,
            "data": base64.b64encode(data).decode(), "packets": change["packets"],
            "variables": change["descriptors"]}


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
    return project.place_player(data["id"], data["address"], data["x"], data["z"],
                                source=source, base=data["base"], changed=data.get("changed", ()))


def export(edits):
    from gclsubset import project
    import forge
    if not isinstance(edits, list) or not 1 <= len(edits) <= MAX_EDITS:
        raise ValueError("Apply a script before exporting")
    sources = {}
    for item in edits:
        pid, text = item["id"], item["source"]
        if type(pid) is not int or pid < 2 or not isinstance(text, str) or pid in sources:
            raise ValueError("Invalid script list")
        sources[pid] = text
    base = ROM.read_bytes()
    image, _ = project.rebuild(sources, rom=base, layout="redirect")
    patch = forge.ips_patch(base, image)
    key = hashlib.sha256(patch).hexdigest()
    path = CACHE / "exports" / key
    path.mkdir(parents=True, exist_ok=True)
    (path / "changes.ips").write_bytes(patch)
    (path / "scripts.json").write_text(json.dumps(edits, indent=2, ensure_ascii=False) + "\n", encoding="utf8")
    return {"bytes": len(patch), "sha256": key,
            "directory": "build/studio/play/exports/" + key,
            "patch": base64.b64encode(patch).decode()}


def route(h, local_page):
    if not local_page(h):
        return h.send(403, {"error": "Use a local Studio page"})
    try:
        length = int(h.headers.get("Content-Length", 0))
        if not 0 < length <= 1024 * 1024:
            raise ValueError("Invalid request length")
        data = json.loads(h.rfile.read(length))
        action = h.path.rsplit("/", 1)[-1]
        with _compile:
            if action == "source":
                result = source(data["id"], data.get("address"))
            elif action == "placement":
                result = placement(data)
            elif action == "compile":
                result = compile_one(data["id"], data["source"], data["free"])
            elif action == "compare":
                from .compare import replay
                result = replay(data["tape"], data.get("save"), data.get("edits", []))
            elif action == "export":
                result = export(data["edits"])
            else:
                raise ValueError("Unknown script action")
        h.send(200, result)
    except (KeyError, TypeError, ValueError, IndexError) as exc:
        h.send(400, {"error": str(exc)[:1200]})
    except OSError:
        h.send(500, {"error": "Could not open the local game project or run its compiler"})
