#!/usr/bin/env python3
"""Build the ROM from generated asm + decompiled C, and compare.

  build.py [--shift N] [--out build/boktai3.gba] [--no-compare]

Steps: split.py (cut asm around src/ units) -> compile C with agbcc ->
assemble segments + data -> link in ROM order -> objcopy -> SHA-1 check.
Unchanged inputs are not rebuilt (content hash).
"""
import argparse
import concurrent.futures
import functools
import hashlib
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
import time

import header_cache
from romlib import BASEROM_SHA1, ROOT
from source_layout import header_paths

TOOLS = os.path.join(ROOT, "build", "tools")
AGBCC = os.environ.get("AGBCC", os.path.join(TOOLS, "agbcc", "agbcc"))
AGBCC_INC = os.path.join(os.path.dirname(AGBCC), "ginclude")
AS = ["arm-none-eabi-as", "-mcpu=arm7tdmi", "-mthumb-interwork", "--no-warn"]
CFLAGS = ["-O2", "-mthumb-interwork", "-fhex-asm"]
CPP = shlex.split(os.environ.get("CPP", "cc -E" if sys.platform == "darwin" else "cpp"))
JOBS = int(os.environ.get("BUILD_JOBS", "4"))   # parallel compiles; 10 cores shared with other workers
# Extra preprocessor defines; check.py --nonmatching adds -DNONMATCHING.
DEFINES = []


SH_STDOUT_LINES = 40  # a failed command's stdout shown in full up to this many lines


def sh(cmd, **kw):
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, **kw)
    if r.returncode:
        # stdout of a failed preprocessor is the whole preprocessed unit (1.6M lines for a big one):
        # show the diagnostics (stderr) and only a short stdout
        out = r.stdout.splitlines()
        if len(out) > SH_STDOUT_LINES:
            sys.stderr.write(f"({len(out)} lines of stdout not shown)\n")
        elif r.stdout:
            sys.stderr.write(r.stdout if r.stdout.endswith("\n") else r.stdout + "\n")
        sys.stderr.write(r.stderr)
        sys.exit(f"failed: {' '.join(cmd) if isinstance(cmd, list) else cmd}")
    return r.stdout


def preprocess(src, depfile=None):
    # macOS /usr/bin/cpp is a legacy shell wrapper which mishandles separated
    # include arguments. The compiler driver provides the same preprocessing.
    deps = ["-MD", "-MT", "unit", "-MF", depfile] if depfile else []
    return sh(CPP + deps + ["-P", "-nostdinc", "-undef"] + DEFINES + ["-I", "include", "-iquote", ".", src])


def stamp_ok(obj, key):
    st = obj + ".hash"
    return os.path.exists(obj) and os.path.exists(st) and Path(st).read_text() == key


def stamp(obj, key):
    Path(obj + ".hash").write_text(key)


def file_hash(*paths, extra=""):
    h = hashlib.sha1(extra.encode())
    for p in paths:
        h.update(Path(ROOT, p).read_bytes())
    return h.hexdigest()


def build_asm(src, obj, defsym=None):
    key = file_hash(src, "asm/macros.inc", extra=str(defsym))
    if stamp_ok(os.path.join(ROOT, obj), key):
        return
    cmd = AS + ["-I", ".", "-o", obj, src]
    if defsym:
        cmd[1:1] = ["--defsym", defsym]
    sh(cmd)
    stamp(os.path.join(ROOT, obj), key)


DATA_START = 0x0824DAFC
# The original link put every object's .rodata after all code (0824DAFC..), then the
# libraries' and the sound data's, then every object's initialized non-const data in
# the same object order from here on (the tables at 08603300.., read in place from ROM):
# a C unit's range below this address is its .rodata, above it its .data.
DATA_SECTION_START = 0x08603300


def c_data_section(addr):
    """The section a C unit's owned ROM range at ADDR comes from (symbols/c_rodata.csv)."""
    return ".data" if addr >= DATA_SECTION_START else ".rodata"


RAW_ROM = re.compile(r"\b0[xX]0([89][0-9A-Fa-f]{6})\b")


def lint_c(src, text=None):
    """A raw ROM-data address in C matches byte-for-byte but stays put when
    the data moves (shift test). Reference the gen/data.s label instead."""
    if text is None:
        text = Path(ROOT, src).read_text()
    text = re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.S)
    bad = [m.group(0) for m in RAW_ROM.finditer(text) if int(m.group(0), 16) >= DATA_START]
    if bad:
        sys.exit(f"{src}: raw ROM data address {', '.join(sorted(set(bad)))}; "
                 f"declare `extern const u8 gUnk_XXXXXXXX[];` (the label in gen/data.s) and use that")


def cflags_for(src, text=None):
    # per-file flags: a line "// CFLAGS: -O2 ..." replaces the default flags
    if text is None:
        text = Path(ROOT, src).read_text()
    m = re.search(r"^// CFLAGS: (.*)$", text, re.M)
    flags = m.group(1).split() + ["-fhex-asm"] if m else CFLAGS.copy()
    # The bundled ARM compiler does not implement the Thumb fork's option.
    if os.path.basename(compiler_for(src, text)) == "agbcc_arm":
        flags = [flag for flag in flags if flag != "-fhex-asm"]
    return flags


def compiler_for(src, text=None):
    """Library objects can predate the game's compiler variant."""
    if text is None:
        text = Path(ROOT, src).read_text()
    m = re.search(r"^// COMPILER: (\S+)\s*$", text, re.M)
    if not m or m.group(1) == "agbcc":
        return AGBCC
    if m.group(1) in ("old_agbcc", "agbcc_arm"):
        return os.path.join(os.path.dirname(AGBCC), m.group(1))
    sys.exit(f"{src}: unknown compiler {m.group(1)!r}; use agbcc, old_agbcc, or agbcc_arm")


@functools.lru_cache(maxsize=None)
def compiler_identity(path):
    # Both the selected executable and its contents affect generated code.
    # Hash once per invocation, rather than once for every translation unit.
    return os.path.realpath(path) + ":" + hashlib.sha1(Path(path).read_bytes()).hexdigest()


@functools.lru_cache(maxsize=None)
def headers_hash():
    # Whole-tree digest for external tools that cache probes across processes.
    headers = header_paths(ROOT)
    return file_hash(*headers, "tools/build.py",
                     extra="\0".join(str(path.relative_to(ROOT)) for path in headers))


def inline_macros(text):
    """Put asm/macros.inc in place of the `.include` that global.h's top-level asm() emits.

    gas reads a source file in 32 KiB buffers. When the first buffer of a .s ends at
    certain points inside a quoted string, gas does not take the `@` that starts the
    included file (macros.inc's first-line comment) as a comment, and the unit fails with
    "asm/macros.inc:1: junk at end of line, first unrecognized character is `@'". -g output
    is big and full of .debug_info strings, and their length depends on the checkout path
    (DW_AT_comp_dir), so which units failed changed with the path. Inlined, the .s
    includes nothing at its top (scope.py's inline_macros does the same)."""
    macros = Path(ROOT, "asm/macros.inc").read_text()
    return re.sub(r'^\s*\.include\s+"asm/macros\.inc"\s*$', lambda m: macros, text, flags=re.M)


@functools.lru_cache(maxsize=None)
def build_context(cpp, assembler):
    tools = [compiler_identity(path) for cmd in (cpp, assembler) if (path := shutil.which(cmd))]
    return file_hash(__file__, header_cache.__file__, extra=repr(tools))


def build_c(src, obj, headers=None):
    source = Path(ROOT, src).read_bytes()
    text = source.decode()
    lint_c(src, text)
    # INCLUDE_ASM pulls in split.py output, which changes with gen/ and symbols.
    deps = ["asm/macros.inc"]
    for name in re.findall(r'INCLUDE_ASM\(\s*"[^"]*"\s*,\s*(\w+)\s*\)', text):
        path = os.path.join("build", "asm", "nonmatching", name + ".s")
        if os.path.exists(os.path.join(ROOT, path)):
            deps.append(path)
    compiler = compiler_for(src, text)
    cflags = cflags_for(src, text)
    context = (build_context(CPP[0], AS[0]), compiler_identity(compiler), CPP, DEFINES, cflags, AS)
    headers = headers or header_cache.Headers(ROOT, (".", "include"))
    # Arbitrary CPP options can inject include directories before ours.
    standard = CPP[1:] in ([], ["-E"]) and all(flag.startswith("-D") for flag in DEFINES)
    inputs = headers.inputs(src, source) if standard else None
    key = headers.key(inputs, file_hash(*deps, extra=repr(context)).encode())
    target = os.path.join(ROOT, obj)
    if key and stamp_ok(target, key):
        return
    # No stamp may survive a failed replacement of the object.
    Path(target + ".hash").unlink(missing_ok=True)
    with tempfile.NamedTemporaryFile() as depfile:
        pre = preprocess(src, depfile.name)
        if not headers.verified(inputs, depfile.name):
            key = "uncached"
    # agbcc emits assembly before it has consumed all preprocessed input.
    # File-backed stdin avoids a two-pipe deadlock observed on macOS.
    with tempfile.TemporaryFile(mode="w+") as compiler_input:
        compiler_input.write(pre)
        compiler_input.seek(0)
        asm = subprocess.run([compiler] + cflags + ["-o", "-"], stdin=compiler_input,
                             cwd=ROOT, capture_output=True, text=True)
    if asm.returncode or "error" in asm.stderr:
        sys.stderr.write(asm.stderr)
        sys.exit(f"{os.path.basename(compiler)} failed on {src}")
    s_path = os.path.join(ROOT, obj[:-2] + ".s")
    # After each function label add a plain (non-Thumb) alias NAME__addr: data
    # that points at the function's even address references it (an ABS32
    # relocation against a Thumb function symbol would set bit 0).
    data = set(re.findall(r"^\t\.type\s+(\w+),object", asm.stdout, re.M))
    text = re.sub(r"^(\w+):\n", lambda m: f"{m.group(1)}:\n\t.global {m.group(1)}__addr\n{m.group(1)}__addr:\n"
                  if m.group(1) not in data else m.group(0), asm.stdout, flags=re.M)
    Path(s_path).write_text(inline_macros(text) + "\t.text\n\t.align\t2, 0\n")
    sh(AS + ["-o", obj, s_path])
    stamp(os.path.join(ROOT, obj), key)


def ram_symbols():
    """Named RAM objects from symbols/ram.csv: {name: address}.

    gUnk_02XXXXXX/gUnk_03XXXXXX names link from their suffix; a real name needs
    its row in the inventory (docs/RAM.md)."""
    import csv
    path = os.path.join(ROOT, "symbols", "ram.csv")
    if not os.path.exists(path):
        return {}
    with open(path, newline="") as f:
        return {r["name"]: int(r["addr"], 16) for r in csv.DictReader(f)
                if r["name"] and not re.search(r"_0[23][0-9A-F]{6}$", r["name"])}


def wait_for_cloud_setup():
    """A cloud session's start hook (tools/cloud_setup.sh --session) may still be
    rebuilding in the background; wait for it instead of racing it."""
    pidfile = os.path.join(ROOT, "build", ".cloud-setup.pid")
    if os.environ.get("B3_SETUP_BG") or not os.path.exists(pidfile):
        return
    try:
        pid = int(open(pidfile).read())
    except (OSError, ValueError):
        return
    # A stale file from an earlier session can name a reused pid (even a thread
    # of a tool that is itself waiting on this build); wait only for the setup.
    try:
        if b"cloud_setup" not in open(f"/proc/{pid}/cmdline", "rb").read():
            return
    except OSError:
        pass
    said = False
    while True:
        try:
            os.kill(pid, 0)
        except OSError:
            return
        if not said:
            print("waiting for the background cloud setup (build/cloud-setup.log)...", file=sys.stderr)
            said = True
        time.sleep(1)


def link_elf(elf):
    # Scope and check.py read this file while a combined build may be linking it.
    destination = os.path.join(ROOT, elf)
    with tempfile.TemporaryDirectory(dir=os.path.dirname(destination)) as directory:
        linked = os.path.join(directory, "linked.elf")
        sh(["arm-none-eabi-ld", "-T", "build/link.ld", "-o", linked])
        os.replace(linked, destination)


def globals_of(text):
    labels = re.findall(r"^(\w+):", text, re.M) + re.findall(r"^\t\.set (\w+),", text, re.M)
    return "".join(f"\t.global {l}\n" for l in labels)


def split_c_rodata(data):
    """Cut gen/data.s at its `@ c_rodata START END UNIT` blocks (symbols/c_rodata.csv).
    Returns ([(unit, its ROM start, ROM start of the asm before it, that asm)], the
    rest after the last block, and that rest's ROM start); the blocks themselves are dropped: the unit's own .rodata replaces them."""
    pieces, cur, unit, end = [], [], None, DATA_START
    for ln in data.split("\n"):
        m = re.match(r"@ c_rodata ([0-9A-F]{8}) ([0-9A-F]{8}) (\S+)$", ln)
        if m:
            pieces.append((m.group(3), int(m.group(1), 16), end, "\n".join(cur)))
            cur, unit, end = [], m.group(3), int(m.group(2), 16)
            continue
        if ln == "@ c_rodata end":
            unit = None
            continue
        if unit is None:
            cur.append(ln)
    return pieces, "\n".join(cur), end


def align_of(addr):
    return 4 if addr % 4 == 0 else 2 if addr % 2 == 0 else 1


def main():
    wait_for_cloud_setup()
    ap = argparse.ArgumentParser()
    ap.add_argument("--shift", default=None)
    ap.add_argument("--out", default="build/boktai3.gba")
    ap.add_argument("--no-compare", action="store_true")
    a = ap.parse_args()
    sh([sys.executable, "tools/split.py"])
    units = [ln.split() for ln in open(os.path.join(ROOT, "build", "units.txt"))]
    headers = header_cache.Headers(ROOT, (".", "include"))

    def one(unit):
        kind, path = unit
        if kind == "asm":
            obj = path[:-2] + ".o"
            build_asm(path, obj)
        else:
            obj = os.path.join("build", path[:-2] + ".o")
            os.makedirs(os.path.join(ROOT, os.path.dirname(obj)), exist_ok=True)
            build_c(path, obj, headers)
        return obj
    # Compile in parallel (subprocess-bound, so threads); objects keep ROM order for the link.
    # Unchanged units are skipped by their content-hash stamps.
    with concurrent.futures.ThreadPoolExecutor(JOBS) as ex:
        objs = list(ex.map(one, units))
    # data region: all labels global so code can reference them
    data_g = os.path.join(ROOT, "build", "asm", "data_g.s")
    data = open(os.path.join(ROOT, "gen", "data.s")).read()
    pieces, data, data_start = split_c_rodata(data)
    hdr = '\t.include "asm/macros.inc"\n\t.syntax unified\n\t.text\n'
    # The shift test's gap opens the data region, before the first .rodata.
    shift_s = "build/asm/rodata_shift.s"
    shift_o = "build/asm/rodata_shift.o" if not a.shift else f"build/asm/rodata_shift_{a.shift}.o"
    body = "\t.section .rodata\n\t.ifdef SHIFT\n\t.space SHIFT\n\t.endif\n"
    if not os.path.exists(os.path.join(ROOT, shift_s)) or open(os.path.join(ROOT, shift_s)).read() != body:
        open(os.path.join(ROOT, shift_s), "w").write(body)
    build_asm(shift_s, shift_o, defsym=f"SHIFT={a.shift}" if a.shift else None)
    # (object, alignment of its ROM address, section) in ROM order
    rodata = [(shift_o, 1, ".rodata")]
    owners = set()
    for k, (unit, start, text_start, text) in enumerate(pieces):
        obj = os.path.join("build", unit[:-2] + ".o")
        sec = c_data_section(start)
        if obj not in objs:
            sys.exit(f"symbols/c_rodata.csv: {unit} is not a unit of this build")
        if text.strip() and (obj, sec) in owners:
            sys.exit(f"symbols/c_rodata.csv: {unit}'s {sec} ranges are not contiguous")
        if text.strip():
            src = os.path.join("build", "asm", f"rodata_{k:03d}.s")
            body = ('\t.include "asm/macros.inc"\n\t.syntax unified\n' + globals_of(text) +
                    "\t.section .rodata\n" + text + "\n")
            if not os.path.exists(os.path.join(ROOT, src)) or Path(ROOT, src).read_text() != body:
                open(os.path.join(ROOT, src), "w").write(body)
            build_asm(src, src[:-2] + ".o")
            rodata.append((src[:-2] + ".o", align_of(text_start), ".rodata"))
        if (obj, sec) not in owners:
            owners.add((obj, sec))
            rodata.append((obj, align_of(start), sec))
    # The link script names each .rodata input in ROM order, so the asm pieces
    # can simply follow the code objects.
    objs += [o for o, _, _ in rodata if o not in objs]
    new = hdr + globals_of(data) + data
    if not os.path.exists(data_g) or open(data_g).read() != new:
        open(data_g, "w").write(new)
    dobj = "build/asm/data_g.o"
    build_asm("build/asm/data_g.s", dobj)
    objs.append(dobj)

    # RAM symbols used by C (gUnk_02XXXXXX / gUnk_03XXXXXX style names)
    syms = set()
    cobjs = [os.path.join("build", path[:-2] + ".o") for kind, path in units if kind == "c"]
    for i in range(0, len(cobjs), 400):                # one nm per 400 objects, not per object
        out = sh(["arm-none-eabi-nm", "-u"] + cobjs[i:i + 400])
        syms |= set(re.findall(r"\b(\w+_(0[23][0-9A-Fa-f]{6}))\b", out))
    # Declare inputs once in ROM order. One file selector per object makes GNU
    # ld repeatedly walk the input list (over ten thousand objects here).
    # A single section wildcard preserves that same input order without the
    # repeated file matching; all other sections keep the existing policy.
    # Code, then the C units' .rodata and .data in ROM order (with the asm pieces between
    # them), then the data region. Only listed objects contribute .rodata or .data.
    # A C unit's .rodata starts at its ROM address's alignment (the bytes before
    # it are the previous unit's tail padding).
    text = ("*(EXCLUDE_FILE(*data_g.o) .text) " +
            " ".join((f". = ALIGN({n}); " if n > 1 else "") + f"{o}({sec})" for o, n, sec in rodata) +
            f" . = ALIGN({align_of(data_start)}); {dobj}(.text)")
    ld = ["INPUT(", *objs, ")", "SECTIONS {", "  . = 0x08000000;",
          f"  .text : {{ {text} }}", "  /DISCARD/ : { *(.comment) *(.ARM.attributes) }", "}"]
    ld += [f"{name} = 0x{addr};" for name, addr in sorted(syms)]
    ld += [f"{name} = 0x{addr:08X};" for name, addr in sorted(ram_symbols().items())]
    ld += open(os.path.join(ROOT, "build", "c_labels.ld")).read().splitlines()
    ram = os.path.join(ROOT, "symbols", "ram.ld")
    if os.path.exists(ram):
        ld += open(ram).read().splitlines()
    open(os.path.join(ROOT, "build", "link.ld"), "w").write("\n".join(ld) + "\n")
    elf = a.out[:-4] + ".elf"
    link_elf(elf)
    sh(["arm-none-eabi-objcopy", "-O", "binary", "-j", ".text", elf, a.out])
    # Shifted or resized data grows the image into the trailing zero padding:
    # trim back to 16 MiB so EEPROM stays at 0x0D000000.
    if True:
        b = open(os.path.join(ROOT, a.out), "rb").read()
        if len(b) > 0x1000000 and not any(b[0x1000000:]):
            open(os.path.join(ROOT, a.out), "wb").write(b[:0x1000000])
    if a.no_compare or a.shift:
        return
    h = hashlib.sha1(open(os.path.join(ROOT, a.out), "rb").read()).hexdigest()
    if h != BASEROM_SHA1:
        base = open(os.path.join(ROOT, "baserom.gba"), "rb").read()
        new = open(os.path.join(ROOT, a.out), "rb").read()
        diff = next((i for i in range(min(len(base), len(new))) if base[i] != new[i]), None)
        # Layout shifts make the first byte difference misleading: name the
        # first function whose linked address differs from its original one.
        moved = None
        for ln in sh(["arm-none-eabi-nm", "-n", elf]).splitlines():
            m = re.match(r"([0-9a-f]{8}) [Tt] sub_([0-9A-F]{8})$", ln)
            if m and int(m.group(1), 16) & ~1 != int(m.group(2), 16):
                moved = m.group(2)
                break
        msg = f"{a.out}: MISMATCH (sha1 {h}); first difference at " + (
            f"{0x08000000 + diff:#010x}" if diff is not None else "(length)")
        if moved:
            msg += (f"\n  layout shifted: sub_{moved} is not at its original address -- the C unit "
                    f"just before it compiles to a different size")
        sys.exit(msg)
    # Every matched function must compile to the whole span progress credits
    # it, or a raw tail after it would be counted as decompiled.
    import progress
    tails = progress.check_tails(elf)
    if tails:
        sys.exit(f"{a.out}: matches, but progress would credit hidden assembly:\n  " + "\n  ".join(tails))
    print(f"{a.out}: OK")


if __name__ == "__main__":
    main()
