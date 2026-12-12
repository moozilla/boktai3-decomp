"""Read ARM pass dumps from the actual agbcc_arm compiler, without Thumb probes."""
from pathlib import Path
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


def compile_sections(scope, src, func):
    """Compile the whole original translation unit. No -g, trimming or pass knobs."""
    build = scope.build
    compiler = Path(scope.ROOT, build.compiler_for(src))
    if compiler.name != "agbcc_arm":
        raise SystemExit(f"{src} does not select agbcc_arm. Keep the COMPILER line in both copies.")
    options = build.cflags_for(src)
    path = Path(scope.workdir(func))
    with TemporaryDirectory(dir=path) as folder:
        directory = Path(folder)
        source = directory / "u.i"
        source.write_text(build.preprocess(src))
        with source.open() as stream:
            child = subprocess.run([compiler, *options, "-da", "-dp", "-o", "u.s"], stdin=stream,
                                   cwd=directory, capture_output=True, text=True,
                                   timeout=scope.COMPILE_TIMEOUT)
        if child.returncode or "error:" in child.stderr:
            raise SystemExit(f"agbcc_arm failed on {src}\n{child.stderr[-1600:]}")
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
