"""Compare a browser take with a fresh mGBA run of the exported script patch."""
import base64
import binascii
import hashlib
from io import BytesIO
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from . import CACHE, ROM, ROOT, saves

# Include the survey fields as well as sunlight and the saved life counter.
# The tick counter numbers input reads from zero. See port/web/poll-log.mjs.
ROW = struct.Struct("<HBxIHhhhHHIIBHHHIx")
SAMPLE = struct.Struct("<HIHhhhHHIIBHHHI")
NAMES = ("keys", "scene", "life", "x", "y", "z", "playerLife", "energy", "hudUpdate", "hudDraw",
         "hudPage", "previous0", "previous1", "previous2", "randomIndex")
KEYS = ("A", "B", "SELECT", "START", "RIGHT", "LEFT", "UP", "DOWN", "R", "L")
MAX_POLLS = 10800


def decode(tape):
    try:
        data = base64.b64decode(tape, validate=True)
    except (binascii.Error, ValueError, TypeError) as exc:
        raise ValueError("Invalid input recording") from exc
    if not data or len(data) % ROW.size or len(data) > MAX_POLLS * ROW.size:
        raise ValueError("Invalid recording length")
    rows = list(ROW.iter_unpack(data))
    if any(keys & ~1023 for keys, *_ in rows):
        raise ValueError("Invalid game buttons")
    return rows


def commands(rows):
    lines = ["trace off", "rtc 1763035200", "tick 08219B24",
             f"tickdump reads 0:{len(rows)} keyinput,02000710+5A4:4,02000710+28:2,02000580+30:6,"
             "02000580+424:2,02000580+428:2,02000214+A50:8,02000214+1414:1,03005260:6,03005308:4"]
    i, light = 0, None
    while i < len(rows):
        keys, level = rows[i][:2]
        if level != light:
            lines.append(f"lux {level}")
            light = level
        j = i + 1
        while j < len(rows) and rows[j][:2] == (keys, level):
            j += 1
        mask = "+".join(k for b, k in enumerate(KEYS) if keys & 1 << b)
        lines.append(f"holdt {mask or 'NONE'} {j-i}")
        i = j
    return "\n".join([*lines, "shot final", ""])


def compare_reads(rows, data):
    if len(data) != len(rows) * SAMPLE.size:
        raise ValueError("The ROM could not replay every input. Try an earlier saved frame.")
    counts = {key: 0 for key in NAMES}
    first = None
    different = 0
    for i, (row, sample) in enumerate(zip(rows, SAMPLE.iter_unpack(data))):
        port = dict(zip(NAMES, (row[0], *row[2:])))
        rom = dict(zip(NAMES, ((~sample[0]) & 1023, *sample[1:])))
        if port != rom:
            different += 1
            for key in NAMES:
                if port[key] != rom[key]:
                    counts[key] += 1
            if first is None:
                first = {"index": i, "port": port, "rom": rom}
    return {"polls": len(rows), "different": different, "differences": counts, "first": first,
            "final": {"port": port, "rom": rom}}


def replay(tape, save, edits, setup=None, *, courses=None):
    from emu.harness_path import harness
    from showcase.rom import ips
    from PIL import Image
    from .scripts import _compile, export

    rows = decode(tape)
    checkpoint = None if save is None else saves().get(save)
    if save is not None and not checkpoint:
        raise ValueError("Choose one of this checkout's saves")
    with _compile:
        patch = export(edits, courses) if edits or courses else None
    CACHE.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=CACHE) as tmp:
        out = Path(tmp)
        if setup is not None:
            from .staging import staging_save
            if not isinstance(setup, dict):
                raise ValueError("Expected a staged room")
            if setup.get("course"):
                from . import course
                battery, _ = course.battery(save)
            else:
                battery = staging_save(save, setup["scene"], setup["entrance"], setup.get("assist", True))
            if hashlib.sha256(battery).hexdigest() != setup["digest"]:
                raise ValueError("The source save changed since starting this trial")
            checkpoint = out / "trial.sav"
            checkpoint.write_bytes(battery)
        rom = ROM
        if patch:
            # Apply the exact IPS returned by Export to an independent base
            # copy. A successful linker call alone cannot validate the patch.
            changes = out / "changes.ips"
            changes.write_bytes(base64.b64decode(patch["patch"]))
            rom = out / "patched.gba"
            rom.write_bytes(ips(ROM.read_bytes(), changes))
        script = out / "take.txt"
        script.write_text(commands(rows))
        env = {k: v for k, v in os.environ.items() if not k.startswith("BOKTAI3_")}
        env.update(BOKTAI3_NO_COVERAGE="1")
        if checkpoint:
            env.update(BOKTAI3_SAV=str(checkpoint))
        try:
            r = subprocess.run([harness(), rom, script, out], env=env, cwd=ROOT,
                               stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, timeout=25)
        except (OSError, subprocess.TimeoutExpired) as exc:
            raise ValueError("Could not run the mGBA harness. Check its build or use a shorter take.") from exc
        if r.returncode or b"holdt:" in r.stderr:
            raise ValueError("The ROM stopped before completing this input recording")
        result = compare_reads(rows, (out / "reads.bin").read_bytes())
        image = BytesIO()
        with Image.open(out / "final.ppm") as frame:
            frame.save(image, format="PNG")
        result.update(image=base64.b64encode(image.getvalue()).decode("ascii"),
                      patch=patch["sha256"] if patch else None)
        return result
