"""Studio's playable view. Only the game session in this tab gets edited."""
import csv
import json
from pathlib import Path
import re
import subprocess
import sys
import threading
import urllib.parse

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
PORT = ROOT / "port"
WEB = PORT / "web"
BUILD = ROOT / "build"
CACHE = BUILD / "studio/play"
PREVIEWS = CACHE / "checkpoints"
TYPES = BUILD / "port/agent/types.json"
WASM = BUILD / "port/game/game.wasm"
ROM = ROOT / "baserom.gba"
FORMATS = {".html": "text/html; charset=utf-8", ".css": "text/css; charset=utf-8",
           ".js": "text/javascript", ".mjs": "text/javascript", ".json": "application/json",
           ".wasm": "application/wasm", ".png": "image/png"}
ASSETS = {"js/entry.mjs": CACHE / "js/entry.mjs",
          "play.html": HERE / "play.html", "play.css": HERE / "play.css",
          "play.mjs": HERE / "play.mjs", "session.mjs": HERE / "session.mjs", "trials.mjs": HERE / "trials.mjs", "scripts.mjs": HERE / "scripts.mjs",
          "pointing.mjs": HERE / "pointing.mjs", "takes.mjs": HERE / "takes.mjs",
          "links.mjs": HERE / "links.mjs", "links.css": HERE / "links.css",
          "lines.mjs": HERE / "lines.mjs", "capture.mjs": HERE / "capture.mjs",
          "movie.mjs": HERE / "movie.mjs", "movie.css": HERE / "movie.css",
          "cues.mjs": HERE / "cues.mjs", "cues.css": HERE / "cues.css",
          "trace.mjs": HERE / "trace.mjs", "trace.css": HERE / "trace.css",
          "rooms.mjs": HERE / "rooms.mjs", "map.mjs": HERE / "map.mjs", "rooms.css": HERE / "rooms.css",
          "mods.mjs": HERE / "mods.mjs", "examples.mjs": HERE / "examples.mjs",
          "compare.mjs": HERE / "compare.mjs", "placement.mjs": HERE / "placement.mjs",
          "game.wasm": WASM, "rom.gba": ROM, "types.json": TYPES,
          "agent/gameapi.mjs": PORT / "agent/gameapi.mjs", "hotc.mjs": HERE / "hotc.mjs"}
for name in ("worker.js", "director.mjs", "call-watch.mjs", "live-scripts.mjs", "live-english.mjs", "live-text.mjs", "live-mods.mjs", "mod-layer.mjs",
             "room-events.mjs", "input-take.mjs", "poll-log.mjs", "solar-timer.mjs", "project-input.mjs", "actor.mjs", "rewind.mjs", "live-actors.mjs", "run-game.mjs", "hot-swap.mjs", "audio.js"):
    ASSETS[name] = WEB / name
_LOCK = threading.Lock()
_progress = {"busy": False}


def saves():
    result = {}
    for directory in (ROOT / "tests/saves", BUILD / "saves"):
        for path in sorted(directory.glob("*.sav")):
            if (re.fullmatch(r"[A-Za-z0-9_.-]{1,80}\.sav", path.name) and path.is_file()
                    and not path.is_symlink() and path.stat().st_size == 8192):
                result.setdefault(path.name, path)
    return result


def catalog():
    from . import arrivals
    from assets.saves import current, fields, read_sav
    with (ROOT / "data/labels/scenes.csv").open(encoding="utf8") as f:
        labels = {int(r["scene"]): {k: r[k] for k in ("label", "place", "area", "confidence")}
                  for r in csv.DictReader(f)}
    records = []
    for name, path in saves().items():
        loaded = current(read_sav(path))
        if not loaded:
            continue
        saved = fields(loaded)
        entry = dict(name=name, **saved)
        info = PREVIEWS / (name + ".json")
        picture = PREVIEWS / (name + ".png")
        if info.is_file() and picture.is_file() and info.stat().st_mtime >= path.stat().st_mtime:
            try:
                data = json.loads(info.read_text())
                entry.update(thumbnail=True, scene=data.get("scene", saved["scene"]), tasks=data.get("tasks", []))
            except ValueError:
                pass
        records.append(entry)
    has_js = ASSETS["js/entry.mjs"].is_file() and all(
        (CACHE / "js" / kind / "index.mjs").is_file() for kind in ("core", "browser", "ffi"))
    return {"javascript": has_js,
            "ready": all(p.is_file() for p in (WASM, TYPES, ROM)), "rom": ROM.is_file(),
            "checkpoints": records, "labels": labels, "trials": arrivals.catalog(), "build": dict(_progress)}


def prepare():
    """The UI only accepts this fixed build. No request parameters reach a subprocess."""
    global _progress
    commands = [("Compiling the game", [sys.executable, "port/build_game.py", "-j", "3"]),
                ("Reading the C types", [sys.executable, "port/agent/gametypes.py", "-j", "2"]),
                ("Drawing checkpoints", ["node", "tools/studio/play/checkpoints.mjs"])]
    try:
        CACHE.mkdir(parents=True, exist_ok=True)
        with (CACHE / "prepare.log").open("w") as log:
            for label, command in commands:
                _progress = {"busy": True, "label": label}
                subprocess.run(command, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT, check=True)
        _progress = {"busy": False}
    except (OSError, subprocess.CalledProcessError):
        _progress = {"busy": False, "error": "Build failed. See build/studio/play/prepare.log."}
    finally:
        _LOCK.release()


def local_page(h):
    port = h.server.server_port
    host = h.headers.get("Host", "")
    return (host in {f"127.0.0.1:{port}", f"localhost:{port}"}
            and h.headers.get("Origin") == "http://" + host
            and h.headers.get_content_type() == "application/json")


def route(h, method):
    if method == "POST":
        if h.path.startswith("/api/play/script/"):
            from . import scripts
            scripts.route(h, local_page)
            return True
        if h.path.startswith("/api/play/c/"):
            from . import hotc
            hotc.route(h, local_page)
            return True
        if h.path.startswith("/api/play/agent/"):
            from . import bridge
            bridge.route(h, local_page)
            return True
        if h.path != "/api/play/build":
            return False
        if not local_page(h):
            h.send(403, {"error": "Open Studio on this computer first"})
        elif not ROM.is_file():
            h.send(409, {"error": "The game needs baserom.gba"})
        else:
            if _LOCK.acquire(blocking=False):
                threading.Thread(target=prepare, daemon=True).start()
            h.send(202, {"busy": True})
        return True

    def serve(path):
        if path and path.is_file():
            h.send(200, path.read_bytes(), FORMATS.get(path.suffix, "application/octet-stream"))
        else:
            h.send(404, {"error": "This play resource isn't available"})

    if h.path == "/play":
        serve(ASSETS["play.html"])
    elif h.path == "/api/play":
        h.send(200, catalog())
    elif h.path == "/api/play/library":
        from . import projects
        h.send(200, list(projects.library()))
    elif h.path.startswith("/api/play/library/"):
        from . import projects
        project = projects.local_project(h.path.split("/api/play/library/", 1)[1])
        if project is None:
            h.send(404, {"error": "This project is missing. Build it first or use Open project."})
        else:
            h.send(200, project)
    elif re.fullmatch(r"/play/hot/(?:base|[0-9a-f]{16})\.wasm", h.path):
        from . import hotc
        try:
            serve(hotc.wasm_path(h.path[10:-5]))
        except ValueError as exc:
            h.send(404, {"error": str(exc)})
    elif h.path.startswith("/play/movie/"):
        from . import movie
        movie.fetch(h)
    elif h.path.startswith("/play/"):
        asset = urllib.parse.unquote(h.path[6:])
        if asset == "agent/lib.json":
            h.send(200, {p.name: p.read_text() for p in sorted((PORT / "agent/lib").glob("*.js"))})
        elif re.fullmatch(r"js/(?:core|browser|ffi)/[A-Za-z0-9.-]+[.]mjs", asset):
            serve(CACHE / asset)
        elif asset.startswith("save/"):
            serve(saves().get(asset[5:]))
        elif asset.startswith("trial/"):
            from . import arrivals
            serve(arrivals.preview(asset[6:]))
        elif asset.startswith("thumb/") and asset[6:] in saves():
            serve(PREVIEWS / (asset[6:] + ".png"))
        else:
            serve(ASSETS.get(asset))
    else:
        return False
    return True
