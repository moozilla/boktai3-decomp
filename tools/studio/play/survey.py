"""Exercise actual room starts on a temporary battery, with input and control branches.

    build/venv/bin/python tools/studio/play/survey.py --scenes 4006 6165
    build/venv/bin/python tools/studio/play/survey.py --save ShinBok2.sav
"""
import argparse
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
from play.arrivals import TEMPLATE, location
from play.staging import entries, staging_save


def trial(out, save, scene, entrance):
    row = dict(scene=scene, entrance=entrance, save=save)
    start = time.monotonic()
    with tempfile.TemporaryDirectory(dir=out) as d:
        battery, image = Path(d) / "test.sav", Path(d) / "frame.png"
        battery.write_bytes(staging_save(save, scene, entrance))
        try:
            r = subprocess.run(["node", HERE / "trial.mjs", battery, image, str(scene)],
                               cwd=ROOT, capture_output=True, text=True, timeout=12)
        except subprocess.TimeoutExpired:
            row["status"] = "timeout"
        else:
            if r.returncode:
                row["status"] = "stopped"
                row["error"] = next((s for s in r.stderr.splitlines() if "Error:" in s), "Game stopped")[:200]
            else:
                row.update(json.loads(r.stdout))
                start_at = row["start"]
                if start_at.get("scene") != scene:
                    row["status"] = "redirect"
                elif "input" in row:
                    row["status"] = "moved"
                elif "x" in start_at:
                    row["status"] = "player"
                else:
                    row["status"] = "scene"
                filename = f"{scene}-{entrance}.png"
                os.replace(image, out / filename)
                row["image"] = filename
    row["ms"] = round((time.monotonic() - start) * 1000)
    return row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--save", default=TEMPLATE)
    parser.add_argument("--scenes", nargs="+", type=int)
    parser.add_argument("--each", action="store_true", help="try every known entrance to each room")
    args = parser.parse_args()
    if args.save not in saves():
        parser.error("Unknown local save")
    dest = location(args.save)
    dest.mkdir(parents=True, exist_ok=True)
    print(dest.relative_to(ROOT), flush=True)
    index = entries()
    for scene in args.scenes or sorted(index):
        options = index[scene]
        if not options:
            print(scene, "no known entrance", flush=True)
        for opt in options if args.each else options[:1]:
            filename = dest / f"{scene}-{opt['id']}.json"
            if filename.exists():
                row = json.loads(filename.read_text())
                if row["status"] not in ("stopped", "timeout") and (dest / row["image"]).exists():
                    continue
            row = trial(dest, args.save, scene, opt["id"])
            temp = filename.with_suffix(".tmp")
            temp.write_text(json.dumps(row))
            os.replace(temp, filename)
            print(scene, opt["id"], row["status"], row["ms"], flush=True)


if __name__ == "__main__":
    main()
