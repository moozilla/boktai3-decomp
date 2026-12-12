"""Rebuild the U33J English release from independent, editable components.

Every component compiles against the clean cartridge. Writes are merged
by interval, so a collision is reported even if the input order changes.
ROM-derived source, the old hook and exported patches stay in build/.
"""
import hashlib
import json
from pathlib import Path
import shutil
import tempfile

from tools.ips import apply_ips, ips_patch
from tools.romlib import load_rom, ROM_BASE
from . import bike_labels, graphics, pause, strings

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
DEFAULT = ROOT / "build" / "english"
# SHA-1 of the resulting cartridges, not of the IPS serialization.
RELEASE = "adf5e8ea861a2fb53f04fe673e54b5ac7b4e22ee"
LAYER_IMAGES = {
    "game_script": "e9f2d7cb2b294be104fc5ec9d65cad277347b4ea",
    "map_names": "9630c73a77c84f744c58c21c47be8a7c2446aafe",
    "menu_titles": "380ed50614e97c2af3784cff2020ce72be678749",
    "yes_no": "801351cb7a7ccd3995443d3ac41bd0df7e76735e",
    "config_menu_fix": "22d935c1040c71d49ac621f5212f1859d8dd9ea4",
}
HOOK = ((0x1759F4, 12), (0x175A9A, 1), (0xF00000, 30))
CONFIG = ("SelectionPanel_UpdateCursor", "Hud_SetConfigFirstValueBounds")


def digest(data):
    return hashlib.sha1(data).hexdigest()


def _save(file, value):
    file.write_text(json.dumps(value, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def _read(file):
    return json.loads(file.read_text(encoding="utf-8"))


def _ranges(original, image):
    if len(original) != len(image):
        raise ValueError("Component resized the image")
    # Skip clean pages while still identifying the exact byte runs in the
    # first and last page of each modified object.
    for start in range(0, len(original), 4096):
        end = min(start + 4096, len(original))
        if original[start:end] == image[start:end]:
            continue
        i = start
        while i < end:
            if original[i] == image[i]:
                i += 1
                continue
            a = i
            while i < end and original[i] != image[i]:
                i += 1
            yield a, i


class Layers:
    def __init__(self, stock):
        self.stock = stock
        self.out = bytearray(stock)
        self.report = {}

    def add(self, name, image, result):
        if name in self.report:
            raise ValueError(f"Duplicate component {name}")
        changed = 0
        for a, b in _ranges(self.stock, image):
            if self.out[a:b] != self.stock[a:b]:
                raise ValueError(f"{name} overlaps another component at {a + ROM_BASE:#010x}")
            self.out[a:b] = image[a:b]
            changed += b - a
        self.report[name] = {**result, "changed": changed, "sha1": digest(image)}


def _archive(stock, directory, cells):
    hook = (directory / "legacy-hook.bin").read_bytes()
    out = bytearray(graphics.settings(stock, cells))
    if len(hook) != sum(n for _, n in HOOK):
        raise ValueError("Incomplete archived configuration hook")
    i = 0
    for a, n in HOOK:
        out[a:a+n] = hook[i:i+n]
        i += n
    return bytes(out), {"mode": "archive", "preservedHook": len(hook)}


def compile_config(directory):
    """Link the project's edited C, one replacement per original function.

    Build a private temporary object to avoid stale mod inputs. Do not use
    an alternate compiler, callback stub, trampoline or writable data area.
    """
    import build
    import check

    if not (ROOT / "build/boktai3.elf").is_file():
        raise ValueError("Build the base game once with make before compiling C replacements")
    symbols = check.elf_symbols()
    _, starts, sizes = check.inventory()
    compiled = {}
    with tempfile.TemporaryDirectory(dir=ROOT / "build") as tmp:
        for name in CONFIG:
            source = directory / "config" / (name + ".c")
            obj = str(Path(tmp, name + ".o"))
            elf = str(Path(tmp, name + ".elf"))
            output = Path(tmp, name + ".bin")
            build.build_c(str(source.resolve()), obj)
            for line in build.sh(["arm-none-eabi-objdump", "-h", obj]).splitlines():
                fields = line.split()
                if len(fields) > 2 and fields[0].isdigit() and fields[1] != ".text":
                    size = int(fields[2], 16)
                    if size and not fields[1].startswith((".comment", ".ARM.attributes", ".debug")):
                        raise ValueError(f"{name} uses {fields[1]} storage outside its function")
            at, defined = check.link_object(obj, elf, syms=symbols)
            if defined != [name] or at != starts[name]:
                raise ValueError(f"Expected one function named {name} at the original address")
            build.sh(["arm-none-eabi-objcopy", "-O", "binary", "-j", ".text", elf, str(output)])
            data = output.read_bytes()
            if not 0 < len(data) <= sizes[name]:
                raise ValueError(f"{name} needs {len(data)} bytes, only {sizes[name]} available")
            compiled[name] = (at, sizes[name], data)
    return compiled


def _config(stock, directory, cells):
    out = bytearray(graphics.settings(stock, cells))
    report = {}
    for name, (address, limit, code) in compile_config(directory).items():
        off = address - ROM_BASE
        out[off:off + len(code)] = code
        report[name] = {"address": address, "bytes": len(code), "capacity": limit}
    return bytes(out), {"mode": "C", "functions": report}


def build_project(directory=DEFAULT, *, layers=None, archive=False, edits=None, revised=False, builtin_config=False):
    """Return a full cartridge image and a component-by-component report."""
    stock = load_rom()
    path = Path(directory)
    meta = _read(path / "project.json")
    if meta.get("version") != 1 or meta.get("source") != RELEASE:
        raise ValueError("Project is not the supported U33J English release")
    selected = list(layers if layers is not None else meta["layers"])
    if not selected or set(selected) - LAYER_IMAGES.keys():
        raise ValueError("Unknown or empty list of components")
    if edits and "game_script" not in selected:
        raise ValueError("Text edits require the game_script component")
    if revised:
        if "game_script" not in selected:
            raise ValueError("The revised menus require game_script")
        fixes = {}
        for name in ("sword-wear", "menus"):
            fixes.update(strings.edits_from_file(HERE / "revisions" / (name + ".json")))
        edits = {**fixes, **(edits or {})}
    result = Layers(stock)
    for layer in selected:
        if layer == "game_script":
            image, report = strings.build(stock, strings.load(path), meta["bank"]["zeroPadding"], edits)
        elif layer == "config_menu_fix":
            module = _archive if archive else _config
            # Web trials must never compile locally edited C from an
            # imported project. Use only the checked-in UI replacements.
            code = HERE if builtin_config and not archive else path
            image, report = module(stock, code, _read(path / "config" / "background.json"))
        else:
            image, report = graphics.build(stock, layer, _read(path / "art" / (layer + ".json")))
        result.add(layer, image, report)
    if revised:
        result.add("pause_labels", *pause.build(stock))
        result.add("button_hints", *pause.hints(stock))
        result.add("bike_labels", *bike_labels.build(stock))
    return bytes(result.out), {"sha1": digest(result.out), "layers": result.report}


def extract(patch, directory=DEFAULT):
    """Import the released patch alone. No access to the old editor is needed."""
    root = Path(directory)
    if root.exists():
        raise ValueError(f"{root} already exists. Choose an empty project path to preserve edits.")
    stock = load_rom()
    shipped = apply_ips(stock, Path(patch).read_bytes())
    if digest(shipped) != RELEASE:
        raise ValueError("Expected the original latest_translation.ips for U33J")
    root.parent.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(dir=root.parent) as tmp:
        stage = Path(tmp) / "english"
        stage.mkdir()
        (stage / "art").mkdir()
        shutil.copytree(HERE / "config", stage / "config")
        bank = strings.extract(stock, shipped, stage)
        for layer in graphics.ART:
            _save(stage / "art" / (layer + ".json"), graphics.extract(stock, shipped, layer))
        _save(stage / "config" / "background.json", graphics.extract_settings(shipped))
        (stage / "legacy-hook.bin").write_bytes(b"".join(shipped[a:a+b] for a, b in HOOK))
        _save(stage / "project.json", {"version": 1, "source": RELEASE, "layers": list(LAYER_IMAGES),
                                       "bank": bank})
        image, report = build_project(stage, archive=True)
        for layer, sha1 in LAYER_IMAGES.items():
            if report["layers"][layer]["sha1"] != sha1:
                raise ValueError(f"{layer} differs from the original individual patch")
        if image != shipped or apply_ips(stock, ips_patch(stock, image)) != shipped:
            raise ValueError("Rebuilt English cartridge differs from supplied patch")
        stage.rename(root)
    return report


def write_patch(directory, output, *, rom=None, **options):
    stock = load_rom()
    image, report = build_project(directory, **options)
    data = ips_patch(stock, image)
    if apply_ips(stock, data) != image:
        raise ValueError("Failed IPS verification")
    output = Path(output)
    if output.suffix.lower() != ".ips":
        raise ValueError("Output must be an IPS file")
    if output.is_symlink() or output.name.lower() == "latest_translation.ips":
        raise ValueError("Choose a separate IPS output and preserve the released patch")
    if rom is not None:
        from tools.romlib import baserom_path
        rom = Path(rom)
        if rom.suffix.lower() != ".gba" or rom.is_symlink() or (rom.exists() and rom.samefile(baserom_path())):
            raise ValueError("Choose a separate .gba output file")
        rom.parent.mkdir(parents=True, exist_ok=True)
        rom.write_bytes(image)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(data)
    return {**report, "patchBytes": len(data)}
