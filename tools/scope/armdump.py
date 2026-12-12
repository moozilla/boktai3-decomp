"""Read ARM pass dumps from the actual agbcc_arm compiler, without Thumb probes."""
import os
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory

if __package__:
    from . import passdump
else:
    import passdump


# gcc_arm/config/arm/arm.h and rest_of_compilation in gcc_arm/toplev.c.
FIRST_PSEUDO = 27
PASSES = ("rtl", "jump", "cse", "addressof", "gcse", "loop", "cse2", "flow",
          "combine", "regmove", "sched", "lreg", "greg", "sched2", "jump2", "mach")


def diagnostic_compiler(scope):
    return Path(scope.ROOT, "build/scope/arm/agbcc_arm")


def compile_sections(scope, src, func, *, probe=None, pre=None):
    """Compile the whole original translation unit. No -g or trimming.

    PROBE is None for stock, {} to check diagnostic parity, or one ARM PRE control.
    """
    build = scope.build
    compiler = Path(scope.ROOT, build.compiler_for(src))
    if compiler.name != "agbcc_arm":
        raise SystemExit(f"{src} does not select agbcc_arm. Keep the COMPILER line in both copies.")
    options = build.cflags_for(src)
    env = {k: v for k, v in os.environ.items() if not k.startswith("AGBCC_ARM_")}
    if probe is not None:
        compiler = diagnostic_compiler(scope)
        env["AGBCC_ARM_PRE_HASH"] = func
        for key, value in probe.items():
            env["AGBCC_ARM_" + key] = f"{value}:{func}"
    path = Path(scope.workdir(func))
    with TemporaryDirectory(dir=path) as folder:
        directory = Path(folder)
        source = directory / "u.i"
        source.write_text(build.preprocess(src) if pre is None else pre)
        with source.open() as stream:
            child = subprocess.run([compiler, *options, "-quiet", "-da", "-dp", "-o", "u.s"], stdin=stream,
                                   cwd=directory, capture_output=True, text=True, env=env,
                                   timeout=scope.COMPILE_TIMEOUT)
        if child.returncode or "error:" in child.stderr:
            raise SystemExit(f"agbcc_arm failed on {src}\n{child.stderr[-1600:]}")
        for key in probe or {}:
            hits = re.findall(r"^ARM_" + key + r" (\S+) ", child.stderr, re.M)
            if hits != [func]:
                raise SystemExit(f"Expected one {key} replay on {func}, observed {hits}. Rebuild the ARM diagnostic.")
        sections = {}
        for stage in PASSES:
            dump = directory / ("gccdump." + stage)
            if not dump.exists():
                continue
            section = passdump.function_section(dump.read_text(), func)
            if section:
                sections[stage] = section
        if not sections:
            raise SystemExit(f"ARM compiler emitted no RTL for {func} in {src}")
        return sections, (directory / "u.s").read_text()


def require_plain(env):
    if env:
        raise SystemExit("ARM pass dumps use stock agbcc_arm and cannot apply Scope compiler knobs.")


def diff(left, right, stages):
    if not left or not right:
        raise SystemExit("No ARM pass data to compare.")
    if set(left) != set(right):
        missing = sorted(set(left) ^ set(right))
        raise SystemExit("Different ARM pass sets. Cannot compare " + ", ".join(missing))
    found = passdump.first_divergence(left, right, stages, first_pseudo=FIRST_PSEUDO)
    counts = [(p, n) for p, n in passdump.diff_counts(left, right, stages, first_pseudo=FIRST_PSEUDO) if n]
    return passdump.divergence_report(found, "A", "B", counts)


def why(scope, src, func, env, uid):
    require_plain(env)
    sections, _ = compile_sections(scope, src, func)
    print(f"{func}  stock ARM RTL for UID {uid}. No Thumb allocation diagnostics.")
    seen = False
    previous = None
    for stage, section in sections.items():
        entry = [text for _, u, text, _ in passdump.items(section) if u == uid]
        if len(entry) > 1:
            raise SystemExit(f"Ambiguous UID {uid} in {stage}")
        current = entry[0] if entry else None
        if current != previous:
            print(f"  {stage:10}  {current or '(gone)'}")
        seen |= current is not None
        previous = current
    if not seen:
        raise SystemExit(f"No RTL item numbered {uid} in {func}")
    return 0


def mark_asm(asm, func):
    """Map -dp UIDs to assembled addresses using zero-byte labels in just FUNC.
    Restrict this to compiler-supplied annotations. ARM pool expansion and
    multi-insn patterns need not have the same UID as their predecessor.
    """
    out, markers, active = [], {}, False
    for line in asm.splitlines(keepends=True):
        if line.rstrip() == func + ":":
            active = True
        elif line.lstrip().startswith(".size"):
            active = False
        if active:
            hit = re.search(r"@\s+(\d+)\s+\S+\s+\[length = \d+\]", line)
            if hit:
                name = f".scope_arm_{len(markers)}"
                markers[name] = int(hit[1])
                out.append(name + ":\n")
        out.append(line)
    if not markers:
        raise SystemExit(f"No ARM -dp annotations in {func}")
    return "".join(out), markers


def linked_function(scope, src, func, asm):
    """Resolve ARM .text normally. Refuse a shifted or unknown function."""
    build = scope.build
    with TemporaryDirectory(dir=scope.workdir(func)) as folder:
        base = os.path.relpath(Path(folder, "u"), scope.ROOT)
        assembly, obj, elf, binfile = (base + ext for ext in (".s", ".o", ".elf", ".bin"))
        text, markers = mark_asm(asm, func)
        Path(scope.ROOT, assembly).write_text(build.inline_macros(text) + "\t.text\n\t.align\t2, 0\n")
        build.sh(build.AS + ["-o", obj, assembly])
        address, _ = scope.check.link_object(obj, elf, syms=scope.elf_syms(),
                                             rodata_at={s: a for s, (a, _) in scope.owned_sections(src, func).items()})
        build.sh(["arm-none-eabi-objcopy", "-O", "binary", "-j", ".text", elf, binfile])
        data = Path(scope.ROOT, binfile).read_bytes()
        symbols = scope.symtab(obj)
        _, starts, sizes = scope.inventory()
        if func not in symbols or func not in starts or func not in sizes:
            raise SystemExit(f"No known ARM text range for {func}")
        offset = symbols[func][0]
        start = starts[func]
        if start != address + offset:
            raise SystemExit(f"Earlier ARM code moved {func}. Restore the other functions before comparing.")
        end = min((v for v, t in symbols.values() if t == "FUNC" and v > offset), default=len(data))
        uids = {symbols[label][0] - offset: uid for label, uid in markers.items() if label in symbols}
        rom = scope.rom_bytes()[scope.off(start):scope.off(start) + sizes[func]]
        return start, data[offset:end], rom, uids
