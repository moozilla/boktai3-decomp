"""Exercise real game code from local checkpoints or temporary room starts.

    build/venv/bin/python tools/studio/play/survey.py --scenes 4006 6165
    build/venv/bin/python tools/studio/play/survey.py --bank --rom
    build/venv/bin/python tools/studio/play/survey.py --each --rom --jobs 2
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import gzip
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools/studio")]
from play import saves
from play.arrivals import TEMPLATE, location, revision
from play.staging import CALLERS, entries, prepare


def atomic(path, data):
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as f:
        f.write(data)
    os.replace(f.name, path)


def trial(out, save, scene, entrance, rom=False, raw=False):
    bank = scene is None
    if bank:
        battery, setup = saves()[save].read_bytes(), {}
    else:
        battery, setup = prepare(save, scene, entrance, not raw)
    name = save if bank else f"{scene}-{entrance}"
    row = dict(scene=scene, entrance=entrance, save=save, digest=hashlib.sha256(battery).hexdigest())
    if setup:
        row["setup"] = setup
    start = time.monotonic()
    with tempfile.TemporaryDirectory(dir=out) as d:
        checkpoint, image = Path(d) / "test.sav", Path(d) / "frame.png"
        checkpoint.write_bytes(battery)
        command = ["node", HERE / "trial.mjs", checkpoint, image, "save" if bank else str(scene)]
        if rom:
            command.append("rom")
        try:
            r = subprocess.run(command, cwd=ROOT, capture_output=True, text=True, timeout=50 if rom else 15)
        except subprocess.TimeoutExpired:
            row["status"] = "timeout"
        else:
            if r.returncode:
                row["status"] = "stopped"
                row["error"] = next((s for s in r.stderr.splitlines() if "Error:" in s), "Game stopped")[:200]
            else:
                row.update(json.loads(r.stdout))
                if row.get("check", {}).get("error"):
                    # Do not serialize harness or temporary directory paths.
                    row["check"]["error"] = "mGBA could not complete this trial"
                start_at = row["start"]
                if bank:
                    row["scene"] = start_at.get("scene")
                if not bank and scene in CALLERS:
                    row["caller"] = CALLERS[scene]
                    row["status"] = "caller"
                elif start_at.get("scene") != row["scene"]:
                    row["status"] = "redirect"
                elif "input" in row:
                    row["status"] = "moved"
                elif "x" in start_at:
                    row["status"] = "player"
                else:
                    row["status"] = "scene"
                filename = name + ".png"
                os.replace(image, out / filename)
                row["image"] = filename
                calls = json.dumps(row.pop("calls"), separators=(",", ":")).encode()
                atomic(out / (name + ".calls.gz"), gzip.compress(calls, compresslevel=2))
    row["ms"] = round((time.monotonic() - start) * 1000)
    return row


def verify(row):
    check = row.get("check")
    if not check:
        return ""
    if "error" in check:
        return "error"
    return "different" if check["first"] or check["pixels"] else "agree"


def run(save=TEMPLATE, scenes=None, each=False, bank=False, rom=False, jobs=1, force=False, progress=print, only=None, raw=False):
    if bank:
        dest = revision() / "bank"
        queue = [(name, name, None, None) for name in saves() if only is None or name == only]
    else:
        dest = location(save)
        if raw:
            dest /= "unassisted"
        index = entries()
        choices = [(scene, index[scene]) for scene in scenes or sorted(index)]
        queue = []
        for scene, options in choices:
            if not options:
                progress(scene, "no known entrance")
            for opt in options if each else options[:1]:
                entry = opt["id"]
                queue.append((f"{scene}-{entry}", save, scene, entry))
    dest.mkdir(parents=True, exist_ok=True)
    progress(dest.relative_to(ROOT), len(queue), "trials")

    def evaluate(job):
        name, checkpoint, scene, entry = job
        filename = dest / (name + ".json")
        if not force and filename.exists():
            row = json.loads(filename.read_text())
            if (row["status"] not in ("stopped", "timeout") and (dest / row["image"]).exists()
                    and (dest / (name + ".calls.gz")).exists() and row["save"] == checkpoint
                    and (not bank or row["digest"] == hashlib.sha256(saves()[checkpoint].read_bytes()).hexdigest())
                    and (not rom or verify(row) in ("agree", "different"))):
                return row
        row = trial(dest, checkpoint, scene, entry, rom, raw)
        atomic(filename, json.dumps(row).encode())
        progress(name, row["status"], row["ms"], verify(row))
        return row

    with ThreadPoolExecutor(max_workers=jobs) as pool:
        return list(pool.map(evaluate, queue))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--save", default=TEMPLATE)
    parser.add_argument("--scenes", nargs="+", type=int)
    parser.add_argument("--each", action="store_true", help="try every known entrance to each room")
    parser.add_argument("--bank", action="store_true", help="play the local saves without staging rooms")
    parser.add_argument("--rom", action="store_true", help="also replay on mGBA and fail on any difference")
    parser.add_argument("--jobs", type=int, default=1)
    parser.add_argument("--raw", action="store_true", help="try entrances without adjusting saved conditions")
    parser.add_argument("--force", action="store_true", help="repeat completed trials")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("Choose at least one job")
    if args.bank and (args.scenes or args.each or args.raw or args.save != TEMPLATE):
        parser.error("--bank uses the unmodified checkpoints, without --scenes, --each, --raw or --save")
    if not args.bank and args.save not in saves():
        parser.error("Unknown local save")
    if args.scenes and set(args.scenes) - entries().keys():
        parser.error("Unknown room")

    rows = run(**vars(args), progress=lambda *items: print(*items, flush=True))
    failed = sum(r["status"] in ("timeout", "stopped") or (args.rom and verify(r) != "agree") for r in rows)
    print(len(rows), "trials,", failed, "failed")
    return int(failed != 0)


if __name__ == "__main__":
    sys.exit(main())
