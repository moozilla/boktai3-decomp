"""Compare a browser take with a fresh mGBA run of the exported script patch."""
import base64
import binascii
from concurrent.futures import ThreadPoolExecutor
import csv
from functools import lru_cache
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


@lru_cache(maxsize=1)
def _sword_names():
    with (ROOT / "data/items.csv").open(encoding="utf8", newline="") as f:
        return {int(row["id"], 16): dict(name=row["en"].title() or row["jp"], icon=row["icon"])
                for row in csv.DictReader(f) if row["category"] == "sword"}


@lru_cache(maxsize=1)
def _effects():
    # Text slots follow Presentation_ApplyGraphicSettings. The translation
    # is an optional local input, never a dependency of the comparison.
    path = ROOT / "build/text/english.tsv"
    if not path.is_file():
        return {}
    with path.open(encoding="utf8") as f:
        rows = (line.rstrip("\n").split("\t", 2) for line in f)
        return {int(row[0]) - 915: row[2] for row in rows if len(row) == 3 and row[0].isdigit()
                and 916 <= int(row[0]) <= 940 and row[1] == "T"}


def equipment(data, slot):
    """SceneValueEquipment at GameState + 0x1C0 + slot * 16."""
    kind, condition, first, second, grade, combo = struct.unpack_from("<BxHB3xB3xBB", data, 16 * slot)
    entry = _sword_names().get(kind, dict(name="Empty" if kind == 255 else f"ID {kind}", icon=""))
    effects = [_effects().get(n, f"Effect {n}") for n in (first, second) if n]
    return dict(slot=slot, id=kind, condition=condition, modifiers=[first, second], grade=grade, combo=combo,
                effects=effects, **entry)


SLOTS = 48
SLOT_BYTES = 16


def _slots(out):
    # The state base can move. Resolve it from the final pointer, never
    # from a particular save's slot address. Keep raw bytes inside this run.
    base = int.from_bytes((out / "state.bin").read_bytes(), "little")
    start = base - 0x0203c400 + 0x1c0
    region = (out / "inventory.bin").read_bytes()
    if base < 0x0203c400 or start + SLOTS * SLOT_BYTES > len(region):
        raise ValueError("Cannot locate equipment in the current game state")
    return region[start:start + SLOTS * SLOT_BYTES]


def _equipment_report(browser, edited, control):
    if not isinstance(browser, str) or len(browser) != 2 * SLOTS * SLOT_BYTES or not all(c in "0123456789abcdef" for c in browser):
        raise ValueError("Invalid equipment sample")
    here = bytes.fromhex(browser)
    changes, different = [], []
    for slot in range(SLOTS):
        a, b, c = (equipment(raw, slot) for raw in (here, edited, control))
        # Check unused and unidentified bytes too. The pretty labels
        # describe only known fields, so report the exact offsets.
        start = slot * SLOT_BYTES
        port_diff = [i for i in range(SLOT_BYTES) if here[start + i] != edited[start + i]]
        edit_diff = [i for i in range(SLOT_BYTES) if edited[start + i] != control[start + i]]
        if port_diff:
            different.append(dict(slot=slot, port=a, rom=b, offsets=port_diff))
        if edit_diff:
            changes.append(dict(slot=slot, original=c, edited=b, offsets=edit_diff))
    return dict(checked=SLOTS, different=different, changes=changes,
                first=equipment(edited, 0))


def replay(tape, save, edits, setup=None, *, courses=None, gear=None, equipment_sample=None, content=None):
    args = (tape, save, edits, setup, courses, content)
    if gear is None or equipment_sample is None:
        return _replay(*args, gear, False)
    # Change only the equipment tables. Both ROMs retain launch scripts,
    # input, course and save. The second run cannot validate the port.
    if gear:
        with ThreadPoolExecutor(max_workers=2) as pool:
            control = pool.submit(_replay, *args, None, True)
            result = _replay(*args, gear, True)
            baseline = control.result()
        original = baseline["slots"]
    else:
        result = _replay(*args, gear, True)
        original = result["slots"]
    result["equipment"] = _equipment_report(equipment_sample, result.pop("slots"), original)
    result["equipment"]["control"] = bool(gear)
    if "battle" in result:
        before = baseline["battle"] if gear else None
        result["equipment"]["battle"] = dict(original=before, edited=result.pop("battle"))
    return result


def run_cartridge(rom, script, out, checkpoint):
    from emu.harness_path import harness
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


def _replay(tape, save, edits, setup, courses, content, gear, inventory):
    from showcase.rom import ips
    from PIL import Image
    from .scripts import _compile, export

    rows = decode(tape)
    checkpoint = None if save is None else saves().get(save)
    if save is not None and not checkpoint:
        raise ValueError("Choose one of this checkout's saves")
    with _compile:
        patch = export(edits, courses, gear, content) if edits or courses or gear is not None or content else None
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
            elif "outfit" in setup and checkpoint is not None:
                from .outfits import battery as equip
                battery = equip(save, setup["outfit"])
            elif (setup.get("gear") or setup.get("story")) and checkpoint is not None:
                battery = checkpoint.read_bytes()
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
        battle = bool(setup and "outfit" in setup and inventory)
        # Player_CalculateTotalAttackPower returns r6. The motion update
        # may replace it before Collider_SetAttackProperties (r1). Read
        # health just *after* each strh in Vanargand_ApplyPendingDamage.
        # A hit is not implied by either of the earlier measurements.
        probes = ("probe power 0814A830\nprobe collider 0814D6CC\n"
                  "probe body 081ACCAE\nprobe part 081ACDB4\n") if battle else ""
        script.write_text(probes + commands(rows) + (
            "dump state 02000710:4\ndump inventory 0203C400:3C00\n" if inventory else ""))
        run_cartridge(rom, script, out, checkpoint)
        result = compare_reads(rows, (out / "reads.bin").read_bytes())
        if inventory:
            result["slots"] = _slots(out)
        if battle:
            final = result["final"]["rom"]
            values, motion, hits = [], [], []
            if (out / "probes.tsv").is_file():
                with (out / "probes.tsv").open(encoding="ascii", newline="") as f:
                    for event in csv.DictReader(f, delimiter="\t"):
                        frame, probe = int(event["frame"]), event["probe"]
                        if probe == "power":
                            value = int(event["r6"], 16)
                            values.append(dict(frame=frame, power=value if value < 2**31 else value-2**32))
                        elif probe == "collider":
                            power = int(event["r1"], 16)
                            if not motion or motion[-1]["power"] != power:
                                motion.append(dict(frame=frame, power=power, count=1))
                            else:
                                motion[-1]["count"] += 1
                        elif probe in ("body", "part"):
                            damage = int(event["r5" if probe == "body" else "r1"], 16)
                            # The body subsequently clamps lethal hits to zero.
                            # Preserve the signed store and the actual subtraction.
                            raw = int(event["r0"], 16) & 0xffff
                            hp = raw - 65536 if raw >= 32768 else raw
                            hits.append(dict(frame=frame, target=probe, damage=damage,
                                             before=(raw + damage) & 0xffff, stored=hp))
            result["battle"] = dict(life=final["playerLife"], energy=final["energy"],
                                    rolls=values[:12], count=len(values), motion=motion[:12],
                                    contactUpdates=sum(v["count"] for v in motion),
                                    hits=hits[:24], hitCount=len(hits))
        image = BytesIO()
        with Image.open(out / "final.ppm") as frame:
            frame.save(image, format="PNG")
        result.update(image=base64.b64encode(image.getvalue()).decode("ascii"),
                      patch=patch["sha256"] if patch else None)
        return result
