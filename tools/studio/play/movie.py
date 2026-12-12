"""Film a local Studio project in mGBA and index it by the game's input reads."""
import argparse
import base64
import bisect
import csv
from fractions import Fraction
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from . import BUILD, ROOT, ROM, projects, saves

MOVIES = BUILD / "studio/movies"
FPS = Fraction(16777216, 280896)


def fingerprint(project, battery):
    """Do not jump from a movie into a project or save that has since changed."""
    data = json.dumps(project, sort_keys=True, separators=(",", ":")).encode()
    return hashlib.sha256(data + b"\0" + battery).hexdigest()


def record_commands(tape, start, tail):
    """Split the step at the cut. Do not change the order of key or light changes."""
    if tape.get("stepsFrom") != "power-on":
        raise ValueError("Choose a project with a power-on recording")
    end = sum(step["frames"] for step in tape["steps"])
    if not (0 <= start < end and 0 <= tail <= 600):
        raise ValueError("Start inside the recording and hold at most 600 extra polls")
    commands = ["trace off", "rtc 1763035200", "lux 232", "fasttick 08219B24",
                "probe read 08219B24"]
    at = 0
    for step in tape["steps"]:
        if "solar" in step:
            commands.append(f"lux {step['solar']}")
        keys = step.get("keys", "").upper() or "NONE"
        count = step["frames"]
        if at <= start < at + count:
            if start > at:
                commands.append(f"holdt {keys} {start-at}")
            commands.append("record take.mp4")
            count -= start - at
        commands.append(f"holdt {keys} {count}")
        at += step["frames"]
    if tail:
        commands.append(f"holdt NONE {tail}")
    return [*commands, "stoprecord"]


def index(reads, first, frames, tape, start, tail):
    """A run [f, p] means that picture f+i follows input p+i until the next run.

    The port draws after reading. Count the poll in this mGBA frame too.
    During missed polls, several pictures can refer to the same input.
    """
    total = sum(row["frames"] for row in tape["steps"])
    if (len(reads) != total + tail or reads != sorted(reads)
            or bisect.bisect_left(reads, first) != start or frames <= 0
            or reads[-1] >= first + frames):
        raise ValueError("The input log does not cover the captured video")
    runs = []
    for f in range(frames):
        pos = bisect.bisect_right(reads, first + f)
        if not runs or pos != runs[-1][1] + f - runs[-1][0]:
            runs.append([f, pos])
    return dict(frames=frames, hz=[FPS.numerator, FPS.denominator], runs=runs, total=total,
                ready=tape["ready"], chapters=tape.get("chapters", []))


def run(path, image, battery, commands):
    from emu.harness_path import harness
    (path / "game.gba").write_bytes(image)
    (path / "slot.sav").write_bytes(battery)
    (path / "take.txt").write_text("\n".join([*commands, ""]), encoding="ascii")
    env = {k: v for k, v in os.environ.items() if not k.startswith("BOKTAI3_")}
    env.update(BOKTAI3_NO_COVERAGE="1", BOKTAI3_SAV=str(path / "slot.sav"))
    result = subprocess.run([Path(harness()).resolve(), "game.gba", "take.txt", "."],
                            cwd=path, env=env, stdout=subprocess.DEVNULL,
                            stderr=subprocess.PIPE, timeout=300)
    log = result.stderr.decode(errors="replace")
    start = re.search(r"^\[frame (\d+)\] record ", log, re.M)
    stop = re.search(r"^\[frame (\d+)\] stoprecord", log, re.M)
    if (not start or not stop or result.returncode or "holdt:" in log
            or "unknown command" in log.lower() or not (path / "take.mp4").is_file()):
        raise ValueError("Recording failed. Check the checkpoint and build the harness with FFmpeg.")
    info = json.loads(subprocess.check_output([
        "ffprobe", "-v", "error", "-select_streams", "v:0", "-of", "json",
        "-show_entries", "stream=r_frame_rate,nb_frames", path / "take.mp4"
    ]))["streams"][0]
    frames = int(info["nb_frames"])
    if Fraction(info["r_frame_rate"]) != FPS or frames != int(stop[1]) - int(start[1]):
        raise ValueError("The movie and the cartridge frame counts disagree")
    with (path / "probes.tsv").open() as f:
        reads = [int(r["frame"]) for r in csv.DictReader(f, delimiter="\t") if r["probe"] == "read"]
    return reads, int(start[1]), frames


def record(key, start=None, tail=0):
    """Build exactly the project used by Studio, including staged private batteries."""
    from gclsubset import project as gcl
    from . import scripts
    draft = projects.local_project(key)
    if not draft:
        raise ValueError("Choose a valid local project from build/studio/projects")
    tape = projects.playback(draft)
    if "ready" not in tape:
        raise ValueError("Choose a project with a power-on recording")
    if start is None:
        start = tape["ready"]
    commands = record_commands(tape, start, tail)
    original = saves().get(draft.get("save"))
    if not original:
        raise ValueError("Install the project's local checkpoint")
    stamp = fingerprint(draft, original.read_bytes())
    trial = projects.launch({"project": draft, "save": draft["save"]})
    image, layout = projects.compile_assets(ROM.read_bytes(), draft.get("courses"), draft.get("gear"), draft)
    if trial["scripts"]:
        image, report = gcl.rebuild(scripts.sources_for(trial["scripts"]), rom=image, layout="redirect",
                                    free_start=layout["free"], allow_new=True, text_count=layout["textCount"])
        if layout["free"] + report["freeUsed"] > layout["limit"]:
            raise ValueError("Script package reaches the English map artwork")
    MOVIES.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=MOVIES) as temp:
        path = Path(temp)
        reads, first, frames = run(path, image, base64.b64decode(trial["battery"]), commands)
        marker = index(reads, first, frames, tape, start, tail)
        movie = path / "take.mp4"
        marker.update(version=1, stamp=stamp, key=key, bytes=movie.stat().st_size,
                      cartridge=hashlib.sha256(image).hexdigest())
        (path / "index.json").write_text(json.dumps(marker) + "\n")
        movie.replace(MOVIES / (key + ".mp4"))
        (path / "index.json").replace(MOVIES / (key + ".json"))
    return marker


def available(key, draft):
    """A shelf movie is valid only for this project and its original battery."""
    if not draft or MOVIES.is_symlink():
        return None
    meta, file = MOVIES / (key + ".json"), MOVIES / (key + ".mp4")
    if meta.is_symlink() or file.is_symlink() or not meta.is_file() or not file.is_file():
        return None
    try:
        if meta.stat().st_size > 512 * 1024:
            return None
        record = json.loads(meta.read_text())
        name = draft.get("save")
        battery = saves().get(name) if isinstance(name, str) else None
        if (isinstance(record, dict) and record.get("version") == 1
                and record.get("key") == key and file.stat().st_size == record.get("bytes")
                and battery and record.get("stamp") == fingerprint(draft, battery.read_bytes())):
            return record
    except (OSError, ValueError, RecursionError):
        pass
    return None


def fetch(h):
    """Serve same-origin range requests so the browser can seek without decoding the whole movie."""
    match = re.fullmatch(r"/play/movie/([A-Za-z0-9][A-Za-z0-9_-]{0,71})\.(json|mp4)", h.path)
    key = match[1] if match else None
    meta = available(key, projects.local_project(key)) if key else None
    if not meta:
        h.send(404, {"error": "Rebuild the movie for this version of the project."})
        return
    if match[2] == "json":
        h.send(200, meta)
        return
    total = meta["bytes"]
    partial = h.headers.get("Range")
    span = byte_range(total, partial)
    if not span:
        h.status, h.size = 416, 0
        h.send_response(h.status)
        h.send_header("Content-Range", f"bytes */{total}")
        h.send_header("Content-Length", "0")
        h.end_headers()
        return
    left, right = span
    h.status, h.size = 206 if partial else 200, right - left + 1
    h.send_response(h.status)
    if partial:
        h.send_header("Content-Range", f"bytes {left}-{right}/{total}")
    h.send_header("Accept-Ranges", "bytes")
    h.send_header("Content-Type", "video/mp4")
    h.send_header("Cross-Origin-Resource-Policy", "same-origin")
    h.send_header("X-Content-Type-Options", "nosniff")
    h.send_header("Cache-Control", "no-store")
    h.send_header("Content-Length", str(h.size))
    h.end_headers()
    with (MOVIES / (key + ".mp4")).open("rb") as movie:
        movie.seek(left)
        remaining = h.size
        while remaining:
            block = movie.read(min(remaining, 256 * 1024))
            if not block:
                break
            try:
                h.wfile.write(block)
            except (BrokenPipeError, ConnectionResetError):
                break  # Seeking or closing the dialog cancels the previous stream.
            remaining -= len(block)


def byte_range(total, header):
    if not header:
        return (0, total - 1) if total > 0 else None
    m = re.fullmatch(r"bytes=(\d{0,18})-(\d{0,18})", header)
    if not m or not (m[1] or m[2]):
        return None
    left = int(m[1]) if m[1] else max(0, total - int(m[2]))
    right = min(total - 1, int(m[2])) if m[1] and m[2] else total - 1
    return (left, right) if left <= right else None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("key", help="name of a project on Studio's local shelf")
    parser.add_argument("--start", type=int, help="start after this many reads (default: project ready point)")
    parser.add_argument("--tail", type=int, default=0, help="extra reads with no buttons after the end")
    args = parser.parse_args()
    sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools/studio")]
    marker = record(args.key, args.start, args.tail)
    print(f'{args.key}: {marker["frames"]} pictures, {marker["total"]} inputs, '
          f'{len(marker["runs"])} timing runs')
    print(f'Open /play?local={args.key}&watch=1')


if __name__ == "__main__":
    main()
