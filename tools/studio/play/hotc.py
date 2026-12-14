"""C hot reload for Play and edit: edit a game C function, rebuild only its unit
(port/hot_build.py) and let the page swap the new code into the running game
(port/web/hot-swap.mjs).

Edits live beside the build (build/port/hot/VERSION/edits/), never in src/: a
version is the set of edited files, named by a hash of their text. The page
keeps the current version; every request names it, so undo is a request for an
earlier version. Each build also runs tools/check.py on every edited file
against the ROM, so the agent knows whether it is doing decomp work (still
matching) or making a mod. "keep" is the one action that writes to src/.
"""
import concurrent.futures
import difflib
import json
from pathlib import Path
import re
import subprocess
import sys
import threading
import time

from . import ROOT

sys.path.insert(0, str(ROOT / "port"))
sys.path.insert(0, str(ROOT / "tools"))
import hot_build  # noqa: E402

EXPORTS = ROOT / "build/studio/play/c-exports"
_lock = threading.Lock()
_pool = concurrent.futures.ThreadPoolExecutor(4)
NAME = re.compile(r"[A-Za-z_]\w{0,80}")


class Builder:
    """port/hot_build.py --serve in a process of its own, started on first use."""

    def __init__(self):
        self.proc = None
        self.lock = threading.Lock()

    def build(self, edits):
        with self.lock:
            if self.proc is None or self.proc.poll() is not None:
                self.proc = subprocess.Popen([sys.executable, str(ROOT / "port/hot_build.py"), "--serve"], cwd=ROOT,
                                             stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
            self.proc.stdin.write(json.dumps({"edits": edits}) + "\n")
            self.proc.stdin.flush()
            line = self.proc.stdout.readline()
        if not line:
            raise ValueError("The C builder stopped")
        reply = json.loads(line)
        if "error" in reply:
            raise (hot_build.NeedsFullBuild if reply["full"] else ValueError)(reply["error"])
        return reply["record"]


_builder = Builder()


def function_span(text, name):
    """(start, end) of NAME's definition in TEXT, or None (as tools/clones.py)."""
    m = re.search(r"^[A-Za-z_][\w \*]*\b" + re.escape(name) + r"\s*\([^;{]*\)\s*\{", text, re.M)
    if not m:
        return None
    depth, i = 0, m.end() - 1
    while i < len(text):
        depth += {"{": 1, "}": -1}.get(text[i], 0)
        i += 1
        if depth == 0:
            return m.start(), i
    return None


def unit_of(name):
    from source_layout import locate
    if not isinstance(name, str) or not NAME.fullmatch(name):
        raise ValueError("Give a C function name")
    entry = locate(name)
    if not entry:
        raise ValueError(f"No C definition of {name} under src/")
    return entry[0], entry[1]


def checked_file(path):
    if not isinstance(path, str) or not re.fullmatch(r"src/[\w/.-]+\.c", path) or ".." in path \
            or not (ROOT / path).is_file():
        raise ValueError("Choose a C file under src/")
    return path


def current(path, edits):
    return edits[path] if path in edits else (ROOT / path).read_text()


def source(data):
    """The function (or file) as the running code version has it."""
    _pool.submit(_builder.build, {})  # an edit usually follows: link the unedited game now
    edits = hot_build.edits_of(data.get("version") or "base")
    if data.get("name"):
        path, definition = unit_of(data["name"])
    else:
        path, definition = checked_file(data.get("file")), None
    text = current(path, edits)
    result = {"file": path, "edited": path in edits, "editedFiles": sorted(edits)}
    if definition:
        span = function_span(text, definition)
        if not span:
            raise ValueError(f"Could not find the body of {definition} in {path}")
        result.update(function=definition, line=text.count("\n", 0, span[0]) + 1, source=text[span[0]:span[1]])
    else:
        result["source"] = text
    return result


def edited_text(data, edits):
    """The new text of one file from a function or file replacement or find/replace."""
    if data.get("name"):
        path, definition = unit_of(data["name"])
    else:
        path, definition = checked_file(data.get("file")), None
    text = current(path, edits)
    start, end = 0, len(text)
    if definition:
        span = function_span(text, definition)
        if not span:
            raise ValueError(f"Could not find the body of {definition} in {path}")
        start, end = span
    part = text[start:end]
    if isinstance(data.get("source"), str):
        new = data["source"].strip("\n") if definition else data["source"]
    elif isinstance(data.get("find"), str) and data["find"] and isinstance(data.get("replace"), str):
        if part.count(data["find"]) != 1:
            raise ValueError("The text to find must occur exactly once in the "
                             + ("function" if definition else "file") + ". Read the current source first.")
        new = part.replace(data["find"], data["replace"])
    else:
        raise ValueError("Supply source, or find and replace")
    if len(new) > 512 * 1024:
        raise ValueError("Source too large")
    return path, definition, text[:start] + new + text[end:]


def check(path, text):
    """tools/check.py on an edited copy: does the unit still match the ROM?"""
    t0 = time.monotonic()
    draft = Path(hot_build.HOT) / "check" / path
    draft.parent.mkdir(parents=True, exist_ok=True)
    draft.write_text(text)
    r = subprocess.run([sys.executable, "tools/check.py", path, "--draft", str(draft), "--match-only"],
                       cwd=ROOT, text=True, capture_output=True, timeout=120)
    lines = [ln for ln in (r.stdout + r.stderr).splitlines() if ln.strip()]
    return {"file": path, "matchesRom": r.returncode == 0, "seconds": round(time.monotonic() - t0, 2),
            "summary": "\n".join(lines[-6:])[-1500:]}


def build(data):
    """Build a new code version: the current one plus this edit (or minus a revert)."""
    t0 = time.monotonic()
    with _lock:
        edits = hot_build.edits_of(data.get("version") or "base")
        if data.get("revert"):
            if data.get("name") or data.get("file"):
                path = unit_of(data["name"])[0] if data.get("name") else checked_file(data["file"])
                if path not in edits:
                    raise ValueError(f"{path} has no C edit in this game")
                edits.pop(path)
            else:
                edits = {}
            function, path = None, None
        else:
            path, function, text = edited_text(data, edits)
            if text == (ROOT / path).read_text():
                edits.pop(path, None)
            elif text == edits.get(path):
                raise ValueError("The C is unchanged")
            else:
                edits[path] = text
        checks = [_pool.submit(check, p, t) for p, t in sorted(edits.items())]
        try:
            record = _builder.build(edits)
        except hot_build.NeedsFullBuild as exc:
            for c in checks:
                c.cancel()
            raise ValueError(f"Full reload needed: {exc}. Hot reload swaps code only; reload the page after a "
                             "full port build to run this change.") from exc
        results = [c.result() for c in checks]
        if not record["compatible"]:
            raise ValueError("Full reload needed: the rebuilt game lays out its memory differently ("
                             + "; ".join(record["reasons"]) + "). Hot reload swaps code only.")
    return {"version": record["version"], "url": f"/play/hot/{record['version']}.wasm",
            "baseUrl": "/play/hot/base.wasm", "file": path, "function": function,
            "editedFiles": sorted(edits), "matches": results,
            "matchesRom": all(r["matchesRom"] for r in results) if results else True,
            "build": record["timings"], "cached": record.get("cached", False),
            "serverSeconds": round(time.monotonic() - t0, 3)}


def diff_of(edits):
    out = []
    for path, text in sorted(edits.items()):
        out += difflib.unified_diff((ROOT / path).read_text().splitlines(True), text.splitlines(True),
                                    "a/" + path, "b/" + path)
    return "".join(out)


def export(data):
    """A patch of the current C edits; with keep, write them into src/."""
    version = data.get("version") or "base"
    edits = hot_build.edits_of(version)
    if not edits:
        raise ValueError("No C edits in this game")
    patch = diff_of(edits)
    EXPORTS.mkdir(parents=True, exist_ok=True)
    path = EXPORTS / f"{version}.patch"
    path.write_text(patch)
    result = {"patch": str(path.relative_to(ROOT)), "diff": patch[:20000], "files": sorted(edits)}
    if data.get("keep"):
        for name, text in edits.items():
            (ROOT / name).write_text(text)
        result["kept"] = sorted(edits)
        result["matches"] = [check(p, t) for p, t in sorted(edits.items())]
        result["note"] = ("Written to src/. Commit only matching C; the running game still uses the hot build "
                          "until the next full port build.")
    return result


def wasm_path(version):
    """The module for /play/hot/VERSION.wasm ('base' is built on first use)."""
    return ROOT / _builder.build(hot_build.edits_of(version))["wasm"]


def route(h, local_page):
    if not local_page(h):
        return h.send(403, {"error": "Use a local Studio page"})
    try:
        length = int(h.headers.get("Content-Length", 0))
        if not 0 < length <= 1024 * 1024:
            raise ValueError("Invalid request length")
        data = json.loads(h.rfile.read(length))
        if not isinstance(data, dict):
            raise ValueError("Expected an object")
        action = h.path.rsplit("/", 1)[-1]
        handler = {"source": source, "build": build, "export": export}.get(action)
        if not handler:
            raise ValueError("Unknown C action")
        h.send(200, handler(data))
    except (KeyError, TypeError, ValueError, OSError) as exc:
        h.send(400, {"error": str(exc)[:3000]})
