"""Private editable source tree and public address-only verification manifest."""
import csv
import io
import json
import os
from pathlib import Path
import re
import tempfile
from collections import Counter

from . import project as p

BUILD = p.ROOT / "build"
DEFAULT = BUILD / "gcl"
PROGRESS = p.ROOT / "gcl/progress.csv"
BLOCKERS = ("procedure", "registry", "field", "arg", "local", "dynamic")


def private(path):
    """Resolve paths including existing symlinks before any ROM-derived write."""
    path = Path(path).resolve()
    if not path.is_relative_to(BUILD.resolve()) or path == BUILD.resolve():
        raise ValueError("keep generated sources, reports and images under build/")
    if path == Path(os.environ.get("BOKTAI3_ROM", p.ROOT / "baserom.gba")).resolve():
        raise ValueError("refusing to replace the base ROM")
    return path


def _write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    f = tempfile.NamedTemporaryFile(dir=path.parent, delete=False)
    tmp = Path(f.name)
    try:
        with f:
            f.write(data)
        os.replace(tmp, path)
    finally:
        tmp.unlink(missing_ok=True)


def save(path, data):
    _write(private(path), data)


def json_bytes(obj):
    return (json.dumps(obj, ensure_ascii=False, indent=2) + "\n").encode()


def progress():
    """Only a verified whole-bank round trip reaches this point. No source, data or names."""
    bank = p._bank()
    result = io.StringIO()
    out = csv.writer(result, lineterminator="\n")
    out.writerow(["proc", "start", "size", "status", *BLOCKERS])

    def row(pid, start, size, status, blockers=()):
        counts = Counter(item.partition(":")[0] for item in blockers)
        if counts.keys() - set(BLOCKERS):
            raise ValueError(f"{pid}: unreported naming blockers")
        out.writerow([pid, f"{start:08X}", size, status, *(counts[k] for k in BLOCKERS)])

    row("signature", p.gcx.IMAGE, 4, "linked")
    row("directory", p.DIRECTORY, p.TEXT-p.DIRECTORY, "linked")
    row("alignment", p.TEXT_END, len(p.structure.alignment(p.TEXT_END)), "linked")
    row("section3", p.CODE-4, 4, "unknown")
    row("body_size", p.CODE, 4, "linked")
    for pid in bank.order:
        r = bank.records[pid]
        if not pid:
            row("main_size", r["address"]-4, 4, "linked")
        row(pid or "main", r["address"], r["size"], r["status"], r["blockers"])
    return result.getvalue().encode()


def check(record=False):
    data = progress()
    if record:
        _write(PROGRESS, data)
    elif not PROGRESS.is_file() or PROGRESS.read_bytes() != data:
        raise ValueError("gcl/progress.csv is stale. Review changes and rerun check --record")
    return p.summary()


def _source(pid):
    return (p._bank().records[pid]["source"] + "\n").encode()


def _path(pid):
    return f"src/{pid}.gcl" if pid else "src/main.gcl"


def export(path=DEFAULT, ids=None):
    """Emit a complete tree or a smaller set for focused edits. Never overwrite user files."""
    root = private(path)
    bank = p._bank()
    if ids is not None:
        ids = set(ids)
        for pid in ids:
            p._id(pid, bank)
    records = [dict(r, path=_path(r["id"])) for r in p.catalog() if ids is None or r["id"] in ids]
    symbols = {k: v for k, v in bank.symbols.items() if k not in ("prints", "texts")}
    files = {r["path"]: _source(r["id"]) for r in records}
    files["bank.json"] = json_bytes(dict(game="U33J", slots=bank.slots,
                                         saveSignatureUtc=p.structure.U33J_SIGNATURE_UTC,
                                         declarations=records))
    files["symbols.json"] = json_bytes(symbols)
    for name, data in files.items():
        dest = private(root / name)
        if dest.exists() and dest.read_bytes() != data:
            raise ValueError(f"refusing to replace {name}. Export to a fresh directory")
    for name, data in files.items():
        dest = root / name
        if not dest.exists():
            save(dest, data)
    return len(records)


def _read_files(paths):
    edits = {}
    for path in paths:
        path = Path(path)
        if path.stat().st_size > 4*p.MAX_SOURCE:
            raise ValueError(f"{path.name} is too large for one declaration")
        source = path.read_text(encoding="utf-8")
        m = re.match(r"(?:\s+|#[^\n]*)*(?:main\b|proc\s+(\d+)\b)", source)
        if not m:
            raise ValueError(f"{path.name} must contain one procedure or main")
        pid = int(m[1] or 0)
        if pid in edits:
            raise ValueError(f"duplicate source for {pid or 'main'}")
        if path.suffix == ".gcl" and (path.stem.isdigit() or path.stem == "main"):
            if path.name != Path(_path(pid)).name:
                raise ValueError(f"{path.name} declares {pid or 'main'}")
        edits[pid] = source
    return edits


def edits(root=DEFAULT, paths=()):
    """Read every selected source file. Directory and size words never come from bank.json."""
    if not paths:
        root = Path(root)
        paths = sorted((root / "src").glob("*.gcl"))
        if not paths:
            raise ValueError("no src/*.gcl files found. Run extract first or specify individual source files")
        manifest = json.loads((root / "bank.json").read_text())
        if not isinstance(manifest, dict) or manifest.get("game") != "U33J":
            raise ValueError("expected U33J bank.json")
        missing = {d["path"] for d in manifest["declarations"]} - {"src/" + f.name for f in paths}
        if missing:
            raise ValueError(f"missing source {min(missing)}")
    inputs = _read_files(paths)
    bank = p._bank()
    # All 5,617 declarations are always compiled from source, even if unchanged.
    # Restrict movement and the patch report to files with edits.
    return {pid: s for pid, s in inputs.items()
            if pid not in bank.records or s != bank.records[pid]["source"] + "\n"}
