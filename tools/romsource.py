#!/usr/bin/env python3
"""Extract and reassemble small U33J data sources in build/. Edits never overwrite the base image."""
import argparse
from dataclasses import dataclass
from pathlib import Path

if __package__:
    from .assets import common_tiles, gear, registry_time, runtime_tables
    from . import romlib
else:
    from assets import common_tiles, gear, registry_time, runtime_tables
    import romlib


@dataclass(frozen=True)
class Source:
    name: str
    start: int
    end: int
    codec: object
    description: str

    def raw(self, rom):
        return rom[self.start-romlib.ROM_BASE:self.end-romlib.ROM_BASE]

    def extract(self, rom):
        raw = self.raw(rom)
        files = self.codec.decode(raw)
        if self.codec.encode(files) != raw:
            raise ValueError(f"{self.name} did not round-trip")
        return files


SOURCES = (
    Source("registry-time", registry_time.START, registry_time.END, registry_time, "Actor registry timestamp"),
    Source("common", common_tiles.START, common_tiles.END, common_tiles, "Common OBJ frames"),
    Source("gear", gear.START, gear.END, gear, "Equipment and item records"),
    Source("runtime", runtime_tables.START, runtime_tables.END, runtime_tables, "Engine and palette tables"),
)
BUILD = Path(romlib.ROOT) / "build"


def _path(path):
    path = Path(path).resolve()
    if not path.is_relative_to(BUILD.resolve()) or path == BUILD.resolve():
        raise ValueError("keep derived data under build/")
    return path


def _write(path, data):
    p = _path(path)
    p.parent.mkdir(parents=True, exist_ok=True)
    with p.open("xb") as dest:
        dest.write(data)


def extract(dest, sources=SOURCES):
    """Create a fresh private tree, verifying all source formats before writing."""
    rom = romlib.load_rom()
    dest = _path(dest)
    files = {dest / u.name / k: b for u in sources for k, b in u.extract(rom).items()}
    if dest.exists():
        raise ValueError("choose a new output directory")
    for path, data in files.items():
        _write(path, data)
    return len(files)


def rebuild(root, rom=None, sources=SOURCES):
    """Build selected directories atomically atop an optional caller-supplied image."""
    base = romlib.load_rom()
    root = _path(root)
    image = bytearray(rom if rom is not None else base)
    if len(image) != len(base) or image[:192] != base[:192]:
        raise ValueError("expected a U33J image")
    dirs = {s.name for s in root.iterdir() if not s.name.startswith(".")}
    if not dirs or not dirs <= {u.name for u in sources}:
        raise ValueError("expected one or more extracted source directories")
    changed = []
    for u in sources:
        if u.name not in dirs:
            continue
        names = set(u.extract(base))
        folder = _path(root / u.name)
        if {p.name for p in folder.iterdir() if not p.name.startswith(".")} != names:
            raise ValueError(f"unexpected or missing {u.name} files")
        files = {k: _path(folder / k).read_bytes() for k in names}
        data = u.codec.encode(files)
        if len(data) != u.end-u.start or u.codec.encode(u.codec.decode(data)) != data:
            raise ValueError(f"invalid rebuilt data for {u.name}")
        if data == u.raw(base):
            continue
        if hasattr(u.codec, "validate_edit"):
            u.codec.validate_edit(u.raw(base), data)
        if u.raw(image) != u.raw(base):
            raise ValueError(f"input image already edits {u.name}")
        image[u.start-romlib.ROM_BASE:u.end-romlib.ROM_BASE] = data
        changed.append(u.name)
    return bytes(image), changed


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    cmd = parser.add_subparsers(dest="action", required=True)
    export = cmd.add_parser("extract")
    export.add_argument("dest", type=Path)
    export.add_argument("names", nargs="*", help="optional subset of " + ", ".join(u.name for u in SOURCES))
    build = cmd.add_parser("build")
    build.add_argument("root", type=Path)
    build.add_argument("-o", "--output", type=Path, required=True)
    build.add_argument("--rom", type=Path, help="apply to a U33J image with unrelated edits")
    args = parser.parse_args()
    try:
        if args.action == "extract":
            if set(args.names) - {u.name for u in SOURCES}:
                raise ValueError("unrecognized data source")
            sources = [u for u in SOURCES if not args.names or u.name in args.names]
            print(f"Extracted {extract(args.dest, sources)} files")
        else:
            if args.output.suffix != ".gba":
                raise ValueError("choose a new .gba output under build/")
            image, names = rebuild(args.root, args.rom.read_bytes() if args.rom else None)
            _write(args.output, image)
            print(f"Wrote {args.output.name} with {len(names)} changed sources")
    except (ValueError, KeyError, TypeError, OSError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()
