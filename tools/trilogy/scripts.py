"""Rebuild whole script directories and executable sections from numeric GCL."""
import base64
import hashlib
import json
from pathlib import Path
import subprocess

from .layout import identity, registry, require, scripts

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "build"


def private(path):
    path = Path(path).resolve()
    require(path.is_relative_to(BUILD.resolve()) and path != BUILD.resolve(),
            "choose a private location under build/")
    return path


def write(path, data):
    path = private(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("xb") as f:
        f.write(data)


def compile_bank(layout, units):
    request = dict(keyed=layout.keyed, slots=layout.slots, units=units)
    try:
        proc = subprocess.run(["node", Path(__file__).with_name("compiler.js")],
                              input=json.dumps(request).encode(), capture_output=True,
                              cwd=ROOT, timeout=60)
    except (OSError, subprocess.TimeoutExpired) as exc:
        raise ValueError("could not run the GCL compiler with Node") from exc
    require(proc.returncode == 0, proc.stderr.decode(errors="replace")[:500] or "compiler failed")
    result = json.loads(proc.stdout)
    return (base64.b64decode(result["directory"]), base64.b64decode(result["code"]),
            {r["id"]: r for r in result["records"]})


def filename(pid):
    return f"{pid or 'main'}.gcl"


class Project:
    """Original image and a validated source view. A change cannot modify
    the input image or silently take code from another revision.
    """
    def __init__(self, image):
        self.image = image
        self.game, self.revision = identity(image)
        self.layout = bank = scripts(image)
        self.handlers = registry(image).handlers
        self.sha = hashlib.sha256(image).hexdigest()
        units = [dict(id=u.id, locals=u.locals,
                      code=base64.b64encode(image[u.start:u.end]).decode()) for u in bank.units]
        directory, code, self.records = compile_bank(bank, units)
        require(directory == image[bank.image+4:bank.base], "rebuilt script directory differs")
        require(code == image[bank.size_header:bank.end], "rebuilt executable blocks differ")
        require(len(self.records) == len(bank.units), "duplicate procedure")
        self.unresolved = self._missing(self.records)

    def _missing(self, records):
        result = set()
        for pid, record in records.items():
            for kind in ("calls", "refs", "actors", "texts"):
                for number in record[kind]:
                    if kind == "actors":
                        valid = number in self.handlers
                    elif kind == "texts":
                        valid = 0 <= number < self.layout.text_count
                    else:
                        valid = number in records and number != 0
                    if not valid:
                        result.add((pid, kind, number))
        return result

    def record(self, pid):
        require(pid in self.records, f"unknown procedure {pid}")
        return self.records[pid]

    def report(self):
        bank = self.layout
        return dict(game=self.game, revision=self.revision, keyed=bank.keyed,
                    procedures=len(bank.units)-1, directory=bank.base-bank.image-4,
                    executable=bank.end-bank.size_header-8, textSlots=bank.text_count,
                    actors=len(self.handlers), unresolved=sorted(self.unresolved))

    def extract(self, folder, ids=None):
        folder = private(folder)
        require(not folder.exists(), "choose a new source directory")
        chosen = self.records if ids is None else dict.fromkeys(ids)
        files = {filename(pid): self.record(pid)["source"]+"\n" for pid in chosen}
        manifest = dict(game=self.game, revision=self.revision, sha256=self.sha, files=list(files))
        write(folder / "index.json", (json.dumps(manifest, indent=2)+"\n").encode())
        for name, text in files.items():
            write(folder / name, text.encode("utf-8"))
        return len(files)

    def changes(self, folder):
        folder = private(folder)
        meta = json.loads(private(folder / "index.json").read_text(encoding="utf-8"))
        require(meta["sha256"] == self.sha, "project was extracted from a different cartridge")
        names = {filename(n): n for n in self.records}
        files = {p.name for p in folder.iterdir() if not p.name.startswith(".") and p.name != "index.json"}
        require(files and files == set(meta["files"]) and files <= names.keys(),
                "source tree contains missing or unexpected files")
        edits = {}
        for name in files:
            pid = names[name]
            source = private(folder / name).read_text(encoding="utf-8").strip()
            if source != self.records[pid]["source"].strip():
                edits[pid] = source
        return edits

    def rebuild(self, edits, relocate=False):
        """Relink in declaration order. For a larger body move the whole
        executable section into blank space, updating its section offset.
        Leave the independent fourth section, GCX signature and text alone.
        """
        require(edits.keys() <= self.records.keys(), "unknown edit target")
        units = [dict(id=n, source=edits.get(n, r["source"])) for n, r in self.records.items()]
        directory, code, records = compile_bank(self.layout, units)
        missing = self._missing(records) - self.unresolved
        if missing:
            pid, kind, value = sorted(missing)[0]
            raise ValueError(f"{pid or 'main'} references unknown {kind} entry {value}")
        bank = self.layout
        require(len(directory) == bank.base - bank.image - 4, "directory changed length")
        start = bank.size_header
        out = bytearray(self.image)
        out[bank.image+4:bank.base] = directory
        if relocate or start + len(code) > bank.end:
            # Reserve a full aligned guard page after the last used byte.
            # Exclude the original executable section even if it ends in zeros.
            start = (max(bank.end, len(self.image.rstrip(b"\0"))) + 8191) & ~4095
            require(start + len(code) <= len(out) and not any(out[start:start+len(code)]),
                    "not enough unused space for the executable section")
            out[bank.base:bank.base+4] = (start - bank.base).to_bytes(4, "little")
        out[start:start+len(code)] = code
        data = bytes(out)
        check = scripts(data)
        require(check.size_header == start and check.end == start + len(code),
                "relocated executable cannot be read back")
        for u in check.units:
            record = records[u.id]
            require(record["locals"] == u.locals and record["size"] == u.end-u.start,
                    "linked procedure does not have its declared shape")
        return data, dict(changed=sorted(edits), moved=start != bank.size_header, start=start,
                          end=start+len(code), sha256=hashlib.sha256(data).hexdigest())
