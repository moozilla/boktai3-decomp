"""Measure timer 3 interrupts for a particular cartridge and input recording."""
from collections import OrderedDict
from functools import lru_cache
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
import threading

from . import CACHE, ROOT
from .compare import KEYS, commands, run_cartridge

_RECORDER = Path(__file__).with_name("timer-log.mjs")
_cache = OrderedDict()
_lock = threading.Lock()


def _record(*args):
    try:
        return subprocess.check_output(["node", _RECORDER, *args], cwd=ROOT, text=True,
                                       stderr=subprocess.PIPE, timeout=10).strip()
    except (subprocess.SubprocessError, OSError) as exc:
        raise ValueError("Could not read the ROM's timer schedule. Check the mGBA harness and Node.") from exc


@lru_cache(maxsize=1)
def _header():
    return _record()


def schedule(image, battery, steps):
    """Use the ROM's interrupt cadence, never the ROM's game state or results."""
    from emu.harness_path import harness
    rows = []
    light = steps[0]["solar"]
    for step in steps:
        light = step.get("solar", light)
        names = set(step.get("keys", "").upper().split("+"))
        mask = sum(1 << b for b, name in enumerate(KEYS) if name in names)
        rows.extend([(mask, light)] * step["frames"])
    script = _header() + "\n" + commands(rows)
    key = (hashlib.sha256(image).digest(), hashlib.sha256(battery).digest(), script,
           Path(harness()).stat().st_mtime_ns)
    with _lock:
        if key in _cache:
            _cache.move_to_end(key)
            return _cache[key]
        CACHE.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=CACHE) as tmp:
            out = Path(tmp)
            rom, save, take = out / "game.gba", out / "trial.sav", out / "take.txt"
            rom.write_bytes(image)
            save.write_bytes(battery)
            take.write_text(script)
            run_cartridge(rom, take, out, save)
            data = json.loads(_record(out / "solarirqs.tsv", str(len(rows))))
        _cache[key] = data
        if len(_cache) > 8:
            _cache.popitem(last=False)
        return data
