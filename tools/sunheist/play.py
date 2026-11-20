#!/usr/bin/env python3
"""Build and run Sun Heist using the supplied ROM and installed local tools."""
import argparse
import csv
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
BUILD = ROOT / "build/sunheist"
FIXTURE = ROOT / "tests/saves/ShinBok2.sav"
sys.path.insert(0, str(ROOT / "tools/showcase"))
from gclasm import Arg, Hash, command, proc
from rom import Rom


FUNCTIONS = """
TaskSystem_RunFrame Script_Call Solar_CaptureBaseline Task4E01_GetOrCreate
Player_SetPositionAndSave Heap_Alloc Heap_Free Projectile_InitializeParams Projectile_SetFlightParams
Projectile_SetDamageParams Projectile_SetTypeAndElement Projectile_SetCollisionSize
Projectile_SetCollisionOffset Projectile_SetVariant Projectile_Spawn Task4E01_RemoveEntry
SceneActorRegistry_UpdateActors TimedEffect_OnContact Ghoul_Destroy
""".split()
GLOBALS = "gGameState gPlayers gCameraOrigin gSceneActorRegistryNode".split()


def checked(*args):
    return subprocess.check_output(args, cwd=ROOT, text=True)


def write_changed(path, text):
    if not path.is_file() or path.read_text() != text:
        path.write_text(text)


def make_header():
    asm = checked("clang", "--target=arm-none-eabi", "-mthumb", "-Iinclude", "-Wno-comment",
                  "-S", str(HERE / "layout.c"), "-o", "-")
    constants = dict(re.findall(r"^(\w+):\s*\.long\s+(\d+)\b", asm, re.M))
    for filename, needed in (("functions", FUNCTIONS), ("ram", GLOBALS)):
        with (ROOT / f"symbols/{filename}.csv").open() as source:
            symbols = {row["name"]: row["addr"] for row in csv.DictReader(source)}
        constants.update((key, f"0x{symbols[key]}u") for key in needed)
    write_changed(BUILD / "game.h", "".join(f"#define {key} {value}\n" for key, value in constants.items()))


def build_variant():
    modified = Rom(translated=False)
    spawn = modified.new_proc_id()
    # A route-local Ghoul with a stable actor ID and no defeat script. The route
    # index is supplied by the receiving scene, which owns the new allocation.
    ghoul = command(0x05A5, N=Hash(0xC871), r=(Arg(1), 0, 0), e=(512, 24),
                    a=(13, 12, 2, 30, 21, 64, 2, 50), P=(80, 180, 120),
                    A=(90, 0, 0, 2, 1026, 1), l=(1, 200, 600), n=(768, 512),
                    C=1, M=512, H=0)
    modified.set_proc(spawn, proc([ghoul]))
    path = BUILD / "sunheist.gba"
    contents = bytes(modified.rom)
    if not path.is_file() or path.read_bytes() != contents:
        path.write_bytes(contents)
    return path, spawn


def build_host():
    source = Path(os.environ.get("MGBA_SRC", Path.home() / "git/mgba")).expanduser()
    flags = (source / "build/CMakeFiles/mgba.dir/flags.make").read_text()
    defines = next(line.split("=", 1)[1] for line in flags.splitlines() if line.startswith("C_DEFINES ="))
    defines = [flag for flag in shlex.split(defines)
               if flag != "-Dmgba_EXPORTS" and not flag.startswith("-DLUA_VERSION_ONLY")]
    binary = BUILD / "sunheist"
    command = [
        "cc", "-O2", "-g", "-Wall", "-Wextra", "-Wno-missing-field-initializers",
        "-DM_CORE_GBA", *defines, f"-I{BUILD}", f"-I{source / 'include'}",
        f"-I{source / 'build/include'}", f"-I{source / 'src'}",
        str(HERE / "host.c"), f"-L{source / 'build'}", f"-Wl,-rpath,{source / 'build'}",
        "-lmgba", "-o", str(binary),
    ]
    subprocess.run(command, cwd=ROOT, check=True)
    return binary


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe", action="store_true", help="inspect two running cartridges")
    args = parser.parse_args()
    BUILD.mkdir(parents=True, exist_ok=True)
    make_header()
    rom, spawn = build_variant()
    binary = build_host()
    subprocess.run([binary, rom, FIXTURE, str(spawn), str(BUILD)], cwd=ROOT, check=True)


if __name__ == "__main__":
    main()
