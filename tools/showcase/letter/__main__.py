"""Build two Studio projects, one local patch and optional cartridge recordings."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile

from . import story
from tools.emu.harness_path import harness
from tools.gclsubset import project
from tools.ips import apply_ips, ips_patch
from tools.studio.play import projects, scripts, saves, story as content, ROM

HERE = Path(__file__).resolve().parent
OUT = project.ROOT / "build/showcase/letter"


def controls(pairs):
    return [f"holdt {keys.upper() or 'NONE'} {count}" for keys, count in pairs]


def run(path, rom, save, commands):
    path.mkdir(parents=True, exist_ok=True)
    (path / "local.gba").write_bytes(rom)
    (path / "local.sav").write_bytes(save.read_bytes())
    (path / "keys.txt").write_text("\n".join([
        "trace off", "rtc 1763035200", "lux 232", "fasttick 08219B24", *commands, "",
    ]), encoding="ascii")
    env = {k: v for k, v in os.environ.items() if not k.startswith("BOKTAI3_")}
    env.update(BOKTAI3_NO_COVERAGE="1", BOKTAI3_SAV=str(path / "local.sav"))
    with (path / "run.log").open("wb") as log:
        subprocess.run([Path(harness()).resolve(), "local.gba", "keys.txt", "."], cwd=path, env=env,
                       stdout=log, stderr=log, check=True, timeout=300)
    return (path / "run.log").read_text(errors="replace")


def capture(path, save):
    """Open Sleep in each edition. The menu is graphics, not just text."""
    start = [("", 942), ("a", 6), ("", 144), ("start", 6), ("", 144), ("a", 6),
             ("", 135), ("a", 6), ("", 300)]
    menu = [("start", 75), ("l", 28), ("l", 28), ("l", 28), ("a", 65)]
    keys = start + [step for button, wait in menu for step in [(button, 3), ("", wait)]]
    frames = []
    for edition in ("release", "revised"):
        run(path / edition, content.edition(edition), save, [*controls(keys), "shot prompt"])
        frames.append(path / edition / "prompt.ppm")
    return json.loads(subprocess.check_output(["node", HERE / "capture.mjs", *frames]))


def link(draft):
    original = ROM.read_bytes()
    image, layout = projects.compile_assets(original, draft["courses"], draft["gear"], draft)
    rom, report = project.rebuild(scripts.sources_for(draft["scripts"]), rom=image, layout="redirect",
                                  free_start=layout["free"], allow_new=True, text_count=layout["textCount"])
    if layout["free"] + report["freeUsed"] > layout["limit"]:
        raise ValueError("the episode overlaps the English artwork")
    patch = ips_patch(original, rom)
    if apply_ips(original, patch) != rom:
        raise ValueError("the patch did not reproduce its cartridge")
    return rom, patch


def replay(path, rom, draft, save, record=False):
    """Count actual calls to verify both the winning branch and the return."""
    commands = ["probe call 0821ad08"]
    steps = draft["steps"]
    commands.extend(controls((s["keys"], s["frames"]) for s in steps[:6]))
    if record:
        commands.append("record episode.mp4")
    commands.extend(controls((s["keys"], s["frames"]) for s in steps[6:]))
    commands.extend(["shot final", "holdt NONE 150", "shot home"])
    if record:
        commands.append("stoprecord")
    log = run(path, rom, save, commands)
    import csv
    with (path / "probes.tsv").open() as f:
        rows = csv.DictReader(f, delimiter="\t")
        calls = [int(row["r0"], 16) for row in rows if row["probe"] == "call"]
    sequence = [2799, 16201, 2803, 16072, 16221]
    if path.name == "north":
        sequence.extend([6165, 16042, 16046, 16082])
    elif 6165 in calls:
        raise ValueError("the shortcut should bypass the boss")
    sequence.extend([2201, 6269, 16111, 16200, 16202, 16215, 16204, 2201])
    cursor = iter(calls)
    for pid in sequence:
        if pid not in cursor:
            raise ValueError(f"{path.name} did not reach procedure {pid}")
    if record and (not (path / "episode.mp4").is_file() or "unknown command" in log.lower()):
        raise ValueError("recording requires an mGBA build with FFmpeg")
    return sequence


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--capture", type=Path, help="reuse a Studio capture with backdrops and sprites")
    parser.add_argument("--check", action="store_true", help="play both routes in mGBA on temporary saves")
    parser.add_argument("--record", action="store_true", help="also save both runs with audio")
    parser.add_argument("--rom", action="store_true", help="also keep the modified local ROM")
    args = parser.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    bank = saves()
    if not args.capture and "ShinBok2.sav" not in bank:
        parser.error("capture needs the menu checkpoint ShinBok2.sav or --capture")
    if (args.check or args.record) and "0004.sav" not in bank:
        parser.error("playback needs checkpoint 0004.sav")
    with tempfile.TemporaryDirectory(dir=OUT) as temp:
        tmp = Path(temp)
        shots = (json.loads(args.capture.read_text()) if args.capture
                 else capture(tmp, bank["ShinBok2.sav"]))
        north = story.make(shots)
        rom, patch = link(north)
        print(f"IPS {len(patch)} bytes, SHA-256 {hashlib.sha256(patch).hexdigest()}")
        (OUT / "capture.json").write_text(json.dumps(shots) + "\n")
        (OUT / "letter.ips").write_bytes(patch)
        if args.rom:
            (OUT / "letter.gba").write_bytes(rom)
        projects.LIBRARY.mkdir(parents=True, exist_ok=True)
        for route in ("north", "south"):
            draft = dict(north, **story.route(route))
            projects.playback(draft)
            (projects.LIBRARY / f"letter-{route}.json").write_text(json.dumps(draft, indent=2) + "\n")
            if args.check or args.record:
                calls = replay(tmp / route, rom, draft, bank[draft["save"]], args.record)
                print(f"{route} reached " + " ".join(map(str, calls)))
                if args.record:
                    (tmp / route / "episode.mp4").replace(OUT / f"{route}.mp4")


if __name__ == "__main__":
    main()
