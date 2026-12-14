#!/usr/bin/env python3
"""Look inside agbcc at one draft: what really differs from the ROM, and where it came from.

  scope.py FILE.c [FUNC]        compile the draft, align it with the ROM, print the real differences
  scope.py FILE.c KNOB=V ...    the same with instrumented-compiler knobs set (a what-if)
  scope.py FILE.c SCOPE_NEIGHBORS_ASM=1 [FUNC]   keep the target draft C; other NONMATCHING blocks use ASM
  scope.py FILE.c spill         is the whole difference reload's spill rotation? (searches AGBCC_SPILL)
  scope.py FILE.c probe         is it one cse/gcse decision? (CSE_NOCANON, CSE_NOFOLLOW, AGBCC_NOPRE)
  scope.py FILE.c try V.c... | try KNOB=V...   score many variants (whole files, or one knob each;
                                shell globs and {a,b} expansion make the list), ~12 ms each, best first
  scope.py FILE.c why all       why on the first differing insn of each hunk
  scope.py FILE.c why UID       why insn UID has the operands it has: pass by pass, and for cse the
                                equivalence class and the canonical-register decision, with C lines
  scope.py FILE.c life NAME...  the insns flow counts toward a value's live length, by C line
  scope.py A.c vs B.c [FUNC]    two drafts' register allocation side by side (rank, priority, refs/live)
  scope.py FILE.c pins [FUNC]   cost of removing each pin / asm barrier of FUNC and its inline helpers, alone
                                and grouped (all, per helper, per variable); writes FUNC.no_pins.c; with none,
                                names the unit's do/while(0) statement macros FUNC uses
  scope.py census [CALLEE]      every pin/barrier in matched code grouped by the call it serves, with
                                clean and draft sites of the same call: missing helpers show up as groups
  scope.py rom FUNC|ADDR        FUNC's ROM listing with calls and literal symbols named (no draft needed)
  scope.py fields OFF... [STRUCT]  structs in include/ with members at these offsets (agbcc's own layout),
                                or STRUCT's member at each offset
  scope.py FILE.c shape         the diff with low registers blanked: order and instruction differences only
  scope.py FILE.c frame         stack slots, ROM against draft, with the pseudo (C variable) in each
  scope.py FILE.c inverse [FUNC] [--against EXACT.c]  infer priority races and missing local evictions
  scope.py FILE.c preorder      the ROM's order of PRE's spilled field addresses against gcse's hash table:
                                the table sizes (insn counts) and pseudo renumberings that give it, and the
                                body lines whose offsets an inline helper folds (fewer insns, same code)
  scope.py FILE.c FUNC dump PASS [--short] [--grep RE]   FUNC's RTL after one pass (dump --list: the passes);
                                dump --diff [A.c] B.c [PASS]: the first differing pass or just PASS
  scope.py FILE.c FUNC shapes LINE|TEXT [TARGET]   a fixed catalog of meaning-preserving rewrites of one
                                statement (swap, split/join, compound, temp, inline, separate, inner/outer
                                declaration, for/while/do, up/down, type, branches, postinc), each scored;
                                TARGET (notie:A:B, pri:A>B, reg:A:rN, pre:N) ranks the ones that flip that
                                compiler decision first
  scope.py FILE.c hoist         loop-invariant motion pass by pass: what loop.c moved out, what stayed, why
  scope.py FILE.c giv           loop strength reduction: each induction value, loop.c's benefit and decision
  scope.py FILE.c pre           gcse's PRE replacements: expression, where it is computed and inserted, the
                                line it replaced, and each one's AGBCC_NOPRE=k score
  scope.py FILE.c put SNIPPET.c [FUNC]   SNIPPET.c (FUNC's definition, with its structs/helpers above) in
                                place of FUNC's definition, then the score: no hand edits of the unit copy
  scope.py todo [N] [addr|prior|size]   functions with no C yet (phase 1), in ROM order
  scope.py twins [N] [all]      drafts (all: also no C) by their closest matched relative: twins first
  scope.py new FUNC             open FUNC: a draft in build/scope/work/ (its unit with a stub, or a twin's C)
  scope.py land FUNC [D.c] [--name NEW] [--note T] [--rom] [--nonmatching] [--allow-pins]   put a matching draft into
                                src/ (unit merge, or a new single-function file and the hidden boundary), check the
                                file, name it; --nonmatching: an unfinished draft under #ifdef NONMATCHING;
                                --allow-pins: land a match that adds pins or barriers (refused without it)
  scope.py rename FUNC NEW [--note T]   functions.csv and every C spelling of the old name or sub_ label
  scope.py like FUNC|ADDR [N]   matched functions whose ROM shares the most rare 3-insn windows with
                                FUNC's, with the calls and constants they share: whose C to read first
  scope.py insn UID [FUNC]      one RTL insn through every pass (from the last compile of FUNC)
                                (FILE.c FUNC insn/uses/life/vs/put ... also works: FUNC moves last)
  scope.py uses REG... [PASS...] [FUNC]   insns (uid@C line) using each pseudo after each pass

One compile with the instrumented agbcc (-g -dp -da) gives the code, the C line of every
instruction (DWARF), the RTL insn behind it (-dp) and the RTL after every pass (-da). Both
sides are disassembled the same way; literal loads compare by value and branches by where
they land after alignment, so offsets that only moved because code shifted are hidden and
counted rather than listed. Each differing draft instruction is tagged with its C line,
its insn uid and the pass that created that insn.

Speed: the first call starts a resident server (scope.py serve; SCOPE_SERVER=0 opts out) that keeps
the ROM and symbols loaded; search commands (probe, spill, pins, try) compile each variant through
an agbcc fork server in ~12 ms. scope.py fastcheck N checks those paths against ld.

Everything is kept in build/scope/FUNC/ for follow-up queries:
  diff.txt    the whole aligned listing     diff.json  the same rows, for jq
  u.s         agbcc output with insn uids   u.i.PASS   RTL after each pass
  stderr.txt  the compiler's stderr (knob traces such as CSE_DEBUG go here)
"""
import collections
import difflib
import glob
from functools import lru_cache
import json
import os
import pickle
import re
import shlex
import socket
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
TOOLS = os.path.dirname(HERE)
SOCK = os.path.join(os.path.dirname(TOOLS), "build", "scope", "serve.sock")
FORWARD = ("AGBCC_", "CSE_", "SCOPE_", "CPP")  # environment a command reads, sent with it to the server


def _client():
    """Run this command in the resident `scope.py serve` when one is up: it keeps the ROM, symbols,
    capstone and inventory warm, so a command costs its own work and not two Python startups and
    cache loads. Without one (or with SCOPE_SERVER=0), start one in the background for next time
    and run here. Returns the exit code, or None to run locally."""
    argv = sys.argv[1:]
    if (os.environ.get("SCOPE_SERVER") == "0" or os.environ.get("SCOPE_IN_SERVER") or os.environ.get("SCOPE_REEXEC")
            or os.environ.get("SCOPE_AGBCC") or (argv and argv[0] == "serve")):
        return None
    if len(SOCK) > 100:  # AF_UNIX path limit
        return None
    c = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    try:
        c.connect(SOCK)
    except OSError:
        c.close()
        try:
            os.makedirs(os.path.dirname(SOCK), exist_ok=True)
            log = open(SOCK[:-5] + ".log", "a")
            subprocess.Popen([sys.executable, os.path.abspath(__file__), "serve"], stdin=subprocess.DEVNULL,
                             stdout=log, stderr=log, start_new_session=True,
                             env={k: v for k, v in os.environ.items() if not k.startswith(FORWARD[:3])})
        except OSError:
            pass
        return None
    env = {k: v for k, v in os.environ.items() if k.startswith(FORWARD)}
    c.sendall((json.dumps({"argv": argv, "cwd": os.getcwd(), "env": env}) + "\n").encode())
    out = sys.stdout.buffer
    tail = b""
    while True:
        chunk = c.recv(65536)
        if not chunk:
            break
        data = tail + chunk
        cut = max(0, len(data) - 64)  # keep the end back: the exit trailer may straddle chunks
        out.write(data[:cut])
        out.flush()
        tail = data[cut:]
    c.close()
    m = re.search(rb"\0SCOPE-EXIT (-?\d+|RESTART)\n$", tail)
    if not m:
        out.write(tail)
        return 1
    out.write(tail[:m.start()])
    out.flush()
    return None if m.group(1) == b"RESTART" else int(m.group(1))


if __name__ == "__main__":
    try:
        _code = _client()
    except BrokenPipeError:  # `scope.py ... | head`
        os.dup2(os.open(os.devnull, os.O_WRONLY), sys.stdout.fileno())
        _code = 0
    if _code is not None:
        sys.exit(_code)

try:
    import capstone
except ImportError:  # the project venv has it
    venv = os.path.join(os.path.dirname(TOOLS), "build", "venv", "bin", "python")
    if os.path.exists(venv) and not os.environ.get("SCOPE_REEXEC"):
        os.environ["SCOPE_REEXEC"] = "1"
        os.execv(venv, [venv] + sys.argv)
    sys.exit("scope.py needs capstone (build/venv)")

sys.path.insert(0, TOOLS)
if HERE not in sys.path:  # also support python -m tools.scope.scope
    sys.path.insert(0, HERE)
import artifacts  # noqa: E402
import build  # noqa: E402
import check  # noqa: E402
from romlib import ROOT, load_rom, off, rom_data_ranges  # noqa: E402
from source_layout import resolve

INSTR = os.environ.get("SCOPE_AGBCC") or os.path.join(ROOT, "build", "scope", "agbcc", "gcc", "agbcc")  # tools/scope/build_agbcc.sh; SCOPE_AGBCC: an experimental build
PASSES = ["rtl", "jump", "cse", "addressof", "gcse", "loop", "cse2", "flow", "combine", "regmove",
          "lreg", "greg", "jump2", "mach"]
PASS_NOTE = {"greg": "greg/reload", "mach": "mach (late split/reorg)"}
CS = capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_THUMB)
CS_ARM = capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_ARM)


# ---------------------------------------------------------------- compile

CACHE = os.path.join(ROOT, "build", "scope", "cache")
# SCOPE_RUN=NAME keeps a worker's per-function traces apart from another worker on the same function
WORK = os.path.join(ROOT, "build", "scope", os.environ.get("SCOPE_RUN", ""))
CLANG = "/Library/Developer/CommandLineTools/usr/bin/clang"
if sys.platform == "darwin" and "CPP" not in os.environ and os.path.exists(CLANG):
    build.CPP = [CLANG, "-E"]  # same output as `cc -E`, without the xcrun shim


_MEMO = {}


def write_cache(path, value):
    """Publish a complete pickle, even when different PID namespaces share this cache."""
    with tempfile.TemporaryDirectory(dir=os.path.dirname(path), prefix="cache-") as temp:
        tmp = os.path.join(temp, "entry")
        with open(tmp, "wb") as f:
            pickle.dump(value, f)
        os.replace(tmp, path)


def cached(name, key_paths, make):
    """make() memoised in memory and on disk, keyed by the paths' mtimes and sizes
    (the ROM ELF changes only on a full build)."""
    key = "|".join(f"{p}:{st.st_ino}:{st.st_mtime_ns}:{st.st_ctime_ns}:{st.st_size}"
                   for p in key_paths for st in [os.stat(p)])
    if _MEMO.get(name, (None,))[0] == key:
        return _MEMO[name][1]
    path = os.path.join(CACHE, name + ".pickle")
    try:
        with open(path, "rb") as f:
            k, value = pickle.load(f)
        if k != key:
            raise ValueError
    except (OSError, ValueError, EOFError, pickle.UnpicklingError):
        value = make()
        os.makedirs(CACHE, exist_ok=True)
        write_cache(path, (key, value))
    _MEMO[name] = (key, value)
    return value


def by_dumps(*files):
    """Memoise f(wd, ...) on the stamps (mtime, size) of FILES in WD (a "*" entry: every u.i.PASS), so the
    explainers can ask for names, uids and insn lists per insn without re-reading the dumps: `why all`
    on a big unit spent most of its time there."""
    def deco(f):
        memo = {}
        def wrapper(wd, *args):
            paths = [os.path.join(wd, "u.i." + p) for p in PASSES] if "*" in files else []
            paths += [os.path.join(wd, n) for n in files if n != "*"]
            if "{pass}" in "".join(files):
                paths = [os.path.join(wd, n.format(**{"pass": args[0]})) for n in files]
            key = (wd, args) + tuple((st.st_ino, st.st_mtime_ns, st.st_ctime_ns, st.st_size) if st else None
                                     for st in (os.stat(p) if os.path.exists(p) else None for p in paths))
            if key not in memo:
                if len(memo) > 256:
                    memo.clear()
                memo[key] = f(wd, *args)
            v = memo[key]
            return v.copy() if isinstance(v, (dict, list)) else v  # callers may extend what they get
        wrapper.__doc__ = f.__doc__
        return wrapper
    return deco


def elf_syms():
    elf = os.path.join(ROOT, "build", "boktai3.elf")
    ram = os.path.join(ROOT, "symbols", "ram.csv")
    functions = os.path.join(ROOT, "symbols", "functions.csv")

    def resolve():
        syms = check.elf_symbols()
        # Match check.link_object's fallback for RAM names added since the
        # last combined build. Preserve the ELF's existing bindings.
        for name, address in build.ram_symbols().items():
            syms.setdefault(name, (address, "OBJECT"))
        return syms

    return cached("elf_symbols", [elf, ram, functions, check.__file__, __file__], resolve)


@lru_cache(maxsize=512)
def _unit_spans(src, func, stamp):
    """Only infer an untracked copy's unit from a unique function-named file."""
    if not src.startswith("src/") and func:
        import csv
        with open(os.path.join(ROOT, "symbols", "c_rodata.csv"), newline="") as inp:
            rows = csv.DictReader(line for line in inp if not line.startswith("#"))
            owners = {r["unit"] for r in rows if os.path.basename(r["unit"]) == func + ".c"}
        if len(owners) != 1:
            return {}
        src = owners.pop()
    return check.c_rodata(src)


def owned_sections(src, func=None, rom=None):
    """Place a unit's own strings and data exactly where check.py would."""
    src = os.path.relpath(os.path.join(ROOT, src), ROOT)
    path = os.path.join(ROOT, "symbols", "c_rodata.csv")
    try:
        st = os.stat(path)
    except FileNotFoundError:
        return {}
    stamp = st.st_ino, st.st_mtime_ns, st.st_ctime_ns, st.st_size
    spans = _unit_spans(src, None, stamp) if src.startswith("src/") else _unit_spans("", func, stamp)
    if not spans:
        return {}
    if rom is None:
        rom = rom_bytes()
    return {key: (a, rom[off(a):off(b)]) for key, (a, b) in spans.items()}


def inventory():
    # progress_functions.csv holds the starts (a newly registered hidden function shortens its neighbor)
    deps = [os.path.join(ROOT, "symbols", f) for f in ("functions.csv", "progress_functions.csv")]
    by_label, addr, sizes = cached("inventory", deps + [os.path.join(ROOT, "build", "boktai3.elf")],
                                   lambda: tuple(check.inventory()))
    return by_label, addr, sizes


_LOCKS = {}


def workdir(func):
    """build/scope/[RUN/]FUNC, locked for the rest of this command: two commands on one function
    under one SCOPE_RUN would overwrite each other's dumps, so the second waits for the first."""
    import fcntl
    d = os.path.join(WORK, func)
    os.makedirs(d, exist_ok=True)
    if d not in _LOCKS:
        fd = os.open(os.path.join(d, ".lock"), os.O_RDWR | os.O_CREAT, 0o644)
        try:
            fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            print(f"(waiting: another scope command is using {os.path.relpath(d, ROOT)})", file=sys.stderr, flush=True)
            fcntl.flock(fd, fcntl.LOCK_EX)
        _LOCKS[d] = fd
    return d


def nonmatching_func(src, strict=False):
    """The function a draft file is about: a workspace draft's own (build/scope/work/FUNC.c, from `new`,
    or any copy of it, by its `// scope: write FUNC here` marker), else the first definition inside
    #ifdef NONMATCHING. STRICT (a verdict such as `try`): a matched unit of several functions gives
    None unless the last-scoped function is one of them, never a guess at its last definition (a try
    batch scored a matched neighbor that way and printed MATCH for every variant)."""
    text = open(os.path.join(ROOT, src)).read()
    ws = os.path.relpath(os.path.join(ROOT, src), os.path.join(WORK, "work"))
    if not ws.startswith(".."):
        name = os.path.basename(ws).split(".")[0]
        if re.search(rf"\b{re.escape(name)}\s*\([^;{{]*\)\s*\{{", text):
            return name
    m = re.search(r"^// scope: write (\w+) here", text, re.M)  # `new`'s marker: also in copies made for try
    if m:
        return m.group(1)
    run = os.environ.get("SCOPE_RUN")  # a campaign worker's assignment, when it is drafted in this file
    if run and any(re.search(rf"^[A-Za-z_][\w \*]*?\b{re.escape(run)}\s*\(", b, re.M)
                   for b in re.findall(r"#ifdef NONMATCHING(.*?)#else", text, re.S)):
        return run
    m = re.search(r"#ifdef NONMATCHING(.*?)#else", text, re.S)
    body = m.group(1) if m else text  # a matched file: its last non-inline, non-static definition
    defs = re.findall(r"^[A-Za-z_][\w \*]*?\b(\w+)\s*\([^;{]*\)\s*\{", body, re.M)
    defs = [d for d in defs if not re.search(r"\b(inline|static)\b.*\b" + d + r"\b", body)]
    if not m and len(defs) > 1 and last_func() in defs:
        return last_func()  # a matched unit: the function `scope.py FILE FUNC` looked at last
    if strict and not m and len(defs) > 1:
        return None
    return defs[-1] if defs else None


def rom_name(src, func):
    """The ROM-side name of the draft: its INCLUDE_ASM in the #else branch (names may lag the C)."""
    _, addr, _ = inventory()
    if func in addr:
        return func
    text = open(os.path.join(ROOT, src)).read()
    # Friendly C names need the INCLUDE_ASM from their own block, not the
    # first draft in a multi-function unit.
    names = []
    for m in re.finditer(r"#ifdef NONMATCHING(.*?)#else(.*?)#endif", text, re.S):
        if re.search(r"\b%s\s*\([^;{}]*\)\s*\{" % re.escape(func), m.group(1)):
            names = re.findall(r'INCLUDE_ASM\(\s*"[^"]*"\s*,\s*(\w+)\s*\)', m.group(2))
            break
    hit = next((n for n in names if n in addr), None)
    for alias in re.findall(r"^#define[ \t]+" + re.escape(func) + r"[ \t]+(\w+)[ \t]*(?://[^\n]*)?$", text, re.M):
        hit = hit or (alias if alias in addr else None)  # `#define Name sub_ADDR` in a matched file
    if hit is None and re.fullmatch(r"sub_[0-9A-Fa-f]{8}", func):  # an address name renamed since
        hit = next((n for n, a in addr.items() if a == int(func[4:], 16)), None)
    return hit or func


def kref(wd, func, x):
    """How a what-if knob should name pseudo X: its C variable name when that is unique (names survive
    edits; numbers shift), else the number."""
    x = local_quantity_owners(wd, func).get(x, x)
    pn = pseudo_names(wd, func)
    n = pn.get(x)
    if n and re.fullmatch(r"[A-Za-z_]\w*(#\d+)?", n) and list(pn.values()).count(n) == 1:
        return n
    return str(x)


def resolve_knobs(src, func, env):
    """Resolve C variable names in pseudo knobs after one unknobbed compile."""
    env = dict(env or {})
    # Unprefixed diagnostic names otherwise reach the compiler as unrelated
    # environment variables, producing a plausible but unchanged comparison.
    for key in ("FORCE", "PRI", "NOTIE", "COMBKEEP", "NOEQUIV", "NOREG", "MOVE"):
        if key in env:
            sys.exit(f"{key}: use AGBCC_{key}; unprefixed knobs have no effect")
    # A knob set in the environment (`AGBCC_NOEQUIV=36 scope.py FILE.c`) reaches the -g compile through
    # os.environ, but the fork server's compile only sees the knobs passed with each request: copy them all
    # into ENV, so the build's (no -g) bytes get them too. Without this the plain compile ran without the
    # knob and scope reported "-g changes agbcc's code" for what was the knob's effect.
    for k, v in os.environ.items():
        if (k.startswith(("AGBCC_", "CSE_")) and k not in ("AGBCC_SERVER", "AGBCC_DUMPPRI", "AGBCC_EXTRA")
                and k not in env and v and " " not in v):
            env[k] = v
    if env.get("AGBCC_FORCE"):
        # Accept the register spellings printed by allocation explanations.
        # The compiler parses decimal register numbers, so passing r6 through
        # silently disables the request.
        aliases = {"sb": 9, "sl": 10, "fp": 11, "ip": 12,
                   "sp": 13, "lr": 14, "pc": 15}
        entries = []
        for entry in env["AGBCC_FORCE"].split(","):
            pseudo, reg = entry.split(":", 1)
            if re.fullmatch(r"r(?:[0-9]|1[0-5])", reg):
                reg = reg[1:]
            elif reg in aliases:
                reg = str(aliases[reg])
            if not reg.isdigit() or not 0 <= int(reg) <= 15:
                sys.exit(f"AGBCC_FORCE: unknown register {reg!r}")
            entries.append(f"{pseudo}:{reg}")
        env["AGBCC_FORCE"] = ",".join(entries)
    pseudo_knobs = ("AGBCC_PRI", "AGBCC_FORCE", "AGBCC_COMBKEEP", "AGBCC_NOEQUIV",
                    "CSE_KEEP", "CSE_NOCANON", "AGBCC_NOREG")
    keys = [k for k in pseudo_knobs if re.search(r"(^|,)=?[A-Za-z_]", env.get(k, ""))]
    if not keys:
        return env
    saved = {k: os.environ.pop(k) for k in keys if k in os.environ}
    try:
        compile_draft(src, func, {k: v for k, v in env.items() if k not in keys})
    finally:
        os.environ.update(saved)
    wd = workdir(func)
    rev = {}
    for p, n in pseudo_names(wd, func).items():
        rev.setdefault(n, []).append(p)
    local_owners = local_quantity_owners(wd, func)
    def sub(tok):
        name, separator, rest = tok.partition(":")
        if name.isdigit():
            return tok
        if len(rev.get(name, [])) != 1:
            sys.exit(f"{name}: " + (f"names pseudos {rev[name]}; use a number" if name in rev else
                                     f"no pseudo by that name (known: {', '.join(sorted(rev))[:300]})"))
        pseudo = rev[name][0]
        return f"{local_owners.get(pseudo, pseudo)}{separator}{rest}"
    out = dict(env, **{k: ",".join(sub(t) for t in env[k].split(",")) for k in keys})
    print("  knobs: " + " ".join(f"{k}={out[k]}" for k in keys), file=sys.stderr)
    return out


def compile_draft(src, func, env=None):
    """Compile with the instrumented agbcc; return (bytes, address, info) for FUNC.
    ENV adds knob settings (CSE_NOCANON=N, AGBCC_FORCE=..., see tools/scope/build_agbcc.sh).
    The dumps, uids and DWARF lines come from a -g compile. Without knobs the bytes are the real
    build's (no -g): where -g changes the code, those win and info["g_differs"] is set."""
    # Resolve C names before the diagnostic compile. Resolving afterwards
    # recompiles the baseline and overwrites the knobbed RTL and traces.
    env = resolve_knobs(src, func, env)
    mine, a, info = compile_draft_g(src, func, env)
    if needs_g(env):  # a knob naming insn uids: the -g compile is the only one it means anything in
        if g_sensitive(src, func):
            info["g_only"] = True
            print(f"note: -g changes agbcc's code for {func}, and {', '.join(k for k in UID_KNOBS if env.get(k))}"
                  " names insn uids, which only the -g compile has: these bytes are the -g compile's with the"
                  " knob, not the build's. A MATCH here does not say the build would match.", file=sys.stderr)
        return mine, a, info
    plain = fast_compile(src, func, env, plain=True)
    if plain is not None and plain[0] != mine:
        if func not in _G_WARNED:
            _G_WARNED.add(func)
            _, _, sizes = inventory()
            g_match = mine == rom_bytes()[off(a):off(a) + sizes[rom_name(src, func)]]
            print(f"note: -g changes agbcc's code for {func}; the bytes here are the real build's (no -g),"
                  " so C lines and insn uids in this listing are approximate"
                  + ("; the -g compile MATCHES the ROM, so knobs that name insn uids (only -g has them) say"
                     " nothing here: find what -g changes (loop.c reads line notes: under -g a `break;` on its own line"
                     " keeps a loop from being reversed; the build does the same for a loop left through"
                     " `goto`, README fact 40)"
                     if g_match else ""), file=sys.stderr)
        info.update(data=plain[2], lines={}, g_differs=True)
        mine = plain[0]
    return mine, a, info


_G_WARNED = set()
_UNINIT_WARNED = set()


@lru_cache(maxsize=4)
def _address_functions(text):
    """Syntax only. Test membership against the current inventory at every use."""
    if "sub_" not in text:
        return ()
    return tuple((m[1], int(m[2], 16)) for m in re.finditer(
        r"^[^\n;#{}]*\b(sub_([0-9A-Fa-f]{8}))\s*\([^;{]*\)\s*\{", text, re.M))


def source_group(src, func, text=None):
    """Include address-named definitions hidden inside FUNC's inventory span.

    Some inventory entries include unlabeled trailing functions as byte data. A
    draft can recover them as ordinary C definitions without changing symbols.
    They remain part of the original span's byte-exact acceptance check.
    """
    name = rom_name(src, func)
    own = [func, name]
    _, addresses, sizes = inventory()
    if name not in addresses:
        return tuple(own)
    lo, hi = addresses[name], addresses[name] + sizes[name]
    if text is None:
        text = open(os.path.join(ROOT, src)).read()
    for n, addr in _address_functions(text):
        if lo < addr < hi and n not in addresses and n not in own:
            own.append(n)
    return tuple(own)


def arm_unit_exit(src, func):
    """Reject commands that assume Thumb register classes or Thumb code."""
    if os.path.basename(build.compiler_for(src)) == "agbcc_arm":
        sys.exit(f"{func} in {src} is an ARM unit. This command requires Thumb agbcc."
                 " Use dump, why UID or preorder for ARM, and tools/check.py for stock validation.")


def diagnostic_source(pre, own):
    """PRE as the dump compile needs it for FUNC: everything after FUNC's body cut (agbcc compiles a
    function at a time), and the bodies of earlier functions that are not inline replaced by their
    prototype, so agbcc neither compiles nor dumps them. Insn uids and pseudo numbers restart in each
    function, so FUNC's dumps are the same (checked with SCOPE_TRIM=0 against the whole unit); the
    whole unit cost 2.3 s per compile in Nidhoggr_ApplyPartDamage's 4,000 lines. Data, declarations and
    inline helpers stay. None when FUNC's definition is not found (compile the unit as it is)."""
    import fast
    parts = fast.split_source(pre, own)
    if parts is None:
        return None
    prefix, body = parts
    out, i = [], 0
    for m in re.finditer(r"^([^\n;#{}()]*\b(\w+)\s*\([^;{}]*\))\s*\{", prefix, re.M):
        if m.start() < i or re.match(r"\s*(typedef|struct|union|enum)\b", m.group(1)):
            continue
        end = fast.body_end(prefix, m.end() - 1)
        if end > len(prefix):
            break
        # A formatter can put the return type (and inline qualifier) on the
        # preceding line. The function-name match then starts too late to see
        # it. Inspect the whole declaration since the previous C boundary.
        declaration_start = max(prefix.rfind(token, i, m.start()) for token in ";{}") + 1
        declaration = prefix[max(i, declaration_start):m.end(1)]
        is_inline = re.search(r"\b(?:inline|__inline|__inline__)\b", declaration)
        if is_inline or m.group(1)[:1].isspace():  # a helper FUNC may inline: kept whole
            out.append(prefix[i:end])
        else:
            out.append(prefix[i:m.start()] + m.group(1) + ";" + "\n" * prefix.count("\n", m.end(1), end))
        i = end
    return "".join(out) + prefix[i:] + body + "\n"


COMPILE_TIMEOUT = float(os.environ.get("SCOPE_COMPILE_TIMEOUT", 300))


_WORK_COUNTS = collections.Counter()


def _event(stage):
    _WORK_COUNTS[stage] += 1


def _run():
    _WORK_COUNTS.clear()
    try:
        return main()
    finally:
        if os.environ.get("SCOPE_STATS") == "1":
            print("scope counts " + json.dumps(dict(_WORK_COUNTS), sort_keys=True), file=sys.stderr)


def _diagnostic_product(src, func, env, wd, pre, own, *, reusable=True, complete=False):
    """Restore all observable compiler outputs or make a fresh set.
    Keep the exact cpp output in the key, before any neighbor trimming."""
    names = os.path.join(wd, "names.txt")
    child_env = {**os.environ, "AGBCC_DUMPPRI": names, "AGBCC_CROSS_TRACE": "1", **env}
    trim = not complete and os.environ.get("SCOPE_TRIM") != "0"
    flags = build.cflags_for(src)
    extra = ["-g", "-ffix-debug-line", "-dp", "-da", "-Wuninitialized", "u.i", "-o", "u.s"]
    files = ["u.i", "u.s", "stderr.txt", "names.txt"] + ["u.i." + p for p in PASSES]
    paths = [os.path.join(wd, name) for name in files]
    key = None
    if (reusable and artifacts.enabled() and artifacts.flags_safe(flags) and "AGBCC_DUMPPRI" not in env
            and "AGBCC_SERVER" not in child_env):
        knobs = {k: v for k, v in child_env.items() if k.startswith(("AGBCC_", "CSE_"))}
        args = [wd, flags, extra, files, trim, func, rom_name(src, func), own]
        key = artifacts.key("diagnostic", pre, args, knobs, [INSTR])
        product = artifacts.store(CACHE).get(key, len(paths))
        if product and all(data is not None for data in product[:3]):
            for path, data in zip(paths, product):
                if data is not None:
                    with open(path, "wb") as output:
                        output.write(data)
                elif os.path.exists(path):
                    os.remove(path)
            _event("diagnostic_hit")
            return product[0].decode(), 0, product[2].decode()
    if trim:
        pre = diagnostic_source(pre, own) or pre
    with open(os.path.join(wd, "u.i"), "w") as stream:
        stream.write(pre)
    for p in PASSES:
        try:
            os.remove(os.path.join(wd, "u.i." + p))
        except FileNotFoundError:
            pass
    if os.path.exists(names):
        os.remove(names)
    # -Wuninitialized changes no code (150 units compared); a draft reading a variable it never set
    # compiles to plausible bytes, so say so
    # Use assembler label differences for DWARF lengths. The legacy size
    # estimator undercounts some large inline line programs (dwarf2out.c:
    # size_of_line_info); its truncated unit then breaks the line reader.
    try:
        _event("diagnostic")
        r = subprocess.run([INSTR, *flags, *extra], cwd=wd, capture_output=True, text=True,
                           timeout=COMPILE_TIMEOUT, env=child_env)
    except subprocess.TimeoutExpired:
        sys.exit(f"COMPILE FAILED: agbcc ran past {COMPILE_TIMEOUT:.0f} s on {src} (SCOPE_COMPILE_TIMEOUT sets the limit)")
    with open(os.path.join(wd, "stderr.txt"), "w") as stream:
        stream.write(r.stderr)
    if r.returncode or "error" in r.stderr:
        return pre, r.returncode, r.stderr
    # The dumps hold every function of the unit, and insn uids restart in each one: keep only FUNC's
    # section, so uid lookups (why, insn, probe, uses) cannot land in another function.
    for p in PASSES:
        path = os.path.join(wd, "u.i." + p)
        if not os.path.exists(path):
            continue
        with open(path) as stream:
            dump = stream.read()
        parts = re.split(r"(?m)^(?=;; Function \w+)", dump)
        mine = [x for x in parts if re.match(r";; Function (\w+)", x)
                and re.match(r";; Function (\w+)", x).group(1) in (func, rom_name(src, func))]
        if mine and len(parts) > 2:
            with open(path, "w") as stream:
                stream.write(parts[0] + "".join(mine))
    if key is not None:
        values = []
        for path in paths:
            try:
                with open(path, "rb") as stream:
                    values.append(stream.read())
            except FileNotFoundError:
                values.append(None)
        artifacts.store(CACHE).put(key, values)
    return pre, r.returncode, r.stderr


def _assemble_diagnostic(wd, rel, text):
    import fast
    asm = text + "\t.text\n\t.align\t2, 0\n"
    with open(os.path.join(wd, "a.s"), "w") as stream:
        stream.write(asm)
    path = os.path.join(wd, "u.o")
    key = None
    if artifacts.enabled() and artifacts.assembler_safe(build.AS) and fast.self_contained(asm):
        key = artifacts.key("diagnostic-asm", asm, [ROOT, rel, build.AS], {}, [build.AS[0]])
        product = artifacts.store(CACHE).get(key, 1)
        if product and product[0]:
            with open(path, "wb") as stream:
                stream.write(product[0])
            _event("assembly_hit")
            return product[0]
    _event("assembly")
    build.sh(build.AS + ["-o", f"{rel}/u.o", f"{rel}/a.s"])
    with open(path, "rb") as stream:
        obj = stream.read()
    if key is not None:
        artifacts.store(CACHE).put(key, [obj])
    return obj


def compile_draft_g(src, func, env=None, *, complete=False):
    arm_unit_exit(src, func)
    env = resolve_knobs(src, func, env)
    wd = workdir(func)
    pre = preprocess(src, env, func)
    own = source_group(src, func)
    pre, returncode, stderr = _diagnostic_product(src, func, env, wd, pre, own, complete=complete)
    uninit = []
    for blk in re.split(r"(?m)^(?=.*In function `)", stderr):
        m = re.search(r"In function `(\w+)'", blk)
        if m and m.group(1) in (func, rom_name(src, func)):
            uninit += re.findall(r":(\d+): warning: `(\w+)' might be used uninitialized", blk)
    if uninit and func not in _UNINIT_WARNED:
        _UNINIT_WARNED.add(func)
        print("note: agbcc: " + ", ".join(f"`{v}' (line {ln})" for ln, v in uninit) + f" might be used"
              f" uninitialized in {func}; inspect its definition and uses",
              file=sys.stderr)
        for _, v in uninit:
            if re.search(r"\b" + re.escape(v) + r'\s+asm\s*\(\s*"r7"\s*\)', pre):
                print(f"  `{v}' is bound to r7, Thumb's eliminable frame pointer: reload can replace"
                      " this binding with sp + an offset even when C initialized it. Remove the r7"
                      " binding before diagnosing this warning (agbcc gcc/thumb.h:581-600).",
                      file=sys.stderr)
    if returncode or "error" in stderr:
        errs = [ln.replace(ROOT + os.sep, "") for ln in stderr.splitlines() if ln.strip()]
        # the errors first: other functions' warnings would push them past the shown lines
        hard = [e for e in errs if re.search(r":\d+: (?!warning)", e)]
        if hard:
            nwarn = sum(1 for e in errs if re.search(r":\d+: warning", e))
            errs = hard + ([f"(and {nwarn} warning(s), not shown)"] if nwarn else [])
        hint = ("\n  (agbcc is C89: in each block, declarations come before statements)"
                if any("parse error" in e or "syntax error" in e for e in errs) else "")
        context = neighbor_failure(src, func, stderr)
        sys.exit(f"COMPILE FAILED: agbcc rejected {src}:\n" + "\n".join("  " + e for e in errs[:15]) + hint + context)
    asm = open(os.path.join(wd, "u.s")).read()
    text = re.sub(r"^(\w+):\n", lambda m: f"{m.group(1)}:\n\t.global {m.group(1)}__addr\n{m.group(1)}__addr:\n"
                  if not m.group(1).startswith(".") else m.group(0), asm, flags=re.M)
    # Inline the macros a top-level asm() includes: gas sometimes misreads the included file's first
    # line (an @ comment) depending on where the .include falls in its input buffer, so the same C
    # failed or assembled depending on the -g/-dp output's size.
    macros = open(os.path.join(ROOT, "asm", "macros.inc")).read()
    text = re.sub(r'^\s*\.include\s+"asm/macros\.inc"\s*$', lambda m: macros, text, flags=re.M)
    # agbcc -g can leave a DWARF location naming a label it deleted (`.4byte .LC2` in .debug_info
    # only); the real build has no -g, so define such labels when no code refers to them.
    dbg = text.find("\t.section\t.debug")
    if dbg >= 0:
        defined = set(re.findall(r"^(\.L\w+):", text, re.M))
        code_refs = set(re.findall(r"(\.L\w+)\b", text[:dbg]))
        dangling = sorted(set(re.findall(r"(\.L\w+)\b", text[dbg:])) - defined - code_refs)
        text += "".join(f"\t.set\t{n}, 0\n" for n in dangling)
    # A call to another function defined in this unit lands where that function's draft sits, which
    # earlier drafts of other sizes move: send such calls to the callee's ROM address instead, so
    # they compare like calls to outside symbols (a phantom bl difference otherwise).
    _, addr_all, _ = inventory()
    local = set(re.findall(r"^\t\.type\t\s*(\w+),function", text, re.M)) - set(own)
    for n in sorted(local):
        a_rom = addr_all.get(n)
        if a_rom is not None and re.search(rf"^\tbl\t{n}\b", text, re.M):
            text = re.sub(rf"^(\tbl\t){n}\b", rf"\g<1>{n}__rom", text, flags=re.M)
            text += f"\t.set\t{n}__rom, 0x{a_rom | 1:08X}\n"
    rel = os.path.relpath(wd, ROOT)
    obj = _assemble_diagnostic(wd, rel, text)
    # Place FUNC at its ROM address from the object itself (fast.py: relocations, mapping symbols and
    # DWARF lines in Python); the linker path below remains for objects it cannot resolve.
    import fast
    _, addr_all, _ = inventory()
    a = addr_all[rom_name(src, func)]
    sections = owned_sections(src, func)
    used = set()
    code, start, funcs, missing = fast.place(obj, own, elf_syms(), a, sections, used=used)
    if used and missing and not complete and os.environ.get("SCOPE_TRIM") != "0":
        # Earlier function bodies can contribute strings. Restore them
        # before trusting the offset of a later reference.
        return compile_draft_g(src, func, env, complete=True)
    if code is not None and not missing and os.environ.get("SCOPE_LINK") != "1":  # SCOPE_LINK=1: the ld path
        names = [n for _, n in funcs]
        obj_name = next(n for n in own if n in names)
        return code, a, {"obj_offset": start, "wd": wd, "env": env or {}, "obj_name": obj_name,
                         "data": fast.place.data, "lines": fast.dwarf_lines(obj)}
    # Link so FUNC itself sits at its ROM address: the drafts before it in a multi-function unit
    # compile to their own sizes, and linking the first function at its address would shift every
    # call FUNC makes to an outside symbol (bl targets off by the size difference).
    pre_syms = sorted((v & ~1, n) for n, (v, t) in symtab(os.path.join(wd, "u.o")).items() if t == "FUNC")
    want = next((v for v, n in pre_syms if n in (func, rom_name(src, func))), None)
    link_at = None
    if want is not None and pre_syms:
        _, addr0, _ = inventory()
        a0 = addr0.get(rom_name(src, func))
        if a0 is not None:
            link_at = a0 - (want - pre_syms[0][0])
    check.link_object(f"{rel}/u.o", f"{rel}/u.elf", syms=elf_syms(), address=link_at,
                      rodata_at={key: sections[key][0] for key in used})
    if used:
        with open(os.path.join(wd, "u.elf"), "rb") as stream:
            linked = stream.read()
        layout = {s["name"]: s for s in fast.elf_sections(linked)}
        for key in sorted(used):
            sec = layout.get(key)
            if not sec or not fast.data_matches(linked[sec["off"]:sec["off"] + sec["size"]], sections[key][1]):
                sys.exit(f"{src}: referenced {key} differs from ROM. Check the full unit with tools/check.py.")
    build.sh(["arm-none-eabi-objcopy", "-O", "binary", "-j", ".text", f"{rel}/u.elf", f"{rel}/u.bin"])
    whole = open(os.path.join(wd, "u.bin"), "rb").read()
    syms = sorted((v, n) for n, (v, t) in symtab(os.path.join(wd, "u.o")).items() if t == "FUNC")
    names = [n for _, n in syms]
    obj_name = next((n for n in (func, rom_name(src, func)) if n in names), names[0] if len(names) == 1 else None)
    if obj_name is None:
        sys.exit(f"{func} is not in the object (functions: {', '.join(names)})")
    start = next(v for v, n in syms if n == obj_name) & ~1
    end = next((v & ~1 for v, n in syms if (v & ~1) > start), len(whole))
    base = syms[0][0] & ~1
    _, addr, _ = inventory()
    a = addr[rom_name(src, func)]
    return whole[start - base:end - base], a, {"obj_offset": start, "wd": wd, "env": env or {}, "obj_name": obj_name}


def symtab(obj):
    out = {}
    for ln in build.sh(["arm-none-eabi-readelf", "-sW", obj]).splitlines():
        p = ln.split()
        if len(p) == 8 and p[0][:-1].isdigit() and p[6] != "UND":
            out.setdefault(p[7], (int(p[1], 16), p[3]))
    return out


def mapping_ranges(obj, start, size):
    """Data ranges of the draft's code, from the assembler's $d/$t mapping symbols."""
    marks = []
    for ln in build.sh(["arm-none-eabi-readelf", "-sW", obj]).splitlines():
        p = ln.split()
        if len(p) == 8 and p[7] in ("$d", "$t") and p[6] != "UND":
            marks.append((int(p[1], 16), p[7]))
    marks.sort()
    data, cur, at = [], "$t", start
    for v, k in marks + [(start + size, "$end")]:
        if v <= start:
            cur = k
            continue
        if v > start + size:
            v = start + size
        if cur == "$d" and v > at:
            data.append((at - start, v - start))
        at, cur = v, k
        if v >= start + size:
            break
    return data


def rom_pool_ranges(code, addr, arm=False):
    """Fallback: literal-pool words found from pc-relative loads."""
    data = set()
    if arm:  # ldr rN, [pc, #+-imm12]
        for i in range(0, len(code) - 3, 4):
            w = int.from_bytes(code[i:i + 4], "little")
            if w & 0x0F7F0000 == 0x051F0000:
                t = i + 8 + (w & 0xFFF if w & (1 << 23) else -(w & 0xFFF))
                if 0 <= t < len(code):
                    data.add(t)
        return sorted((t, t + 4) for t in data)
    for i in range(0, len(code) - 1, 2):
        h = int.from_bytes(code[i:i + 2], "little")
        if any(t <= i < t + 4 for t in data):
            continue  # a pool word's halfword (0x08604A48 holds 0x4A48, an `ldr r2, [pc]`) is not a load
        if h & 0xF800 == 0x4800:
            t = ((addr + i + 4) & ~3) + (h & 0xFF) * 4 - addr
            if 0 <= t < len(code):
                data.add(t)
    return sorted((t, t + 4) for t in data)


def rom_data(func, addr, code, arm=False):
    """The ROM function's data ranges: its generated assembly's, or (a function the disassembler
    left as .incbin has no labels at all) the literal pools its pc-relative loads reach."""
    if os.environ.get("SCOPE_POOL_SCAN") == "1":
        # Explicit diagnostic override when generated assembly labels reachable code as .word.
        # Byte acceptance still compares the original ROM span without modification.
        return rom_pool_ranges(code, addr, arm)
    found = rom_data_ranges(func, addr)
    if not found or not (found[0] or found[1]):
        return rom_pool_ranges(code, addr, arm)
    labeled, blobs = found
    # the disassembler's data labels are exact; bytes it left as .incbin get the pool scan
    pools = [r for r in rom_pool_ranges(code, addr, arm) if any(a <= r[0] < b for a, b in blobs)]
    return sorted(set(labeled) | set(pools))


def is_arm(name, addr, index=None):
    """FUNC is ARM code: its functions.csv mode, or its unit is built with agbcc_arm."""
    import land
    if any(a == addr and m == "arm" for a, m in arm_starts()):
        return True
    kind, dest, _ = land.where(ROOT, name, addr, index)
    path = os.path.join(ROOT, dest)
    return kind == "unit" and "// COMPILER: agbcc_arm" in open(path).read()


# ---------------------------------------------------------------- decode

@lru_cache(maxsize=8192)
def _instruction(arm, addr, window):
    """Cache disassembly only. Branch labels and pool values can change
    between otherwise identical instructions at the same address."""
    cs = CS_ARM if arm else CS
    item = next(cs.disasm_lite(window, addr, count=1), None)
    if item:
        _, size, mnemonic, operands = item
        return size, mnemonic, f"{mnemonic} {operands}".strip()


def decode(code, addr, data, arm=False):
    """[(offset, size, text, key, target_offset)]; data words decode as .word. ARM=True for ARM code."""
    step, pc = (4, 8) if arm else (2, 4)
    rows, i = [], 0
    data = sorted(data)
    lo, hi = addr, addr + len(code)
    while i < len(code):
        d = next(((a, b) for a, b in data if a <= i < b), None)
        if d:
            n = min(4, d[1] - i, 4 - (addr + i) % 4 if (addr + i) % 4 else 4)
            v = int.from_bytes(code[i:i + n], "little")
            text = f".word 0x{v:08X}" if n == 4 else f".{n}byte 0x{v:0{n * 2}X}"
            if n == 2 and v == 0 and not arm:
                text = "movs r0, r0"  # pool alignment: the other side may decode it as code
            tgt = (v & ~1) - addr if n == 4 and lo <= (v & ~1) < hi else None
            rows.append((i, n, text, ".word ->" if tgt is not None else text, tgt))
            i += n
            continue
        ins = _instruction(arm, addr + i, bytes(code[i:i + 4]))
        if ins is None:
            v = int.from_bytes(code[i:i + step], "little")
            rows.append((i, step, f".{step}byte 0x{v:0{step * 2}X}", f".{step}byte 0x{v:0{step * 2}X}", None))
            i += step
            continue
        size, mnemonic, text = ins
        key, tgt = text, None
        m = re.match(r"ldr (\w+), \[pc, #(-?0x[0-9a-f]+|-?\d+)\]", text)
        if m:
            la = ((addr + i + pc) & ~3) + int(m.group(2), 0) - addr
            if 0 <= la <= len(code) - 4:
                v = int.from_bytes(code[la:la + 4], "little")
                if lo <= (v & ~1) < hi:
                    key, tgt = f"ldr {m.group(1)}, =->", (v & ~1) - addr
                else:
                    key = f"ldr {m.group(1)}, =0x{v:X}"
                text = key if tgt is None else f"ldr {m.group(1)}, =func+0x{tgt:X}"
        elif mnemonic.startswith("b") and mnemonic not in ("bic", "bics"):
            m = re.match(r"(\w+(?:\.\w+)?) #(0x[0-9a-f]+)$", text)
            if m:
                t = int(m.group(2), 16)
                if lo <= t < hi:
                    key, tgt = f"{m.group(1)} ->", t - addr
                    text = f"{m.group(1)} func+0x{tgt:X}"
        elif re.match(r"(add|adr) \w+, pc", text):
            key = re.sub(r"#.*", "#->", text)
        rows.append((i, size, text, key, tgt))
        i += size
    return rows


def draft_annotations(wd, func, rows, obj_offset, lines=None, data=()):
    """C line and insn uid for each draft code row. LINES: {text offset: (file, line)} if known."""
    if lines is None:
        lines = {}
        out = build.sh(["arm-none-eabi-objdump", "--dwarf=decodedline", os.path.join(wd, "u.o")])
        for ln in out.splitlines():
            p = ln.split()
            if len(p) >= 3 and p[1].isdigit() and re.match(r"(0x[0-9a-f]+|0)$", p[2]):
                lines[int(p[2], 16)] = (p[0], int(p[1]))
    # walk the .s of FUNC: instruction lines carry "@ UID" (-dp)
    asm = open(os.path.join(wd, "u.s")).read()
    m = re.search(r"^" + re.escape(func) + r":\n(.*?)(?=^\s*\.size\s+" + re.escape(func) + r"|^\S+:\n\s*\.globl|\Z)",
                  asm, re.S | re.M)
    body = m.group(1) if m else ""
    seq = []
    for ln in body.splitlines():
        s = ln.strip()
        if not s or s.startswith((".", "@")) or s.endswith(":"):
            continue
        u = re.search(r"@\s+(\d+)\s", s + " ")
        seq.append((s.split()[0], int(u.group(1)) if u else None))
    # decode renders zero halfwords in literal-pool alignment as `movs r0, r0`
    # to compare them with ROM padding. They have no assembly instruction or
    # RTL uid: including even one would discard annotations for the whole unit.
    code = [r for r in rows if not r[2].startswith(".")
            and not any(lo <= r[0] < hi for lo, hi in data)]
    if os.environ.get("SCOPE_TAIL") == "1":
        # The dumps and -dp sequence belong to FUNC, although the compared byte span includes
        # following routines. Keep its annotations instead of discarding every uid on a length mismatch.
        import fast
        obj = open(os.path.join(wd, "u.o"), "rb").read()
        secs = fast.elf_sections(obj)
        text_i = next(i for i, sec in enumerate(secs) if sec["name"] == ".text")
        following = [v & ~1 for _, v, sh, typ in fast.elf_symbols(obj, secs)
                     if sh == text_i and typ == 2 and (v & ~1) > obj_offset]
        if following:
            end = min(following) - obj_offset
            code = [r for r in code if r[0] < end]
    ann = {}
    if len(seq) == len(code):
        for (mn, uid), r in zip(seq, code):
            ann[r[0]] = {"uid": uid}
    cur = None
    for o, n, *_ in rows:
        a = obj_offset + o
        if a in lines:
            cur = lines[a]
        ann.setdefault(o, {})["line"] = cur
    return ann


@by_dumps("*")
def born_passes(wd):
    """uid -> (first pass the insn appears in, its RTL there)."""
    born = {}
    for p in PASSES:
        path = os.path.join(wd, "u.i." + p)
        if not os.path.exists(path):
            continue
        text = open(path).read()
        for m in re.finditer(r"^\((?:insn|jump_insn|call_insn)(?:/\w)* (\d+) .*?(?=^\(|\Z)", text, re.S | re.M):
            u = int(m.group(1))
            if u not in born:
                born[u] = (p, one_line(m.group(0)))
    return born


def one_line(rtl):
    rtl = re.sub(r"\(insn_list.*|\(expr_list.*", "", rtl, flags=re.S)
    rtl = re.sub(r"^\((?:insn|jump_insn|call_insn)(?:/\w)* \d+ \d+ \d+ ", "", rtl)
    rtl = re.sub(r"\s+", " ", rtl).strip()
    rtl = re.sub(r"( \(nil\))+\)?$", "", rtl)
    return re.sub(r" (\d+ \{[^}]*\}|-1)$", "", rtl)


# ---------------------------------------------------------------- align

def lcs_anchors(a_shape, b_shape, a_full, b_full):
    """[(i, j)]: the alignment that pairs the most instructions of the same shape (low registers blanked)
    and, among those, the most identical ones: an exact LCS (numpy, a row at a time), not difflib's greedy
    longest block, which in a function of repeated blocks (four quadrants, a per-channel loop body
    written out) anchors on the wrong occurrence and pairs everything after it with unrelated code."""
    # An exact final pair has the largest possible weight. Any alignment
    # that used just one endpoint can replace its last pair with this one.
    # Traceback chooses that diagonal first on a tie. The same argument
    # does NOT hold at the beginning of a repetitive function.
    n, m = len(a_shape), len(b_shape)
    tail = []
    while n and m and a_full[n - 1] == b_full[m - 1] and a_shape[n - 1] == b_shape[m - 1]:
        n, m = n - 1, m - 1
        tail.append((n, m))
    if not n or not m:
        return tail[::-1]
    if n == m and a_shape[:n] == b_shape[:m]:
        # A full shape match forces every diagonal, including register changes.
        return [(i, i) for i in range(len(a_shape))]
    import numpy as np
    vocab = {}
    ids = lambda xs: np.array([vocab.setdefault(x, len(vocab)) for x in xs], dtype=np.int32)
    A, B, Af, Bf = ids(a_shape[:n]), ids(b_shape[:m]), ids(a_full[:n]), ids(b_full[:m])
    # same-shape pairs first: identical-first (the count is n + m - 2 x identical pairs, so it gives the
    # lowest count) pairs `adds r1, r5, r1` with a coincidentally identical insn of the next statement
    # instead of its twin `adds r1, r4, r1` (PaletteFade_StartFromScript): the lower count is not the
    # correspondence. Over 149 drafts this is still 3% fewer differing insns than difflib's alignment.
    K, I = m + 1, 1
    W = ((A[:, None] == B[None, :]) * K + (Af[:, None] == Bf[None, :]) * I).astype(np.int32)
    L = np.zeros((n + 1, m + 1), dtype=np.int32)
    for i in range(1, n + 1):
        prev = L[i - 1]  # a row never falls along j, so a weight of 0 on the diagonal changes nothing
        np.maximum.accumulate(np.maximum(prev[1:], prev[:-1] + W[i - 1]), out=L[i, 1:])
    out, i, j = tail, n, m
    while i > 0 and j > 0:
        v = L[i, j]
        if W[i - 1, j - 1] and v == L[i - 1, j - 1] + W[i - 1, j - 1]:
            out.append((i - 1, j - 1))
            i, j = i - 1, j - 1
        elif v == L[i - 1, j]:
            i -= 1
        else:
            j -= 1
    return out[::-1]


@lru_cache(maxsize=4096)
def _shape(key):
    return re.sub(r"func\+0x[0-9A-Fa-f]+", "func+X", norm_insn(key))


def align(rom, mine):
    pairs = []  # (rom_index|None, mine_index|None, tag)
    shape = lambda rows: [_shape(r[3]) for r in rows]
    if len(rom) * len(mine) <= 6_000_000 and os.environ.get("SCOPE_ALIGN") != "difflib":
        anchors = lcs_anchors(shape(rom), shape(mine), [r[3] for r in rom], [r[3] for r in mine])
        a = c = 0
        op = lambda r: re.sub(r"#-?(?:0x[0-9a-fA-F]+|\d+)|=\S+", "#N", norm_insn(r[3]))  # operation, operand form
        for x, y in anchors + [(len(rom), len(mine))]:
            if a != x or c != y:
                # the gap before an anchor: what is left on each side. Rows of the same operation and operand
                # form (`sub sp, #0x1c` / `sub sp, #0x20`) pair as changed insns; the others stay one-sided
                # (pairing `ldr` with an unrelated `adds` by position hid that the load had moved)
                gap = difflib.SequenceMatcher(None, [op(r) for r in rom[a:x]], [op(r) for r in mine[c:y]],
                                              autojunk=False)
                for tag, i1, i2, j1, j2 in gap.get_opcodes():
                    if tag == "equal":
                        pairs += [(a + i1 + k, c + j1 + k, "~") for k in range(i2 - i1)]
                    else:
                        pairs += [(a + k, None, "-") for k in range(i1, i2)]
                        pairs += [(None, c + k, "+") for k in range(j1, j2)]
            if x < len(rom):
                pairs.append((x, y, "=" if rom[x][3] == mine[y][3] else "~"))
            a, c = x + 1, y + 1
    else:  # SCOPE_ALIGN=difflib: the old greedy alignment (and the fallback for giant listings)
        sm = difflib.SequenceMatcher(None, [r[3] for r in rom], [r[3] for r in mine], autojunk=False)
        for tag, a, b, c, d in sm.get_opcodes():
            if tag == "equal":
                pairs += [(a + k, c + k, "=") for k in range(b - a)]
            else:
                n = max(b - a, d - c)
                for k in range(n):
                    x = a + k if a + k < b else None
                    y = c + k if c + k < d else None
                    pairs.append((x, y, "~" if x is not None and y is not None else ("-" if y is None else "+")))
    # branch targets: equal pairs must land on aligned rows
    r_at = {r[0]: i for i, r in enumerate(rom)}
    m_at = {r[0]: i for i, r in enumerate(mine)}
    r2m = {x: y for x, y, t in pairs if t == "=" and x is not None}
    shifted = 0
    out = []
    for x, y, t in pairs:
        if t == "=":
            rt, mt = rom[x][4], mine[y][4]
            if rt is not None or mt is not None:
                ri, mi = r_at.get(rt), m_at.get(mt)
                # Identical target offsets are positive evidence that the branch
                # target did not move, even when its destination instruction has
                # different registers and SequenceMatcher did not pair it as equal.
                if rt == mt:
                    if rom[x][0] != mine[y][0]:
                        shifted += 1
                elif ri is None or mi is None or r2m.get(ri) != mi:
                    t = "→"  # different offsets, not aligned to the same destination
                elif rom[x][2] != mine[y][2] or rom[x][0] != mine[y][0]:
                    shifted += 1
            elif rom[x][0] != mine[y][0]:
                pass
        out.append((x, y, t))
    return out, shifted


# ---------------------------------------------------------------- report

def report(src, func, rom_code, addr, mine, info, t_compile):
    wd = info["wd"]
    rom = decode(rom_code, addr, rom_data(rom_name(src, func), addr, rom_code))
    mdata = info["data"] if "data" in info else mapping_ranges(os.path.join(wd, "u.o"), info["obj_offset"], len(mine))
    dr = decode(mine, addr, mdata)
    ann = draft_annotations(wd, info["obj_name"], dr, info["obj_offset"], info.get("lines"), mdata)
    born = born_passes(wd)
    pairs, shifted = align(rom, dr)

    def ctag(y):
        if y is None:
            return ""
        a = ann.get(dr[y][0], {})
        ln = a.get("line")
        lt = "" if not ln else (f"{ln[1]}" if os.path.basename(ln[0]) == os.path.basename(src)
                                else f"{os.path.basename(ln[0])}:{ln[1]}")
        u = a.get("uid")
        bp = born.get(u, ("", ""))[0] if u else ""
        return lt, u, bp

    rows_json = []
    full = []
    for x, y, t in pairs:
        r = rom[x] if x is not None else None
        m = dr[y] if y is not None else None
        lt, u, bp = ctag(y) if y is not None else ("", None, "")
        rows_json.append({"tag": t, "rom_addr": f"{addr + r[0]:08X}" if r else None, "rom": r[2] if r else None,
                          "draft_off": m[0] if m else None, "draft": m[2] if m else None,
                          "line": lt, "uid": u, "born": bp,
                          "target_relation": ("same target offset" if r[4] == m[4] else
                                              "aligned destination" if t == "=" else "different destination")
                          if r and m and (r[4] is not None or m[4] is not None) else None})
        full.append(f"{t} {(f'{addr + r[0]:08X} ' + r[2]) if r else '':40} {(m[2] if m else ''):32} "
                    f"{lt:>6} {u or '':>5} {bp}")
    open(os.path.join(wd, "diff.txt"), "w").write("\n".join(full) + "\n")
    json.dump(rows_json, open(os.path.join(wd, "diff.json"), "w"), indent=0)

    real = [i for i, (_, _, t) in enumerate(pairs) if t != "="]
    hunks, cur = [], []
    for i in real:
        if cur and i - cur[-1] > 4:
            hunks.append(cur); cur = []
        cur.append(i)
    if cur:
        hunks.append(cur)
    nr = sum(1 for _, _, t in pairs if t in "-~")
    nb = sum(1 for _, _, t in pairs if t == "→")
    nm = sum(1 for _, _, t in pairs if t in "+~")
    same = rom_code == mine
    rel = os.path.relpath(wd, ROOT)
    knobs = " ".join(f"{k}={v}" for k, v in info.get("env", {}).items())
    print(f"{func}  {src}  ROM {len(rom_code)} B / draft {len(mine)} B  compile {t_compile:.1f}s"
          + (f"  [{knobs}]" if knobs else ""))
    if same:
        print("MATCH" + ("  [the -g compile, which a uid knob needs; not the build's: see the note]"
                         if info.get("g_only") else ""))
        return 0
    only_targets = nb and not nr and not nm and len(rom_code) == len(mine)
    print(f"{len(hunks)} hunk(s): {nr} ROM / {nm} draft insns differ"
          + (f" (+{nb} branch(es) whose target moved"
             + ("" if only_targets else ": they follow from the others") + ")" if nb else "")
          + f"; shape {shape_distance(rom, dr)} (register-blind distance, what try ranks by)"
          + f"; {shifted} offset-only shifts hidden.  full listing: {rel}/diff.txt (json: diff.json)")
    moved = moved_rows_note(rows_json)
    if moved:
        print(moved)
    for i, ln, tied, shared in and_tie_hints(rows_json):
        if shared:
            print(f"line {ln}: the ROM's `{rows_json[i]['rom']}` writes a constant of its own, the draft's"
                  f" `{rows_json[i]['draft']}` the value's register: the draft's constant "
                  + (f"is shared with the and on line {shared} and does not die here" if shared != "reload"
                     else "is a spilled pseudo that reload loads here, and it lives on past this and")
                  + "; no operand order ties to it. Give this and its"
                  f" own constant pseudo: cse merges equal constants of one mode, and u16 operands narrow to"
                  f" HImode, `x & K` copying its constant to SImode and `(x >> n) & K` using the HImode one"
                  f" (README fact 37)")
            continue
        print(f"line {ln}: the ROM's `{rows_json[i]['rom']}` writes the {tied}'s register, the draft's"
              f" `{rows_json[i]['draft']}` the other operand's. "
              + (("Write the constant first so the and is tied to it: `u32 m = K; m &= v; x = m;`"
                  if tied == "constant" else "Write the value first: `m = v & K;`")
                 if rows_json[i]["rom"].startswith("ands") else
                 ("Load the value, then write the constant first: `u32 v = x; u32 m = K; m |= v; x = m;`"
                  if tied == "constant" else "Write the value first: `m = v | K;`"))
              + " (README fact 33)")
    for i, ln, reg, kind in arg_order_hints(rows_json):
        if kind == "constant":
            print(f"line {ln}: the ROM sets r{reg} first for `{rows_json[i]['rom']}`, in argument order; the"
                  f" draft loads a constant argument ahead of it. expand_call put the constant in a pseudo"
                  f" before the earlier arguments' copies, and cse turned the argument into a register"
                  f" already live: give that argument a pseudo of its own set before the constant, e.g. an"
                  f" inline wrapper whose parameter is the argument (`static inline void F(void *p)"
                  f" {{ Call(p, K); }}`) (README fact 61)")
            continue
        print(f"line {ln}: the ROM sets r{reg} first for `{rows_json[i]['rom']}`, the draft later. expand_call"
              f" precomputes an argument that needs converting to its parameter's type: declare that"
              f" parameter narrower (`u8`) or cast the argument (README fact 35)")
    for i, ln, down in reversed_loop_hints(rows_json)[:3]:
        ln = ln if str(ln).startswith("at ") else f"line {ln}"
        if down == "draft":
            print(f"{ln}: loop.c reversed this loop in the draft (its counter counts down to 0); the ROM's"
                  f" counts up. Nothing else reads the counter, and the test is the last insn before the loop"
                  f" end. Leave the loop through `goto` to a label after it instead of `break` or a do-while"
                  f" condition: the loop is not rotated, and loop.c leaves the counter alone (README fact 40)")
        else:
            print(f"{ln}: the ROM's loop counts its counter down to 0 (loop.c reversed it), the draft's"
                  f" counts up: let nothing but the test read the counter, and end the loop in its test (a"
                  f" do-while condition, or a `break` the loop rotates to its end) (README fact 40)")
    for i, ln, reg, k, set_line, calls in shared_constant_hints(rows_json)[:2]:
        print(f"line {ln}: the ROM reads {k} from r{reg}, set near line {set_line} and kept across {calls}"
              f" call(s); the draft builds {k} again here. A constant held that long for one late use is"
              f" cse's: the original wrote this statement in every branch that reaches it (each switch case"
              f" before its `break`, each arm of an if), cse followed the jumps from the earlier {k} into each"
              f" copy with it known in the same mode (a byte op's constant is QImode) and gave them its"
              f" register, and jump2 merged the identical copies into this tail (README fact 65)")
    for i, ln, z in zero_orr_hints(rows_json)[:2]:
        print(f"line {ln}: the ROM's `{rows_json[i]['rom']}` ors in r{z}, a zero set in an earlier block;"
              f" the draft has no such or. It is a u16 field updated in two statements, `f |= A; f &= ~B;`"
              f" (not `f = (f | A) & ~B;`): each field store is an insert `(f & 0) | v`, and cse gives the"
              f" second one's 0 the held zero register, which combine cannot fold across blocks (README"
              f" fact 103)")
    for i, ln, z in bitfield_zero_hints(rows_json)[:2]:
        print(f"line {ln}: the ROM sets r{z} to 0 between a field's load and the or/and that is stored back;"
              f" the draft has no such zero. It is the and-mask of a full-width bitfield store: update the"
              f" field through a view like `struct {{ u16 bits : 16; }}` (`f->bits = A | f->bits;`), and"
              f" later zero stores can reuse that register (README fact 25)")
    if untouched_r0_hint(rows_json):
        print("the ROM never writes r0 and calls nothing, the draft does: the caller's r0 (the first argument)"
              " stays live to the end. A non-void function with no return statement does that (its"
              " implicit use of the return register); try dropping `return x;`, or a void function if no"
              " caller reads the value (README fact 95)")
    for i, ln in flag_thread_hints(rows_json)[:3]:
        print(f"line {ln}: the ROM keeps a 0/1 flag (`{rows_json[i]['rom']}`, a jump, the other constant,"
              f" `cmp #0`) that the draft's jumps skip: jump.c threads a jump after a constant set past a"
              f" test of the same register. Return the flag from an inline predicate typed u8"
              f" (`static inline u8 IsX(...) {{ if (c) return 1; return 0; }}`, tested as `if (IsX(...))`):"
              f" its test reads a QImode subreg, a different register after reload (README fact 51)")
    try:
        cross = cross_jump_hints(rows_json, cross_merges(open(os.path.join(wd, "stderr.txt")).read(),
                                                         info["obj_name"]),
                                 *jump2_input(wd, info["obj_name"])[:2], uid_lines(wd),
                                 jump2_input(wd, info["obj_name"])[2])
    except OSError:
        cross = []
    for ln, count, to, via, extra in cross[:6]:
        if count is None:
            print(f"line {ln}: the draft keeps this tail whole and the ROM's is shorter. jump2 shares a tail"
                  f" with the code that falls into the jump's label first, then with the other jumps to that"
                  f" label, the last first"
                  + ("; here the code before the label ends in a call and flow's (use 0) nop (a call that falls"
                     " into a label), which a call followed by a jump does not match" if extra == "nop" else
                     "; here nothing falls into the label" if extra == "barrier" else ""))
            continue
        print(f"line {ln}: jump2 cross-jumps this tail ({count} insn{'s' if count != 1 else ''}) into line"
              f" {to}'s copy" + (" (the code before its label)" if via == "label" else " (another jump to its label)")
              + (", where the ROM keeps code of its own" if extra else ""))
    if cross:
        print("  To keep a tail apart: end it in `return` (it shares only its r0 set with the last return, then"
              " jumps to a new label with no jump chain), or let its call fall into a label, as an if/else"
              " chain's last branch before shared code does: flow puts a (use 0) nop after that call, which no"
              " jumping tail matches. When two arms of an inner if/else merge, put a `return` right after that"
              " if/else (inside the enclosing branch): the else arm's call then falls into the return's label"
              " (ScenePool_SelectRepeatOrExit). To share one, let it jump to that label (README fact 39)")
    tail = []
    for x, y, t in reversed(pairs):
        if y is not None or x is None:
            break
        tail.insert(0, rom[x])
    if tail and (tail[0][2] == "bx lr" or re.match(r"push \{.*lr\}", tail[0][2])):
        # gbadisasm folded a following function into this one (often after a literal pool)
        at = addr + tail[0][0]
        print(f"ROM goes on past the draft's end with what starts a function at {at:08X} ({tail[0][2]}).  If it is"
              f" one, register it and rescore: python3 tools/add_function.py {at:08X}")
    if only_targets:
        # Same instructions, same size: a label sits before a different instruction. Name both targets.
        at_r = {o: i for i, (o, *_) in enumerate(rom)}
        at_m = {o: i for i, (o, *_) in enumerate(dr)}
        for x, y, t in pairs:
            if t != "→":
                continue
            tr = re.search(r"func\+0x([0-9A-Fa-f]+)", rom[x][2])
            tm = re.search(r"func\+0x([0-9A-Fa-f]+)", dr[y][2])
            if not (tr and tm):
                continue
            ir, im = at_r.get(int(tr.group(1), 16)), at_m.get(int(tm.group(1), 16))
            if ir is None or im is None:
                continue
            # identical code: the draft insn at the ROM target's offset carries its C line
            lr = ctag(at_m.get(rom[ir][0], im))[0]
            lm = ctag(im)[0]
            print(f"\nThe code is identical; only where a label sits differs. ROM `{rom[x][2]}` lands on"
                  f" `{rom[ir][2]}` (line {lr or '?'}), the draft's on `{dr[im][2]}` (line {lm or '?'}).")
            back = int(tr.group(1), 16) <= rom[x][0]
            if back and ir > im:
                print("  Loop head: the insns between the two targets run once before the loop in the ROM but"
                      " on every pass in the draft. Typical cause: a loop invariant the ROM hoisted (set"
                      " before the loop, or left unpinned for loop.c to hoist) that the draft assigns inside"
                      " the loop, often a pinned register.")
            elif back:
                print("  Loop head: the insns between the two targets run on every pass in the ROM but once"
                      " in the draft. Move that assignment into the loop body.")
            elif re.match(r"(cmp|tst|cmn)\b", dr[im][2]) or (
                    re.match(r"movs (r\d+), #", dr[im][2]) and im + 1 < len(dr)
                    and re.match(rf"cmp {re.match(r'movs (r[0-9]+)', dr[im][2]).group(1)}, ", dr[im + 1][2])):
                print("  Jump threading: the draft's branch lands on a second test of a value it has already"
                      " tested; the ROM's skips that test and goes where it leads. Which repeated tests"
                      " GCC threads depends on how each reaches RTL (an inline helper's parameter, a"
                      " macro, an explicit `p && ...`), and rewriting one test can change whether another"
                      " branch is threaded. Try the repeated tests of that value written the other way,"
                      " one at a time; a version that threads too much drops the ROM's cmp/branch pairs."
                      " First run `scope.py FILE.c probe`: threading usually follows a cse"
                      " canonical-register choice it can name. cse also carries a known value"
                      " (a `result = 0` it can test) into a jump's target only when that label"
                      " is used once and nothing falls into it: a label reached by a goto and"
                      " by fall-through stops the threading there; `return 0` paths do not.")
            else:
                print("  The join or block order differs: the insns between the two targets belong to"
                      " different blocks in the ROM and the draft. Compare the C around both lines.")
    shown = 0
    for h in hunks:
        if shown >= 8:
            print(f"... {len(hunks) - shown} more hunks in {rel}/diff.txt")
            break
        shown += 1
        lo, hi = max(0, h[0] - 2), min(len(pairs), h[-1] + 3)
        first = next((pairs[i][0] for i in range(lo, hi) if pairs[i][0] is not None), None)
        lines_here = sorted({ctag(pairs[i][1])[0] for i in range(lo, hi) if pairs[i][1] is not None} - {""},
                            key=lambda s: (len(s), s))
        print(f"\n@ ROM {addr + rom[first][0]:08X}  C lines {', '.join(lines_here[:6])}")
        print(f"  {'ROM':34} {'draft':34} {'line':>5} {'insn':>5}  born")
        for i in range(lo, hi):
            x, y, t = pairs[i]
            r = rom[x][2] if x is not None else ""
            m = dr[y][2] if y is not None else ""
            lt, u, bp = ctag(y) if y is not None else ("", None, "")
            mark = {"=": " ", "~": "!", "-": "-", "+": "+", "→": ">"}[t]
            bp_s = PASS_NOTE.get(bp, bp)
            print(f"{mark} {r:34} {m:34} {lt:>5} {u or '':>5}  {bp_s}")
    print("\nnext: FILE.c why UID / why all (why these registers) | probe (one cse/gcse/loop decision?) | spill"
          " (only reload rotation?) | try V1.c V2.c... (score variants, ~12 ms each) | life NAME (live length by"
          " line) | A.c vs B.c (two drafts' allocation) | pins | insn UID | uses REG   (scope.py --help)")
    return 1


def dumped_function(func):
    """The name FUNC's dumps are kept under: a run directory is named for the C spelling, so a
    sub_XXXXXXXX label or an address of a function renamed since resolves to that directory."""
    def dumped(name):
        d = os.path.join(WORK, name)
        return os.path.isdir(d) and any(f.startswith("u.i.") for f in os.listdir(d))
    if dumped(func):
        return func
    by_label, addr, _ = inventory()
    m = re.fullmatch(r"(?:sub_|0x)?(0?8[0-9A-Fa-f]{6})", func)
    name = by_label.get(func) or (next((n for n, a in addr.items() if a & ~1 == int(m.group(1), 16)), func)
                                  if m else func)
    if name in addr:
        same = [n for n in ([name, last_func()] + sorted(os.listdir(WORK) if os.path.isdir(WORK) else []))
                if n and addr.get(n, -1) & ~1 == addr[name] & ~1 and dumped(n)]
        if same:
            return same[0]
    sys.exit(f"{func}: no compiler dumps under {os.path.relpath(WORK, ROOT)}; "
             f"compile it first with scope.py FILE.c {func}")


def cmd_insn(uid, func):
    func = dumped_function(func)
    wd = workdir(func)
    last = None
    print(f"insn {uid} in {func}:")
    for p in PASSES:
        path = os.path.join(wd, "u.i." + p)
        if not os.path.exists(path):
            continue
        text = open(path).read()
        m = re.search(r"^\((?:insn|jump_insn|call_insn)(?:/\w)* " + str(uid) + r" .*?(?=^\(|\Z)", text, re.S | re.M)
        cur = one_line(m.group(0)) if m else None
        if cur != last:
            print(f"  {PASS_NOTE.get(p, p):12} {cur if cur else '(gone)'}")
            last = cur


def hard_reg_arg(arg):
    """Hard register number for an argument spelled r0..r12, sb, sl, fp or ip; None otherwise."""
    m = re.fullmatch(r"r(\d{1,2})", arg)
    if m and int(m.group(1)) < 13:
        return int(m.group(1))
    return REG_ALIASES.get(arg) if arg in ("sb", "sl", "fp", "ip") else None


def cmd_uses_hard(hard, func):
    """`uses rN`: the pseudos the draft placed in hard register N, with how they were placed (local
    alloc in which block, or global rank and priority) and the C lines of their mentions, so a value
    that keeps a register from another can be found by name."""
    func = dumped_function(func)
    wd = workdir(func)
    recs = alloc_records(wd, func)
    names = pseudo_names(wd, func)
    placed = sorted(x for x, h in hard_of(wd).items() if h == hard)
    print(f"{rname(hard)} in {func}: {len(placed)} pseudo(s)")
    lines = uid_lines(wd)
    for x in placed:
        rec = recs.get(x)
        how = ("local, block %d, priority %d" % (rec[1], rec[2]) if rec and rec[0] == "L" else
               "global #%d, priority %d (%d refs / live %d)" % (rec[1], rec[2], rec[3], rec[4]) if rec else
               "no allocation record")
        uids = [u for u, _, r in insn_list(wd, "lreg") if re.search(r"\(reg(?:/[a-z]+)*:\w+ %d\)" % x, r or "")]
        where = sorted({lines.get(u) for u in uids if isinstance(lines.get(u), int)})
        span = f", C lines {where[0]}-{where[-1]}" if where else ""
        print(f"  {x} ({names.get(x, '-')}): {how}{span}")


def cmd_uses(regs, func, passes):
    """For each pseudo, the insns (uid@C line) that mention it after each pass."""
    func = dumped_function(func)
    wd = workdir(func)
    for reg in regs:
        print(f"pseudo {reg} in {func}:")
        for p in passes:
            path = os.path.join(wd, "u.i." + p)
            if not os.path.exists(path):
                continue
            line, out = 0, []
            for blk in re.split(r"\n\n", open(path).read()):
                m = re.search(r'\(note \d+ \d+ \d+ \("[^"]*"\) (\d+)\)', blk)
                if m:
                    line = int(m.group(1))
                    continue
                m = re.match(r"\((?:insn|jump_insn|call_insn)(?:/\w)* (\d+)", blk)
                if m and re.search(r"\(reg(?:/[a-z]+)*:\w+ %d\)" % reg, blk):
                    out.append(f"{m.group(1)}@{line}")
            print(f"  after {p:8} {' '.join(out) or '(none)'}")


def flow_blocks(wd):
    """Basic blocks of flow's dump: [(live_at_start set, [(uid, kind, pattern text)], label uids, jump
    targets, falls through)]."""
    path = os.path.join(wd, "u.i.flow")
    text = open(path).read() if os.path.exists(path) else ""
    blocks, cur = [], None
    for blk in re.split(r"\n(?=\(|;;)", text):
        m = re.match(r";; Start of basic block \d+, registers live:(.*)", blk)
        if m:
            cur = [set(int(x) for x in re.findall(r"(?<!\[)\b(\d+)\b(?![^\[]*\])", m.group(1))), [], set(), set(), True]
            blocks.append(cur)
            continue
        if cur is None:
            continue
        m = re.match(r"\((insn|jump_insn|call_insn|code_label|barrier)(?:/\w)* (\d+)", blk)
        if not m:
            continue
        kind, uid = m.group(1), int(m.group(2))
        flat = " ".join(blk.split())
        if kind == "code_label":
            if not cur[1]:
                cur[2].add(uid)
            continue
        if kind == "barrier":
            cur[4] = False
            continue
        pat = re.split(r" \((?:expr|insn)_list:REG_| \(insn_list ", flat)[0]
        cur[1].append((uid, kind, pat))
        if kind == "jump_insn":
            cur[3].update(int(x) for x in re.findall(r"\(label_ref (\d+)\)", pat))
            if "(return)" in pat or re.search(r"\(set \(pc\) \(label_ref", pat):
                cur[4] = False
    return blocks


def live_insns(wd, reg):
    """The insns flow counts toward REG's live length (flow.c: one per insn where it is live before the
    insn, plus one where it is set), from block liveness walked backward."""
    blocks = flow_blocks(wd)
    by_label = {lab: i for i, b in enumerate(blocks) for lab in b[2]}
    pat_reg = r"\(reg(?:/\w)*:\w+ %d\)" % reg
    out = []
    for i, (live_in, insns, _, targets, falls) in enumerate(blocks):
        succ = {by_label[t] for t in targets if t in by_label}
        if falls and i + 1 < len(blocks):
            succ.add(i + 1)
        live = any(reg in blocks[j][0] for j in succ)
        counted = []
        for uid, kind, pat in reversed(insns):
            sets = re.findall(r"\((?:set|clobber) " + pat_reg, pat)
            mentions = len(re.findall(pat_reg, pat))
            uses = mentions - len(sets)
            if sets and not uses:
                live_before = False
            else:
                live_before = live or uses > 0
            if live_before or sets:
                counted.append((uid, bool(mentions)))
            live = live_before
        out.extend(reversed(counted))
    return out


def early_names(wd, func):
    """pseudo -> C name for user variables that never reach allocation (cse or gcse removed them, so
    AGBCC_DUMPPRI has no record): the name assigned on the C line of the variable's first set at expand."""
    path = os.path.join(wd, "u.i.rtl")
    src = os.path.join(wd, "u.i")
    if not os.path.exists(path) or not os.path.exists(src):
        return {}
    known = pseudo_names(wd, func)
    text = open(src).read().split("\n")
    lines = uid_lines(wd)
    files = {}  # cpp line markers: map the dump's C lines back onto u.i
    out = {}
    for u, _, r in insn_list(wd, "rtl"):
        m = re.match(r"\(set \(reg/v(?:/\w)*:\w+ (\d+)\)", r)
        if not m or int(m.group(1)) in known or int(m.group(1)) in out or u not in lines:
            continue
        files.setdefault("map", source_line_map(text))
        code = files["map"].get(lines[u], "")
        a = re.findall(r"\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*=(?!=)", code)
        if len(a) == 1:
            out[int(m.group(1))] = a[0]
            continue
        # an inline helper's parameter copy (fact 15): the sets sit on the call's line, one per parameter
        if "inl" not in files:
            whole = "\n".join(text)
            files["inl"] = {f.group(1): [re.findall(r"(\w+)\s*(?:\[\d*\])?$", x.strip())[0]
                                         for x in f.group(2).split(",") if re.search(r"\w\s*$", x.strip())]
                            for f in re.finditer(r"\binline\b[^;{()]*?\b(\w+)\s*\(([^()]*)\)\s*\{", whole)}
        calls = [c for c in re.findall(r"\b(\w+)\s*\(", code) if files["inl"].get(c)]
        if calls:
            n = files.setdefault(("n", lines[u], calls[0]), [0])
            params = files["inl"][calls[0]]
            if n[0] < len(params):
                out[int(m.group(1))] = f"{params[n[0]]}@{calls[0]}"
            n[0] += 1
    return out


def source_line_map(pre_lines):
    """C line number in the main file -> its text, from the preprocessed unit's line markers."""
    out, cur, main = {}, None, None
    for ln in pre_lines:
        m = re.match(r'# (\d+) "([^"]+)"', ln)
        if m:
            main = main or m.group(2)
            cur = int(m.group(1)) if m.group(2) == main else None
            continue
        if cur is not None:
            out[cur] = ln
            cur += 1
    return out


def eliminated_life(wd, func, reg, name):
    """For a pseudo flow never sees: its sets and uses in each dump up to the pass that removed it, and
    what that pass put in its place. cse's canonical-register choice (fact 4) compares these last uses."""
    lines = uid_lines(wd)
    pat = re.compile(r"\(reg(?:/\w)*:\w+ %d\)" % reg)
    at = lambda u: f"{u} (line {lines[u]})" if lines.get(u) else str(u)
    prev = None
    print(f"pseudo {reg} ({name}): no live length (flow never sees it); the passes before:")
    for p in ("rtl", "jump", "cse", "gcse", "loop", "cse2", "flow"):
        il = insn_list(wd, p)
        if not il:
            continue
        mine = [(u, r) for u, _, r in il if pat.search(r)]
        if not mine:
            if prev:
                after = {u: r for u, _, r in il}
                repl = []
                for u, r in prev[1]:
                    if u in after:
                        new = sorted(set(regs_of(after[u])) - set(regs_of(r)))
                        repl.append(f"{at(u)}: {', '.join(map(str, new)) or 'folded'}")
                    else:
                        repl.append(f"{at(u)}: insn gone")
                print(f"  {p}: removed it. In its uses: " + "; ".join(repl[:8])
                      + (" ..." if len(repl) > 8 else ""))
            break
        sets = [u for u, r in mine if re.match(r"\(set " + pat.pattern, r)]
        uses = [u for u, r in mine if u not in sets or len(pat.findall(r)) > 1]
        print(f"  after {p:6}: set at {', '.join(at(u) for u in sets) or '-'}; used at"
              f" {', '.join(at(u) for u in uses[:10]) or '-'}{' ...' if len(uses) > 10 else ''}"
              + (f"; last use {at(uses[-1])}" if uses else ""))
        prev = (p, mine)
    print("  cse makes the longer-lived of two equal registers canonical (fact 4): compare this last use with"
          " the value it copied (`life` on that one); an alias that outlives its source takes over its uses")


def cmd_life(names, func):
    """What makes up a pseudo's live length: the insns flow counted (liveness across branches), grouped
    by C line. Pass pseudo numbers or C variable names (names survive edits; numbers shift). A pseudo
    that cse or gcse removed gets its sets and uses before that pass instead."""
    wd = workdir(func)
    pn = {**early_names(wd, func), **pseudo_names(wd, func)}
    lines = uid_lines(wd)
    recs = alloc_records(wd, func)
    flow = live_lengths(wd, "flow")
    for name in names:
        regs = [int(name)] if name.isdigit() else [r for r, n in pn.items() if n == name]
        if not regs:
            print(f"{name}: no pseudo by that name (known: {', '.join(sorted(set(pn.values())))[:300]})")
            continue
        for reg in regs:
            ins = live_insns(wd, reg)
            rec = recs.get(reg)
            if not ins and reg not in flow:
                eliminated_life(wd, func, reg, pn.get(reg, "-"))
                continue
            pri = (f", priority {rec[2]} ({rec[3]} refs{ref_note(wd, reg, rec[3])}, live {rec[4]} at allocation)"
                   if rec and rec[0] == "G" else "")
            print(f"pseudo {reg} ({pn.get(reg, '-')}): flow live length {flow.get(reg, '?')}{pri};"
                  f" counted here: {len(ins)}")
            by, order = {}, []
            for u, m in ins:
                ln = lines.get(u, 0)
                if ln not in by:
                    by[ln] = []
                    order.append(ln)
                by[ln].append(f"{u}{'*' if m else ''}")
            for ln in order:
                print(f"  line {ln:4}: {len(by[ln]):3}  {' '.join(by[ln])}")
            print("  (* = mentions it; compare two drafts by variable name to see which line gained or lost insns)")
            note = combine_dead_note([u for u, _ in ins], {u for u, _, _ in insn_list(wd, "combine")},
                                     {u: r for u, _, r in insn_list(wd, "flow")}, lines)
            if note:
                print(note)


def combine_dead_note(counted, after_combine, flow_rtl, lines):
    """A struct halfword `|=`/`&=` expands as a field insertion, `(old & 0) | new`; its zero and second
    ior reach flow, which counts them toward every life that spans them, and combine deletes them
    after. In a priority swap those insns are life without code (README fact 34). COUNTED: the uids
    flow counted toward one pseudo's life; AFTER_COMBINE: the uids still in combine's dump; FLOW_RTL:
    uid -> rtl at flow. Names the lines with such a zero and how many of their counted insns go."""
    if not after_combine:
        return ""
    gone = [u for u in counted if u in flow_rtl and u not in after_combine]
    zero_lines = []
    for u in gone:
        if re.match(r"\(set \(reg:HI \d+\) \(const_int 0\)\)", flow_rtl[u]) and lines.get(u, 0) not in zero_lines:
            zero_lines.append(lines.get(u, 0))
    if not zero_lines:
        return ""
    per = ", ".join(f"line {ln} ({sum(1 for u in gone if lines.get(u, 0) == ln)})" for ln in zero_lines)
    return (f"  halfword field insertion counted in this life, deleted by combine: {per}. A struct u16"
            " `|=`/`&=` stores as `(old & 0) | new`; written through a `u16 *` (a helper's parameter)"
            " it has none of these insns (README fact 34)")


def alloc_table(wd, func):
    """Named pseudos with their allocation facts, keyed by a label that survives edits: the C name or
    constant label plus the C line of the first insn that mentions it (and a counter for repeats)."""
    pn, lines, recs, prefs, hard = pseudo_names(wd, func), uid_lines(wd), alloc_records(wd, func), preferences(wd), hard_of(wd)
    first = {}
    for u, _, r in insn_list(wd, "lreg"):
        for x in regs_of(r):
            if x >= 16:
                first.setdefault(x, u)
    out, seen = {}, {}
    for x in sorted(recs, key=lambda x: (first.get(x, 1 << 30), x)):
        rec = recs[x]
        name = pn.get(x, "-")
        if name == "-" and (rec[0] == "L" or rec[4] < 8):
            continue  # short-lived temporaries: renumbered by every edit, rarely the point
        # named values match by name and order; unnamed ones (inline parameter copies, temporaries)
        # by the C line where they first appear
        key = (name, 0) if name != "-" else ("-", lines.get(first.get(x), 0))
        seen[key] = seen.get(key, 0) + 1
        key = key + (seen[key],)
        out[key] = dict(pseudo=x, kind=rec[0], rank=rec[1] if rec[0] == "G" else None, pri=rec[2],
                        refs=rec[3] if rec[0] == "G" else rec[5], live=rec[4] if rec[0] == "G" else None,
                        prefs=prefs.get(x, []), hard=hard.get(x, rec[6]), galloc=rec[6])
    return out


def cmd_vs(src_a, src_b, func, env):
    """Allocation of two drafts side by side: which named values moved, and what about them changed."""
    import contextlib
    import io
    tabs = []
    for src in (src_a, src_b):
        mine, addr, info = compile_draft(src, func, env)
        _, _, sizes = inventory()
        rom_code = load_rom(verify=False)[off(addr):off(addr) + sizes[rom_name(src, func)]]
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            report(src, func, rom_code, addr, mine, info, 0)
        head = buf.getvalue().splitlines()
        print(f"{src}: {head[1] if len(head) > 1 else ''}")
        tabs.append(alloc_table(info["wd"], info["obj_name"]))
        # keep A's dumps: B's compile reuses the work directory
        if src is src_a:
            import shutil
            keep = info["wd"] + ".A"
            if os.path.exists(keep):
                os.rename(keep, f"{keep}.{time.time_ns()}")
            shutil.copytree(info["wd"], keep)
    a, b = tabs
    def fmt(d):
        if not d:
            return "(absent)"
        g = f"#{d['rank'] + 1} " if d["rank"] is not None else "local "
        pr = ("pref " + ",".join(rname(h) for h in d["prefs"]) + " ") if d["prefs"] else ""
        ev = f" (was {rname(d['galloc'])})" if d["kind"] == "G" and d["galloc"] != d["hard"] and d["galloc"] >= 0 else ""
        lv = f"/{d['live']}" if d["live"] is not None else ""
        return f"{g}pri {d['pri']} ({d['refs']}{lv}) {pr}-> {rname(d['hard'])}{ev}"
    rows = []
    for k in sorted(set(a) | set(b), key=lambda k: (k[1], k[0], k[2])):  # named first, then by line
        da, db = a.get(k), b.get(k)
        if da and db and da["hard"] == db["hard"] and da["prefs"] == db["prefs"] and da["pri"] == db["pri"]:
            continue
        rows.append((k, da, db))
    print(f"named values whose allocation differs (A = {src_a}, B = {src_b}); (refs/live), #rank in global alloc:")
    for (name, line, n), da, db in rows:
        tag = (name if line == 0 else f"(unnamed)@{line}") + (f" #{n}" if n > 1 else "")
        print(f"  {tag:28} A: {fmt(da):44} B: {fmt(db)}")
    if not rows:
        print("  (none: the same allocation for every named value)")
    return 0


# ---------------------------------------------------------------- why

@by_dumps("names.txt")
def dump_func(wd, func):
    """The function name AGBCC_DUMPPRI used in WD's names.txt: the draft may #define a friendly name to
    the ROM symbol, so FUNC falls back to the only function recorded there."""
    path = os.path.join(wd, "names.txt")
    seen = []
    if os.path.exists(path):
        with open(path) as trace:
            for ln in trace:
                p = ln.split()
                if len(p) > 1 and p[0] in "GLRF" and p[1] not in seen:
                    seen.append(p[1])
    return func if func in seen or len(seen) != 1 else seen[0]


@by_dumps("names.txt")
def pseudo_names(wd, func):
    """pseudo -> C variable name, from AGBCC_DUMPPRI (local-alloc 'L' and global-alloc 'G' lines)."""
    func = dump_func(wd, func)
    out = {}
    path = os.path.join(wd, "names.txt")
    if not os.path.exists(path):
        return out
    for ln in open(path):
        p = ln.split()
        if len(p) > 11 and p[0] == "L" and p[1] == func and p[11] != "-":
            out[int(p[3])] = p[11]
        elif len(p) > 8 and p[0] == "G" and p[1] == func and p[8] != "-":
            out[int(p[2])] = p[8]
    return out


@by_dumps("*")
def uid_lines(wd):
    """insn uid -> C line, from the line notes in the RTL dumps."""
    return {uid: location[1] for uid, location in uid_locations(wd).items()}


@by_dumps("*")
def uid_locations(wd):
    """insn uid -> (source file, C line), preserving inlined header provenance."""
    out = {}
    for p in PASSES:
        path = os.path.join(wd, "u.i." + p)
        if not os.path.exists(path):
            continue
        file, line = None, 0
        for blk in re.split(r"\n\n", open(path).read()):
            m = re.search(r'\(note(?:/[a-z]+)* \d+ \d+ \d+ \("([^"]*)"\) (\d+)\)', blk)
            if m:
                file, line = m.group(1), int(m.group(2))
                continue
            m = re.match(r"\((?:insn|jump_insn|call_insn|code_label|note)(?:/\w)* (\d+)", blk)
            if m:
                out.setdefault(int(m.group(1)), (file, line))
    return out


uid_sources = uid_locations  # name used by source_statement


def source_statement(wd, src, uid):
    """Display location and source text for UID, never borrowing another file's line.

    Main-file statements retain the author's spelling. Header statements come from
    the compiled preprocessor input, so the explanation also works for saved dumps.
    """
    filename, line = uid_sources(wd).get(uid, (None, 0))
    if not filename or not line:
        return None, ""
    if os.path.normpath(os.path.join(ROOT, filename)) == os.path.normpath(os.path.join(ROOT, src)):
        with open(os.path.join(ROOT, src)) as stream:
            lines = stream.read().splitlines()
        return str(line), lines[line - 1].strip() if line <= len(lines) else ""
    label = f"{line} ({filename})"
    path = os.path.join(wd, "u.i")
    if not os.path.exists(path):
        return label, ""
    current, number = None, 0
    with open(path, errors="replace") as stream:
        preprocessed = stream.read().splitlines()
    for text in preprocessed:
        marker = re.match(r'# (\d+) "([^"]*)"', text)
        if marker:
            number, current = int(marker.group(1)), marker.group(2)
            continue
        if current == filename and number == line:
            return label, text.strip()
        number += 1
    return label, ""


def dispositions(wd):
    """pseudo -> hard register, from global-alloc's 'Register dispositions'."""
    path = os.path.join(wd, "u.i.greg")
    out = {}
    if os.path.exists(path):
        text = open(path).read()
        m = re.search(r";; Register dispositions:\n(.*?)\n\n", text, re.S)
        if m:
            for a, b in re.findall(r"(\d+) in (\d+)", m.group(1)):
                out[int(a)] = int(b)
    return out


def regs_of(rtl):
    return [int(n) for n in re.findall(r"\(reg(?:/[a-z]+)*:\w+ (\d+)", rtl or "")]


def register_words(rtl):
    """Register operands and their SUBREG word offsets (agbcc offsets are ARM words)."""
    pattern = (r"\(subreg:\w+\s+\(reg(?:/[a-z]+)*:\w+ (\d+)[^()]*\)\s+(\d+)\)"
               r"|\(reg(?:/[a-z]+)*:\w+ (\d+)")
    return [(int(subreg or reg), int(word or 0))
            for subreg, word, reg in re.findall(pattern, rtl or "")]


def register_widths(insns):
    """Pseudo/hard-register widths in 32-bit ARM words, including enclosing SUBREGs.

    A DI value allocated at r2 also occupies r3; looking only at its first
    hard register misses that conflict. Narrow uses must not shrink its width.
    """
    words = {"PDI": 2, "DI": 2, "DF": 2, "CSI": 2, "CDI": 4, "CTI": 8,
             "COI": 16, "SC": 2, "DC": 4, "XC": 6, "TC": 8}
    out = {}
    for _, _, rtl in insns:
        for mode, number in re.findall(r"\(reg(?:/[a-z]+)*:(\w+) (\d+)", rtl):
            reg = int(number)
            out[reg] = max(out.get(reg, 1), words.get(mode, 1))
    return out


def occupies_hard_register(reg, want, hard, widths):
    first = reg if reg < 16 else hard.get(reg, -1)
    return 0 <= first < 16 and first <= want < min(16, first + widths.get(reg, 1))


def function_trace(text, func):
    """Only FUNC's trace records. UIDs and decision indices restart in each function.
    PRE runs after cse1, so its unlabelled records belong to that cse marker;
    loop traces carry their own function marker before the next cse pass.
    """
    out, current = [], None
    for ln in text.splitlines():
        m = re.match(r"cse pass \d (\w+)$|loopopt fn=(\w+)$", ln)
        if m:
            current = m.group(1) or m.group(2)
        if current == func:
            out.append(ln)
    return "\n".join(out)


def parse_trace(text, func):
    """FUNC's CSE_WHY / CSE_DEBUG output, split by pass; never mix units' UIDs."""
    text = function_trace(text, func)
    passes, cur = {}, None
    block = None
    for seq, ln in enumerate(text.splitlines()):
        m = re.match(r"cse pass (\d)", ln)
        if m:
            cur = passes.setdefault(int(m.group(1)), {"eqv": [], "why": []})
            block = None
            continue
        if cur is None:
            continue
        if ln.startswith("path "):
            d = re.match(r"path pass=\d from=(\d+) to=(\d+) cuid=(\d+)\.\.(\d+) branches=\d+:(.*)", ln)
            if d:
                cur.setdefault("paths", {})[(int(d.group(3)), int(d.group(4)))] = (
                    int(d.group(1)), int(d.group(2)), d.group(5).split())
            continue
        if ln.startswith("eqv "):
            d = dict(re.findall(r"(\w+)=(-?\d+)", ln))
            cur["eqv"].append(dict({k: int(v) for k, v in d.items()}, seq=seq))
        elif ln.startswith("cse_why"):
            block = {"head": ln, "rows": [], "seq": seq}
            cur["why"].append(block)
        elif block is not None and ln.startswith("  ") and not ln.startswith("  (equal"):
            m = re.match(r"\s+(\w+)\s+cost\s+(-?\d+)\s+(?:entered at insn\s+(\d+)\s+)?(?:canon\s+(\d+)\s+)?(.*)", ln)
            if m:
                block["rows"].append({"kind": m.group(1), "cost": int(m.group(2)),
                                      "entered": int(m.group(3)) if m.group(3) else None,
                                      "canon": int(m.group(4)) if m.group(4) else None,
                                      "exp": m.group(5).strip()})
            elif block["rows"]:
                block["rows"][-1]["exp"] += " " + ln.strip()
    return passes


@by_dumps("u.i.{pass}")
def insn_list(wd, p):
    """[(uid, kind, rtl)] for every insn in pass P's dump, in order."""
    path = os.path.join(wd, "u.i." + p)
    if not os.path.exists(path):
        return []
    return [(int(m.group(2)), m.group(1), one_line(m.group(0)))
            for m in re.finditer(r"^\((insn|jump_insn|call_insn)(?:/\w)* (\d+) .*?(?=^\(|\Z)", open(path).read(), re.S | re.M)]


def equiv_constant_inherit(greg, lreg, uid, got):
    """Reload's find_equiv_reg inheritance of a constant (reload.c): an operand pseudo with a REG_EQUIV
    constant is replaced by the constant before reload, and an earlier insn that loaded that constant
    into a low register (often the reload of the pseudo's own set) serves it. GREG and LREG are
    insn_list rows. Returns (pseudo, constant, load uid, set uid) or None."""
    order = [u for u, _, _ in greg]
    after = {u: r for u, _, r in greg}
    kinds = {u: k for u, k, _ in greg}
    if uid not in after:
        return None
    sets = {}
    for u, _, r in lreg:
        m = re.match(r"\(set \(reg(?:/\w)*:\w+ (\d+)\) \(const_int (-?\d+)\)\)", r or "")
        if m:
            sets.setdefault(int(m.group(1)), []).append((u, int(m.group(2))))
    before = {u: r for u, _, r in lreg}.get(uid)
    if before is None:
        return None
    i = order.index(uid)
    for u in reversed(order[max(0, i - 12):i]):
        r = after[u] or ""
        m = re.match(r"\(set \(reg(?:/\w)*:\w+ (\d+) \w+\) (.*)\)$", r)
        if kinds[u] == "call_insn":  # a call clobbers the low registers
            return None
        if not m or int(m.group(1)) != got:
            continue
        mc = re.match(r"\(const_int (-?\d+)\)$", m.group(2))
        if not mc:
            return None
        c = int(mc.group(1))
        for ps in regs_of(before):
            ss = sets.get(ps, [])
            if len(ss) == 1 and ss[0][1] == c:
                return ps, c, u, ss[0][0]
        return None
    return None


def missing_inherited_copies(rows, greg, lreg):
    """Explain a ROM-only inverse copy that reload omitted by reusing its constant load.

    Require the adjacent matching copy and consumer, and verify both against
    the pre/post-reload RTL. This is compiler evidence about the candidate;
    it does not assert which source spelling produced the ROM's extra copy.
    """
    after = {u: r for u, _, r in greg}
    out = []
    for i, row in enumerate(rows):
        if row.get("tag") != "-":
            continue
        m = re.fullmatch(r"mov (r[0-7]), (r[89]|sl|sb|ip)", row.get("rom") or "")
        if not m or i == 0 or i + 1 >= len(rows):
            continue
        low, high = m.groups()
        prev, following = rows[i - 1], rows[i + 1]
        if prev.get("tag") != "=" or prev.get("draft") != f"mov {high}, {low}":
            continue
        uid = following.get("uid")
        if following.get("tag") != "=" or not uid:
            continue
        consumer = re.match(r"\(set \(reg[^)]*\) (.*)\)$", after.get(uid) or "")
        if not consumer or int(low[1:]) not in regs_of(consumer.group(1)):
            continue
        evidence = equiv_constant_inherit(greg, lreg, uid, int(low[1:]))
        if not evidence:
            continue
        pseudo, constant, load_uid, set_uid = evidence
        hnum = {"sb": 9, "sl": 10, "ip": 12}.get(high, int(high[1:]) if high.startswith("r") else -1)
        inverse = (rf"\(set \(reg(?:/\w)*:SI {hnum} \w+\) "
                   rf"\(reg(?:/\w)*:SI {low[1:]} \w+\)\)")
        if not re.fullmatch(inverse, after.get(set_uid) or ""):
            continue
        # A copy still present before jump2 was eliminated later, not inherited
        # by reload. Do not mislabel that separate mechanism.
        order = [u for u, _, _ in greg]
        lo, hi = order.index(set_uid), order.index(uid)
        copy_back = rf"\(set \(reg(?:/\w)*:\w+ {low[1:]} \w+\) \(reg(?:/\w)*:\w+ {hnum} \w+\)\)"
        if any(re.fullmatch(copy_back, after[u] or "") for u in order[lo + 1:hi]):
            continue
        out.append({"rom_addr": row.get("rom_addr"), "copy": row["rom"], "pseudo": pseudo,
                    "constant": constant, "load_uid": load_uid, "set_uid": set_uid,
                    "consumer_uid": uid, "low": low, "high": high})
    return out


def hard_of(wd):
    """pseudo -> hard register, read off the insns: each operand before allocation (lreg) against the
    same operand after reload (greg). Covers local-alloc pseudos, which 'Register dispositions' omits."""
    after = {u: r for u, _, r in insn_list(wd, "greg")}
    out = {}
    for u, _, r in insn_list(wd, "lreg"):
        a, b = register_words(r), register_words(after.get(u))
        if len(a) == len(b):
            for (x, xword), (y, yword) in zip(a, b):
                if x >= 16 and y < 16:
                    out.setdefault(x, y + yword - xword)
    # the operand can be a reload register (a value loaded into r2, then copied to ip): what global
    # alloc decided wins for its pseudos
    out.update(dispositions(wd))
    return out


def alloc_records(wd, func, *, global_order=False):
    """Pseudo allocation records. Request global_order to retain the G record of a locally placed pseudo.

    G: rank, priority, refs, live, calls, hard. L: block, priority, birth, death, refs, hard.
    """
    func = dump_func(wd, func)
    out = {}
    path = os.path.join(wd, "names.txt")
    rank = 0
    if not os.path.exists(path):
        return out
    with open(path) as trace:
        for ln in trace:
            p = ln.split()
            if p[0] == "G" and p[1] == func:
                if out.get(int(p[2]), ("G",))[0] != "L":
                    out[int(p[2])] = ("G", rank, int(p[3]), int(p[4]), int(p[5]), int(p[6]), int(p[7]))
                rank += 1
            elif not global_order and p[0] == "L" and p[1] == func and int(p[10]) >= 0:
                # local alloc runs first; a pseudo it placed also shows up in the G list, so L wins
                out[int(p[3])] = ("L", int(p[2]), int(p[5]), int(p[6]), int(p[7]), int(p[8]), int(p[10]))
    if not global_order:
        for member, owner in local_quantity_owners(wd, func).items():
            out[member] = out[owner]
    return out


@by_dumps("u.i.lreg", "names.txt")
def local_quantity_owners(wd, func):
    """Recover tied local members omitted by the quantity-head-only L records.

    lreg records every placed pseudo. A dying operand and its destination in
    the same hard register connect members; accept only components with one
    recorded quantity head. Separate recorded quantities are never merged.
    """
    path = os.path.join(wd, "u.i.lreg")
    if not os.path.exists(path):
        return {}
    with open(path) as stream:
        text = stream.read()
    names_path = os.path.join(wd, "names.txt")
    func = dump_func(wd, func)
    recorded_heads = set()
    names = []
    if os.path.exists(names_path):
        with open(names_path) as stream:
            names = stream.readlines()
    for line in names:
        fields = line.split()
        if len(fields) > 10 and fields[0] == "L" and fields[1] == func and int(fields[10]) >= 0:
            recorded_heads.add(int(fields[3]))
    placed = {int(p): int(h) for p, h in re.findall(r"^;; Register (\d+) in (\d+)\.", text, re.M)}
    graph = {p: set() for p in placed}
    for match in re.finditer(r"^\(insn(?:/\w)* \d+ .*?(?=^\(|\Z)", text, re.M | re.S):
        block = match.group(0)
        dest = re.match(r"\(set \(reg(?:/\w)*:\w+ (\d+)\)", one_line(block))
        if not dest or int(dest.group(1)) not in placed:
            continue
        x = int(dest.group(1))
        operands = regs_of(one_line(block))
        for dead in re.findall(r"REG_DEAD \(reg(?:/\w)*:\w+ (\d+)\)", block):
            y = int(dead)
            if y != x and y in operands[1:] and y in placed and placed[x] == placed[y]:
                graph[x].add(y)
                graph[y].add(x)
    owners, seen = {}, set()
    for start in graph:
        if start in seen:
            continue
        pending, component = [start], set()
        while pending:
            x = pending.pop()
            if x in component:
                continue
            component.add(x)
            pending.extend(graph[x] - component)
        seen.update(component)
        heads = list(component & recorded_heads)
        if len(heads) == 1:
            owners.update((x, heads[0]) for x in component if x != heads[0])
    return owners


def small_sort_order(pris):
    """local-alloc's allocation order for a block's qtys, given their priorities by qty number.
    block_alloc sorts 2 or 3 qtys by hand, but its qty_compare(0, 1) and qty_compare(1, 2) compare qty
    numbers, not the entries of qty_order being exchanged; 4 or more go through qsort (priority, then
    qty number). Returns (order used, order by priority)."""
    n = len(pris)
    real = sorted(range(n), key=lambda q: (-pris[q], q))
    order = list(range(n))
    cmp = lambda a, b: pris[b] - pris[a]
    if n == 3:
        if cmp(0, 1) > 0:
            order[0], order[1] = order[1], order[0]
        if cmp(1, 2) > 0:
            order[2], order[1] = order[1], order[2]
    if n in (2, 3) and cmp(0, 1) > 0:
        order[0], order[1] = order[1], order[0]
    return (order if n in (2, 3) else real), real


@by_dumps("names.txt")
def small_sort_quantities(wd, func):
    """All local heads by block and quantity number, including failed placements."""
    func = dump_func(wd, func)
    path = os.path.join(wd, "names.txt")
    blocks = {}
    if os.path.exists(path):
        with open(path) as stream:
            for line in stream:
                p = line.split()
                if len(p) >= 11 and p[0] == "L" and p[1] == func:
                    record = int(p[3]), int(p[5]), p[11] if len(p) > 11 else "-", int(p[9])
                    blocks.setdefault(int(p[2]), {})[int(p[4])] = record
    return blocks


def small_sort_ties(qtys):
    """Strictly rising priorities put quantity 0 last. Either adjacent tie puts it first."""
    if sorted(qtys) != [0, 1, 2] or any(v[3] for v in qtys.values()):
        return ()
    low, middle, high = (qtys[i][1] for i in range(3))
    if low < middle < high:
        return ((qtys[0][0], middle - low), (qtys[2][0], middle - high))
    return ()


def small_sort_note(wd, func, blk):
    """Explain the relevant thresholds in local-alloc's two- and three-quantity sort."""
    qtys = small_sort_quantities(wd, func).get(blk, {})
    say1 = lambda q: f"{qtys[q][0]}{'' if qtys[q][2] == '-' else ' ' + qtys[q][2]} (priority {qtys[q][1]})"
    if sorted(qtys) == [0, 1] and qtys[1][1] > qtys[0][1]:
        # Two qtys sort by priority, so qty 1 goes first. A third local value born after them with a
        # lower priority than qty 1 (say a loaded value kept in its own temp, not a user variable)
        # makes the hand sort's swaps cancel and allocates the first-born qty 0 first.
        return (f"    block {blk} has two local quantities, allocated by priority: {say1(1)} before"
                f" {say1(0)}. With a third local value born after them and a lower priority than the first"
                f" (for example a loaded value multiplied at the call, so the load is a temp rather than a"
                f" user variable), block_alloc's hand sort allocates the first-born {qtys[0][0]} first (fact 38)")
    if len(qtys) != 3 or sorted(qtys) != [0, 1, 2]:
        return None
    if ties := small_sort_ties(qtys):
        changes = " or ".join(f"AGBCC_PRI={p}:{delta:+d}" for p, delta in ties)
        return (f"    block {blk} has exactly three local quantities with rising priorities"
                f" {say1(0)} < {say1(1)} < {say1(2)}. block_alloc allocates the last-born first."
                f" Either adjacent tie puts {qtys[0][0]} first by the hand sort (fact 38). Try {changes}.")
    used, real = small_sort_order([qtys[q][1] for q in range(3)])
    if used == real:
        return None
    say = lambda order: ", ".join(f"{qtys[q][0]}{'' if qtys[q][2] == '-' else ' ' + qtys[q][2]}"
                                  f" (priority {qtys[q][1]})" for q in order)
    return (f"    block {blk} has exactly three local quantities. block_alloc sorts so few by hand, and its"
            f" qty_compare(0, 1) / (1, 2) compare qty numbers, not the entries it swaps (local-alloc.c), so they"
            f" are allocated as {say(used)} instead of by priority ({say(real)}). A fourth local value in"
            f" the block (for example a store through a block-local pointer), or one fewer, gives a real sort"
            f" (fact 38)")


def conflicts(wd):
    """pseudo -> (pseudo conflicts, hard-register conflicts), from global-alloc's dump."""
    out = {}
    path = os.path.join(wd, "u.i.greg")
    for m in re.finditer(r"^;; (\d+) conflicts:(.*)$", open(path).read() if os.path.exists(path) else "", re.M):
        ns = [int(x) for x in m.group(2).split()]
        out[int(m.group(1))] = ({n for n in ns if n >= 16}, {n for n in ns if n < 16})
    return out


REG_ALIASES = {"sb": 9, "sl": 10, "fp": 11, "ip": 12, "sp": 13, "lr": 14, "pc": 15}


def rname(n):
    """The assembler's name for hard register N."""
    return {v: k for k, v in REG_ALIASES.items()}.get(n, f"r{n}")


def reg_nums(text):
    """Register operands of an assembly line in order, as numbers (sb/sl/fp/ip/sp/lr/pc included)."""
    out = []
    for m in re.finditer(r"\b(?:r(\d+)|(sb|sl|fp|ip|sp|lr|pc))\b", (text or "").split(None, 1)[-1] if text else ""):
        out.append(int(m.group(1)) if m.group(1) else REG_ALIASES[m.group(2)])
    return out


def commuted_register_operands(rom, draft):
    """Same three-register commutative instruction with only its inputs exchanged.

    Do not turn this into two allocation diagnoses: changing register assignments
    would disturb the surrounding instructions without addressing operand order.
    """
    pattern = r"(adds?|muls?|ands?|orrs?|eors?)\s+((?:r\d+|sb|sl|fp|ip|sp|lr|pc)\s*,\s*(?:r\d+|sb|sl|fp|ip|sp|lr|pc)\s*,\s*(?:r\d+|sb|sl|fp|ip|sp|lr|pc))"
    a, b = re.fullmatch(pattern, rom or ""), re.fullmatch(pattern, draft or "")
    if not a or not b or a[1] != b[1]:
        return False
    rr, dr = reg_nums(rom), reg_nums(draft)
    return rr[0] == dr[0] and rr[1] != rr[2] and rr[1:] == dr[:0:-1]


def register_permutation(before, after):
    """An order change preserving every register occurrence, including repeats."""
    return before != after and sorted(before) == sorted(after)


REG_TOKEN = re.compile(r"\b(?:r\d+|sb|sl|fp|ip|sp|lr|pc)\b")


def register_twin(rows, row):
    """The ROM row a '+' row stands for when the listing shows them as '-' and '+' only because the
    alignment counts high registers (`mov ip, r2` against `mov sb, r2`): in the run of '-' rows next to
    the run of '+' rows holding ROW, the one at the same position, or else the only one, with the same
    text once registers are set aside. None if there is none."""
    if not row or row.get("tag") != "+" or row.get("rom") or not row.get("draft"):
        return None
    idx = next((i for i, r in enumerate(rows) if r is row), None)
    if idx is None:
        return None
    def copy_shape(text):  # a low-register copy is `adds rD, rS, #0`, a high one `mov rD, rS`: one insn
        t = REG_TOKEN.sub("R", text)
        return "mov R, R" if t == "adds R, R, #0" else t
    shape = copy_shape(row["draft"])

    def run(i, tag, step):
        out = []
        while 0 <= i < len(rows) and rows[i]["tag"] == tag:
            out.append(i)
            i += step
        return out
    lo = idx
    while lo - 1 >= 0 and rows[lo - 1]["tag"] == "+":
        lo -= 1
    hi = idx
    while hi + 1 < len(rows) and rows[hi + 1]["tag"] == "+":
        hi += 1
    pos = idx - lo
    for minus in (run(lo - 1, "-", -1)[::-1], run(hi + 1, "-", 1)):
        same = [j for j in minus if rows[j]["rom"] and copy_shape(rows[j]["rom"]) == shape]
        if pos < len(minus) and minus[pos] in same:
            return rows[minus[pos]]
        if len(same) == 1:
            return rows[same[0]]
    return None


def moved_rows(rows, window=8):
    """{index: partner index} for a '+' row and a '-' row with the same text close together: the
    same instruction at another position (an order difference), not a missing or extra one."""
    out = {}
    for i, r in enumerate(rows):
        if r["tag"] != "+" or i in out:
            continue
        for j in range(max(0, i - window), min(len(rows), i + window + 1)):
            q = rows[j]
            if q["tag"] == "-" and j not in out and q["rom"] == r["draft"]:
                out[i], out[j] = j, i
                break
    return out


def moved_rows_note(rows):
    """One line for report() about the moved_rows pairs, or "". It suggests `why UID` only for a
    moved draft row that has an RTL uid (pool data and other unattributed rows have none)."""
    moved = moved_rows(rows)
    if not moved:
        return ""
    uid = next((rows[i]["uid"] for i in sorted(moved)
                if rows[i]["tag"] == "+" and rows[i].get("uid") is not None), None)
    detail = (f"`why {uid}` names what reads each copy" if uid is not None else
              "the moved rows have no RTL UIDs, see the full listing")
    count = len(moved) // 2
    return (f"The listings share {count} instruction{'s' if count != 1 else ''} at different positions"
            f" (an order difference, not a missing one): {detail}")


def constant_def(texts, i, reg, window=8):
    """True when register REG holds a constant at TEXTS[i]: its last write within WINDOW lines
    before i is `movs`/`ldr =`, possibly through a self-applied `rsbs`/`lsls`/`mvns` of it."""
    for j in range(i - 1, max(-1, i - 1 - window), -1):
        t = texts[j]
        if not t or asm_dest(t) != reg:
            continue
        if re.match(r"(movs\s+r\d+,\s*#|ldr\s+r\d+,\s*=)", t):
            return True
        if re.match(r"(rsbs|lsls|mvns)\s", t) and reg_nums(t)[1:2] == [reg]:
            return constant_def(texts, j, reg, window)
        return False
    return False


def last_write(texts, i, reg, window=8):
    """The index of the last line within WINDOW before TEXTS[i] that writes REG, or None."""
    for j in range(i - 1, max(-1, i - 1 - window), -1):
        if texts[j] and asm_dest(texts[j]) == reg:
            return j
    return None


def and_tie_hints(rows):
    """[(row index, line, tied, shared)] where the ROM's `ands rA, rB` (or `orrs`) writes the
    register holding the constant and the draft's writes the value (or the other way round): the
    tied operand differs, which the C operand order decides (README fact 33). Identical text counts
    too, when the registers' roles differ. SHARED is set when the ROM keeps the constant's register
    and the draft's constant lives on past the and: the line of a later and that reads its register
    again, or "reload" when reload loads it there (a spilled pseudo, which regmove did not tie to,
    so it does not die here). regmove cannot tie to such a constant whatever the operand order
    (README fact 37)."""
    rom = [r["rom"] for r in rows]
    dr = [r["draft"] for r in rows]
    out = []
    for i, r in enumerate(rows):
        op = (r["rom"] or "").split(" ", 1)[0]
        if op not in ("ands", "orrs") or (r["draft"] or "").split(" ", 1)[0] != op:
            continue
        a, b = (reg_nums(r["rom"]) + [None, None])[:2]
        p, q = (reg_nums(r["draft"]) + [None, None])[:2]
        if a is None or p is None:
            continue
        rk = constant_def(rom, i, a), constant_def(rom, i, b)
        dk = constant_def(dr, i, p), constant_def(dr, i, q)
        if rk[0] != rk[1] and dk[0] != dk[1] and rk[0] != dk[0]:
            shared = None
            if rk[0]:
                later = [j for j in readers_after(rows, i, "draft", q) if (dr[j] or "").startswith("ands ")]
                d = last_write(dr, i, q)
                shared = ((rows[later[0]].get("line") or "?") if later
                          else "reload" if d is not None and (rows[d].get("born") or "").startswith("greg") else None)
            out.append((i, r.get("line") or "", "constant" if rk[0] else "value", shared))
    return out


def arg_order_hints(rows):
    """[(row index of the bl, line, register, kind)] where the ROM sets argument register rN first in
    the setup of a call and the draft sets it later. kind "precomputed": the ROM pulled rN ahead of
    the others, so expand_call precomputed that argument, which it does for one that needs a
    conversion to the parameter's type (README fact 35). kind "constant": the ROM sets the
    registers in ascending order and the draft loads a constant argument (`ldr rX, =K`,
    `movs rX, #K`) ahead of them, so the draft's constant pseudo was set before the argument
    copies; an argument set into a fresh pseudo before the constant (an inline wrapper's parameter)
    gives the ROM's order (README fact 61)."""
    out = []
    for i, r in enumerate(rows):
        if not (r["rom"] or "").startswith("bl ") or not (r["draft"] or "").startswith("bl "):
            continue
        orders = {}
        for side in ("rom", "draft"):
            seq = []
            for j in range(i - 1, max(-1, i - 13), -1):
                t = rows[j][side]
                if t is None:
                    continue
                if re.match(r"(bl?|b[a-z]{2}|bx|cmp|pop|push)\s", t) or t.startswith("."):
                    break
                d = asm_dest(t)
                if d is not None and d <= 3 and d not in seq:
                    seq.append(d)
            orders[side] = seq[::-1]
        ro, do = orders["rom"], orders["draft"]
        if len(ro) < 2 or sorted(ro) != sorted(do) or ro == do:
            continue
        first = ro[0]
        if do.index(first) > 0 and [x for x in ro if x != first] == [x for x in do if x != first]:
            kind = "precomputed"
            if ro == sorted(ro):
                early = do[0]
                for j in range(i - 1, max(-1, i - 13), -1):
                    t = rows[j]["draft"]
                    if t is not None and asm_dest(t) == early:
                        if re.match(r"(ldr r\d+, =|movs r\d+, #)", t):
                            kind = "constant"
                        break
            out.append((i, r.get("line") or "", first, kind))
    return out


def reversed_loop_hints(rows):
    """[(row index, line, side)] where loop.c reversed a loop on SIDE ("draft" or "rom") and not on
    the other (README fact 40). The draft's reversed loop ends in a `cmp rN, #0` that loop.c made
    (born "loop"), near a ROM `cmp rM, #K` with K != 0 that the draft lacks; the ROM's is a
    `cmp rN, #0` after `subs rN, #1` aligned with a draft `cmp rM, #K` after `adds rM, #1`."""
    cmp = re.compile(r"cmp (r\d+|sb|sl|fp|ip), #(0x[0-9a-f]+|\d+)$")
    out, seen = [], set()
    for i, r in enumerate(rows):
        m = cmp.match(r["draft"] or "")
        if not m or int(m.group(2), 0) != 0 or r["tag"] == "=":
            continue
        near = range(max(0, i - 8), min(len(rows), i + 9))
        if r.get("born") != "loop":
            # no pass names (the build's bytes differ from the -g compile's): ask for the decrement
            # (`subs rN, #1`, or -1 made by `rsbs` for a high register) and the ROM's increment
            back = [rows[j]["draft"] or "" for j in range(max(0, i - 6), i)]
            if not any(t == f"subs {m.group(1)}, #1" or re.match(r"rsbs (r\d), \1, #0$", t) for t in back):
                continue
            if not any(rows[j]["tag"] != "=" and re.match(r"adds (r\d+), #1$", rows[j]["rom"] or "")
                       for j in near):
                continue
        for j in near:
            mr = cmp.match(rows[j]["rom"] or "")
            if mr and int(mr.group(2), 0) != 0 and rows[j]["tag"] != "=":
                if j not in seen:
                    seen.add(j)
                    out.append((i, r.get("line") or rows[j].get("line") or f"at ROM {rows[j]['rom_addr']}",
                                "draft"))
                break
    for i, r in enumerate(rows):
        mr, md = cmp.match(r["rom"] or ""), cmp.match(r["draft"] or "")
        if not (mr and md) or int(mr.group(2), 0) != 0 or int(md.group(2), 0) == 0:
            continue
        steps = 0
        for side, op, reg in (("rom", "subs", mr.group(1)), ("draft", "adds", md.group(1))):
            for j in range(i - 1, max(-1, i - 6), -1):
                t = rows[j][side]
                if t is None:
                    continue
                if t == f"{op} {reg}, #1":
                    steps += 1
                    break
                if re.match(r"(bl?|b[a-z]{2}|bx|pop|push)\s", t) or t.startswith("."):
                    break
        if steps == 2:
            out.append((i, r.get("line") or f"at ROM {r['rom_addr']}", "rom"))
    return out


def shared_constant_hints(rows):
    """[(row index, line, register, constant, line of its set, calls)] where the ROM reads a constant
    from a call-saved register (r4-r7) that a `movs rH, #K` set before at least one call, and the
    draft's insn on that row reads a `movs rY, #K` of its own a few insns up. cse gave the late use
    the register of an earlier one: the original wrote the statement in every branch reaching it,
    which cse entered by following jumps, and jump2 merged the copies (README fact 65)."""
    rom = [r["rom"] for r in rows]
    dr = [r["draft"] for r in rows]
    out, seen = [], set()
    for i, r in enumerate(rows):
        if r["tag"] == "=" or not rom[i] or not dr[i]:
            continue
        for h in asm_reads(rom[i]):
            if not 4 <= h <= 7 or h in seen:
                continue
            j = next((k for k in range(i - 1, -1, -1) if rom[k] and asm_dest(rom[k]) == h), None)
            m = re.match(r"movs r\d+, #(0x[0-9a-f]+|\d+)$", rom[j] or "") if j is not None else None
            if not m:
                continue
            calls = sum(1 for k in range(j + 1, i) if (rom[k] or "").startswith("bl "))
            if not calls:
                continue
            k_text = f"#{m.group(1)}"
            mine = [k for k in range(max(0, i - 4), i)
                    if re.match(r"movs (r\d+), %s$" % re.escape(k_text), dr[k] or "")]
            if not any(reg_nums(dr[k])[0] in asm_reads(dr[i]) for k in mine):
                continue
            seen.add(h)
            set_line = next((rows[k].get("line") for k in list(range(j, len(rows))) if rows[k].get("line")), "?")
            out.append((i, r.get("line") or "?", h, k_text, set_line, calls))
    return out


def zero_orr_hints(rows):
    """[(row index, line, zero register)] where the ROM has an `orrs rX, rZ` the draft lacks, rZ set
    by a `movs rZ, #0` earlier with a branch between (another basic block). Two statements updating a
    u16 field, `f |= A; f &= ~B;`, leave the field insert's cleared part as that zero register
    (README fact 103)."""
    out = []
    rom = [r["rom"] for r in rows]
    for i, r in enumerate(rows):
        if r["tag"] != "-":
            continue
        m = re.match(r"orrs r\d+, r(\d+)$", rom[i] or "")
        if not m:
            continue
        z = int(m.group(1))
        j = next((k for k in range(i - 1, -1, -1) if rom[k] and asm_dest(rom[k]) == z), None)
        if j is None or not re.match(r"movs r\d+, #0$", rom[j]):
            continue
        if not any(re.match(r"b[a-z]{2} ", rom[k] or "") for k in range(j + 1, i)):
            continue
        line = next((rows[k].get("line") for k in list(range(i, len(rows))) + list(range(i, -1, -1))
                     if rows[k].get("line")), "?")
        out.append((i, line, z))
    return out


def bitfield_zero_hints(rows):
    """[(row index, line, zero register)] where the ROM has a `movs rZ, #0` the draft lacks, sitting
    between a load (ldr/ldrh/ldrb) and the orrs/ands that combines with it, whose result is stored
    back to the loaded address. That zero is the and-mask of a full-width bitfield store
    (`f->bits = A | f->bits;` through a `u16 bits : 16` or `u8 bits : 8` view, README fact 25)."""
    out = []
    rom = [r["rom"] for r in rows]
    for i, r in enumerate(rows):
        if r["tag"] != "-":
            continue
        m = re.match(r"movs r(\d+), #0$", rom[i] or "")
        if not m:
            continue
        load = next((k for k in range(i - 1, max(-1, i - 4), -1)
                     if re.match(r"ldr[bh]? r\d+, \[r\d+", rom[k] or "")), None)
        op = next((k for k in range(i + 1, min(len(rom), i + 4))
                   if re.match(r"(orrs|ands) r\d+, r\d+$", rom[k] or "")), None)
        if load is None or op is None:
            continue
        base = re.search(r"\[(r\d+(?:, #0x[0-9a-f]+)?)\]", rom[load]).group(1)
        dest = re.match(r"(?:orrs|ands) (r\d+)", rom[op]).group(1)
        if not any(re.match(rf"str[bh]? {dest}, \[{re.escape(base)}\]$", rom[k] or "")
                   for k in range(op + 1, min(len(rom), op + 3))):
            continue
        line = next((rows[k].get("line") for k in list(range(i, len(rows))) + list(range(i, -1, -1))
                     if rows[k].get("line")), "?")
        out.append((i, line, int(m.group(1))))
    return out


def flag_thread_hints(rows):
    """[(row index, line)] where the ROM keeps a materialized 0/1 flag the draft has lost: on the
    ROM side `movs rX, #A`, `b`, (pool words), `movs rX, #B`, `cmp rX, #0` with {A, B} = {0, 1},
    and at least one of those insns missing from the draft. jump.c threaded the draft's jumps past
    the test (README fact 51)."""
    seq = [(i, r["rom"]) for i, r in enumerate(rows)
           if r["rom"] and not r["rom"].startswith(".") and r["rom"] != "movs r0, r0"]
    out = []
    for k in range(len(seq) - 3):
        (i0, a), (_, b), (_, c), (i3, d) = seq[k:k + 4]
        m1, m2 = re.match(r"movs (r\d), #([01])$", a), re.match(r"movs (r\d), #([01])$", c)
        if not (m1 and m2 and b.startswith("b ") and m1.group(1) == m2.group(1)
                and m1.group(2) != m2.group(2) and d == f"cmp {m1.group(1)}, #0"):
            continue
        if any(rows[j]["tag"] == "-" for j in range(i0, i3 + 1)):
            line = next((rows[j].get("line") for j in list(range(i3, len(rows))) + list(range(i0, -1, -1))
                         if rows[j].get("line")), "?")
            out.append((i0, line))
    return out


R0_NO_WRITE = ("str", "cmp", "cmn", "tst", "b", "push", "pop", "bx", "svc", "swi", ".")


def writes_r0(text):
    """True when the Thumb instruction TEXT writes r0 (its first operand, for an op that writes it)."""
    op, _, rest = text.partition(" ")
    if op.startswith(R0_NO_WRITE) or op == "movs" and rest == "r0, r0":
        return op.startswith("pop") and "r0" in rest
    return rest.split(",")[0].strip() == "r0"


def untouched_r0_hint(rows):
    """True when the ROM body reads r0, never writes it and calls nothing, while the draft writes r0:
    a non-void function with no return statement keeps the incoming r0 live (README fact 95)."""
    rom = [r["rom"] for r in rows if r.get("rom") and not r["rom"].startswith(".")]
    draft = [r["draft"] for r in rows if r.get("draft") and not r["draft"].startswith(".")]
    if not rom or any(t.partition(" ")[0] in ("bl", "blx") for t in rom):
        return False
    reads = any(re.search(r"\br0\b", t.partition(" ")[2]) for t in rom)
    return reads and not any(writes_r0(t) for t in rom) and any(writes_r0(t) for t in draft)


def statement_macros(text, reach, starts):
    """[(name, 1-based line)] for each `#define NAME(...) do {` macro the unit defines and uses inside
    the functions REACH covers (the first use): the single-use statement macros CLAUDE.md counts as
    a matching concession."""
    out = []
    for m in re.finditer(r"^#define\s+(\w+)\([^)]*\)\s*\\?\s*\n?\s*do\s*\{", text, re.M):
        name = m.group(1)
        for u in re.finditer(r"\b%s\s*\(" % re.escape(name), text):
            if u.start() == m.start(1):
                continue
            if not reach or any(a <= u.start() < b for a, b in reach.values()):
                out.append((name, text.count("\n", 0, u.start()) + 1))
                break
    return out


def cross_merges(stderr, func):
    """[(jump, target, first, first_target)]: jump2's cross-jumps in FUNC, from AGBCC_CROSS_TRACE.
    JUMP's tail from FIRST on is replaced by a jump to FIRST_TARGET, the same code before TARGET
    (the label JUMP goes to, or another jump to that label)."""
    out = []
    for m in re.finditer(r"^CROSS (?:(\S+) )?jump (\d+) target (\d+): share (\d+) with (\d+)$", stderr, re.M):
        if m.group(1) in (None, func):
            out.append(tuple(int(m.group(k)) for k in range(2, 6)))
    return out


def jump2_input(wd, func):
    """(real insn uids in order, uid -> kind, all insns and labels in order as (uid, kind, head)) for
    FUNC as jump2 starts (the greg dump). USE and CLOBBER insns are left out of the order:
    cross-jumping compares them but does not count them."""
    path = os.path.join(wd, "u.i.greg")
    order, kinds, seq = [], {}, []
    if not os.path.exists(path):
        return order, kinds, seq
    text = open(path).read()
    parts = re.split(r"(?m)^(?=;; Function \w+)", text)
    mine = [p for p in parts if re.match(r";; Function %s\b" % re.escape(func), p)]
    for blk in re.split(r"\n\n", mine[0] if mine else text):
        blk = re.sub(r"\A(?:;;[^\n]*\n)+", "", blk.lstrip("\n"))
        m = re.match(r"\((insn|jump_insn|call_insn|code_label|barrier)(?:/\w)* (\d+) \d+ \d+ ?(.*)", blk, re.S)
        if not m:
            continue
        u = int(m.group(2))
        kinds[u] = m.group(1)
        seq.append((u, m.group(1), m.group(3)))
        if m.group(1) not in ("code_label", "barrier") and not re.match(r"\((?:use|clobber) ", m.group(3)):
            order.append(u)
    return order, kinds, seq


def label_fallin(seq, jump):
    """What reaches JUMP's label by falling into it, as jump2's first try sees it: "nop" when the code
    before the label ends in a call and flow's (use 0) after it, "barrier" when nothing falls in,
    else None."""
    at = {u: i for i, (u, _, _) in enumerate(seq)}
    i = at.get(jump)
    m = re.search(r"\(label_ref (\d+)\)", seq[i][2]) if i is not None else None
    j = at.get(int(m.group(1))) if m else None
    if j is None:
        return None
    j -= 1
    while j >= 0 and seq[j][1] == "code_label":
        j -= 1
    if j < 0:
        return None
    if seq[j][1] == "barrier":
        return "barrier"
    if seq[j][2].startswith("(use (const_int 0))") and j > 0 and seq[j - 1][1] == "call_insn":
        return "nop"
    return None


def cross_jump_hints(rows, merges, order, kinds, lines, seq=()):
    """[(line, count, target line, via, apart)] for the cross-jumps next to a difference.
    A merge of one insn into the code before a label is a return's r0 set joining the last return
    (README fact 39) and is left out. APART is True when the ROM keeps code there that the draft's
    merge deleted (ROM rows the draft lacks next to the jump). Then (line, None, None, None, why)
    for a tail the draft keeps whole while the ROM's is shorter: draft-only rows ending at a jump
    that jump2 did not merge; WHY is label_fallin's reason the first try failed."""
    at = {r.get("uid"): i for i, r in enumerate(rows) if r.get("uid")}
    pos = {u: i for i, u in enumerate(order)}
    out, merged = [], set()
    for jump, target, first, first_t in merges:
        merged.add(jump)
        if first not in pos or jump not in pos:
            continue
        count = pos[jump] - pos[first]
        via = "label" if kinds.get(target) == "code_label" else "jump"
        if count < 2 and via == "label":
            continue
        i = at.get(jump)
        if i is None:
            continue
        near = rows[max(0, i - 5):i + 1]
        if all(r["tag"] == "=" for r in near):
            continue
        apart = any(r["tag"] == "-" for r in near)
        out.append((lines.get(jump, "?"), count, lines.get(target, "?"), via, apart))
    for i, r in enumerate(rows):
        u = r.get("uid")
        if not u or kinds.get(u) != "jump_insn" or u in merged or not (r["draft"] or "").startswith("b "):
            continue
        run = 0
        for j in range(i - 1, -1, -1):
            if rows[j]["tag"] != "+":
                break
            run += 1
        if run >= 2:
            out.append((lines.get(u, r.get("line") or "?"), None, None, None, label_fallin(seq, u)))
    return out


def asm_dest(text):
    """The register an assembly line writes, or None (stores, compares and branches write none)."""
    op = (text or "").split(None, 1)
    if not op or re.match(r"(str|cmp|cmn|tst|b|bl|bx|push|pop|\.)", op[0]):
        return None
    regs = reg_nums(text)
    return regs[0] if regs else None


def asm_reads(text):
    """Registers an assembly line reads."""
    regs = reg_nums(text)
    if asm_dest(text) is None:
        return regs
    if text.count(",") == 1 and re.match(
        r"(?:add|sub|and|orr|eor|mul|lsl|lsr|asr|adc|sbc|ror)s?\b", text
    ):
        # The two-operand form uses the destination as its first input.
        return regs[1:] + regs[:1]
    return regs[1:]


def readers_after(rows, i, side, reg, limit=12):
    """Rows after row I (on SIDE: 'rom' or 'draft') that read REG before it is written again."""
    out = []
    for j in range(i + 1, min(len(rows), i + 1 + 4 * limit)):
        t = rows[j][side]
        if not t:
            continue
        if reg in asm_reads(t):
            out.append(j)
        if asm_dest(t) == reg or len(out) >= limit:
            break
    return out


def preferences(wd):
    """pseudo -> hard registers global alloc prefers for it (greg dump), after expand_preferences."""
    path = os.path.join(wd, "u.i.greg")
    text = open(path).read() if os.path.exists(path) else ""
    return {int(m.group(1)): [int(x) for x in m.group(2).split()]
            for m in re.finditer(r"^;; (\d+) preferences:(.*)$", text, re.M)}


def pref_sources(wd, x, reg):
    """Where X picked up a preference for hard register REG in expand_preferences (global.c): insns that
    set an allocno while another dies, merging their preferences, walked in insn order and REG_DEAD note
    order as global.c does. Returns [(uid, other pseudo, notes in order)]."""
    prefs = preferences(wd)
    out = []
    path = os.path.join(wd, "u.i.lreg")
    text = open(path).read() if os.path.exists(path) else ""
    for m in re.finditer(r"^\((insn)(?:/\w)* (\d+) .*?(?=^\(|\Z)", text, re.S | re.M):
        flat = " ".join(m.group(0).split())
        d = re.match(r"\(insn(?:/\w)* \d+ \d+ \d+ \((?:parallel\[ \()?set \(reg(?:/\w)*:\w+ (\d+)\)", flat)
        if not d:
            continue
        dest = int(d.group(1))
        dead = [int(n) for n in re.findall(r"REG_DEAD \(reg(?:/\w)*:\w+ (\d+)\)", flat)]
        if x == dest:
            others = [n for n in dead if reg in prefs.get(n, [])]
        elif x in dead and reg in prefs.get(dest, []):
            others = [dest]
        else:
            continue
        if others:
            out.append((int(m.group(2)), others[0], dest, dead))
    return out


def rom_hard(wd):
    """pseudo -> the ROM's register for it: every aligned row with the same mnemonic votes, operand by
    operand, through the pseudos the lreg insn holds in the draft's register at that position."""
    hmap = hard_of(wd)
    pre = {u: r for u, _, r in insn_list(wd, "lreg")}
    votes = {}
    for row in json.load(open(os.path.join(wd, "diff.json"))):
        if not row.get("uid") or not row.get("rom") or not row.get("draft"):
            continue
        if row["rom"].split()[0] != row["draft"].split()[0]:
            continue
        rr, dr = reg_nums(row["rom"]), reg_nums(row["draft"])
        if len(rr) != len(dr):
            continue
        regs = regs_of(pre.get(row["uid"]))
        for a, b in zip(rr, dr):
            for x in regs:
                if x >= 16 and hmap.get(x) == b:
                    votes.setdefault(x, {}).setdefault(a, 0)
                    votes[x][a] += 1
    return {x: max(v, key=v.get) for x, v in votes.items()}


def live_lengths(wd, p):
    """pseudo -> REG_LIVE_LENGTH as the pass's dump prints it ('Register N used R times across L insns')."""
    path = os.path.join(wd, "u.i." + p)
    text = open(path).read() if os.path.exists(path) else ""
    return {int(m.group(1)): int(m.group(2))
            for m in re.finditer(r"^Register (\d+) used \d+ times across (\d+) insns", text, re.M)}


def life_note(wd, x, live):
    """Why global alloc's live length differs from flow's: update_equiv_regs (local-alloc.c) doubles the
    length of a register equivalent to a constant (REG_EQUIV: a symbol address or a number), so it gets half
    the priority, and regmove moves lengths between registers when it rewrites copies."""
    fl = live_lengths(wd, "flow").get(x)
    if fl is None or fl == live:
        return ""
    if live == 2 * fl:
        if not has_equiv_note(wd, x):
            return (f" [flow measured {fl}; doubled by update_equiv_regs (local-alloc.c) at its first set,"
                    f" a constant; a later non-constant set dropped the equivalence but not the doubling."
                    f" The doubling goes away only if the non-constant set comes first in the code]")
        return (f" [flow measured {fl}; doubled because it always holds a constant (REG_EQUIV):"
                f" update_equiv_regs, local-alloc.c, halves constant registers' priority]")
    if live % 2 == 0 and 0 < abs(live // 2 - fl) <= 2 and constant_set(wd, x):
        return (f" [flow measured {fl}; regmove's tie merged a constant's register into it (its set"
                f" `(set reg {x} (const_int ...))`, now {live // 2} insns), and update_equiv_regs (local-alloc.c)"
                f" doubled that at the constant set before the second set dropped the equivalence (fact 20):"
                f" {live}. Untied, or with the non-constant set first, it would not be doubled]")
    k = equiv_sets(wd, x)
    if k >= 2 and live == fl << k:
        return (f" [flow measured {fl}; update_equiv_regs (local-alloc.c) doubled it once for each of its"
                f" {k} sets with a REG_EQUIV note (x{1 << k}), so its priority fell to 1/{1 << k}."
                f" Setting it to the constant once (one set) doubles it only once]")
    return f" [flow measured {fl}; regmove changed it while rewriting copies]"


def constant_set(wd, x):
    """Pseudo X is set to a constant somewhere in the lreg dump (as after regmove ties a constant's
    register into it)."""
    path = os.path.join(wd, "u.i.lreg")
    if not os.path.exists(path):
        return False
    return re.search(rf"\(set \(reg(?:/\w)*:\w+ {x}\)\s*\(const_int -?\d+\)\)", open(path).read()) is not None


def equiv_sets(wd, x):
    """How many sets of pseudo X carry a REG_EQUIV note in the lreg dump: update_equiv_regs doubles a
    register's live length once per such set (REG_LIVE_LENGTH (regno) *= 2 in its insn walk)."""
    path = os.path.join(wd, "u.i.lreg")
    if not os.path.exists(path):
        return 0
    return sum(1 for b in re.split(r"\n\n", open(path).read())
               if re.search(rf"\(set \(reg(?:/\w)*:\w+ {x}\)", b) and "REG_EQUIV" in b)


def has_equiv_note(wd, x):
    """Pseudo X still carries a REG_EQUIV note on one of its sets after local-alloc."""
    path = os.path.join(wd, "u.i.lreg")
    if not os.path.exists(path):
        return True
    return any(re.search(rf"\(set \(reg(?:/\w)*:\w+ {x}\)", b) and "REG_EQUIV" in b
               for b in re.split(r"\n\n", open(path).read()))


def reg_pref(wd, x):
    """Pseudo X's preferred register class as regclass left it ('Register N used ...; pref CLASS' in the
    lreg dump), or None."""
    path = os.path.join(wd, "u.i.lreg")
    text = open(path).read() if os.path.exists(path) else ""
    m = re.search(rf"^Register {x} used [^\n]*?pref (\w+)", text, re.M)
    return m.group(1) if m else None


def class_note(wd, x, got, want):
    """A line when X's preferred class holds no register global alloc can give it (Thumb's STACK_REG is
    sp alone, HI_REGS r8-r15), so it lands in the alternate class: the usual reason a value that should
    be in r4-r7 sits in ip or r8. Empty otherwise."""
    pref = reg_pref(wd, x)
    if pref not in ("STACK_REG", "HI_REGS") or (got >= 8) == (want >= 8):
        return ""
    why = ("its only uses are adds of constants that `add rd, sp, #imm` could encode (multiples of 4 up to"
           " 1020), so regclass prices sp cheapest" if pref == "STACK_REG" else
           "regclass found high registers cheapest for its uses")
    return (f"    its preferred class is {pref} ({why}); find_reg finds nothing there and takes"
            f" {rname(got)} from the alternate class. Lever: give it a use that needs a low register (a load"
            f" or store through it, an in-place add), or fold it into a variable that has one")


HI_NAMES = {8: "r8", 9: "sb", 10: "sl", 11: "fp", 12: "ip"}


def minus_one_copy(rows):
    """Lines for a ROM `movs rA, #1; rsbs rA, rA, #0; adds rB, rA, #0` the draft lacks: reload loading -1
    for a QImode pseudo (movqi takes only constants 0..255, so -1 goes through a SImode spill register and
    a copy). A local s8/u8 is promoted to SImode and loads -1 directly (or #0xff); the unpromoted QImode
    temporary comes from a conditional stored into a struct field, `p->field = c ? 1 : -1;`, which
    store_field expands into a temporary. Through a cast pointer, `*(s8 *)(p + off) = c ? 1 : -1;`,
    store_expr instead stores in each arm (Armor_InitPartStretch, Armor_BeginPartTravelToPlayer)."""
    def triples(seq):
        out = []
        for i in range(len(seq) - 2):
            a = re.fullmatch(r"movs (r\d), #1", seq[i][0])
            if not a:
                continue
            r = a.group(1)
            b = re.fullmatch(rf"rsbs {r}, {r}, #0", seq[i + 1][0])
            c = re.fullmatch(rf"adds (r\d), {r}, #0", seq[i + 2][0])
            if b and c and c.group(1) != r:
                out.append(seq[i])
        return out
    rom, last = [], None
    for r in rows:  # a ROM-only row has no C line: use the last one seen
        last = r.get("line") or last
        if r.get("rom"):
            rom.append((r["rom"], r.get("line") or last, r.get("tag")))
    draft = [(r["draft"], r.get("line"), r.get("tag")) for r in rows if r.get("draft")]
    have = triples(rom)
    if not have or len(triples(draft)) >= len(have):
        return []
    lines = sorted({str(x[1]) for x in have if x[1]})
    at = f" (near C line {', '.join(lines)})" if lines else ""
    return [f"minus-one copy: the ROM loads -1 into a spill register and copies it{at}, which is reload "
            "moving -1 into a QImode pseudo. Store the conditional straight into a struct field, "
            "`p->field = c ? 1 : -1;` (not through a cast pointer, and not via a local s8, which is "
            "promoted to SImode)."]


def class_misplaced(wd, func, rom_text):
    """Lines for global-alloc pseudos whose preferred class has no allocatable register (STACK_REG, or
    HI_REGS) and that sit in a high register the ROM never names: their class, not their priority, put
    them there (Slime_EmitDeathDebris: an actor copy used only in adds of sp-encodable offsets went to ip)."""
    hard, names, out = hard_of(wd), pseudo_names(wd, func), []
    used = set(re.findall(r"\b(r\d+|sb|sl|fp|ip)\b", rom_text))
    for x, rec in sorted(alloc_records(wd, func).items()):
        h = hard.get(x, rec[6])
        if rec[0] != "G" or h not in HI_NAMES or HI_NAMES[h] in used:
            continue
        pref = reg_pref(wd, x)
        if pref in ("STACK_REG", "HI_REGS"):
            nm = f"{x} ({names[x]})" if names.get(x) else str(x)
            out.append(f"class: {nm} prefers {pref} and sits in {HI_NAMES[h]}, which the ROM never uses."
                       + class_note(wd, x, h, 0).replace("    its preferred class", " Its preferred class"))
    return out


def g_priority(refs, live):
    """global.c allocno_compare: floor_log2(refs) * refs / live * 10000 (size 1)."""
    return (max(refs, 1).bit_length() - 1) * refs * 10000 // max(live, 1)


def _sexp_end(t, i):
    d = 0
    while i < len(t):
        c = t[i]
        if c == '"':
            i = t.index('"', i + 1)
        elif c == "(":
            d += 1
        elif c == ")":
            d -= 1
            if d == 0:
                return i + 1
        i += 1
    return i


@by_dumps("u.i.{pass}")
def _all_mentions(wd, dump):
    """reg -> [(uid, loop depth)] for each mention in insn patterns of a dump (notes excluded). flow.c adds
    the loop depth (1 outside loops, +1 per enclosing loop) to REG_N_REFS for every use and set, so a
    mention inside a loop counts 2; combine and regmove adjust the count afterwards."""
    path = os.path.join(wd, "u.i." + dump)
    if not os.path.exists(path):
        return {}
    with open(path) as stream:
        t = stream.read()
    out, depth = collections.defaultdict(list), 1
    for m in re.finditer(r"^\((insn|jump_insn|call_insn|note)(?:/\w)* (\d+) \d+ \d+ ", t, re.M):
        if m.group(1) == "note":
            line = t[m.start():t.find("\n", m.end())]
            depth += ("NOTE_INSN_LOOP_BEG" in line) - ("NOTE_INSN_LOOP_END" in line)
            continue
        i = m.end()
        while t[i] in " \n\t":
            i += 1
        pat = t[i:_sexp_end(t, i)]
        for n in re.findall(r"\(reg(?:/\w)*:\w+ (\d+)\)", pat):
            out[int(n)].append((int(m.group(2)), depth))
    return out


def ref_mentions(wd, reg, dump="regmove"):
    return list(_all_mentions(wd, dump).get(reg, ()))


def ref_note(wd, reg, refs):
    """' = 3 mentions in a loop (x2) + 1 outside'-style breakdown of an allocation ref count."""
    ms = ref_mentions(wd, reg)
    if not ms:
        return ""
    by = {}
    for _, d in ms:
        by[d] = by.get(d, 0) + 1
    parts = [f"{n} mention{'s' if n > 1 else ''} " + ("outside loops" if d == 1 else f"in a loop (x{d})")
             for d, n in sorted(by.items())]
    total = sum(d for _, d in ms)
    txt = f"; refs = {' + '.join(parts)}"
    if total != refs:
        txt += f" = {total} in the regmove dump; combine/regmove adjusted the allocator's count to {refs}"
    return txt


def find_reg_view(wd, func):
    """pseudo -> [records] from AGBCC_DUMPPRI's F lines, one per find_reg call (global alloc, then reload's
    retries): dict with used1 (conflicts and class limits), sofar (regs_used_so_far), someone
    (regs_someone_prefers), cpref/pref (its preferences), first/pass (what the two passes found),
    final (after preferences), as hard-register sets."""
    func = dump_func(wd, func)
    def bits(h):
        v = int(h, 16)
        return {i for i in range(16) if v >> i & 1}
    out = {}
    path = os.path.join(wd, "names.txt")
    for ln in open(path) if os.path.exists(path) else []:
        p = ln.split()
        if p[0] == "F" and p[1] == func:
            out.setdefault(int(p[2]), []).append(dict(
                retrying=int(p[3]), alt=int(p[4]), used1=bits(p[5]), sofar=bits(p[6]), someone=bits(p[7]),
                cpref=bits(p[8]), pref=bits(p[9]), first=int(p[10]), passno=int(p[11]), final=int(p[12])))
    return out


@by_dumps("names.txt")
def local_takeovers(wd, func):
    """Actual global-alloc takeovers, keyed by (taker, hard register).

    K records the density comparison for a candidate register. Only E
    records confirm eviction and identify the displaced pseudos.
    """
    func = dump_func(wd, func)
    path = os.path.join(wd, "names.txt")
    comparisons, takeovers = {}, {}
    if not os.path.exists(path):
        return takeovers
    with open(path) as stream:
        for line in stream:
            fields = line.split()
            if len(fields) < 2 or fields[1] != func:
                continue
            if fields[0] == "K" and len(fields) == 9:
                taker, reg, local_refs, local_live, refs, live, wins = map(int, fields[2:])
                if wins:
                    comparisons[taker, reg] = (local_refs, local_live, refs, live)
                else:
                    comparisons.pop((taker, reg), None)
            elif fields[0] == "E" and len(fields) == 5:
                taker, victim, reg = map(int, fields[2:])
                key = taker, reg
                _, victims = takeovers.setdefault(key, (comparisons.get(key), []))
                victims.append(victim)
    return takeovers


def takeover_density(comparison):
    if comparison is None:
        return ""
    local_refs, local_live, refs, live = comparison
    return (f" The taker has {refs} refs / {live} live insns against"
            f" {local_refs} refs / {local_live} live insns for the local assignments there.")


def regset(rs):
    return "{" + ", ".join(rname(r) for r in sorted(rs)) + "}" if rs else "{}"


def explain_find_reg(wd, func, pseudo, want, got, nm, recs, rec):
    """Walk find_reg (global.c) for PSEUDO as the compiler ran it: pass 0 reuses a register already in use
    (regs_used_so_far) that it doesn't conflict with and no lower-priority conflicting pseudo prefers; pass 1
    takes the first free one from r0; then a preferred register of the same class replaces that choice.
    Says which test kept WANT out and what would let it in. Returns True if it printed."""
    view = find_reg_view(wd, func).get(pseudo)
    if not view or not rec or rec[0] != "G":
        return False
    f = next((entry for entry in view if not entry["retrying"] and entry["final"] >= 0), view[0])
    if f["first"] < 0 and f["final"] >= 0:
        comparison, victims = local_takeovers(wd, func).get((pseudo, f["final"]), (None, []))
        print(f"    find_reg (global.c) found no free register for {nm(pseudo)}. It took"
              f" {rname(f['final'])} from local allocation: its references per live instruction"
              " exceed the aggregate for the locals placed there. All their assignments are"
              " cleared, including locals in other blocks." + takeover_density(comparison))
        if victims:
            print("      evicted: " + ", ".join(map(nm, victims)) + ".")
        return True
    lo = set(range(8))
    used = f["used1"] & lo
    pass0 = (f["sofar"] - f["used1"] - f["someone"]) & lo
    found = f"found {rname(f['first'])} in pass {f['passno']}" if f["first"] >= 0 else "found nothing"
    print(f"    find_reg (global.c) for {nm(pseudo)}: conflicts {regset(used)}; pass 0 may reuse registers"
          f" already in use {regset(f['sofar'] & lo)} minus conflicts and those a lower-ranked conflicting pseudo"
          f" prefers {regset(f['someone'] & lo)}, leaving {regset(pass0)}; it {found}"
          + (f", then its preference moved it to {rname(f['final'])}" if f["final"] != f["first"] else "") + ".")
    if want in f["used1"]:
        print(f"      {rname(want)} conflicts: a pseudo allocated earlier or a hard-register use overlaps its life.")
        return True
    if want in f["pref"] | f["cpref"]:
        return True
    if want in f["someone"]:
        print(f"      {rname(want)} is held back in pass 0 by a lower-ranked conflicting preference.")
        prefs = preferences(wd)
        pc = conflicts(wd).get(pseudo, (set(), set()))[0]
        # prune_preferences follows allocno_order even when local_alloc already placed a pseudo.
        order = alloc_records(wd, func, global_order=True)
        later = sorted((x for x in pc if want in prefs.get(x, []) and
                        x in order and order[x][1] > rec[1]), key=lambda x: order[x][1])
        for x in later[:4]:
            xr = order[x]
            allocation = recs[x]
            placed = allocation[6]
            if allocation[0] == "L":
                result = f"local allocation already placed it in {rname(placed)}"
            else:
                result = f"it ultimately gets {rname(placed)}" if placed >= 0 else "it ultimately spills"
            print(f"        {nm(x)} prefers {rname(want)}: global rank {xr[1] + 1}, priority {xr[2]},"
                  f" {xr[3]} refs, live {xr[4]}; {result}."
                  + mention_lines(wd, x))
        return True
    if want not in f["sofar"]:
        hard = hard_of(wd)
        later = sorted((x for x, r in recs.items() if r[0] == "G" and r[1] > rec[1] and
                        hard.get(x, r[6]) == want), key=lambda x: recs[x][1])
        rom = rom_hard(wd)
        later.sort(key=lambda x: (rom.get(x) != want, recs[x][1]))
        txt = (f"      {rname(want)} was not in use yet, so pass 0 could not reuse it, and pass 1 takes the lowest free"
               f" register ({rname(f['first'])}).")
        if later:
            y = later[0]
            txt += (f" {nm(y)} takes {rname(want)} later (allocated {recs[y][1] + 1}, priority {recs[y][2]}"
                    + (", the ROM keeps it there too" if rom.get(y) == want else "") + f"). Had {nm(y)} been"
                    f" allocated before {nm(pseudo)}, {rname(want)} would have been in use and pass 0 would have"
                    f" picked it.")
            print(txt)
            print(f"      to flip the order (priority = floor_log2(refs) * refs / live * 10000): "
                  + "; or ".join(flip_levers(nm, y, recs[y], pseudo, rec, wd)))
            print(f"      what-if: AGBCC_PRI={kref(wd, func, y)}:+{max(rec[2] - recs[y][2] + 1, 1)}")
        else:
            print(txt)
        return True
    return False


def copy_joined(wd, reg):
    """True when pseudo REG is set by two or more insns before allocation and one of those sets copies
    another pseudo: a variable joined from two paths, the shape gcse's PRE copy takes on its own."""
    sets = [r for _, _, r in insn_list(wd, "regmove")
            if re.match(r"\(set \(reg(?:/\w)*:SI %d\) " % reg, r or "")]
    copies = [r for r in sets if re.match(r"\(set \(reg(?:/\w)*:SI %d\) \(reg(?:/\w)*:SI \d+\)\)$" % reg, r)]
    return len(sets) >= 2 and bool(copies)


def flip_levers(nm, lo, lo_rec, hi, hi_rec, wd=None):
    """What would let LO outrank HI in global alloc: LO's uses or life, or HI's. Lives are given as flow
    counts them in the source; a constant register's is doubled before allocation (see life_note)."""
    _, _, lpri, lrefs, llive, _, _ = lo_rec
    _, _, hpri, hrefs, hlive, _, _ = hi_rec
    fl = live_lengths(wd, "flow") if wd else {}
    ld = 2 if fl.get(lo) and llive == 2 * fl[lo] else 1
    hd = 2 if fl.get(hi) and hlive == 2 * fl[hi] else 1
    out = []
    r = next((r for r in range(lrefs + 1, lrefs + 40) if g_priority(r, llive) > hpri), None)
    if r:
        out.append(f"{nm(lo)} with {r} refs instead of {lrefs} ({g_priority(r, llive)})")
    lb = lrefs.bit_length() - 1
    if lb:
        m = lb * lrefs * 10000 // (hpri + 1)
        if 0 < m < llive:
            out.append(f"{nm(lo)} living {m // ld} insns or fewer instead of {llive // ld}"
                       + (" (flow's count; it is doubled as a constant register)" if ld == 2 else "")
                       + (", or the same life if it were not a constant (in C, give its variable a"
                          " non-constant value *before* the constant one in the code, e.g. reuse it for"
                          " an earlier value the ROM keeps in the same register; a non-constant set"
                          " after it drops the equivalence but keeps the doubled life; fact 20)" if ld == 2
                          and lb * lrefs * 10000 // (llive // 2) > hpri else ""))
    hb = hrefs.bit_length() - 1
    if hb:
        m = hb * hrefs * 10000 // max(lpri, 1) + 1
        out.append(f"{nm(hi)} living {-(-m // hd)}+ insns instead of {hlive // hd}"
                   + (" (flow's count; doubled as a constant register)" if hd == 2 else ""))
    if hrefs > 1:
        r = next((r for r in range(hrefs - 1, 0, -1) if g_priority(r, hlive) < lpri), None)
        if r:
            out.append(f"{nm(hi)} with {r} refs instead of {hrefs}" + (mention_lines(wd, hi) if wd else ""))
    if wd and copy_joined(wd, lo):
        out.append(f"{nm(lo)} is set in more than one place, one of them a plain register copy: if it holds"
                   " the same address on each path (an if/else that both take `&p->field`), give each arm its"
                   " own variable and name the address again at the later use; gcse then makes the"
                   " long-lived copy, a new pseudo ranked on its own (MuspellHead_UpdateState's"
                   " collider)")
    for jl, stmt, paths, nl, nh, pl, ph in (join_lever(wd, lo, lo_rec, hi, hi_rec) if wd else []):
        out.append(f"line{'s' if len(stmt) > 1 else ''} {', '.join(map(str, stmt))}, right after a join of"
                   f" {paths} paths (line {jl}), written again at the end of each arm that reaches it: jump2"
                   f" cross-jumps the copies back into one (fact 27, the same code), but flow counts each copy,"
                   f" giving {nm(lo)} {nl} refs ({pl}) against {nm(hi)}'s {nh} ({ph}). A value the copies set"
                   f" that later code reads can stay assigned in the arms and read once after the join, so its"
                   f" own refs don't rise (fact 91)")
    lever = macro_lever(wd, lo, lo_rec, hi, hi_rec) if wd else None
    if lever:
        a, b, nl, nh = lever
        alone = macro_lines(wd, lo, lo_rec, hi, hi_rec)
        src = source_lines(wd)
        text = " ".join(src.get(ln, "") for ln in alone or range(a, b + 1))
        shared = shared_statement_macros(want_index="[" in text)
        out.append(f"a statement macro (`do {{ ... }} while (0)`) around lines {a}-{b}: flow counts each ref"
                   f" inside its loop notes twice, giving {nm(lo)} {nl} refs ({g_priority(nl, llive)}) against"
                   f" {nm(hi)}'s {nh} ({g_priority(nh, hlive)})"
                   + (f"; each of lines {', '.join(map(str, alone))} flips it alone" if len(alone) > 1 else "")
                   + ". Only as a macro the original plausibly had, one several functions share (twins"
                   " computing the same thing); a single-use wrapper is a priority knob and counts as a barrier"
                   " (tools/statement_macros.py). The loop notes also end cse blocks there"
                   + ("; shared ones in include/: " + "; ".join(
                       f"{n} ({h}, {k} files: {body})" for n, h, k, body in shared) if shared else ""))
    return out


def macro_lines(wd, lo, lo_rec, hi, hi_rec, mentions=None, lines=None):
    """The single C lines whose mentions, inside one more loop, would each let LO outrank HI."""
    if mentions is None:
        mentions = {r: ref_mentions(wd, r) for r in (lo, hi)}
    if lines is None:
        lines = uid_lines(wd)
    count = {}
    for reg in (lo, hi):
        for u, _ in mentions.get(reg, []):
            ln = lines.get(u)
            if isinstance(ln, int):
                count.setdefault(reg, {}).setdefault(ln, 0)
                count[reg][ln] += 1
    lo_l, hi_l = count.get(lo, {}), count.get(hi, {})
    return [ln for ln in sorted(lo_l)
            if g_priority(lo_rec[3] + lo_l[ln], lo_rec[4]) > g_priority(hi_rec[3] + hi_l.get(ln, 0), hi_rec[4])]


_SHARED_MACROS = None


def _statement_users(base, names, cache):
    """Only a few header names matter. Read changed C files once and
    retain users of these spellings, including when a new header adds one."""
    old = {}
    if cache:
        try:
            with open(cache, "rb") as stream:
                indexed, entries = pickle.load(stream)
            if indexed == names:
                old = entries
        except (OSError, ValueError, EOFError, pickle.UnpicklingError):
            pass
    new, callers = {}, collections.defaultdict(set)
    for i, f in enumerate(glob.glob(os.path.join(base, "src", "**", "*.c"), recursive=True)):
        st = os.stat(f)
        stamp = (st.st_ino, st.st_mtime_ns, st.st_ctime_ns, st.st_size)
        key = os.path.relpath(f, base)
        if old.get(key, (None,))[0] == stamp:
            new[key] = old[key]
        else:
            with open(f, errors="replace") as stream:
                new[key] = (stamp, names.intersection(re.findall(r"\b(\w+)\(", stream.read())))
        for fn in new[key][1]:
            callers[fn].add(i)
    if cache and new != old:
        os.makedirs(os.path.dirname(cache), exist_ok=True)
        write_cache(cache, (names, new))
    return callers


def shared_statement_macros(want_index=False, limit=3, root=None):
    """[(name, header, files, body)] for the statement macros (`do { ... } while (0)` with a body) in
    include/ that two or more src files use, directly or through a static inline of the same header: the
    shared ones count as evidence the original had them. WANT_INDEX keeps the ones that read through an
    index (`x[i]`), the usual case for a random-table sample."""
    global _SHARED_MACROS
    found = _SHARED_MACROS if root is None else None
    if found is None:
        found, base = [], root or ROOT
        macros, names = [], set()
        for h in sorted(glob.glob(os.path.join(base, "include", "**", "*.h"), recursive=True)):
            with open(h, errors="replace") as stream:
                text = stream.read()
            for m in re.finditer(r"#define\s+(\w+)\([^)]*\)\s*\\\n\s*do\s*\{(.*?)\}\s*while\s*\(\s*0\s*\)",
                                 text, re.S):
                name, body = m.group(1), re.sub(r"\s*\\\n\s*", " ", m.group(2)).strip()
                if not body:
                    continue  # an empty one is a barrier (DEBUG_NOP), not evidence
                users = {name} | {f.group(1) for f in re.finditer(
                    r"static inline [^;{]*?\b(\w+)\([^;{]*\)\s*\{(?:[^{}]|\{[^{}]*\})*?\b%s\(" % name, text)}
                names.update(users)
                macros.append((name, h, users, body))
        cache = None
        if root is None and os.environ.get("SCOPE_REUSE") != "0":
            cache = os.path.join(CACHE, "statement-users.pickle")
        callers = _statement_users(base, names, cache) if names else {}
        for name, h, users, body in macros:
            files = len(set().union(*(callers.get(fn, ()) for fn in users)))
            if files >= 2:
                found.append((name, os.path.relpath(h, base), files, body[:60]))
        found.sort(key=lambda r: -r[2])
        if root is None:
            _SHARED_MACROS = found
    rows = [r for r in found if not want_index or "[" in r[3]]
    return rows[:limit]


def macro_lever(wd, lo, lo_rec, hi, hi_rec, mentions=None, lines=None):
    """The narrowest run of C lines (a, b, lo_refs, hi_refs) such that wrapping lines a..b in a do-while(0)
    lets LO outrank HI: flow adds the loop depth per mention, so a mention moved inside one more loop counts
    one more ref. Only runs that hold one of LO's mentions at either end are tried. None if none does."""
    lrefs, llive = lo_rec[3], lo_rec[4]
    hrefs, hlive = hi_rec[3], hi_rec[4]
    if mentions is None:
        mentions = {r: ref_mentions(wd, r) for r in (lo, hi)}
    if lines is None:
        lines = uid_lines(wd)

    def by_line(reg):
        d = {}
        for u, _ in mentions.get(reg, []):
            ln = lines.get(u)
            if isinstance(ln, int):
                d[ln] = d.get(ln, 0) + 1
        return d

    lo_l, hi_l = by_line(lo), by_line(hi)
    keys = sorted(lo_l)
    best = None
    for i, a in enumerate(keys):
        for b in keys[i:]:
            nl = lrefs + sum(n for ln, n in lo_l.items() if a <= ln <= b)
            nh = hrefs + sum(n for ln, n in hi_l.items() if a <= ln <= b)
            if g_priority(nl, llive) > g_priority(nh, hlive) and (best is None or b - a < best[1] - best[0]):
                best = (a, b, nl, nh)
                break
    return best


def join_items(wd, regs, dump="regmove"):
    """[(kind, uid, targets, {reg: mentions})] for the insns, jumps and labels of a dump in order (notes
    dropped): what join_lever walks. TARGETS are a jump's label_ref uids."""
    path = os.path.join(wd, "u.i." + dump)
    t = open(path).read() if os.path.exists(path) else ""
    out = []
    for m in re.finditer(r"^\((insn|jump_insn|call_insn|code_label|barrier)(?:/\w)* (\d+) ", t, re.M):
        kind, uid = m.group(1), int(m.group(2))
        if kind in ("code_label", "barrier"):
            out.append((kind, uid, (), {}))
            continue
        i = m.end()
        while i < len(t) and t[i] in " \n\t0123456789":
            i += 1
        pat = t[i:_sexp_end(t, i)]
        targets = tuple(int(x) for x in re.findall(r"\(label_ref (\d+)\)", pat)) if kind == "jump_insn" else ()
        out.append((kind, uid, targets,
                    {r: len(re.findall(r"\(reg(?:/\w)*:\w+ %d\)" % r, pat)) for r in regs}))
    return out


def join_lever(wd, lo, lo_rec, hi, hi_rec, items=None, lines=None):
    """[(join line, statement lines, paths, lo refs, hi refs)]: statements right after a join (a label that
    two or more paths reach) whose copy at the end of one more arm would let LO outrank HI. jump2
    cross-jumps the copies back into one (fact 27), so the code is the same, but flow counted each copy's
    refs and insns (EffectParticle_UpdateDissipating: the frame step's `entry = a->data + a->frame` in each
    arm gave `a` the refs to outrank `p`)."""
    if items is None:
        items = join_items(wd, (lo, hi))
    if lines is None:
        lines = uid_lines(wd) if wd else {}
    lrefs, llive = lo_rec[3], lo_rec[4]
    hrefs, hlive = hi_rec[3], hi_rec[4]
    preds = {}
    for k, (kind, uid, targets, _) in enumerate(items):
        for x in targets:
            preds[x] = preds.get(x, 0) + 1
        if kind == "code_label" and k and items[k - 1][0] != "barrier":
            preds[uid] = preds.get(uid, 0) + 1

    def span(reg):
        at = [k for k, it in enumerate(items) if it[3].get(reg)]
        return (at[0], at[-1]) if at else (-1, -1)

    lsp, hsp = span(lo), span(hi)
    found = []
    for k, (kind, uid, _, _) in enumerate(items):
        if kind != "code_label" or (k and items[k - 1][0] == "code_label"):
            continue
        group = [uid]
        while k + len(group) < len(items) and items[k + len(group)][0] == "code_label":
            group.append(items[k + len(group)][1])
        # labels in a row are one join: the falls between them aren't paths of their own
        paths = sum(preds.get(x, 0) for x in group) - (len(group) - 1)
        if paths < 2:
            continue
        run = []
        for it in items[k + len(group):]:
            if it[0] != "insn":
                break
            run.append(it)
        dl = dh = n = 0
        stmt = []
        for j, it in enumerate(run):
            dl += it[3].get(lo, 0)
            dh += it[3].get(hi, 0)
            n += 1
            ln = lines.get(it[1])
            if ln is not None and ln not in stmt:
                stmt.append(ln)
            if j + 1 < len(run) and lines.get(run[j + 1][1]) == ln:
                continue  # a statement's insns go together
            if not dl:
                continue
            nl = lrefs + dl
            nh = hrefs + dh
            ll = llive + (n if lsp[0] < k < lsp[1] else 0)
            hl = hlive + (n if hsp[0] < k < hsp[1] else 0)
            if g_priority(nl, ll) > g_priority(nh, hl):
                found.append((lines.get(uid), list(stmt), paths, nl, nh, g_priority(nl, ll), g_priority(nh, hl)))
                break
    found.sort(key=lambda f: len(f[1]))
    return found[:3]


def mention_lines(wd, reg):
    """' (counted at line 43 x2 in a shift, line 47 x2)': where REG's refs come from, by C line, so a worker
    can see which mention to drop. A shift is marked: `i << 6` and `i * 64` count differently once cse and
    combine are done with them (WORKER.md)."""
    ms = ref_mentions(wd, reg)
    if not ms:
        return ""
    lines = uid_lines(wd)
    pats = {u: r for u, _, r in insn_list(wd, "regmove")}
    parts = []
    for u, d in ms:
        shift = re.search(r"\((?:ashift|ashiftrt|lshiftrt):SI \(reg(?:/\w)*:SI %d\)" % reg, pats.get(u, "")) \
            or re.search(r"\(set \(reg(?:/\w)*:SI %d\) \((?:ashift|ashiftrt|lshiftrt):" % reg, pats.get(u, ""))
        parts.append(f"line {lines.get(u, '?')}" + (f" x{d}" if d > 1 else "") + (" in a shift" if shift else ""))
    # refs in code that jump2 deletes as a duplicate tail (cross-jumping, fact 27) count for allocation
    # but leave no instruction: a source that reaches the surviving copy instead never counts them
    after_reload = {u for u, _, _ in insn_list(wd, "greg")}
    kept = {u for u, _, _ in insn_list(wd, "jump2")}
    crossed = [u for u, _ in ms if u in after_reload and kept and u not in kept]
    tail = ""
    if crossed:
        where = sorted({lines.get(u, '?') for u in crossed}, key=lambda x: (not isinstance(x, int), x))
        tail = (f"; {len(crossed)} of them in tails jump2 cross-jumps away (line{'s' if len(where) > 1 else ''} "
                + ", ".join(map(str, where)) + "): a source that shares that code instead of writing it"
                " out again has that many fewer refs, with the same instructions")
    return " (counted at " + ", ".join(parts) + tail + ")"


def later_holders_only(holders, calls, rec, recs):
    """True when every value seen holding the wanted register is a global-alloc pseudo allocated after
    this one: the dump's hard-register conflicts include registers handed out later, so the register
    was free when this pseudo chose, and the order (not a prior holder) is the cause."""
    if calls or not holders or not rec or rec[0] != "G":
        return False
    return all(x >= 16 and recs.get(x, ("L",))[0] == "G" and recs[x][1] > rec[1] for x in holders)


def explain_retry(attempts, got):
    """Show the successful retry. A shared hard register in the ROM cannot prove an extra conflict."""
    if not attempts or not attempts[-1]["retrying"] or attempts[-1]["final"] != got:
        return
    retry = attempts[-1]
    free = set(range(16)) - retry["used1"]
    reusable = free & (retry["sofar"] - retry["someone"])
    print(f"    retry_global_alloc -> find_reg: allowed by class and conflicts {regset(free)},"
          f" reusable in pass 0 {regset(reusable)}.")
    if retry["first"] < 0:
        return
    print(f"    pass {retry['passno']} selected {rname(retry['first'])}"
          + (f", then a preference changed it to {rname(got)}." if retry["first"] != got else "."))
    first = next((entry for entry in attempts if not entry["retrying"] and entry["final"] >= 0), None)
    if first and got not in first["sofar"] and got in reusable:
        print(f"    {rname(got)} joined regs_used_so_far after the initial allocation."
              " Check allocation order with inverse before assuming a different live range.")


def explain_alloc(wd, func, pseudo, want, got, nm, at):
    """Why PSEUDO got hard register GOT and not WANT (the ROM's)."""
    recs, conf, hard = alloc_records(wd, func), conflicts(wd), hard_of(wd)
    rec = recs.get(pseudo)
    seq = insn_list(wd, "lreg")
    widths = register_widths(seq)
    first, width = hard.get(pseudo, -1), widths.get(pseudo, 1)
    if width > 1 and occupies_hard_register(pseudo, got, hard, widths) \
            and occupies_hard_register(pseudo, want, hard, widths):
        # greg's aggregate conflicts include a locally placed pseudo's own
        # hard registers. Its upper word is not an unknown competing holder.
        word, wanted_first = got - first, want - (got - first)
        kind = {"L": "local-alloc", "G": "global-alloc"}.get(rec[0], "allocated") if rec else "allocated"
        priority = f" (priority {rec[2]})" if rec else ""
        print(f"    {nm(pseudo)} is a {width}-word {kind} value{priority}, starting at {rname(first)}"
              f" and spanning {regset(set(range(first, first + width)))}.")
        print(f"    this instruction uses word {word} in {rname(got)}; the ROM wants that scalar word"
              f" in {rname(want)}. {rname(want)} already holds word {want - first} of"
              f" {nm(pseudo)} itself, not a separate holder.")
        print("    the aggregate hard-register conflicts can include the existing allocation itself;"
              " they do not establish an external blocker here.")
        print(f"    placing word {word} in {rname(want)} requires allocation start {rname(wanted_first)}"
              f" and span {regset(set(range(wanted_first, wanted_first + width)))}."
              " Check the wide value's representation and whole-register lifetime; the scalar"
              " word cannot be allocated independently.")
        print(f"    what-if: AGBCC_FORCE={kref(wd, func, pseudo)}:{wanted_first} (moves the whole allocation)")
        return
    path = os.path.join(wd, "names.txt")
    total = sum(1 for ln in (open(path) if os.path.exists(path) else [])
                if ln.startswith("G " + dump_func(wd, func) + " "))
    if rec and rec[0] == "G":
        _, rank, pri, refs, live, calls, _ = rec
        print(f"    {nm(pseudo)} is a global-alloc pseudo: allocated {rank + 1} of {total} by priority {pri}"
              f" ({refs} refs{ref_note(wd, pseudo, refs)}, live {live} insns, crosses {calls} call(s)); it got"
              f" {rname(got)}, the ROM has {rname(want)}." + life_note(wd, pseudo, live))
        note = class_note(wd, pseudo, got, want)
        if note:
            print(note)
    elif rec:
        _, blk, pri, birth, death, refs, _ = rec
        print(f"    {nm(pseudo)} is a local-alloc pseudo (block {blk}, priority {pri}, {refs} refs);"
              f" it got {rname(got)}, the ROM has {rname(want)}.")
        owner = local_quantity_owners(wd, func).get(pseudo)
        if owner is not None:
            print(f"    it shares the local quantity headed by {nm(owner)} (dying operands tied to their"
                  " destinations in lreg). These refs and priority belong to the whole quantity;"
                  f" allocation knobs must name its head, {kref(wd, func, owner)}.")
        if rec[6] != got:
            for owner, attempts in find_reg_view(wd, func).items():
                if any(not f["retrying"] and f["first"] < 0 and f["final"] == rec[6] for f in attempts):
                    print(f"    local allocation first placed {nm(pseudo)} in {rname(rec[6])}."
                          f" Global allocation took that register for {nm(owner)}, evicting"
                          " every value local allocation had placed there.")
                    if want == rec[6]:
                        return
                    break
        note = small_sort_note(wd, func, blk)
        if note:
            print(note)
    else:
        print(f"    {nm(pseudo)} has no allocation record; it got {rname(got)}, the ROM has {rname(want)}.")
    if rec and rec[0] == "G" and rec[6] != got:
        before = "no register" if rec[6] < 0 else rname(rec[6])
        print(f"    global allocation gave it {before}. After reload it occupies {rname(got)}.")
        explain_retry(find_reg_view(wd, func).get(pseudo, []), got)
        print(f"    what-if: AGBCC_FORCE={kref(wd, func, pseudo)}:{want}")
        return
    if rec and rec[0] == "G" and rec[5] and want < 4:
        print(f"    it lives across a call, so r0-r3 are unavailable to it: the ROM's value does not cross that call.")
        return
    pc, hc = conf.get(pseudo, (set(), set()))
    holders, calls = {}, []
    if want in hc:
        idx = [i for i, (_, _, r) in enumerate(seq) if pseudo in regs_of(r)]
        if idx:
            for u, kind, r in seq[idx[0]:idx[-1] + 1]:
                if kind == "call_insn" and want < 4:
                    calls.append(u)
                for x in regs_of(r):
                    if x != pseudo and occupies_hard_register(x, want, hard, widths):
                        holders.setdefault(x, u)
    if want in hc and not later_holders_only(holders, calls, rec, recs):
        what = [f"{nm(x) if x >= 16 else 'hard r%d' % x} (from {at(u)})" for x, u in list(holders.items())[:5]]
        if calls:
            what.append(f"a call at {at(calls[0])}")
        print(f"    {rname(want)} was already taken during its life (local alloc or a fixed use runs first): "
              + (", ".join(what) if what else "holder not found in its span"))
        if rec and rec[0] == "L":
            for (taker, reg), (comparison, victims) in local_takeovers(wd, func).items():
                if reg != want or taker not in holders:
                    continue
                for victim in victims:
                    local = recs.get(victim)
                    if not local or local[0] != "L" or local[1] != blk:
                        continue
                    if max(local[3], birth) >= min(local[4], death):
                        continue
                    print(f"    during local allocation, {rname(want)} held {nm(victim)}"
                          f" (local priority {local[2]}). Global allocation later evicted it"
                          f" for {nm(taker)}." + takeover_density(comparison))
                    new_home = hard.get(victim, -1)
                    if new_home >= 0 and new_home != want:
                        print(f"    what-if: AGBCC_FORCE={kref(wd, func, victim)}:{new_home}"
                              f" (place {nm(victim)} in its final register during local allocation)")
                    return
        print(f"    lever: shorten {nm(pseudo)}'s life or move the other value's, so they don't overlap in"
              f" {rname(want)}; or make the other value land elsewhere")
        return
    placed = {x: recs[x][6] for x in recs}
    placed.update(hard)
    takers = [x for x in pc if x != pseudo and occupies_hard_register(x, want, placed, widths)]
    before = [x for x in takers if recs.get(x, ("L",))[0] == "L" or
              (recs.get(x) and rec and rec[0] == "G" and recs[x][1] < rec[1])]
    if before:
        ds = ", ".join(f"{nm(x)} (priority {recs[x][2]}{life_note(wd, x, recs[x][4]) if recs[x][0] == 'G' else ''})"
                       for x in sorted(before)[:5] if x in recs)
        print(f"    {rname(want)} went to a conflicting pseudo allocated earlier: {ds}")
        top = max((x for x in before if recs.get(x, ("L",))[0] == "G"), key=lambda x: recs[x][2], default=None)
        if top is not None and rec[0] == "G":
            print(f"    to flip the order (priority = floor_log2(refs) * refs / live * 10000; flow counts refs"
                  f" inside loops weighted by depth): " + "; or ".join(flip_levers(nm, pseudo, rec, top, recs[top], wd)))
            print(f"    what-if: AGBCC_PRI={kref(wd, func, pseudo)}:+{recs[top][2] - rec[2] + 1} or AGBCC_FORCE={kref(wd, func, pseudo)}:{want}")
            fl = live_lengths(wd, "flow").get(pseudo)
            if fl and rec[4] == 2 * fl and has_equiv_note(wd, pseudo) and g_priority(rec[3], fl) > recs[top][2]:
                print(f"    its doubled life alone decides it: without the equivalence it would rank"
                      f" {g_priority(rec[3], fl)} against {recs[top][2]}. what-if: AGBCC_NOEQUIV={pseudo} (no REG_EQUIV,"
                      f" no doubling; the random table often needs this, see fact 20 and"
                      f" notes/opus-charged-burst-spark_2026-10-31.md)")
        else:
            print(f"    lever: raise {nm(pseudo)}'s priority above theirs (more uses or a shorter life), or end"
                  f" the overlap; what-if: AGBCC_PRI={kref(wd, func, pseudo)}:+N or AGBCC_FORCE={kref(wd, func, pseudo)}:{want}")
        return
    # the rival: a conflicting pseudo the ROM keeps in {rname(got)}; we took that register first
    rom = rom_hard(wd)
    rivals = [x for x in pc if rom.get(x) == got and hard.get(x, recs.get(x, (0,) * 7)[6]) != got]
    if rec and rec[0] == "G":
        for x in sorted(rivals, key=lambda x: -recs.get(x, (0, 0, 0))[2])[:2]:
            xr = recs.get(x)
            if xr and xr[0] == "L":
                print(f"    the ROM keeps {nm(x)} in {rname(got)}, but local allocation already placed its"
                      f" quantity in {rname(hard.get(x, xr[6]))} before global allocation ran."
                      " The first cause is that local quantity's placement or tie; changing this"
                      " global pseudo's priority does not move the earlier local allocation.")
                return
            if not xr or xr[0] != "G":
                continue
            prefs = preferences(wd).get(pseudo, [])
            if xr[1] < rec[1]:
                print(f"    the ROM keeps {nm(x)} in {rname(got)}; it conflicts with {nm(pseudo)} and was allocated"
                      f" first (priority {xr[2]} vs {pri}), but it took {rname(hard.get(x, xr[6]))}, so"
                      f" {rname(got)} was left for {nm(pseudo)}. The first cause is {nm(x)}'s placement: ask `why`"
                      f" on an insn that uses it.")
                return
            print(f"    the ROM keeps {nm(x)} in {rname(got)}; it conflicts with {nm(pseudo)}, and global alloc ran"
                  f" {nm(pseudo)} first (priority {pri} vs {xr[2]}: {xr[3]} refs, live {xr[4]}{life_note(wd, x, xr[4])})," +
                  (f" so it took {rname(got)}, its preferred register (preferences: {' '.join('r%d' % h for h in prefs)})."
                   if got in prefs else f" so it took {rname(got)}.") +
                  f" {nm(x)} then got {rname(hard.get(x, xr[6]))}.")
            if got not in prefs:
                explain_find_reg(wd, func, pseudo, want, got, nm, recs, rec)
            src = pref_sources(wd, pseudo, got) if got in prefs else []
            if src:
                u, other, dest, dead = src[-1]
                print(f"      {nm(pseudo)} inherits {rname(got)} at {at(u)}: it sets {nm(dest)} while"
                      f" {', '.join(nm(n) for n in dead)} die (REG_DEAD notes in that order). expand_preferences"
                      f" (global.c) merges preferences across such an insn note by note: each dying value and the"
                      f" set value swap preferences, so a value whose note comes after another's also receives what"
                      f" that one brought in. Lever: a different note order (combine rewriting that insn rewrites"
                      f" its notes), or {nm(pseudo)} not dying there.")
            elif got in prefs and got not in preferences(wd).get(x, []):
                print(f"      (the preference is inherited: expand_preferences, global.c, merges preferences"
                      f" across an insn where one pseudo dies and another is set, so it spreads along value chains)")
            elif got in prefs:
                print(f"      (both prefer {rname(got)}: expand_preferences, global.c, merges preferences across an insn"
                      f" where one pseudo dies and another is set, so a preference spreads along value chains)")
            lev = flip_levers(nm, x, xr, pseudo, rec, wd)
            print(f"    to flip the order (priority = floor_log2(refs) * refs / live * 10000; flow counts refs"
                  f" inside loops weighted by depth): " + "; or ".join(lev))
            print(f"    what-if: AGBCC_PRI={kref(wd, func, x)}:+{max(pri - xr[2] + 1, 1)} (should match if this is the only cause)")
            return
    if explain_find_reg(wd, func, pseudo, want, got, nm, recs, rec):
        return
    who = "local alloc" if rec and rec[0] == "L" else "global alloc"
    print(f"    {rname(want)} was free for it; {who} preferred {rname(got)} (copy/tie preferences or register order)."
          f" If the ROM's value was instead a constant that reload loaded (an integer address or offset"
          f" rather than a symbol, or a variable left without a register), it would take the rotation's"
          f" register: try `spill`. what-if: AGBCC_FORCE={kref(wd, func, pseudo)}:{want}")


def reload_records(wd, func):
    """[(k, uid, spill_reg, line, label)] from AGBCC_DUMPPRI's R lines: reload register choices in order."""
    func = dump_func(wd, func)
    path = os.path.join(wd, "names.txt")
    out = []
    for ln in open(path) if os.path.exists(path) else []:
        p = ln.split()
        if p[0] == "R" and p[1] == func:
            out.append((int(p[2]), int(p[3]), int(p[4]), int(p[5]), p[7] if len(p) > 7 else "-"))
    return out


@by_dumps("names.txt")
def spill_states(wd, func):
    """{k: {"uid", "start", "pass", "rotate", "regs": [spill regs in rotation order], "st": {reg: code}}} from the X
    line after each R line: the rotation reload choice K scanned (it starts after index START; -1 means
    the first entry, either an initial rotation or a forced group) and each spill register's standing: S shared (pass 0 takes
    these first), A free, L<n> pseudo N lives there, H a hard register lives there, T another reload of
    the insn has it, C not in the class, M wrong mode."""
    func = dump_func(wd, func)
    path = os.path.join(wd, "names.txt")
    out = {}
    for ln in open(path) if os.path.exists(path) else []:
        p = ln.split()
        if p[0] == "X" and len(p) > 5 and p[1] == func:
            regs, st = [], {}
            fields = dict(f.split("=", 1) for f in p[4:] if "=" in f)
            for f in (f for f in p[4:] if ":" in f):
                r, c = f.split(":")
                regs.append(int(r))
                st[int(r)] = c
            out[int(p[2])] = {"uid": int(p[3]), "start": int(fields["start"]), "pass": int(fields["pass"]),
                              "rotate": bool(int(fields["rotate"])) if "rotate" in fields else None,
                              "regs": regs, "st": st}
    return out


@by_dumps("names.txt")
def inherit_records(wd, func):
    """[(uid, pseudo, spill index, from uid, kind)] from AGBCC_DUMPPRI's I lines: reloads that reused a
    register still holding the value from an earlier insn's reload (inherit), or read it from there
    (override). Neither makes a reload choice, so neither advances the spill rotation."""
    func = dump_func(wd, func)
    path = os.path.join(wd, "names.txt")
    out = []
    for ln in open(path) if os.path.exists(path) else []:
        p = ln.split()
        if p[0] == "I" and len(p) > 6 and p[1] == func:
            out.append((int(p[2]), int(p[3]), int(p[4]), int(p[5]), p[6]))
    return out


SPILL_WORDS = {"S": "shared (another reload of this insn uses it; pass 0 takes these first)", "A": "free",
               "H": "holds a hard-register value live here (an argument or return value)",
               "T": "taken by another reload of this insn", "C": "not in the reload's class",
               "M": "cannot hold the reload's mode"}


def spill_pick(x, start):
    """The register allocate_reload_reg takes for X's reload when the rotation starts after index START."""
    regs, n = x["regs"], len(x["regs"])
    order = [(start + 1 + j) % n for j in range(n)] if start >= 0 else range(n)
    for ok in ("S", "SA"):
        for j in order:
            if x["st"][regs[j]] in ok:
                return regs[j]
    return None


def spill_shifts(x, want):
    """[D] (1 <= D < n) such that AGBCC_SPILL=K:D makes X's reload take WANT; [] if no rotation can."""
    n = len(x["regs"])
    # The first normal choice starts at -1 but AGBCC_SPILL can shift it.  A
    # forced group also records -1 and ignores rotation.  Old traces cannot
    # distinguish them, so preserve the conservative answer for those traces.
    if x.get("rotate") is False or (x["start"] < 0 and x.get("rotate") is not True):
        return []
    return [d for d in range(1, n) if spill_pick(x, (x["start"] + d) % n) == want]


def spill_options(x, got):
    """[(D, register)] for reload choice X: one AGBCC_SPILL shift per register other than GOT that the
    shift makes it take. The first normal choice records start=-1 with rotate=1, and AGBCC_SPILL still
    shifts it; only a forced group (rotate=0, or an old trace without the field) ignores the rotation."""
    out, seen = [], {got}
    movable = x["start"] >= 0 or x.get("rotate") is True
    for d in range(1, len(x["regs"])) if movable else []:
        g = spill_pick(x, (x["start"] + d) % len(x["regs"]))
        if g not in seen:
            seen.add(g)
            out.append((d, g))
    return out


def spill_word(code, nm):
    if code.startswith("L"):
        return f"holds pseudo {nm(int(code[1:]))}"
    return SPILL_WORDS.get(code, code)


@by_dumps("u.i")
def source_lines(wd):
    """{line: text} for the compiled C file itself (not its headers), from u.i's line markers."""
    path = os.path.join(wd, "u.i")
    if not os.path.exists(path):
        return {}
    out, main, cur, line = {}, None, None, 0
    for text in open(path, errors="replace").read().split("\n"):
        m = re.match(r'# (\d+) "([^"]*)"', text)
        if m:
            line, cur = int(m.group(1)), m.group(2)
            if main is None:
                main = cur
            continue
        if cur == main:
            out[line] = text
        line += 1
    return out


def gotos_before(wd, func, uid, limit=4, src=None, lines=None):
    """The `goto` statements of FUNC's C that come before insn UID's line, nearest last (at most LIMIT):
    [(line, text)]. Bound the search by the function definition in the preprocessed source."""
    import land

    lines = uid_lines(wd) if lines is None else lines
    src = source_lines(wd) if src is None else src
    at = lines.get(uid)
    if not isinstance(at, int) or at not in src:
        return []
    text = "\n".join(src.get(line, "") for line in range(1, max(src) + 1))
    span = land.definition_span(text, dump_func(wd, func))
    if not span:
        return []
    first = text.count("\n", 0, span[0]) + 1
    last = text.count("\n", 0, span[1] - 1) + 1
    if not first <= at <= last:
        return []
    hits = [(ln, src[ln].strip()) for ln in sorted(src) if first <= ln < at and re.search(r"\bgoto\s+\w+\s*;", src[ln])]
    return hits[-limit:]


@by_dumps("u.i.greg", "names.txt")
def reload_order(wd, func):
    """Include deleted placeholders so a real reload that later vanished still bounds its span."""
    import loopdump
    path = os.path.join(wd, "u.i.greg")
    if not os.path.exists(path):
        return []
    with open(path) as f:
        section = loopdump.function_section(f.read(), dump_func(wd, func))
    if not section:
        return [uid for uid, _, _ in insn_list(wd, "greg")]
    return [int(m[1]) for m in re.finditer(
        r"^\((?:insn|jump_insn|call_insn|note(?= .*NOTE_INSN_DELETED))(?:/\w)* (\d+) ", section, re.M)]


@by_dumps("names.txt", "u.i.loop", "u.i.lreg", "u.i.greg")
def deleted_reload_sets(wd, func):
    """Choice -> (evidence for a high-register SET deleted during reload, hoisted UID or None).

    An absent UID alone is insufficient. Require the deletion note, the original
    SET, the allocator's hard register and an actual scratch choice. Only trace
    a hoist back through a matching destination UID *and* pseudo.
    """
    import loopdump
    func = dump_func(wd, func)
    choices = reload_records(wd, func)
    if not choices:
        return {}

    def section(p):
        path = os.path.join(wd, "u.i." + p)
        if not os.path.exists(path):
            return ""
        with open(path) as f:
            return loopdump.function_section(f.read(), func) or ""

    gone = set(map(int, re.findall(r"^\(note (\d+) .*NOTE_INSN_DELETED\)", section("greg"), re.M)))
    if not any(uid in gone for _, uid, *_ in choices):
        return {}
    sets = {int(u): int(p) for u, p in re.findall(
        r"^\(insn(?:/\w)* (\d+) \d+ \d+ \(set \(reg(?:/\w)*:\w+ (\d+)\)", section("lreg"), re.M)}
    origins = {(int(new), int(p)): int(old) for old, p, new in re.findall(
        r"^Insn (\d+): regno (\d+) .* moved to (\d+)\b", section("loop"), re.M)}
    assigned = alloc_records(wd, func, global_order=True)
    names = pseudo_names(wd, func)
    out = {}
    for k, uid, scratch, _, _ in choices:
        p = sets.get(uid)
        rec = assigned.get(p)
        if uid not in gone or not rec or not 8 <= rec[-1] <= 12:
            continue
        origin = origins.get((uid, p))
        name = f" ({names[p]})" if p in names else ""
        detail = (f"choice #{k} took r{scratch} for insn {uid}, p{p}{name} in r{rec[-1]}. "
                  "The set is gone in greg. Its scratch choice still counts in the rotation.")
        if origin is not None:
            detail += f" loop.c moved insn {origin} here. Test with AGBCC_NOMOVE={origin}."
        out[k] = (detail, origin)
    return out


def explain_spill(wd, func, k, want, got, nm, at, indent="    "):
    """Why reload choice K took GOT and what gives the ROM's WANT: the spill set as the choice saw it, the
    concrete AGBCC_SPILL shift (and so which register the previous choice must have taken), or why no
    rotation reaches WANT here. Returns (shift or None, one-line conclusion, detail lines)."""
    xs = spill_states(wd, func)
    x = xs.get(k)
    if not x:
        return None, "", []
    out = []
    print = out.append  # noqa: A001 (the lines go back to the caller)
    rel = reload_records(wd, func)
    regs, n = x["regs"], len(x["regs"])
    def rn(r):
        return "r%d" % r
    print(f"{indent}spill registers at this insn, in rotation order: "
          + ", ".join(f"{rn(r)} {spill_word(x['st'][r], nm)}" for r in regs))
    prev = [r for r in rel if r[0] < k][-3:]
    if x["start"] < 0:
        if x.get("rotate") is True:
            print(f"{indent}the initial round-robin scan starts at {rn(regs[0])}; no previous choice exists")
        elif x.get("rotate") is False:
            print(f"{indent}this is a forced group reload: it always scans from {rn(regs[0])}, whatever the rotation")
        else:
            print(f"{indent}legacy trace: start=-1 cannot distinguish initial rotation from a forced group; rebuild scope's compiler")
    else:
        took = regs[x["start"]]
        print(f"{indent}the scan starts after {rn(took)}, the register the previous choice took"
              + (" (" + "; ".join(f"#{q} {rn(g)} for {at(u)}" for q, u, g, _, _ in reversed(prev)) + ")"
                 if prev else ""))
    erased = deleted_reload_sets(wd, func)
    for q, *_ in reversed(prev):
        if q in erased:
            print(indent + erased[q][0])
    pos = {u: i for i, u in enumerate(reload_order(wd, func))}
    lo, hi = pos.get(prev[-1][1], -1) if prev else -1, pos.get(x["uid"], 1 << 30)
    inh = [r for r in inherit_records(wd, func) if lo <= pos.get(r[0], -2) <= hi]
    if inh:
        print(f"{indent}inherited since the previous choice (no choice made, the rotation does not move): "
              + "; ".join(f"{at(u)} reuses {rn(regs[i]) if 0 <= i < n else 'r?'} from {at(f)}"
                          for u, _, i, f, _ in inh[:4]))
    if want not in regs:
        per = collections.Counter(u for _, u, _, _, _ in rel)
        u, most = per.most_common(1)[0] if per else (None, 0)
        print(f"{indent}{rn(want)} is not one of this function's spill registers ({', '.join(map(rn, regs))}),"
              " so no rotation gives it. Reload's spill set is the registers some insn's reloads needed,"
              f" free low registers first (find_reload_regs); the most any draft insn takes is {most}"
              + (f" ({at(u)})" if u else "") + f". {rn(want)} in the ROM's set means a ROM insn needed more"
              " reload registers at once (a reload the draft's C does not make, such as a secondary scratch"
              " for a constant or an address), or had fewer low registers free (a value living there that"
              f" the draft keeps elsewhere: `scope.py FILE.c uses {rn(want)}`)")
        return None, f"; {rn(want)} is not a spill register here", out
    code = x["st"][want]
    if x["start"] < 0 and x.get("rotate") is None:
        return None, "; rotation status is unknown in this legacy trace", out
    if x.get("rotate") is False:
        return None, "; forced group scan ignores AGBCC_SPILL rotation", out
    ds = spill_shifts(x, want)
    if ds:
        d = ds[0]
        if x["start"] < 0:
            print(f"{indent}AGBCC_SPILL={k}:{d} gives {rn(want)} by shifting the initial scan {d} places;"
                  " this does not imply a previous ROM reload choice")
            return d, f"; shifting the initial reload scan gives {rn(want)}", out
        need = sorted({regs[(x["start"] + e) % n] for e in ds}, key=regs.index)
        print(f"{indent}AGBCC_SPILL={k}:{d} gives {rn(want)}: the ROM's previous choice took"
              f" {' or '.join(map(rn, need))}, not {rn(regs[x['start']])}. Each choice advances the rotation to"
              " the register it took, so the ROM made a different number of reload choices before this"
              " (one more or fewer per place, mod "
              f"{n}), or one of the previous choices took a different register; an inherited reload makes no"
              " choice")
        gotos = gotos_before(wd, func, x["uid"])
        if gotos:
            print(f"{indent}gotos into shared code before this insn: "
                  + "; ".join(f"line {ln} `{t}`" for ln, t in gotos)
                  + ". Cross-jumping (jump2) runs after reload, so a tail the original wrote out on each path"
                  " makes its reload choices there before jump2 merges it into this goto shape: write such a"
                  " tail out in place of its goto (Armor_ApplySceneCommands, sub_0818911C)")
        return d, (f"; the ROM's {rn(want)} means its previous choice took {' or '.join(map(rn, need))},"
                   f" not {rn(regs[x['start']])}"), out
    if code.startswith("L"):
        print(f"{indent}no rotation gives {rn(want)}: pseudo {nm(int(code[1:]))} lives in it across this insn. In the"
              f" ROM that value is elsewhere or dead here: its allocation differs"
              f" (`scope.py FILE.c life {code[1:]}`)")
    elif code == "T":
        o = [f"#{q} for {at(u)}" for q, u, g, _, _ in rel if u == x["uid"] and g == want and q != k]
        print(f"{indent}no rotation gives {rn(want)}: another reload of this insn has it"
              + (f" ({', '.join(o)})" if o else "") + ". The ROM gave that reload a different register,"
              " or made the reloads in another order")
    elif code == "A" and any(c == "S" for c in x["st"].values()):
        sh = [rn(r) for r in regs if x["st"][r] == "S"]
        print(f"{indent}no rotation gives {rn(want)}: pass 0 first takes a register another reload of this"
              f" insn already uses ({', '.join(sh)}), and only then a free one. In the ROM the insn's other"
              f" reload did not use {sh[0]}, or used {rn(want)}")
    else:
        print(f"{indent}no rotation gives {rn(want)}: it {spill_word(code, nm)}")
    why = (f"pseudo {nm(int(code[1:]))} lives in {rn(want)} here" if code.startswith("L") else spill_word(code, nm))
    return None, f"; no rotation gives {rn(want)} ({why[:80]})", out


_FAST = {}
_PREFIX_POOL = None


def _borrow_prefix(flags, prefix):
    import prefix_pool
    return prefix_pool.acquire(_PREFIX_POOL, CACHE, flags, prefix, _event)


_PRE = {}


def nonmatching_blocks(text):
    """Positive NONMATCHING guards with an #else, respecting nested preprocessor guards."""
    stack, blocks = [], []
    aliases = dict(re.findall(r"^#define[ \t]+(\w+)[ \t]+(\w+)[ \t]*(?://[^\n]*)?$", text, re.M))
    for m in re.finditer(r"^[ \t]*#[ \t]*(if|ifdef|ifndef|elif|else|endif)\b([^\n]*)", text, re.M):
        kind, expr = m.group(1), m.group(2).strip()
        if kind in ('if', 'ifdef', 'ifndef'):
            positive = kind == 'ifdef' and expr == 'NONMATCHING' or kind == 'if' and bool(
                re.fullmatch(r"defined\s*(?:\(\s*NONMATCHING\s*\)|NONMATCHING)", expr))
            stack.append({'start': m.start(), 'body': m.end(), 'positive': positive, 'else': None, 'elif': False})
        elif stack and kind == 'else':
            stack[-1]['else'] = (m.start(), m.end())
        elif stack and kind == 'elif':
            stack[-1]['elif'] = True
        elif stack and kind == 'endif':
            b = stack.pop()
            if not b['positive'] or b['else'] is None or b['elif']:
                continue
            body = text[b['body']:b['else'][0]]
            names = set(re.findall(r"^[A-Za-z_][\w \t*]*?\b(\w+)\s*\([^;{}]*\)\s*\{", body, re.M))
            names.update(aliases[n] for n in list(names) if n in aliases)
            names.update(re.findall(r'INCLUDE_ASM\(\s*"[^"]*"\s*,\s*(\w+)\s*\)', text[b['else'][1]:m.start()]))
            b.update(names=names, end=m.end())
            blocks.append(b)
    return blocks


def neighbors_as_asm(text, targets):
    """Disable only other draft blocks, preserving every source line and the target's complete block."""
    dropped = []
    for b in sorted(nonmatching_blocks(text), key=lambda b: b['start'], reverse=True):
        if set(targets) & b['names']:
            continue
        text = text[:b['start']] + '#if 0 /* scope: neighbor draft uses INCLUDE_ASM */' + text[b['body']:]
        dropped.extend(sorted(b['names']))
    return text, sorted(set(dropped))


def neighbor_failure(src, func, stderr):
    """Name the first failed function, without mistaking a later warning's function for the error."""
    current, failed = None, []
    for ln in stderr.splitlines():
        m = re.search(r"In function [`'‘’](\w+)", ln)
        if m:
            current = m.group(1)
        elif "At top level" in ln:  # a declaration-level error belongs to no function
            current = None
        elif current and re.search(r"error|undeclared|conflicting types|redefinition|previously defined", ln, re.I):
            if current not in failed:
                failed.append(current)
    if not failed:
        return ''
    targets = {func, rom_name(src, func)}
    owners = ', '.join(failed)
    note = f"\n  failed function(s): {owners}; selected target: {func}"
    text = open(os.path.join(ROOT, src)).read()
    guarded = set().union(*(b['names'] for b in nonmatching_blocks(text) if not targets & b['names']))
    if any(f in guarded for f in failed):
        run = os.environ.get('SCOPE_RUN')
        prefix = f"SCOPE_RUN={shlex.quote(run)} " if run else ''
        command = shlex.join(['build/venv/bin/python', 'tools/scope/scope.py', src, func, 'SCOPE_NEIGHBORS_ASM=1'])
        note += ("\n  a neighbor NONMATCHING draft failed; retry with its INCLUDE_ASM branch (no source edits):\n  "
                 + prefix + command)
    return note


def preprocess(src, env=None, func=None):
    """The unit's preprocessed text, memoised on its mtime and size (knob-only variants reuse it)."""
    st = os.stat(os.path.join(ROOT, src))
    tf = (env or {}).get("SCOPE_TRANSFORM") or os.environ.get("SCOPE_TRANSFORM")
    isolated = (env or {}).get('SCOPE_NEIGHBORS_ASM', os.environ.get('SCOPE_NEIGHBORS_ASM')) == '1'
    key = (src, st.st_ino, st.st_mtime_ns, st.st_ctime_ns, st.st_size,
           tf, func if isolated else None, isolated)
    if key not in _PRE:
        if len(_PRE) > 64:
            _PRE.clear()
        _PRE[key] = _preprocess(src, env, func)
    return _PRE[key]


_CPP1 = {}


def cpp_command(src):
    """The preprocessor command for SRC. build.CPP is a compiler driver (`cc -E`), which on macOS goes
    through the xcrun shim and then forks the real preprocessor: 23 ms where the preprocessor itself
    takes 9. Ask the driver once (-###) what it would run, and run that directly with SRC swapped in.
    Falls back to build.CPP if the driver's answer cannot be used."""
    args = ["-nostdinc", "-undef"] + build.DEFINES + ["-DNONMATCHING", "-I", "include", "-iquote", "."]
    if "cmd" not in _CPP1:
        _CPP1["cmd"] = None
        try:
            r = subprocess.run(build.CPP + args + [src, "-###"], cwd=ROOT, capture_output=True, text=True)
            last = [ln for ln in r.stderr.splitlines() if ln.startswith((' "', '"', " /"))]
            cmd = shlex.split(last[-1]) if r.returncode == 0 and len(last) == 1 else None
            if cmd and cmd.count(src) == 1 and "-E" in cmd:
                _CPP1["cmd"] = cmd
                _CPP1["src"] = src
        except (OSError, ValueError):
            pass
    cmd = _CPP1["cmd"]
    if not cmd:
        return build.CPP + args + [src]
    old = _CPP1["src"]
    return [src if a == old else os.path.basename(src) if a == os.path.basename(old) else a for a in cmd]


CPP_TIMEOUT = float(os.environ.get("SCOPE_CPP_TIMEOUT", 60))
CPP_ERRORS_SHOWN = 15


def run_cpp(cmd, src, input=None):
    """Preprocessed text from CMD (a cpp command for SRC). On failure exit with the preprocessor's
    error lines only, at most CPP_ERRORS_SHOWN, as `FILE:LINE: error: text` (what `try` reads): a
    failed cpp's stdout is the whole unit, which build.sh would print. Stops after CPP_TIMEOUT s."""
    try:
        r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, input=input, timeout=CPP_TIMEOUT)
    except subprocess.TimeoutExpired:
        sys.exit(f"PREPROCESS FAILED: the preprocessor ran past {CPP_TIMEOUT:.0f} s on {src}"
                 " (SCOPE_CPP_TIMEOUT sets the limit)")
    if r.returncode == 0:
        return r.stdout
    sys.exit(cpp_failure(src, r.stderr, r.returncode))


def cpp_failure(src, stderr, returncode=1):
    """The message for a failed preprocessor run: its errors (clang's `F:L:C: error: ...` written as
    `F:L: error: ...`, gcc's as they are), bounded, with the count of the rest."""
    errs = []
    for ln in stderr.splitlines():
        m = re.match(r"^(.*?):(\d+):(?:\d+:)?\s*(?:fatal )?error:?\s*(.*)$", ln)
        if m:
            errs.append(f"{m[1]}:{m[2]}: error: {m[3]}"[:300])
    if not errs:
        errs = [ln[:300] for ln in stderr.splitlines() if ln.strip()][-5:] or [f"exit status {returncode}"]
    more = len(errs) - CPP_ERRORS_SHOWN
    return (f"PREPROCESS FAILED: cpp rejected {src}:\n" + "\n".join("  " + e for e in errs[:CPP_ERRORS_SHOWN])
            + (f"\n  ({more} more)" if more > 0 else ""))


def _preprocess(src, env=None, func=None):
    isolated = (env or {}).get('SCOPE_NEIGHBORS_ASM', os.environ.get('SCOPE_NEIGHBORS_ASM')) == '1'
    if isolated:
        func = func or nonmatching_func(src)
        if not func:
            sys.exit('SCOPE_NEIGHBORS_ASM=1 needs a selected function')
        text = open(os.path.join(ROOT, src)).read()
        text, dropped = neighbors_as_asm(text, (func, rom_name(src, func)))
        cmd = ['-' if a == src else a for a in cpp_command(src)]
        cmd += ['-iquote', os.path.dirname(src) or '.']
        pre = run_cpp(cmd, src, input=f'#line 1 "{src}"\n' + text)
        if dropped:
            print('  neighbors as INCLUDE_ASM: ' + ', '.join(dropped[:8])
                  + (f' (+{len(dropped) - 8} more)' if len(dropped) > 8 else ''))
    else:
        pre = run_cpp(cpp_command(src), src)
    tf = (env or {}).get("SCOPE_TRANSFORM") or os.environ.get("SCOPE_TRANSFORM")
    if tf:  # a what-if over the preprocessed source: a module with transform(text) -> text
        import importlib.util
        spec = importlib.util.spec_from_file_location("scope_transform", os.path.join(ROOT, tf))
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        pre = mod.transform(pre)
    return pre


_HEADS = {}
_BODY_TOKEN = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|/\*.*?\*/|//[^\n]*|[A-Za-z_]\w*|.', re.S)
_DYNAMIC = {"__LINE__", "__FILE__", "__DATE__", "__TIME__", "__COUNTER__", "__INCLUDE_LEVEL__", "__BASE_FILE__"}


def fast_preprocess(src, env=None, func=None):
    """preprocess() for the fork server, without running cpp on every variant. A draft is a block of
    #includes and then plain C; cpp's output for the include block is cached (keyed by its text and the
    headers' mtimes), and the C after it passes through with comments blanked, as cpp would leave it,
    when it holds no directive, line splice, trigraph or name of a macro the headers define. Anything else
    goes to cpp. Bytes only: the line markers name a stand-in file."""
    if ((env or {}).get("SCOPE_TRANSFORM") or os.environ.get("SCOPE_TRANSFORM")
            or (env or {}).get('SCOPE_NEIGHBORS_ASM', os.environ.get('SCOPE_NEIGHBORS_ASM')) == '1'):
        return preprocess(src, env, func)
    with open(os.path.join(ROOT, src)) as source:
        text = source.read()
    lines = text.split("\n")
    last = max((i for i, ln in enumerate(lines) if ln.lstrip().startswith("#")), default=-1)
    head = "\n".join(lines[:last + 1]) + "\n"
    body = "\n".join(lines[last + 1:])
    if last < 0 or any(not re.match(r"\s*(#\s*include\b.*)?$", ln) and not re.match(r"\s*(//.*)?$", ln)
                       for ln in lines[:last + 1]):
        return preprocess(src, env, func)  # a #define, #if, or code between the includes
    source_dir = os.path.dirname(os.path.abspath(os.path.join(ROOT, src)))
    key = (source_dir, head)
    h = _HEADS.get(key)
    if h is not None and any(not os.path.exists(os.path.join(ROOT, f))
                             or os.path.getmtime(os.path.join(ROOT, f)) != t for f, t in h[2]):
        h = None
    if h is None:
        work = os.path.join(WORK, "cache")
        os.makedirs(work, exist_ok=True)
        rel = os.path.relpath(os.path.join(work, "head.c"), ROOT)
        with tempfile.NamedTemporaryFile(dir=work, suffix=".c", mode="w") as source:
            source.write(head)
            source.flush()
            trel = os.path.relpath(source.name, ROOT)
            cmd = cpp_command(trel)
            e = cmd.index("-E") + 1
            cmd = cmd[:e] + ["-iquote", source_dir] + cmd[e:]
            # Keep line markers stable across private preprocessing files.
            out = re.sub(r"\n+\Z", "\n", run_cpp(cmd, src)).replace(f'"{trel}"', f'"{rel}"')
            out += f'# {last + 2} "{rel}"\n'
            defs = run_cpp(cmd[:e] + ["-dM"] + cmd[e:], src)
        macros = set(re.findall(r"^#define (\w+)", defs, re.M)) | _DYNAMIC
        files = sorted({f for f in re.findall(r'^# \d+ "([^"<][^"]*)"', out, re.M) if os.path.exists(os.path.join(ROOT, f))})
        h = _HEADS[key] = (out, macros, [(f, os.path.getmtime(os.path.join(ROOT, f))) for f in files])
    out, macros, _ = h
    if "\\\n" in body or "??" in body:
        return preprocess(src, env, func)
    parts = []
    for m in _BODY_TOKEN.finditer(body):
        t = m.group(0)
        if t[:2] == "/*":
            parts.append(" " + "\n" * t.count("\n"))
        elif t[:2] == "//":
            parts.append(" ")
        elif t == "#" or (t[0].isalpha() or t[0] == "_") and t in macros:
            return preprocess(src, env, func)
        else:
            parts.append(t)
    return out + "".join(parts)


def inline_macros(text):
    """Inline the macros a top-level asm() includes (gas sometimes misreads the included file)."""
    if ".include" not in text:
        return text
    macros = open(os.path.join(ROOT, "asm", "macros.inc")).read()
    return re.sub(r'^\s*\.include\s+"asm/macros\.inc"\s*$', lambda m: macros, text, flags=re.M)


def has_knobs(env):
    return any(k.startswith(("AGBCC_", "CSE_")) for k in (env or {}))


# Knobs that name insn uids. -g puts line notes between the insns, and notes take uids, so a uid
# means another insn (or none) in the build's own compile (no -g): only these force a -g compile.
# The others name pseudos (AGBCC_PRI, AGBCC_FORCE, CSE_NOCANON, CSE_KEEP) or count events
# (AGBCC_SPILL, AGBCC_NOPRE, CSE_NOFOLLOW) and are compiled as the build compiles.
UID_KNOBS = ("AGBCC_CROSS_LIMIT", "AGBCC_NOCROSS", "AGBCC_NOGIV", "AGBCC_GIV", "AGBCC_NOMOVE", "AGBCC_MOVE", "AGBCC_NOTIE", "CSE_WHY", "CSE_NOFOLLOW_JUMP")


def needs_g(env):
    return any((env or {}).get(k) for k in UID_KNOBS)


def g_sensitive(src, func):
    """Does -g change agbcc's code for FUNC in SRC (without knobs)? Storage_RefreshConsumableSlots: -g keeps
    a loop counting up that the build's compile reverses, so a uid knob's MATCH there is the -g compile's."""
    with open(os.path.join(ROOT, src)) as source:
        key = ("g", src, func, source.read())
    if key not in _MEMO:
        # fast_compile imports shell knobs through resolve_knobs. A uid knob
        # refers to different instructions with and without -g, so letting it
        # into this baseline comparison can falsely report a debug effect.
        saved = {k: os.environ.pop(k) for k in tuple(os.environ)
                 if k.startswith(("AGBCC_", "CSE_"))
                 and k not in ("AGBCC_SERVER", "AGBCC_DUMPPRI", "AGBCC_EXTRA")}
        try:
            plain = fast_compile(src, func, {}, plain=True)
            g = fast_compile(src, func, {}, plain=False)
        finally:
            os.environ.update(saved)
        _MEMO[key] = plain is not None and g is not None and plain[0] != g[0]
    return _MEMO[key]


def _fast_session(src, func, env, plain):
    """One exact preprocessed source and one set of compiler flags."""
    import fast
    if os.path.basename(build.compiler_for(src)) == "agbcc_arm":
        return None
    env = resolve_knobs(src, func, env)
    if plain is None:
        plain = not needs_g(env)
    # -g only for a knob that names insn uids (UID_KNOBS): debug notes take uids, so without -g the uids
    # `why` and `insn` print name other insns. But -g is not always the same code
    # (Storage_RefreshConsumableSlots: -g keeps a loop counting up that the plain compile reverses), so
    # every other compile, whose bytes are a verdict, goes without it.
    flags = tuple(build.cflags_for(src)) + (() if plain else ("-g",))
    _, addr_all, _ = inventory()
    addr = addr_all[rom_name(src, func)]
    key = (flags, addr)
    f = _FAST.get(key)
    symbols = elf_syms()
    if f is None:
        import atexit
        f = _FAST[key] = fast.Fast(INSTR, list(flags), build.AS, symbols, addr,
                                   os.path.join(WORK, "cache"), fixup=inline_macros)
        f.event = _event
        atexit.register(f.close)  # stops its agbcc servers and removes their directories
        os.makedirs(os.path.join(WORK, "cache"), exist_ok=True)
    else:
        f.rom_syms = symbols
    f.sections = owned_sections(src, func)
    knobs = {k: v for k, v in (env or {}).items() if k.startswith(("AGBCC_", "CSE_"))}
    f.acquire = None
    if (_PREFIX_POOL is not None and artifacts.enabled() and artifacts.flags_safe(flags)
            and os.environ.get("SCOPE_SHARE_PREFIX") != "0" and "SCOPE_PREFIX_SERVERS" not in os.environ):
        f.acquire = _borrow_prefix
    # The only non-source input of our assembly fixup is macros.inc.
    f.products = None
    if (artifacts.enabled() and artifacts.flags_safe(flags) and artifacts.assembler_safe(build.AS)
            and "AGBCC_DUMPPRI" not in knobs and "AGBCC_SERVER" not in knobs):
        f.products = artifacts.store(CACHE), os.path.join(ROOT, "asm", "macros.inc")
    return f, fast_preprocess(src, env, func), source_group(src, func), knobs


def fast_compile(src, func, env=None, plain=None):
    """(FUNC's bytes, address, data ranges) through scope's agbcc fork server (tools/scope/fast.py):
    a few ms per variant, bytes only. None when the unit cannot be served (then use compile_draft).
    PLAIN (default: when ENV sets no knob) compiles without -g, as the real build does."""
    request = _fast_session(src, func, env, plain)
    if request is None:
        return None
    f, pre, own, knobs = request
    code, err = f.bytes(pre, own, knobs)
    if code is None:
        return None
    return code, f.address, f.data


_ROMBYTES = []


def rom_bytes():
    if not _ROMBYTES:
        _ROMBYTES.append(load_rom(verify=False))
    return _ROMBYTES[0]


@lru_cache(maxsize=16)
def _rom_listing(name, addr, data, scan, stamp):
    return tuple(decode(data, addr, rom_data(name, addr, data)))


@lru_cache(maxsize=128)
def _fast_metrics(rom, addr, mine, ranges, alignment, details=True):
    """Aligned counts and similarities for identical placed bytes and pool boundaries."""
    dr = decode(mine, addr, ranges)
    pairs, _ = align(rom, dr)
    rows = [{"tag": t} for _, _, t in pairs]
    return (sum(1 for r in rows if r["tag"] != "="), count_text(rows),
            shape_distance(rom, dr) if details else None, fuzzy_percent(rom, dr) if details else None)


def fast_score(src, func, env, plain=None):
    """(differing rows, count text) through the fork server, or None if the unit cannot be served."""
    r = fast_compile(src, func, env, plain=plain)
    if r is None:
        return None
    mine, addr, mdata = r
    n, text, fast_score.shape, fast_score.fuzzy = _measure_bytes(src, func, mine, addr, mdata)
    return n, text


def _measure_bytes(src, func, mine, addr, mdata, details=True):
    _, _, sizes = inventory()
    name = rom_name(src, func)
    rom_code = rom_bytes()[off(addr):off(addr) + sizes[name]]
    if mine == rom_code:
        return 0, "MATCH", 0, 100.0
    try:
        st = os.stat(os.path.join(ROOT, "build", "asm", "nonmatching", name + ".s"))
        stamp = st.st_ino, st.st_size, st.st_mtime_ns, st.st_ctime_ns
    except FileNotFoundError:
        stamp = None
    rom = _rom_listing(name, addr, rom_code, os.environ.get("SCOPE_POOL_SCAN"), stamp)
    measure = _fast_metrics if os.environ.get("SCOPE_REUSE") != "0" else _fast_metrics.__wrapped__
    return measure(rom, addr, mine, tuple(mdata), os.environ.get("SCOPE_ALIGN"), details)


def trial_counts(src, func, env, changes):
    """Aligned counts for independent compiler decisions on the same source.

    Each (knob, value) is a numeric control from an actual trace. Prepare
    the unit once per compile mode and overlap one fork with the previous
    result. Keep the user-facing order and every debug sensitivity label.
    Slow fallbacks run only after all compiler replies have been collected.
    """
    from contextlib import closing
    from itertools import groupby

    changes = list(changes)
    requests = [dict(env, **{k: f"{env[k]},{v}" if env.get(k) else v}) for k, v in changes]
    results = [None] * len(requests)
    pure = {"CSE_NOCANON", "CSE_NOFOLLOW", "AGBCC_NOPRE", "AGBCC_NOMOVE", "AGBCC_GIV", "AGBCC_NOGIV"}
    if (len(requests) > 1 and all(k in pure and re.fullmatch(r"\d+(?::\d+)?", v) for k, v in changes)
            and artifacts.enabled() and os.environ.get("SCOPE_FAST") != "0"
            and os.environ.get("SCOPE_PIPELINE") != "0" and not has_knobs(env)
            and not has_knobs(resolve_knobs(src, func, {}))):
        for debug, group in groupby(range(len(requests)), key=lambda i: needs_g(requests[i])):
            indices = list(group)
            setup = _fast_session(src, func, env, plain=not debug)
            if not setup:
                break
            f, pre, own, _ = setup
            controls = [{k: v} for k, v in (changes[i] for i in indices)]
            label = " [-g compile]" if debug and g_sensitive(src, func) else ""
            with closing(f.variants(pre, own, controls)) as variants:
                for i, (code, ranges, _) in zip(indices, variants):
                    if code is not None:
                        n, counts, _, _ = _measure_bytes(src, func, code, f.address, ranges, details=False)
                        results[i] = n, counts + label
    for i, request in enumerate(requests):
        if results[i] is None:
            n, info = score(src, func, request)
            results[i] = n, info.get("counts", "MATCH" if not n else str(n))
    return results


def fuzzy_percent(rom, mine):
    """check.py's fuzzy score (instruction-text similarity, addresses masked), for a NONMATCHING draft."""
    norm = lambda rows: [re.sub(r"0x[0-9a-fA-F]{7,8}", "ADDR", r[3]) for r in rows]
    return min(99.9, 100 * difflib.SequenceMatcher(None, norm(rom), norm(mine), autojunk=False).ratio())


def score(src, func, env, full=False, *, keep_bytes=False):
    """Compile with ENV and return the number of differing instructions (0 = MATCH), silently.
    Through the fork server unless FULL (callers that read dumps or traces) or KEEP_BYTES
    (include the draft bytes for comparing individual corrections)."""
    import contextlib
    import io
    if not full and not keep_bytes and os.environ.get("SCOPE_FAST") != "0":  # SCOPE_FAST=0: one-shot compiles (A/B, debugging)
        r = fast_score(src, func, env)
        if r is not None:
            info = {"counts": r[1], "shape": fast_score.shape if r[0] else 0,
                    "fuzzy": fast_score.fuzzy if r[0] else 100.0}
            if needs_g(env) and g_sensitive(src, func):
                info.update(g_only=True, counts=r[1] + " [-g compile]")
            return r[0], info
    mine, addr, info = compile_draft(src, func, env)
    if keep_bytes:
        info["code"] = mine
    _, _, sizes = inventory()
    rom_code = load_rom(verify=False)[off(addr):off(addr) + sizes[rom_name(src, func)]]
    if mine == rom_code:  # the listing can misalign a literal pool at a 2-byte offset; bytes decide
        # A full score promises a current work directory. An earlier
        # failure (or a successful plain listing) can have left a diff.
        if full:
            for artifact in ("diff.txt", "diff.json"):
                try:
                    os.remove(os.path.join(info["wd"], artifact))
                except FileNotFoundError:
                    pass
        info.update(counts="MATCH" + (" [-g compile]" if info.get("g_only") else ""), shape=0, fuzzy=100.0)
        return 0, info
    with contextlib.redirect_stdout(io.StringIO()):
        report(src, func, rom_code, addr, mine, info, 0)
    rows = json.load(open(os.path.join(info["wd"], "diff.json")))
    data = info["data"] if "data" in info else mapping_ranges(os.path.join(info["wd"], "u.o"),
                                                              info["obj_offset"], len(mine))
    rom_rows = decode(rom_code, addr, rom_data(rom_name(src, func), addr, rom_code))
    draft_rows = decode(mine, addr, data)
    info.update(counts=count_text(rows) + (" [-g compile]" if info.get("g_only") else ""),
                shape=shape_distance(rom_rows, draft_rows), fuzzy=fuzzy_percent(rom_rows, draft_rows))
    return sum(1 for r in rows if r["tag"] != "="), info


def shape_distance(rom, mine):
    """Insns to delete or insert to turn the draft into the ROM with low registers blanked: what is left
    once register choice is set aside (order and instruction shape). A moved block costs twice its length."""
    # a branch's offset moves with every size difference before it (the diff shows those as moved
    # targets, not differences), so only its kind counts here
    a = [_shape(r[3]) for r in rom]
    b = [_shape(r[3]) for r in mine]
    return len(a) + len(b) - 2 * lcs_length(a, b)


def lcs_length(a, b):
    """Longest common subsequence of A and B (bit-parallel, Hyyro 2004). SequenceMatcher's greedy
    longest-block pairing misses most of the alignment in a long, repetitive listing, which made a
    fuller draft of a big function score worse than a skeleton."""
    masks = {}
    for i, x in enumerate(a):
        masks[x] = masks.get(x, 0) | (1 << i)
    full = (1 << len(a)) - 1
    v = full
    for y in b:
        u = v & masks.get(y, 0)
        v = ((v + u) | (v - u)) & full
    return len(a) - bin(v).count("1")


def count_text(rows):
    """'6 ROM / 6 draft (+2 moved branches)': the same count the main display prints, from diff.json rows."""
    nr = sum(1 for r in rows if r["tag"] in "-~")
    nm = sum(1 for r in rows if r["tag"] in "+~")
    nb = sum(1 for r in rows if r["tag"] == "→")
    return f"{nr} ROM / {nm} draft" + (f" (+{nb} moved branch{'es' if nb > 1 else ''})" if nb else "")


def function_lines(text, func):
    """The 1-based line numbers of FUNC's definition in TEXT (a list of lines), or an empty range."""
    for i, ln in enumerate(text):
        if re.match(rf"^\w[^;=(]*\b{re.escape(func)}\s*\(", ln) and not ln.rstrip().endswith(";"):
            for j in range(i + 1, len(text)):
                if text[j].startswith("}"):
                    return range(i + 1, j + 2)
    return range(0)


def rotation_hints(src, wd, func, rel, k, d, regs, order):
    """What lies between reload choice K-1 and K that decides how many choices the ROM made there."""
    prev = next((r for r in rel if r[0] == k - 1), None)
    cur = next(r for r in rel if r[0] == k)
    lo = order.index(prev[1]) if prev and prev[1] in order else 0
    hi = order.index(cur[1]) if cur[1] in order else len(order)
    span = set(order[lo:hi + 1])
    lines = uid_lines(wd)
    names = pseudo_names(wd, func)
    recs = alloc_records(wd, func)
    hard = hard_of(wd)
    text = open(os.path.join(ROOT, src)).read().splitlines()
    cl = sorted({lines[u] for u in span if lines.get(u)})
    print(f"    between reload {k - 1} (line {prev[3] if prev else '?'}) and {k} (line {cur[3]})"
          f" a shift of {d} step(s) on ({' '.join('r%d' % r for r in regs)}) helped."
          f" Check the preceding choices on C lines {', '.join(map(str, cl)) or 'unknown'}.")
    used_lines = set(lines.values())
    fl = function_lines(text, func)
    pins = [i + 1 for i, t in enumerate(text) if re.search(r"register\b[^;]*asm\s*\(", t)
            and (i + 1 in used_lines or i + 1 in fl)]
    if pins:
        print(f"      register pins in this function and its inlined helpers (each removes the reload of its"
              f" value): lines"
              f" {', '.join(map(str, pins))}")
    used = {}
    for u, _, r in insn_list(wd, "lreg"):
        if u in span:
            for x in regs_of(r):
                if x >= 16:
                    used.setdefault(x, u)
    high = [x for x in used if 8 <= hard.get(x, recs.get(x, (0,) * 7)[6]) <= 12]
    none = [x for x in used if x in recs and recs[x][0] == "G" and recs[x][6] < 0]
    def nm(x):
        return f"{x} ({names[x]})" if x in names else str(x)
    if high:
        print(f"      values in high registers used here (each use by a low-register insn is a reload):"
              f" {', '.join(nm(x) + ' r%d' % hard.get(x, recs.get(x, (0,) * 7)[6]) for x in high)}")
    if none:
        print(f"      values with no register (reloaded from a constant or the stack at each use):"
              f" {', '.join(nm(x) for x in none)}")
    print("      levers: a value moved from a low register to a high one, or to no register (make it a"
          " longer-lived variable set earlier), adds reloads; a pin, or a value already in a low register,"
          " removes them")
    print("      a tail that several branches jump to may be one the C writes in each branch (an inline"
          " helper: fact 55 keeps its field addresses apart); jump2 merges the copies after reload, and"
          " each copy's reload choices still count (README facts 59, 234)")
    print("      a constant above 255 stored to a halfword goes through a spill register (*movhi_insn takes"
          " only 0..255), which shifts the rotation like any reload (README fact 235)")
    rnd = [n for n in cl if 0 < n <= len(text) and re.search(r"gRandomTable|gUnk_0203B400", text[n - 1])]
    if rnd:
        print(f"      the random table is read here (line {', '.join(map(str, rnd))}): reading it through"
              " RANDOM_TABLE_ADDR (`*(u16 *)(RANDOM_TABLE_ADDR + (gRandomIndex << 1))`, or"
              " SCOPE_TRANSFORM=tools/scope/transforms/random_table_literal.py) changes the reloads around the"
              " table address (ScenePool_UpdateSpeedPulse, _ScheduleSpeedControl)")


PIN_RE = re.compile(r'\s+(?:asm|__asm__)\s*\(\s*"(?:r\d+|sb|sl|fp|ip|lr)"\s*\)')
BARRIER_RE = re.compile(r'^\s*(?:asm|__asm__)(?:\s+(?:volatile|__volatile__))?\s*\(\s*""[^;]*\)\s*;\s*(?:(?://[^\n]*|/\*[\s\S]*?\*/)\s*)*\\?\s*$')


def concession_sites(text):
    """[(line index, kind, removal)] for each register pin (`register T x asm("rN")`) and each empty asm
    barrier statement (`asm("" : "+r"(x));`) in TEXT; removal(lines) returns the lines without it."""
    lines = text.split("\n")
    out = []
    skip_until = 0
    for i, ln in enumerate(lines):
        if i < skip_until:
            continue
        if ln.lstrip().startswith("//"):
            continue
        if PIN_RE.search(ln) and "register" in ln:
            # one site per pin: `register s32 a asm("r9"), b asm("r6");` declares two
            names = [m.group(1) for m in re.finditer(r"(\w+)" + PIN_RE.pattern, ln)]
            for name in names or [None]:
                def drop(ls, i=i, name=name):
                    if name is None:
                        return ls[:i] + [PIN_RE.sub("", ls[i], count=1)] + ls[i + 1:]
                    pat = re.compile(r"\b(" + re.escape(name) + r")" + PIN_RE.pattern)
                    return ls[:i] + [pat.sub(r"\1", ls[i], count=1)] + ls[i + 1:]
                out.append((i, "pin", drop))
        elif re.match(r'^\s*(?:asm|__asm__)(?:\s+(?:volatile|__volatile__))?\s*\(\s*""', ln):
            end = i + 1
            while ";" not in "\n".join(lines[i:end]) and end < len(lines):
                end += 1
            if BARRIER_RE.match("\n".join(lines[i:end])):
                out.append((i, "barrier", lambda ls, i=i, end=end: ls[:i] + ls[end:]))
                skip_until = end
    return out


_ASSIGN = r"(?:=(?!=)|\+=|-=|\*=|/=|%=|&=|\|=|\^=|<<=|>>=|\+\+|--)"


def sole_definitions(lines, i):
    """Variables that the barrier on line I defines (an output-only `"=r"(x)` operand) and that nothing
    else in the enclosing function sets. Removing such a barrier leaves x read with no value: same bytes
    perhaps, but not C anyone wrote (a pinned register variable gets no uninitialized warning)."""
    end = i + 1
    while ";" not in "\n".join(lines[i:end]) and end < len(lines):
        end += 1
    ln = "\n".join(lines[i:end])
    outs = re.findall(r'"=[^"]*"\s*\(\s*(\w+)\s*\)', ln.split(":")[1] if ln.count(":") >= 1 else "")
    if not outs:
        return []
    lo = next((j for j in range(i, -1, -1) if re.match(r"\w.*\)\s*\{?\s*$", lines[j]) and not lines[j][0].isspace()), 0)
    hi = next((j for j in range(i, len(lines)) if lines[j].startswith("}")), len(lines) - 1)
    body = "\n".join(lines[lo:i] + lines[end:hi + 1])
    sole = []
    for x in outs:
        x_re = re.escape(x)
        if (re.search(rf"\b{x_re}\s*{_ASSIGN}", body) or re.search(rf"(\+\+|--|&)\s*{x_re}\b", body)
                or re.search(rf'"[=+][^"]*"\s*\(\s*{x_re}\s*\)', body)):
            continue
        if re.search(rf"\b{x_re}\b", body):  # read somewhere, and this is its only definition
            sole.append(x)
    return sole


def function_reach(text, func):
    """{name: (start, end)} of FUNC's definition in TEXT and of the inline helpers defined in TEXT that it
    reaches by calls, transitively. Only these can change FUNC's code: agbcc -O2 inlines only functions
    declared inline, and every other definition is compiled on its own. Definitions inside an
    `#ifdef NONMATCHING` draft are left out (the build compiles the INCLUDE_ASM branch).
    The first entry is FUNC's source spelling, which may be a file-local alias."""
    drafts = []
    for m in re.finditer(r"^#\s*ifdef\s+NONMATCHING\b.*?^#\s*endif\b", text, re.M | re.S):
        drafts.append((m.start(), m.end()))
    defs = {}
    for (a, b), (name, t) in zip(top_level_spans(text), item_names(text)):
        if not name or not t.rstrip().endswith("}") or any(x <= a < y for x, y in drafts):
            continue
        head = t[:t.index("{")]
        if not re.search(r"\b%s\s*\(" % re.escape(name), head):
            continue
        inline = bool(re.search(r"\b(?:inline|__inline|__inline__)\b", head))
        defs[name] = (a, b, inline)
    # Older units spell a definition with a descriptive, file-local alias while
    # the symbol table still calls it sub_ADDR. Keep source names as owners, but
    # resolve simple object-like aliases when looking up definitions and calls.
    aliases = {}
    for m in re.finditer(r"^#[ \t]*define[ \t]+(\w+)[ \t]+(\w+)[ \t]*(?://[^\n]*|/\*[^\n]*?\*/[ \t]*)?$", text, re.M):
        if not any(x <= m.start() < y for x, y in drafts):
            aliases[m.group(1)] = m.group(2)

    def expanded(name):
        seen = set()
        while name in aliases and name not in seen:
            seen.add(name)
            name = aliases[name]
        return name

    by_symbol = {expanded(name): name for name in defs}
    target = by_symbol.get(expanded(func))
    if target is None:
        return {}
    # Function-like and object-like macros: a concession in a macro body changes the code of every
    # function that expands it, so a reached function's macros are reached too (keyed `#NAME`).
    macros = {}
    for m in re.finditer(r"^#\s*define\s+(\w+)(?:.*\\\n)*.*$", text, re.M):
        if not any(x <= m.start() < y for x, y in drafts):
            macros[m.group(1)] = (m.start(), m.end())
    reach, todo = {}, [target]
    while todo:
        n = todo.pop()
        if n in reach:
            continue
        if n.startswith("#"):
            a, b = macros[n[1:]]
            reach[n] = (a, b)
            body = text[a:b].split(None, 2)[-1]
        else:
            a, b, _ = defs[n]
            reach[n] = (a, b)
            body = text[a:b]
            body = body[body.index("{"):]
        for c in set(re.findall(r"\b(\w+)\s*\(", body)):
            c = by_symbol.get(expanded(c), c)
            if c in defs and defs[c][2] and c not in reach:
                todo.append(c)
        for c in set(re.findall(r"\b(\w+)\b", body)):
            if c in macros and "#" + c not in reach and c != n[1:]:
                todo.append("#" + c)
    return reach


def site_variables(line):
    """C variable names a concession site names: a pin's declarator and a barrier's operands."""
    out = set()
    if "register" in line:
        out |= set(re.findall(r"(\w+)\s+(?:asm|__asm__)\s*\(\s*\"", line))
    if re.match(r"\s*(?:asm|__asm__)\b", line):
        out |= set(re.findall(r"\"[^\"]*\"\s*\(\s*(\w+)\s*\)", line))
    return out


def unprobed_concessions(text, reach):
    """Other tracked source concessions in the target and reached inline helpers.

    The pins pass removes bindings and empty asm only. In particular, its no_pins
    draft can still contain volatile locals that force stack storage.
    """
    from concessions import EXCUSABLE, sites
    found = set()
    for name, (start, end) in reach.items():
        first_line = text.count("\n", 0, start)
        for site in sites(text[start:end], kinds=EXCUSABLE):
            found.add((first_line + site.line, site.kind, name))
    return sorted(found)


def cmd_pins(src, func, env):
    """Phase 3 helper: the concessions (register pins and empty asm barriers) that can change FUNC's
    code, i.e. those in FUNC's definition and in the inline helpers of the unit it reaches. Each is
    removed alone and in groups (all of FUNC's together, each helper's together, a pin with the
    barriers on the same variable), then a greedy pass removes every single or group that adds no
    differences. Writes FUNC.no_pins.c (reachable pins/barriers removed: the draft to work from)
    and FUNC.fewer_pins.c (the greedy result)."""
    pins_dir = os.path.join(ROOT, "build", "scope", "drafts", ".pins", os.environ.get("SCOPE_RUN", ""))
    out_dir = os.path.join(ROOT, "build", "scope", "drafts", os.environ.get("SCOPE_RUN", ""))
    memo, compiles, counts = {}, [0], {}

    def run(text, tag):
        if text in memo:  # the same variant again (greedy repeats single removals): no compile
            return memo[text]
        path = os.path.join(pins_dir, f"{func}_{tag}.c")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        open(path, "w").write(text)
        compiles[0] += 1
        try:
            n, info = score(os.path.relpath(path, ROOT), func, env)
        except SystemExit:
            n, info = None, {}
        memo[text] = n
        counts[n] = info.get("counts", "MATCH" if n == 0 else "?")
        return n

    def show(n):
        return "compile fails" if n is None else f"{n} rows ({counts.get(n, '?')})"
    # clang-format breaks a long pin as `register T *x asm(\n "ip");`: join it so the line scan sees it
    text = re.sub(r'(\b(?:asm|__asm__)\s*\()\s*\n\s*("(?:r\d+|sb|sl|fp|ip|lr)"\s*\))', r'\1\2',
                  open(os.path.join(ROOT, src)).read())
    lines = text.split("\n")
    reach = function_reach(text, func)
    extra = unprobed_concessions(text, reach)
    if extra:
        print("  additional tracked concessions not removed by pins: "
              + ", ".join(f"{kind} at line {line} ({name})" for line, kind, name in extra)
              + ". The no_pins draft still needs these addressed.")
    source_func = next(iter(reach), func)
    starts = [0]
    for ln in lines:
        starts.append(starts[-1] + len(ln) + 1)

    def owner(i):
        return next((n for n, (a, b) in reach.items() if a <= starts[i] < b), None)
    every = concession_sites(text)
    sites = [s for s in every if owner(s[0])] if reach else every
    others = len(every) - len(sites)
    note_others = (f"; {others} more in other functions of the unit, which cannot change {func}'s code"
                   if others else "")
    if not sites:
        print(f"{src}: no register pins or empty asm barriers in {func} or the inline helpers it reaches"
              + note_others)
        header_pins(text, reach, func)
        macros = statement_macros(text, reach, starts)
        if macros:
            print("  statement macros (do/while(0) bodies), a concession too: "
                  + ", ".join(f"{name} (line {use})" for name, use in macros)
                  + ". Write their statements in place. The loop each makes weights every mention inside it"
                  " twice in flow's refs (loop_depth), so a value one sets or reads can lose priority without"
                  " it: `life NAME` counts mentions in a loop, and `FILE.c vs MACRO.c` shows whose rank moved;"
                  " give that value its extra mention in ordinary C (Spider_BeginPlayerPursuit: its mask clear"
                  " written in both failure branches)")
        return 0
    base = run(text, "base")
    print(f"{func}: {show(base)} with all {len(sites)} pin/barrier sites"
          f" ({sum(k == 'pin' for _, k, _ in sites)} pins, {sum(k == 'barrier' for _, k, _ in sites)} barriers"
          f" in {', '.join(n for n in reach if any(owner(s[0]) == n for s in sites))}){note_others}")
    sole = {n: (sole_definitions(lines, i) if kind == "barrier" else []) for n, (i, kind, _) in enumerate(sites)}
    removable = [n for n in range(len(sites)) if not sole[n]]

    def without(ns):
        ls = lines
        for m in sorted(ns, key=lambda m: -sites[m][0]):  # bottom up, so earlier line numbers stay valid
            ls = sites[m][2](ls)
        return "\n".join(ls)
    cost = {}
    for n, (i, kind, rm) in enumerate(sites):
        where = owner(i)
        where = "" if where == source_func else f" [{where}]"
        if sole[n]:  # never offered: without it the variable is read with no value
            print(f"  line {i + 1:4d} {kind:7s} {lines[i].strip()[:70]:70s} -> kept: the only definition of"
                  f" {', '.join(sole[n])} (write the value it should hold, then remove it){where}")
            continue
        r = run(without([n]), f"one{n}")
        cost[(n,)] = r
        d = "compile fails" if r is None else f"{show(r)}, {r - base:+d}"
        print(f"  line {i + 1:4d} {kind:7s} {lines[i].strip()[:70]:70s} -> {d}{where}")
    # groups: removals that only work together
    groups = {}
    for n in removable:
        for v in site_variables(lines[sites[n][0]]):
            groups.setdefault(f"variable {v}", []).append(n)
    for name in reach:
        groups[f"all in {name}"] = [n for n in removable if owner(sites[n][0]) == name]
    groups = {k: tuple(sorted(set(v))) for k, v in groups.items() if len(set(v)) > 1}
    seen = set()
    for k, g in sorted(groups.items(), key=lambda kv: (len(kv[1]), kv[0])):
        if g in seen:
            continue
        seen.add(g)
        r = run(without(g), "group_" + re.sub(r"\W+", "_", k))
        cost[g] = r
        d = "compile fails" if r is None else f"{show(r)}, {r - base:+d}"
        print(f"  group {k} ({len(g)} sites, lines {', '.join(str(sites[n][0] + 1) for n in g)}) -> {d}")
    allg = tuple(removable)
    r = cost.get(allg)
    if r is None and allg not in cost:
        r = run(without(allg), "none")
        cost[allg] = r
    no_pins = os.path.join(out_dir, f"{func}.no_pins.c")
    os.makedirs(out_dir, exist_ok=True)
    open(no_pins, "w").write(without(allg))
    print(f"  all {len(allg)} removed: {show(r)}; written to {os.path.relpath(no_pins, ROOT)}"
          " (the draft to work from: `scope.py` on it gives the hunks, `why` their causes)")
    if any(owner(sites[n][0]) != source_func for n in allg):
        used = {}
        for n, (a, b) in function_reach_all(text).items():
            for h in reach:
                if h != source_func and n != h and re.search(r"\b%s\s*\(" % re.escape(h), text[a:b]):
                    used.setdefault(h, []).append(n)
        for h, users in sorted(used.items()):
            users = [u for u in users if u != source_func]
            if users:
                print(f"  helper {h} is also used by {', '.join(sorted(users))}: check those after changing it,"
                      " or give the pin-free spelling a new helper")
    # greedy: cheapest first, singles and groups; keep a removal if the count does not grow
    tryall = "--all" in sys.argv  # by default only removals that are free alone join the greedy pass
    order = sorted(cost, key=lambda g: (cost[g] is None, cost[g] if cost[g] is not None else 0, -len(g)))
    keep_out, cur, best = set(), text, base
    for g in order:
        if cost[g] is None or set(g) <= keep_out or (not tryall and base is not None and cost[g] > base):
            continue
        trial = keep_out | set(g)
        t = without(trial)
        r = run(t, "greedy" + "_".join(map(str, sorted(trial)))[:60])
        if r is not None and r <= best:
            keep_out, cur, best = trial, t, r
    out = os.path.join(out_dir, f"{func}.fewer_pins.c")
    open(out, "w").write(cur)
    left = len(sites) - len(keep_out)
    print(f"  greedy: removed {len(keep_out)} of {len(sites)} with no added differences -> {best} differ,"
          f" {left} pin/barrier sites left; written to {os.path.relpath(out, ROOT)}  [{compiles[0]} compiles;"
          f" {'every removal tried' if tryall else 'only removals free alone tried greedily; --all tries the rest'}]")
    print("  A removal that costs instructions shows where the C's shape still differs: ask `why` on the"
          f" first new difference in that variant ({os.path.relpath(pins_dir, ROOT)}/).")
    header_pins(text, reach, func)
    missing_args(src, rom_callees(rom_name(src, func)))
    return 0


def function_reach_all(text):
    """{name: (start, end)} of every function definition in TEXT outside NONMATCHING drafts."""
    out = {}
    for (a, b), (name, t) in zip(top_level_spans(text), item_names(text)):
        if name and t.rstrip().endswith("}") and re.search(r"\b%s\s*\(" % re.escape(name), t[:t.find("{")]):
            out[name] = (a, b)
    return out


def header_pins(text, reach, func):
    """Say which inline helpers from include/ that FUNC calls carry pins: those need a header edit
    (and a check of every unit including the header), which `pins` does not try."""
    bodies = "".join(text[a:b] for a, b in reach.values())
    called = set(re.findall(r"\b(\w+)\s*\(", bodies))
    hits = []
    for h in sorted(glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True)):
        ht = open(h, errors="replace").read()
        if not PIN_RE.search(ht) and "asm(\"\"" not in ht.replace(" ", ""):
            continue
        for name, (a, b) in function_reach_all(ht).items():
            if name in called and concession_sites(ht[a:b]):
                hits.append(f"{name} ({os.path.relpath(h, ROOT)})")
    if hits:
        print(f"  {func} calls header helpers with concessions: {', '.join(hits)}; removing those is a"
              " header change: check every unit that includes the header")


def cmd_calls(src, func, env):
    """The ROM's call sequence against the draft's: each `bl` to another function, by name, aligned so
    a missing, extra or reordered call shows at its place. A `bl` into the function itself is a far
    branch (to a shared tail), not a call, and is left out. For a big draft this says which calls and
    blocks are still missing without reading the whole listing."""
    mine, addr, info = compile_draft(src, func, env)
    by_label, addrs, sizes = inventory()
    name = rom_name(src, func)
    rom_code = load_rom(verify=False)[off(addr):off(addr) + sizes[name]]
    data = info["data"] if "data" in info else mapping_ranges(os.path.join(info["wd"], "u.o"),
                                                              info["obj_offset"], len(mine))
    names = {}
    for n, a in addrs.items():
        names.setdefault(a, n)

    def calls(rows):
        out = []
        for o, _, text, _, _ in rows:
            m = re.match(r"bl #(0x[0-9a-f]+)$", text)
            if m:
                t = int(m.group(1), 16)
                out.append((o, names.get(t, names.get(t | 1, f"0x{t:08X}"))))
        return out
    rom = calls(decode(rom_code, addr, rom_data(name, addr, rom_code)))
    dr = calls(decode(mine, addr, data))
    sm = difflib.SequenceMatcher(None, [n for _, n in rom], [n for _, n in dr], autojunk=False)
    same = sum(b.size for b in sm.get_matching_blocks())
    print(f"{func}: {len(rom)} ROM calls, {len(dr)} draft calls, {same} in the same order"
          + ("" if same < len(rom) or len(rom) != len(dr) else ": every call present, in order"))
    # per callee: a block laid out elsewhere shows below as missing + extra although nothing is missing
    import collections
    want, got = collections.Counter(n for _, n in rom), collections.Counter(n for _, n in dr)
    short = {n: c - got[n] for n, c in want.items() if c > got[n]}
    over = {n: c - want[n] for n, c in got.items() if c > want[n]}
    if not short and not over:
        if same < len(rom):
            print("  every callee called as often as in the ROM: the differences below are order only")
    else:
        print("  by callee: " + ", ".join([f"{n} {c} fewer" for n, c in sorted(short.items())]
                                          + [f"{n} {c} more" for n, c in sorted(over.items())]))
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            continue
        before = rom[i1 - 1][1] if i1 else "(entry)"
        for o, n in rom[i1:i2]:
            print(f"  missing  ROM +0x{o:X}  {n}  (after {before})")
        for o, n in dr[j1:j2]:
            print(f"  extra    draft +0x{o:X}  {n}  (after {before})")
    missing_args(src, {n for _, n in rom})
    return 0


def entry_arg_regs(rows):
    """The argument registers (r0-r3) a function reads before writing them, walking its code in order
    from the entry until the first call, return or unconditional branch: a lower bound on how many
    register arguments it takes (a register read only on a path past a branch is missed)."""
    read, written = set(), set()
    for _, _, text, _, _ in rows:
        m = re.match(r"(\w+)\s*(.*)$", text or "")
        if not m:
            continue
        op, rest = m.group(1), m.group(2)
        regs = [int(r[1:]) for r in re.findall(r"\br[0-7]\b", rest)]
        if op in ("bl", "blx", "b", "pop") or (op == "bx"):
            for r in regs if op in ("bx", "blx") else ():
                if r not in written:
                    read.add(r)
            break
        if op.startswith("b") and op != "bics":
            continue  # a conditional branch: keep walking the fall-through path
        if op.startswith("str") or op in ("cmp", "cmn", "tst", "push") or op.startswith("stm"):
            srcs, dsts = regs, []
        elif op.startswith("ldm"):
            srcs, dsts = regs[:1], regs[1:]
        else:
            ops = [o.strip() for o in rest.split(",")]
            two = len(ops) == 2 and not op.startswith("ldr") and op not in ("mov", "movs", "mvns", "negs")
            srcs, dsts = (regs if two else regs[1:]), regs[:1]
        for r in srcs:
            if r not in written:
                read.add(r)
        written.update(dsts)
    return {r for r in read if r <= 3}


def rom_callees(name):
    """The names of the functions NAME's ROM code calls with `bl` (a far branch into itself left out)."""
    by_label, addrs, sizes = inventory()
    code = load_rom(verify=False)[off(addrs[name]):off(addrs[name]) + sizes[name]]
    names = {}
    for n, a in addrs.items():
        names.setdefault(a, n)
    out = set()
    for _, _, text, _, _ in decode(code, addrs[name], rom_data(name, addrs[name], code)):
        m = re.match(r"bl #(0x[0-9a-f]+)$", text or "")
        if m:
            t = int(m.group(1), 16)
            n = names.get(t, names.get(t | 1))
            if n and n != name:
                out.add(n)
    return out


def missing_args(src, callees):
    """Print each callee that reads more argument registers at its entry than SRC declares it with:
    the ROM passes another argument there (a value pinned to r1-r3 across the call is the usual sign
    of the missing one). Returns how many it printed."""
    by_label, addrs, sizes = inventory()
    text, found = open(os.path.join(ROOT, src)).read(), 0
    for callee in sorted(set(callees) & set(sizes)):
        try:
            code = load_rom(verify=False)[off(addrs[callee]):off(addrs[callee]) + sizes[callee]]
            used = entry_arg_regs(decode(code, addrs[callee], rom_data(callee, addrs[callee], code)))
        except Exception:
            continue
        have = declared_params(text, callee)
        if used and have is not None and max(used) + 1 > have:
            found += 1
            print(f"  {callee} reads r{max(used)} at its entry, but the draft declares {have} parameter(s):"
                  f" the ROM likely passes {max(used) + 1} (declare it and pass the value the ROM leaves in"
                  f" r{max(used)}; a pin on that register around the call is this missing argument)")
    return found


def declared_params(text, name):
    """How many parameters the source declares NAME with (its prototype or definition), or None."""
    for m in re.finditer(r"\b" + re.escape(name) + r"\s*\(([^;{}()]*(?:\([^()]*\)[^;{}()]*)*)\)\s*[;{]", text):
        params = m.group(1).strip()
        if params == "void":
            return 0
        if params == "" or "..." in params:
            return None  # unprototyped `f()` or variadic: the count is open
        depth, n = 0, 1
        for ch in params:
            depth += ch == "("
            depth -= ch == ")"
            n += ch == "," and depth == 0
        return n
    return None


def spill_list_gap(wd, func, rows, regs):
    """Name the low registers the ROM reloads into that are not in the draft's spill list. reload1.c's
    finish_spills builds spill_regs from every register some insn's find_reg picked; allocate_reload_reg
    then rotates over that list, so one register more or fewer shifts nearly every later choice."""
    def reload_reg(text):  # the register a reload insn loads, copies or stores
        ops = re.findall(r"\b(r\d|sl|sb|ip|fp)\b", text or "")
        low = [int(o[1:]) for o in ops if re.fullmatch(r"r[0-7]", o)]
        if not ops or not low:
            return None
        return low[0] if re.fullmatch(r"r[0-7]", ops[0]) else (low[0] if len(ops) > 1 else None)
    seen = {}
    for r in rows:
        if r["tag"] in "=~" and (r.get("born") or "").startswith("greg") and r.get("rom"):
            n, d = reload_reg(r["rom"]), reload_reg(r.get("draft"))
            # the draft's own register must be a spill register, or this is a copy into an allocated one
            if n is not None and n not in regs and d in regs:
                seen.setdefault(n, []).append(r["rom_addr"])
    if not seen:
        return
    recs = alloc_records(wd, func)
    names = pseudo_names(wd, func)
    for n, addrs in sorted(seen.items()):
        held = sorted((x for x, rec in recs.items() if rec[-1] == n), key=lambda x: -recs[x][2])
        who = ", ".join(f"{names.get(x, x)} ({'global' if recs[x][0] == 'G' else 'local'}, priority {recs[x][2]}"
                        + (f", live {recs[x][4]} insns" if recs[x][0] == "G" else "") + ")" for x in held[:4])
        print(f"  the ROM reloads into r{n} ({len(addrs)} aligned reload insn(s), first at {addrs[0]}), but r{n} is not"
              f" one of the draft's spill registers, so the ROM's rotation has {len(regs) + 1}. A register joins the"
              f" list only where some insn's find_reg picks it: there the registers before it hold live values."
              f" In the draft r{n} holds: {who or 'no pseudo'}. Find the ROM insn that needs r{n} as a reload"
              f" register, and the value the draft keeps in r{n} (or in the lower ones) there.")


def cmd_spill(src, func, env):
    """Is the whole difference reload's spill rotation? Greedily shift the rotation (AGBCC_SPILL) before
    each reload choice, from the first differing instruction on, keeping shifts that reduce the diff.
    Each choice tries only the shifts that give it a different register (its X record says which), and
    the choices that serve differing insns go first."""
    base, info = score(src, func, env, full=True)
    wd = info["wd"]
    rel = reload_records(wd, info["obj_name"])
    xs = spill_states(wd, info["obj_name"])
    order = [u for u, _, _ in insn_list(wd, "greg")]
    pos = {u: i for i, u in enumerate(order)}
    regs = sorted({r[2] for r in rel})
    if xs:
        regs = next(iter(xs.values()))["regs"]
    reg_text = ", ".join("r%d" % r for r in regs)
    diff_path = os.path.join(wd, "diff.json")
    if info["counts"].startswith("MATCH"):  # full scores on a match skip report()
        print(f"{func}: MATCH; {len(rel)} reload register choices, spill registers {reg_text}")
        for detail, _ in deleted_reload_sets(wd, info["obj_name"]).values():
            print("  " + detail)
        return 0
    rows = json.load(open(diff_path))
    bad = [pos[r["uid"]] for r in rows if r["tag"] != "=" and r["uid"] in pos]
    first = min(bad, default=0)
    print(f"{func}: {count_text(rows)} differ ({base} by spill's count); {len(rel)} reload register choices,"
          f" spill registers {reg_text}")
    spill_list_gap(wd, info["obj_name"], rows, regs)
    budget = int(os.environ.get("SCOPE_SPILL_MAX", "42"))

    def shifts(k, got):  # [(D, register it gives)], one D per register other than GOT
        x = xs.get(k)
        if not x:
            return [(d, None) for d in range(1, 8)]
        return spill_options(x, got)

    def near(uid):  # the choice serves a differing insn (its own, or one of the few after it)
        p = pos.get(uid)
        return p is not None and any(p <= q <= p + 3 for q in bad)

    cands = [r for r in rel if pos.get(r[1], 1 << 30) >= first - 2]
    cands = [r for r in cands if near(r[1])] + [r for r in cands if not near(r[1])]
    spec, best, tried, accepted, skipped = [], base, 0, [], []
    print(f"  searching up to {budget} compiles (SCOPE_SPILL_MAX=N to change); choices next to differing"
          " insns first, each trying only the shifts that give it another register")
    for k, uid, reg, line, lab in cands:
        if best == 0:
            break
        opts = shifts(k, reg)
        if not opts:
            continue
        if tried + len(opts) > budget:
            skipped.append(k)
            continue
        cand = None
        for d, g in opts:
            tried += 1
            n, _ = score(src, func, dict(env, AGBCC_SPILL=",".join(spec + [f"{k}:{d}"])))
            if n < best and (cand is None or n < cand[0]):
                cand = (n, d, g)
        if cand:
            best = cand[0]
            spec.append(f"{k}:{cand[1]}")
            gives = f" -> r{cand[2]}" if cand[2] is not None else ""
            print(f"  reload {k} (insn {uid}, line {line}, {lab}, got r{reg}{gives}): shift {cand[1]} ->"
                  f" {best} differ")
            accepted.append((k, cand[1]))
    if skipped and best:
        print(f"  over the budget, not tried: choices {', '.join('#%d' % k for k in sorted(skipped)[:12])}"
              + (" ..." if len(skipped) > 12 else ""))
    if accepted:
        erased = deleted_reload_sets(wd, info["obj_name"])
        spans = reload_order(wd, info["obj_name"])
        for k, d in accepted:
            if k - 1 in erased:
                detail, origin = erased[k - 1]
                print("    " + detail)
                # A single rotation fix and a specific preceding movement
                # make a testable prediction. Check motion independently of
                # the rotation, respecting both the budget and caller knobs.
                if (origin is not None and len(accepted) == 1 and not best and tried < budget
                        and not {"AGBCC_NOMOVE", "AGBCC_MOVE", "AGBCC_SPILL"} & env.keys()):
                    _, control = score(src, func, dict(env, AGBCC_NOMOVE=str(origin)))
                    tried += 1
                    print(f"    without a rotation override, AGBCC_NOMOVE={origin} gives {control['counts']}.")
            rotation_hints(src, wd, info["obj_name"], rel, k, d, regs, spans)
    inh = inherit_records(wd, info["obj_name"])
    if inh and best:
        lines = uid_lines(wd)
        near_inh = [r for r in inh if near(r[0])]
        if near_inh:
            print("  inherited reloads next to differing insns (no choice, so they do not move the rotation;"
                  " the ROM may have reloaded afresh here, or inherited where the draft reloads): "
                  + "; ".join(f"insn {u} (line {lines.get(u, '?')}) from insn {f}" for u, _, _, f, _ in near_inh[:6]))
    print(f"  {tried} compiles. " + (f"MATCH with AGBCC_SPILL={','.join(spec)}: the C's shape is right; only"
          " reload's round-robin spill choice differs (last_spill_reg, reload1.c). The ROM made a different"
          " number of reload choices, or had a different spill set, before these points."
          if best == 0 else f"best {best} differing with AGBCC_SPILL={','.join(spec) or '(none)'}:"
          + (f" {len(skipped)} choice(s) were over the budget: raise SCOPE_SPILL_MAX, or `why` their insns"
             if skipped else " the rotation is not the whole story (`why UID` on a differing insn says which"
             " registers its choice could take)")))
    return 0


def probe_no_improvement(tried, regressions):
    """Report negative probes without ruling out interacting compiler decisions."""
    print(f"  {tried} compiles: no single tested cse/gcse/loop decision improves the count.")
    if regressions:
        print("  These probes changed the code but worsened the count; their mechanisms may still interact:")
        for knob, val, counts in regressions[:4]:
            print(f"    {knob}={val}: {counts}")
        if len(regressions) > 4:
            print(f"    ({len(regressions) - 4} more worsening probes)")
    else:
        print("  None of these probes changed the count; interacting decisions are still possible.")
    print("  Next: why (allocation), spill (reload), pre or hoist (placement and interactions).")


def invariant_hoists(trace, fnames):
    """Profitable loop movements, plus a scoped probe for a nested decision.

    A set kept in the inner loop may move in the outer one. Suppressing
    every move also disables a later visit to the inner loop. Older
    compilers lack the loop field, so retain the plain UID in all cases.
    """
    loops, moved = {}, {}
    for m in re.finditer(r"^move fn=(\w+) insn=(\d+) regno=(\d+) threshold=(-?\d+) savings=(\d+) lifetime=(\d+)"
                         r" insn_count=(\d+) moved_once=(\d) already_moved=(\d)([^\n]*)", trace, re.M):
        if m[1] not in fnames:
            continue
        uid, reg, t, sv, life, count, once, done = map(int, m.groups()[1:9])
        site = re.search(r" loop=(\d+)", m[10])
        loop = int(site[1]) if site else None
        loops.setdefault(uid, set()).add(loop)
        needed = count * (2 if once else 1)
        if done or t * sv * life >= needed:
            moved.setdefault(uid, {}).setdefault((None if done else loop), (reg, t, sv, life, needed, done))
    for uid, locations in sorted(moved.items()):
        if len(loops[uid]) > 1:
            for loop, record in locations.items():
                if loop is not None:
                    yield f"{uid}:{loop}", uid, record
        yield str(uid), uid, next(iter(locations.values()))


def cmd_probe(src, func, env):
    """Which cse / gcse / loop decision is the difference? One traced compile lists the decisions: pseudos
    make_regs_eqv makes a class's canonical register (CSE_NOCANON), jumps cse follows into their
    target (CSE_NOFOLLOW), computations gcse's PRE replaces with a copy (AGBCC_NOPRE), induction
    values loop.c strength-reduces or not (AGBCC_NOGIV / AGBCC_GIV), invariants loop.c hoists out
    of a loop (AGBCC_NOMOVE). Then each is
    flipped alone; a flip that matches or lowers the count names the decision (rtlprobe.py's
    canon / follow / pre, inside scope's loop and with its counts)."""
    base, info = score(src, func, env, full=True)
    wd = info["wd"]
    _event("trace")
    tr = subprocess.run([INSTR] + build.cflags_for(src) + ["-g", "u.i", "-o", "/dev/null"], cwd=wd,
                        capture_output=True, text=True,
                        env=dict(os.environ, CSE_DEBUG="1", CSE_PATH="1", AGBCC_PRE_TRACE="1", AGBCC_LOOP_TRACE="1",
                                 **{k: v for k, v in info["env"].items()})).stderr
    tr = function_trace(tr, info["obj_name"])
    heads, copied = set(), {}
    for m in re.finditer(r"eqv new=(\d+) old=(\d+) first=(\d+) newlast=(\d+) newfirst=(\d+) "
                         r"firstlast=(-?\d+) bb=(\d+)\.\.(\d+)", tr):
        new, old, first, nl, nf, fl, b0, b1 = map(int, m.groups())
        if fl >= 0 and (nl > b1 or nf < b0) and nl > fl:
            heads.add(new)
            copied.setdefault(new, old)
    follows = {int(m.group(1)): int(m.group(2))
               for m in re.finditer(r"follow k=(\d+) pass=1 jump=\d+ label=\d+ line=(\d+)", tr)}
    pres = sorted({int(m.group(1)) for m in re.finditer(r"pre k=(\d+) insn=(\d+) expr=\d+", tr)})
    pre_of = {r["k"]: r for r in pre_records(wd, info["obj_name"])}
    fnames = (func, rom_name(src, func))
    givs = {}  # insn uid -> (addr|reg, reduced?) for loop strength reduction in this function
    for m in re.finditer(r"giv fn=(\w+) insn=(\d+) type=(\w+) (?:benefit=-?\d+ lifetime=\d+ )?reduce=(\w+)", tr):
        if m.group(1) in fnames:
            givs[int(m.group(2))] = (m.group(3), m.group(4) in ("1", "combined"))
    hoists = list(invariant_hoists(tr, fnames))
    names = pseudo_names(wd, info["obj_name"])
    lines = uid_lines(wd)
    rtl = open(os.path.join(wd, "u.i.rtl")).read()

    body = {}  # uid -> line of the inline body it came from (the note/i line notes uid_lines skips)
    cur = None
    for blk in re.split(r"\n\n", rtl):
        m = re.search(r'\(note/i \d+ \d+ \d+ \("[^"]*"\) (\d+)\)', blk)
        if m:
            cur = int(m.group(1))
            continue
        if re.search(r'\(note \d+ \d+ \d+ \("[^"]*"\) (\d+)\)', blk):
            cur = None
            continue
        m = re.match(r"\((?:insn|jump_insn|call_insn)(/i)?(?:/\w)* (\d+)", blk)
        if m and m.group(1) and cur:
            body[int(m.group(2))] = cur
    src_lines = open(os.path.join(ROOT, src)).read().split("\n")

    def owner(ln):  # the function whose definition encloses source line LN
        for i in range(min(ln, len(src_lines)) - 1, -1, -1):
            m = re.match(r"(?:static\s+)?(?:inline\s+)?[\w\s\*]+?\b(\w+)\s*\([^;]*$", src_lines[i])
            if m and not src_lines[i].startswith((" ", "\t")):
                return m.group(1)
        return None

    def sets(n):  # C lines of the insns that set pseudo N in the first RTL, with the inline they are in
        us = [int(m.group(1)) for m in re.finditer(r"\n\((?:insn|call_insn)(?:/\w)* (\d+) (?:(?!\n\().)*?"
                                                   rf"\(set \(reg(?:/\w)*:\w+ {n}\)", rtl, re.S)]
        out = []
        for u in us:
            if u in body and owner(body[u]):
                out.append(f"{body[u]} (in {owner(body[u])}, inlined at line {lines.get(u, '?')})")
            elif u in lines:
                out.append(str(lines[u]))
        return list(dict.fromkeys(out))

    def who(n):
        return f"pseudo {n}" + (f" `{names[n]}`" if n in names else "") + (
            f" set at line {', '.join(sets(n))}" if sets(n) else "")
    cands = ([("CSE_NOCANON", str(n), who(n) + (f", made canonical over {who(copied[n])}" if n in copied else ""))
              for n in sorted(heads)]
             + [("CSE_NOFOLLOW", str(k), f"cse follow of the jump at line {ln}") for k, ln in sorted(follows.items())]
             + [("AGBCC_NOPRE", str(k), pre_text(wd, info["obj_name"], pre_of[k]) if k in pre_of
                 else f"PRE replacement {k}") for k in pres]
             + [("AGBCC_NOMOVE", selector, f"loop invariant hoist of {who(r)} (insn {u}, line {lines.get(u, '?')}"
                 + (f" in loop {selector.split(':')[1]}" if ":" in selector else "")
                 + (" already moved)" if done else f", {t} x {sv} x {life} >= {n})"))
                for selector, u, (r, t, sv, life, n, done) in hoists]
             + [("AGBCC_NOGIV" if red else "AGBCC_GIV", str(u),
                 f"loop strength reduction of the {'address' if t == 'addr' else 'value'} computed at line"
                 f" {lines.get(u, '?')} (insn {u}, {'reduced' if red else 'not reduced'})")
                for u, (t, red) in sorted(givs.items())])
    budget = int(env.get("SCOPE_PROBE_MAX") or os.environ.get("SCOPE_PROBE_MAX", "150"))
    print(f"{func}: {info.get('counts') or base} differ; {len(heads)} cse canonical-register choices,"
          f" {len(follows)} cse jump follows, {len(pres)} PRE replacements"
          + f", {len(givs)} loop induction values, {len(hoists)} loop invariant hoists"
          + (f"; trying the first {budget} (SCOPE_PROBE_MAX=N)" if len(cands) > budget else ""))
    g_base = None
    if g_sensitive(src, func) and any(k in UID_KNOBS for k, _, _ in cands[:budget]):
        r = fast_score(src, func, env, plain=False)
        g_base = r[0] if r else base
        print(f"  note: -g changes this function's code ({base} differing without -g, {g_base} with it). The"
              f" {'/'.join(sorted({k for k, _, _ in cands if k in UID_KNOBS}))} candidates name insn uids,"
              " which exist only in the -g compile: they are scored against the -g count and marked"
              " [-g compile]; such a hit says what the -g compile does, not the build.")
    hits = []
    regressions = []
    selected = cands[:budget]
    trials = trial_counts(src, func, env, [(k, v) for k, v, _ in selected])
    for (knob, val, what), (n, counts) in zip(selected, trials):
        if n < (g_base if g_base is not None and knob in UID_KNOBS else base):
            hits.append((n, knob, val, what, counts))
        elif n > (g_base if g_base is not None and knob in UID_KNOBS else base):
            regressions.append((n, knob, val, counts))
    fix = {"CSE_NOCANON": "cse made this value the canonical register of a copy class (it lives longer"
                          " than the value it was copied from), so later tests and uses read it. In C make"
                          " the ROM-side value the longer-lived one (one shared variable, the copy kept"
                          " inside one block, an inline's result tested where it is returned).",
           "CSE_NOFOLLOW": "cse carried what it knew (a constant in a register, an equal value) past"
                           " this jump into its target. In C keep the value from being known there:"
                           " another mode (a `(u8)` narrow constant), or recompute it after the branch.",
           "AGBCC_NOPRE": "gcse found this computation redundant and reused the reaching register (computed"
                          " where it says). The ROM recomputed it: make the occurrences different expressions"
                          " to gcse (another base pointer; an offset Thumb encodes inline vs one loaded from"
                          " the pool, fact 2; a load in another mode, as a u32 copy's zero_extend; type,"
                          " alias set and volatile-free MEM flags don't count, since expr_equiv_p compares"
                          " only code, mode and operands) or read the value from a variable set once. `pre`"
                          " lists every"
                          " PRE decision with its C lines and score.",
           "AGBCC_NOGIV": "loop.c turned this per-iteration computation into its own register stepped"
                          " each pass (strength reduction; often a post-increment address). First check"
                          " the ROM listing: if the ROM also steps it (a post-increment or an add of the"
                          " element size each pass), the gain is an allocation side effect, not the cause."
                          " If the ROM recomputes it from the index: in C index the array where it is used"
                          " (base[i], base + i * size) instead of walking a pointer, keep one loop"
                          " counter, or make the step not a constant multiple of the counter.",
           "AGBCC_GIV": "the ROM steps this value in its own register each pass; the draft recomputes"
                        " it. In C walk a pointer (p++ / p += size) instead of indexing. If the value"
                        " is a running offset (`x -= 5` beside the counter, or `base - offset` with"
                        " `offset += 5`), loop.c scores it benefit 0 and leaves it: write it as a"
                        " multiple of the counter in its own statement, `u32 left = base - index * 5;`;"
                        " the multiply gives the giv a positive benefit, so it is reduced, and an invariant"
                        " base load is hoisted through its pointer, out of cse's reach"
                        " (DamageNumberDisplay_UpdateLeaving; AGBCC_LOOP_TRACE=1 prints each benefit).",
           "AGBCC_NOMOVE": "loop.c hoisted this invariant out of the loop; the ROM sets it inside each"
                           " pass. In C make the set unmovable (scope.py FILE.c hoist shows why each one"
                           " moved): assign the same variable again in a later block of the body, past a"
                           " join label, so cse cannot drop the repeat and loop.c sees it set in two blocks"
                           " (flow deletes the dead store afterwards); or set it after a branch in the body"
                           " when its uses span blocks (maybe_never). Each earlier hoist also lowers the"
                           " threshold by 3, but loop runs twice, so luck rarely holds in both passes."}
    score(src, func, env, full=True)  # leave the workdir's dumps at the unmodified draft
    if not hits:
        probe_no_improvement(min(len(cands), budget), [r[1:] for r in sorted(regressions)])
        return 0
    hits.sort()
    for n, knob, val, what, counts in hits[:8]:
        print(f"  {knob}={val}: {counts}  ({what})")
    seen = []
    for _, knob, *_ in hits[:8]:
        if knob not in seen:
            seen.append(knob)
            print(f"  {knob}: {fix[knob]}")
    print(f"  {min(len(cands), budget)} compiles. A knob is a what-if: confirm the decision with it, then"
          " write C with the same effect.")
    return 0


def why_all_issues(text):
    """Compact mechanism keys from why's own diagnostic sections; full prose stays in why-all.txt."""
    issues = []
    ids = lambda s: [int(n) for n in re.findall(r"(?:^|, )(\d+)\b", s)]
    knob = lambda s: next(iter(re.findall(r"(?:AGBCC_|CSE_)[A-Z_]+=[^\s;()]+", s)), None)
    # Move explanations precede the corresponding why header, so collect them independently.
    for line in text.splitlines():
        missing = re.match(r"  reload inheritance for missing (.*?): pseudo (\d+), consumer (\d+); (.*)", line)
        if missing:
            issues.append((("reload inheritance", int(missing.group(2))),
                           "reload inheritance: missing `" + missing.group(1) + "`; " + missing.group(4),
                           None, int(missing.group(3))))
        m = re.match(r"   `([^`]+)` (.*)", line)
        if m:
            issues.append((('order', norm_insn(m.group(1)), m.group(2)),
                           'order: `' + m.group(1) + '` ' + m.group(2), None, None))
    for part in re.split(r"(?m)(?=^why insn \d+)", text):
        head = re.match(r"why insn (\d+)  line ([^:]+):", part)
        if not head:
            continue
        uid, line = int(head.group(1)), head.group(2)
        found = False
        for section in re.split(r"(?m)(?=^  (?:allocation:|cse pass \d replaced|regmove replaced|reload:))", part):
            inserted = re.search(
                r"^    regmove inserted (.*?) = (.*?) at insn (\d+)(?: \(line [^)]+\))?"
                r" immediately before insn (\d+)\b", section, re.M)
            alloc = re.match(r"  allocation: (\d+)([^\n]*)", section)
            cse = re.match(r"  cse pass (\d) replaced (.*?) by (.*?)\.\n", section)
            regmove = re.match(r"  regmove replaced (.*?) by (.*?)\.\n", section)
            reload = re.match(r"  reload:.*?choice #(\d+)", section)
            inherit = re.match(r"  reload: (\S+) is inherited by find_equiv_reg[^\n]*?: (\d+) \(?(\w*)", section)
            whatif = knob(section)
            if inserted:
                dest, source, copy_uid, operation_uid = inserted.groups()
                key = ('regmove operand copy', int(copy_uid), int(operation_uid))
                title = (f"regmove operand copy: insn {copy_uid} copies {source} into {dest} for"
                         f" two-address insn {operation_uid}; inspect operand order before regmove")
                whatif = None
            elif alloc:
                # find_reg can print a nested explanation for an intervening
                # pseudo first. Replay the outer pair's actual priority change.
                direct = re.search(r"^    what-if: (AGBCC_PRI=\S+)", section, re.M)
                if direct:
                    whatif = direct.group(1)
                pseudo = int(alloc.group(1))
                other = re.search(r"the ROM keeps (\d+)|went to a conflicting pseudo allocated earlier: (\d+)", section)
                pair = tuple(sorted((pseudo, int(other.group(1) or other.group(2))))) if other else (pseudo,)
                takeover = next((s.strip() for s in section.splitlines()
                                 if 'Global allocation later evicted it' in s), None)
                mechanism = ('local eviction' if takeover else
                             'allocation order' if 'to flip the order' in section else
                             'reload eviction' if 'reload then needed' in section else 'allocation')
                lines = [s.strip() for s in section.splitlines()[1:] if s.strip()]
                summary = takeover or next((s for s in lines if 'the ROM keeps ' in s or 'went to a conflicting pseudo' in s), lines[0] if lines else 'see full explanation')
                key = (mechanism, pair)
                title = f"{mechanism}, pseudos {' / '.join(map(str, pair))}: {summary}"
            elif cse:
                old, new = ids(cse.group(2)), ids(cse.group(3))
                key = ('cse' + cse.group(1), tuple(sorted(set(old + new))))
                title = f"cse{cse.group(1)}: {cse.group(2)} -> {cse.group(3)}"
                takeover = re.search(r"    (\d+).* became canonical over", section)
                if takeover:
                    whatif = f"CSE_NOCANON={takeover.group(1)}"
                elif len(new) == 1:
                    whatif = f"CSE_NOCANON={new[0]}"
            elif regmove:
                key = ('regmove', tuple(sorted(set(ids(regmove.group(1)) + ids(regmove.group(2))))))
                title = f"regmove: {regmove.group(1)} -> {regmove.group(2)}"
            elif inherit:
                key = ('reload inheritance', int(inherit.group(2)))
                title = (f"reload inheritance: {inherit.group(1)} still holds the REG_EQUIV constant of"
                         f" {inherit.group(2)} ({inherit.group(3)}); the ROM reloads it afresh")
            elif reload:
                key = ('reload rotation', int(reload.group(1)))
                title = section.splitlines()[0].strip()
            else:
                continue
            issues.append((key, title, whatif, uid))
            found = True
        if not found:
            moved = re.search(r"^  moved: (the ROM has this same instruction[^\n]*?);", part, re.M)
            draft = re.search(r"^  ROM: .*?   draft: (.*?)   \[differs\]$", part, re.M)
            if moved and draft:
                insn = draft[1]
                title = f"order: `{insn}` (draft line {line}): {moved[1]}"
                issues.append((('order', norm_insn(insn), moved[1]), title, None, uid))
                continue
            shape = re.search(r"^  (this is a shape difference[^\n]*|insn \d+ is in no RTL dump[^\n]*)", part, re.M)
            title = shape.group(1) if shape else f"insn {uid}, line {line}: no supported causal summary; see details"
            issues.append((('shape/emission', uid), title, knob(part), uid))
    return issues


def cmd_why_all(src, func, env, rng=None):
    """One summary per mechanism/pseudo pair; complete per-hunk reasoning is an artifact."""
    import contextlib
    import io
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        result = why_all_details(src, func, env, rng)
    details = buf.getvalue()
    wd = workdir(func)
    path = os.path.join(wd, 'why-all.txt')
    open(path, 'w').write(details)
    if result == 0:
        print(details.rstrip())
        return 0
    groups = {}
    for key, title, knob, uid in why_all_issues(details):
        item = groups.setdefault(key, {'mechanism': key[0], 'title': title, 'knob': knob, 'uids': []})
        if uid is not None and uid not in item['uids']:
            item['uids'].append(uid)
        if not item['knob'] and knob:
            item['knob'] = knob
    # Causes first. Then order differences, ranked by how much they can be trusted: an insn whose shape
    # occurs once in the ROM listing moved for certain; a `movs rN, #0` or a stack store that occurs a
    # dozen times may be paired with another copy of itself (Hud_InitMenuGraphics: 29 of the first 41
    # "mechanisms" were such moves), so those are counted, not listed.
    rows = json.load(open(os.path.join(wd, "diff.json"))) if os.path.exists(os.path.join(wd, "diff.json")) else []
    freq = {}
    for r in rows:
        if r.get("rom"):
            freq[norm_insn(r["rom"])] = freq.get(norm_insn(r["rom"]), 0) + 1
    def unique(item):
        m = re.match(r"order: `([^`;]+)", item["title"])
        return bool(m) and freq.get(norm_insn(m.group(1)), 0) <= 1
    merged = {}  # cse substitutions into one register (Hud_InitMenuGraphics: eleven copies replaced by 63) are one cause
    for key in list(groups):
        g = groups[key]
        m = re.match(r"cse(\d): (.*?) -> (.*)", g["title"])
        if g["mechanism"].startswith("cse") and m and g["knob"]:
            first = merged.setdefault((g["mechanism"], g["knob"], m.group(3)), g)
            if first is not g:
                first.setdefault("_from", [re.match(r"cse\d: (.*?) -> ", first["title"]).group(1)]).append(m.group(2))
                first["uids"] += [u for u in g["uids"] if u not in first["uids"]]
                del groups[key]
    for (mech, _, to), g in merged.items():
        if g.get("_from"):
            g["title"] = f"{mech}: {len(g['_from'])} substitutions into {to} (replacing {', '.join(g.pop('_from'))})"
    causes = [g for g in groups.values() if g["mechanism"] != "order"]
    orders = [g for g in groups.values() if g["mechanism"] == "order"]
    sure = [g for g in orders if unique(g)]
    common = [g for g in orders if not unique(g)]
    for g in orders:
        g["unique_insn"] = unique(g)
    groups = {i: g for i, g in enumerate(causes + sure + common)}
    first = details.splitlines()[0] if details else func
    scope_note = [ln for ln in details.splitlines() if re.match(r"\(\d+ of \d+ hunks in", ln)]
    print(first.split('; per hunk:')[0] + f"; {len(groups)} distinct mechanism(s)"
          + (" " + scope_note[0] if scope_note else ""))
    rom_text = " ".join(r.get("rom") or "" for r in rows)
    for ln in class_misplaced(wd, func, rom_text):
        print("  - " + ln)
    for ln in minus_one_copy(rows):
        print("  - " + ln)
    shown = causes + sure
    if len(shown) < 12:
        shown += common[:12 - len(shown)]
    base_n = None
    for item in shown[:12]:
        us = ', '.join(map(str, item['uids']))
        title = item['title']
        print('  - ' + title[:300] + ('...' if len(title) > 300 else '') + (f" [insns {us}]" if us else ''))
        if item['knob']:
            verdict = ""
            k, _, v = item['knob'].partition("=")
            if v and not re.search(r":D\b", v):  # a concrete knob: say what it does (some suggestions do nothing)
                try:
                    if base_n is None:
                        base_n = score(src, func, env)[0]
                    m, inf = score(src, func, dict(env, **{k: f"{env[k]},{v}" if env.get(k) else v}))
                    item["knob_result"] = inf.get("counts", "MATCH") if m else "MATCH"
                    verdict = (f" -> {item['knob_result']}" + (" (better)" if m < base_n else " (worse)" if m > base_n
                               else " (no change: not this decision, or not alone)"))
                except SystemExit as e:
                    verdict = f" -> {str(e.code).splitlines()[0][:80]}"
            print('    what-if: ' + item['knob'] + verdict)
    if not groups:
        # Preserve the actionable no-UID/branch-only diagnosis, rather than inventing a mechanism.
        print('\n'.join(details.splitlines()[1:8]))
    if base_n is not None:
        score(src, func, env, full=True)  # leave the workdir's dumps at the unmodified draft
    json.dump(list(groups.values()), open(os.path.join(wd, 'why-all.json'), 'w'), indent=2)
    rest = [g for g in groups.values() if g not in shown[:12]]
    if rest:
        nc = sum(1 for g in rest if g in common)
        print(f"  ... {len(rest)} more in why-all.json" + (
            f" ({nc} of them order differences of insns that occur several times in the function, such as"
            " `movs rN, #0` or a stack store: the pairing may be with another copy; look at the causes first)"
            if nc else ""))
    for ln in details.splitlines():
        if "later hunks not analyzed" in ln:
            print("  " + ln)
    print(f"  full reasoning: {os.path.relpath(path, ROOT)} (structured summary: why-all.json)")
    return result


def parse_why_range(tok, addr):
    """`why all RANGE`: (kind, lo, hi) for ROM addresses (`0x0819396C-0x08193A00`, or offsets from the
    function's start `+0x40-+0x80`) or C lines (`120-180`); either end may be left open (`0x08193A00-`)."""
    m = re.fullmatch(r"([^-]*)-([^-]*)", tok)
    if not m:
        return None
    ends = m.groups()
    if all(re.fullmatch(r"\d*", e) for e in ends):
        return ("line", int(ends[0] or 0), int(ends[1]) if ends[1] else 1 << 30)
    def a(e, dflt):
        if not e:
            return dflt
        if e.startswith("+"):
            return addr + int(e[1:], 16)
        v = int(e, 16)
        return v if v >= 0x08000000 else v | 0x08000000
    try:
        return ("addr", a(ends[0], 0), a(ends[1], 1 << 32))
    except ValueError:
        return None


def why_all_details(src, func, env, rng=None):
    """why for the first differing insn (with a uid) of each hunk: every hunk in RNG (parse_why_range),
    else the first SCOPE_WHY_MAX (default 24)."""
    # The CSE observer prints every candidate in one execution. All other
    # inputs to cmd_why (RTL, reasons, order, lines) are UID-independent.
    trace_env = dict(env, CSE_WHY_ALL="1", CSE_DEBUG="1", CSE_PATHS="1")
    n, info = score(src, func, trace_env, full=True)
    if n == 0:
        print(f"{func}: MATCH")
        return 0
    rows = json.load(open(os.path.join(info["wd"], "diff.json")))
    picks, last = [], -10
    for i, r in enumerate(rows):
        if r["tag"] == "=":
            continue
        if i - last > 4:  # a new hunk (same rule as the diff view)
            picks.append(None)
        last = i
        if picks[-1] is None and r["uid"] and r["tag"] != "→":  # a branch that only lands elsewhere is no cause
            picks[-1] = r["uid"]
    picks = [u for u in picks if u][:8]
    if not picks:
        rom_only = [r for r in rows if r["tag"] == "-" and r["rom"]]
        if not rom_only:
            print(f"{func}: {count_text(rows)} differ; only branch targets moved, so there is no insn for why."
                  " The plain scope run names both targets; `scope.py FILE.c probe` finds the cse decision")
            return 1
        print(f"{func}: {count_text(rows)} differ; checking ROM-only instructions (no differing draft RTL uid)")
        for r in rom_only[:8]:
            print(f"  {r['rom_addr']} {r['rom']}")
        inherited = missing_inherited_copies(rows, insn_list(info["wd"], "greg"),
                                            insn_list(info["wd"], "lreg"))
        for hit in inherited:
            print(f"  reload inheritance for missing {hit['copy']}: pseudo {hit['pseudo']},"
                  f" consumer {hit['consumer_uid']}; already absent in greg/reload. Reload reused {hit['low']},"
                  f" loaded with {hit['constant']} by insn {hit['load_uid']}, for pseudo {hit['pseudo']}"
                  f" at insn {hit['consumer_uid']}; insn {hit['set_uid']} copied that same constant"
                  f" into {hit['high']}. This is constant reload inheritance, not a missing C operation"
                  " or a cse/PRE replacement. `AGBCC_RTRACE=1` exposes reload's decisions. The C must"
                  " change the value/mode available to inheritance; an extra plain copy is redundant."
                  " For a mask in a narrow field assignment, a literal inside the field expression"
                  " can supply an HImode constant read through an SImode subreg (fact 221).")
        if any(re.match(r"(svc|swi)\b", r["rom"]) for r in rom_only):
            print("  `svc`/`swi` is a BIOS call written inline (the SDK's SystemCall macro: an asm statement);"
                  " agbcc has no C construct that emits it. Not a register or order problem: no knob applies.")
        elif len(inherited) < len(rom_only):
            print("  Find the C that produces them (a missing statement, a different expression shape); a"
                  " draft-only row that is alignment padding follows from the size change. A load or"
                  " computation the draft lacks is often one cse or gcse removed as redundant (PRE, a"
                  " followed jump): probe flips each such decision:")
            cmd_probe(src, func, env)
        return 1
    print(f"{func}: {count_text(rows)} differ; per hunk: moved insns, then why on the first insn left\n")
    wd = info["wd"]
    lines = uid_lines(wd)
    srclines = open(os.path.join(ROOT, src)).read().splitlines()
    at = lambda u: f"insn {u} (line {lines[u]})" if lines.get(u) else f"insn {u}"
    spans = hunk_spans(rows)
    if rng:
        kind, a, b = rng
        def where(i):  # the hunk row's ROM address (a draft-only row: the ROM row before it) and C line
            j = next((k for k in range(i, -1, -1) if rows[k]["rom_addr"]), None)
            ln = rows[i]["line"]
            return (int(rows[j]["rom_addr"], 16) if j is not None else 0,
                    int(ln) if ln and str(ln).isdigit() else None)
        def inside(lo, hi):
            for i in range(lo, hi + 1):
                if rows[i]["tag"] == "=":
                    continue
                ad, ln = where(i)
                if (a <= ad <= b) if kind == "addr" else (ln is not None and a <= ln <= b):
                    return True
            return False
        chosen = [s for s in spans if inside(*s)]
        print(f"({len(chosen)} of {len(spans)} hunks in {'ROM' if kind == 'addr' else 'C lines'}"
              f" {'0x%08X-0x%08X' % (a, b) if kind == 'addr' else f'{a}-{b}'})")
        cap = len(chosen)
    else:
        chosen = spans
        cap = int(env.get("SCOPE_WHY_MAX") or os.environ.get("SCOPE_WHY_MAX", "24"))
    prepared = None
    path = os.path.join(wd, "stderr.txt")
    if (not info.get("g_differs") and not env.get("CSE_WHY") and not os.environ.get("CSE_WHY")
            and os.path.isfile(path)):
        with open(path) as stream:
            batch = stream.read()
        # Older diagnostic compilers ignore CSE_WHY_ALL. Preserve the
        # single-UID path on those and when debug and plain bytes differ.
        if "cse_why insn " in batch:
            prepared = info, batch
    for lo, hi in chosen[:cap]:
        diff = [i for i in range(lo, hi + 1) if rows[i]["tag"] != "="]
        print(f"hunk at ROM {next((rows[i]['rom_addr'] for i in diff if rows[i]['rom_addr']), '?')}:")
        moved = explain_order(wd, rows, lo, hi, at, srclines)
        moves, kept = order_moves(rows, lo, hi)
        placed = {m[0] for m in moves} | {m[1] for m in moves} | {i for pair in kept for i in pair}
        # what is left for the register/shape why: an in-place insn in other registers, or one nothing explains
        regs = [d for r, d in kept if rows[r]["rom"] != rows[d]["draft"] and rows[d]["born"] in PASSES]
        other = [i for i in diff if i not in placed and rows[i]["uid"] and rows[i]["tag"] != "→"]
        u = rows[(regs or other)[0]]["uid"] if regs or other else None
        if u and moved and regs:
            print("  in place but in other registers (this can follow from the moves above):")
        if u:
            cmd_why(src, func, u, env, prepared=prepared)
            trace = os.path.join(wd, "stderr.txt")
            if os.path.exists(trace):
                saved = os.path.join(wd, f"why-all-{u}.stderr.txt")
                open(saved, "w").write(open(trace).read())
                print(f"  saved trace: {os.path.relpath(saved, ROOT)}")
        elif not moved:
            print("  (no insn with an RTL uid here)")
        print()
    if len(chosen) > cap:
        nxt = next((rows[i]["rom_addr"] for i in range(chosen[cap][0], chosen[cap][1] + 1)
                    if rows[i]["tag"] != "=" and rows[i]["rom_addr"]), None)
        print(f"{len(chosen) - cap} later hunks not analyzed (SCOPE_WHY_MAX={cap}); the rest:"
              f" `why all 0x{nxt}-`, or any range `why all 0xLO-0xHI` (ROM), `+0x40-+0x80` (offsets),"
              " `120-180` (C lines)")
    return 1


def regmove_fixes(wd):
    """[(kind, insn, operand)] from the regmove dump's log, in order. kind: 'tie' (fixup_match_1: the output
    of a two-address insn takes its dying input's register), 'rename' (the backward pass renames the input
    to the output back to the insn that set it), 'offset' (fixup_match_2: an add rewritten from an earlier
    add of the same base), 'could' (a tie it considered and did not make)."""
    path = os.path.join(wd, "u.i.regmove")
    if not os.path.exists(path):
        return []
    out, section = [], 0
    for ln in open(path):
        if ln.startswith("Starting backward pass..."):
            section += 1
        elif ln.startswith("Starting forward pass"):
            section = 0
        m = re.match(r"(Fixed|Could fix) operand (?:(\d+) )?of insn (\d+)", ln)
        if not m:
            continue
        if m.group(1) == "Could fix":
            out.append(("could", int(m.group(3)), m.group(2)))
        elif m.group(2) is None:
            out.append(("offset", int(m.group(3)), None))
        else:
            out.append(("rename" if section >= 3 else "tie", int(m.group(3)), m.group(2)))
    return out


def reg_copy_coalesce(wd, uid, gone, new):
    """regmove's optimize_reg_copy_1 (regmove.c) does not log. Find its footprint before regmove: a copy
    `(set NEW GONE)` earlier in insn UID's block (no label, jump or call between) with GONE dying at UID
    and neither register set between. Returns (copy uid, NEW, GONE) or None."""
    path = os.path.join(wd, "u.i.combine")
    if not os.path.exists(path):
        return None
    forms = [(m.group(1), int(m.group(2)), one_line(m.group(0)), m.group(0)) for m in re.finditer(
        r"^\((insn|jump_insn|call_insn|code_label|barrier|note)(?:/\w)* (\d+) .*?(?=^\(|\Z)",
        open(path).read(), re.S | re.M)]
    at = next((i for i, f in enumerate(forms) if f[1] == uid and f[0] == "insn"), None)
    if at is None:
        return None
    reg = lambda n: r"\(reg(?:/\w)*:\w+ %d\)" % n
    for g in gone:
        if not re.search(r"REG_DEAD\s+" + reg(g), forms[at][3]):
            continue
        for kind, u, rtl, _ in reversed(forms[:at]):
            if kind in ("code_label", "jump_insn", "call_insn", "barrier"):
                break
            if kind != "insn":
                continue
            m = re.match(r"\(set \(reg(?:/\w)*:\w+ (\d+)\) \(reg(?:/\w)*:\w+ (\d+)\)\)", rtl)
            if m and int(m.group(2)) == g and int(m.group(1)) in new:
                return u, int(m.group(1)), g
            if re.match(r"\(set " + reg(g), rtl) or any(re.match(r"\(set " + reg(n), rtl) for n in new):
                break
    return None


def byte_constant_operand(insns, uid):
    """(reg, value) when insn UID (in INSNS, [(uid, kind, rtl)] of one pass) is an and/or/xor whose operand
    is a register set elsewhere to a small constant (0..255) and read again after UID: the constant the
    ROM keeps in a register and copies (README fact 54). Else None."""
    rtl = next((r for x, _, r in insns if x == uid), "")
    m = re.search(r"\(set \(reg(?:/\w)*:SI \d+\) \((?:ior|and|xor):SI (.*)\)\)", rtl)
    if not m:
        return None
    later = False
    consts = {}
    for x, _, r in insns:
        c = re.search(r"\(set \(reg(?:/\w)*:\w+ (\d+)\) \(const_int (-?\d+)\)\)", r)
        if c and 0 <= int(c.group(2)) < 256:
            consts[int(c.group(1))] = int(c.group(2))
    ops = regs_of(m.group(1))
    after = [r for x, _, r in insns[[x for x, _, _ in insns].index(uid) + 1:]]
    for reg in ops:
        if reg in consts and any(re.search(r"\(reg(?:/\w)*:\w+ %d\)" % reg, r) for r in after):
            return reg, consts[reg]
    return None


def regmove_inserted_operand_copy(wd, uid):
    """Find a new copy immediately before UID that satisfies its two-address operand.

    This is not a logged dying-input tie. In particular, a later logged tie that
    mentions the same register does not explain this copy.
    """
    before = {u: r for u, _, r in insn_list(wd, "combine")}
    after = {u: r for u, _, r in insn_list(wd, "regmove")}
    reg = r"\(reg(?:/\w)*:(\w+) (\d+)\)"
    binary = r"\(set " + reg + r" \((and|ior|xor|plus|mult):\w+ " + reg + " " + reg + r"\)\)"
    b = re.fullmatch(binary, before.get(uid, ""))
    a = re.fullmatch(binary, after.get(uid, ""))
    if not b or not a or b.group(1, 2, 3) != a.group(1, 2, 3):
        return None
    dest = int(b.group(2))
    old = [int(b.group(5)), int(b.group(7))]
    current = [int(a.group(5)), int(a.group(7))]
    changes = [(x, y) for x, y in zip(old, current) if x != y]
    if len(changes) != 1 or changes[0][1] != dest:
        return None
    source = changes[0][0]
    path = os.path.join(wd, "u.i.regmove")
    with open(path) as stream:
        dump = stream.read()
    forms = [(m.group(1), int(m.group(2)), one_line(m.group(0))) for m in re.finditer(
        r"^\((insn|jump_insn|call_insn|code_label|barrier|note)(?:/\w)* (\d+) .*?(?=^\(|\Z)",
        dump, re.S | re.M)]
    previous = None
    for kind, u, rtl in forms:
        if u == uid:
            break
        if kind != "note":
            previous = kind, u, rtl
    if previous is None or previous[0] != "insn" or previous[1] in before:
        return None
    copy = re.fullmatch(r"\(set " + reg + " " + reg + r"\)", previous[2])
    if copy and int(copy.group(2)) == dest and int(copy.group(4)) == source:
        return previous[1], dest, source
    return None


def regmove_operand_copy_operation(wd, uid):
    """The operation served by a new regmove copy UID, without crossing a boundary."""
    path = os.path.join(wd, "u.i.regmove")
    if not os.path.exists(path):
        return None
    with open(path) as stream:
        forms = [(m.group(1), int(m.group(2))) for m in re.finditer(
            r"^\((insn|jump_insn|call_insn|code_label|barrier|note)(?:/\w)* (\d+)\b",
            stream.read(), re.M)]
    start = next((i for i, (kind, u) in enumerate(forms) if kind == "insn" and u == uid), None)
    if start is None:
        return None
    for kind, operation in forms[start + 1:]:
        if kind == "note":
            continue
        if kind != "insn":
            return None
        inserted = regmove_inserted_operand_copy(wd, operation)
        return operation if inserted and inserted[0] == uid else None
    return None


def regmove_scan_note(wd, kind, uid, op, nm, at):
    """The replay of fixup_match_1's forward scan for the tie regmove made (KIND 'tie') or only considered
    ('could') at insn UID, operand OP: what it reached or what stopped it (tools/scope/regmovescan.py)."""
    import passdump
    import regmovescan
    path = os.path.join(wd, "u.i.combine")
    if not os.path.exists(path):
        return None
    items = passdump.items(open(path).read())
    pat = next((t for k, u, t, _ in items if u == uid and k == "insn"), None)
    ops = regmovescan.operands(pat or "")
    if not ops:
        return None
    dst, ins = ops
    after = regmovescan.operands(next((r for x, _, r in insn_list(wd, "regmove") if x == uid), "") or "")
    if kind == "tie" and after and after[0] != dst:
        src = after[0]
    elif op is not None and str(op).isdigit() and 1 <= int(op) <= len(ins):
        src = ins[int(op) - 1]
    else:
        return None
    res = regmovescan.scan(items, uid, src, dst)
    who = f"regmove's tie of {nm(dst)} (output) to {nm(src)} (dying input) at {at(uid)}"
    made = "was made" if kind == "tie" else "was considered and not made"
    return f"    {who} {made}; " + regmovescan.describe(res, nm, at) + "."


def explain_regmove(wd, uid, gone, new, nm, at):
    """regmove merged one pseudo into another at or before insn UID: name the two-address tie that did it,
    what in the C would have kept the ROM's separate copy, and the knob that forbids the tie."""
    inserted = regmove_inserted_operand_copy(wd, uid)
    if inserted:
        cu, dest, source = inserted
        print(f"    regmove inserted {nm(dest)} = {nm(source)} at {at(cu)} immediately before"
              f" {at(uid)} so the output also supplies its two-address input.")
        print("    This is an inserted operand copy, not a logged dying-input tie; AGBCC_NOTIE"
              " on a later instruction that mentions the same register does not control it."
              " Inspect the operand order before regmove, including cse's ordering of a"
              " known constant, and the C operand modes (README facts 37 and 54).")
        return
    fixes = [f for f in regmove_fixes(wd) if f[0] != "could"]
    pats = {u: r for u, _, r in insn_list(wd, "combine")}
    regs = set(gone) | set(new)
    hit = [f for f in fixes if f[1] == uid] or \
          [f for f in fixes if regs and regs <= set(regs_of(pats.get(f[1], "")))]
    # A shared input alone does not connect two ties. In Spider_UpdateWanderGoal,
    # the mask participates in several independent operations; attributing the
    # first operation's change to a later tie suggested an ineffective NOTIE.
    if not hit:
        copy = reg_copy_coalesce(wd, uid, gone, new)
        if copy:
            cu, d, s = copy
            print(f"    regmove's optimize_reg_copy_1 coalesced the copy {nm(d)} = {nm(s)} at {at(cu)}: {nm(s)}"
                  f" died at {at(uid)} with no label, jump, call or set of either register between, so regmove"
                  f" made the insns between read {nm(d)} and moved {nm(s)}'s death to the copy.")
            bare = lambda r: (re.search(r"\((\w+)\)$", nm(r)) or [None, f"v{r}"])[1]
            print(f"    If the ROM keeps reading {nm(s)} here, its C sets {bare(s)} in place between the copy and"
                  f" this use (`{bare(d)} = {bare(s)}++;` rather than `{bare(d)} = {bare(s)};` then"
                  f" `{bare(s)} + 1`), or uses {bare(s)} again past a branch so it does not die here"
                  " (SpriteOam_QueueProjectedSprites:"
                  " `matrix = tmp++; *count = tmp;`).")
            return
        could = [f for f in regmove_fixes(wd) if f[0] == "could" and f[1] == uid]
        note = regmove_scan_note(wd, "could", uid, could[0][2], nm, at) if could else None
        if note:
            print(note)
            return
        print("    (the regmove log names no tie that touches these registers, and no copy that"
              " optimize_reg_copy could have coalesced was found before this insn)")
        return
    kind, u, op = hit[0]
    # operand by operand, before and after regmove: which pseudo took which one's place
    before = regs_of(next((r for x, _, r in insn_list(wd, "combine") if x == uid), None))
    after = regs_of(next((r for x, _, r in insn_list(wd, "regmove") if x == uid), None))
    swaps = [(x, y) for x, y in zip(before, after) if x != y] if len(before) == len(after) else []
    if swaps:  # the output pseudo (x) now lives in the input's register (y)
        out_r, in_r = swaps[0]
        b, a = nm(out_r), nm(in_r)
    else:
        a = ", ".join(nm(r) for r in new) or "the input"
        b = ", ".join(nm(r) for r in gone) or "the output"
    what = {"tie": f"insn {u} is a two-address Thumb op (its output must equal its operand {op}); the input {a}"
                   f" died there, so regmove (fixup_match_1) put the output {b} in {a}'s register instead of"
                   f" copying an operand into {b} first",
            "rename": f"insn {u} is a two-address Thumb op; its input {a} died there and was set earlier in the"
                      f" same block with nothing in between using {a} or {b}, so regmove renamed {a} to {b} back"
                      " to that set and the copy disappeared",
            "offset": f"regmove (fixup_match_2) rewrote the add at insn {u} relative to an earlier add of the"
                      " same base"}[kind]
    print(f"    {what} [{at(u)}].")
    if kind == "tie":
        note = regmove_scan_note(wd, "tie", u, op, nm, at)
        if note:
            print(note)
    if kind != "offset":
        print(f"    If the ROM keeps a separate copy here, its C differs in one of the things regmove checks:"
              f" {a} is still used after insn {u} (so it does not die there), or {a} or {b} is read between"
              f" {a}'s set and insn {u}, or a label, branch, loop note (a loop's start or end, also a"
              f" do-while(0)'s) or call separates them, or {a} is a constant set in"
              " another block. Levers: use the value again later, compute it in its own statement before an"
              " if, or give the result its own variable that is read before the operation. For a"
              " byte read and masked (`u8` flags), read it into a byte union and narrow the and:"
              " `control.raw = a->flags; first = (u8)(control.raw & bit);` (DisplaySequence_ApplyFrame,"
              " include/engine/video/display_sequence_inline.h; it matched AnimatedTile_TickAlternateAnimation where"
              " `u8 left`/`u8 input` did not). For a u16/u8 field masked by a constant, write the and"
              " on the read itself, `(*field & K)`, not through u32 variables: the constant then sits in"
              " an HImode pseudo read through a subreg, which regmove does not tie, and cse does not move a"
              " known-constant variable to operand 2 (README fact 37; TutorialOtenkoPalette_UpdateReverseFade's"
              " `(*field & 15) | 0xd0` replaced three pins).")
        kept = byte_constant_operand(insn_list(wd, "combine"), u)
        if kept:
            print(f"    The other operand {nm(kept[0])} is the constant {kept[1]}, read again later. When the ROM"
                  " copies it into the result (`adds rX, rK, #0` before the op) and reuses rK, declare it a"
                  f" `u8` local (`u8 one = {kept[1]}; p->flags |= one; ... q->flags |= one;`): a promoted"
                  " variable, so the narrowed byte op reads its SImode register directly and cse leaves it a"
                  " register, while the byte load is a subreg regmove does not tie (README fact 54;"
                  " TutorialOtenkoMarker_TryActivate).")
    # the same tie in other inlined copies of this code: same pattern up to register numbers
    shape = lambda r: re.sub(r"\(reg(/\w)*:(\w+) \d+\)", r"(reg:\2)", r or "")
    rowline = {}
    if os.path.exists(os.path.join(wd, "diff.json")):
        rowline = {r["uid"]: r["line"] for r in json.load(open(os.path.join(wd, "diff.json"))) if r.get("uid")}
    twins = [f[1] for f in fixes if f[0] == kind and f[1] != u and shape(pats.get(f[1])) == shape(pats.get(u))
             and rowline.get(f[1]) is not None and rowline.get(f[1]) == rowline.get(u)]
    us = ",".join(map(str, [u] + twins))
    print(f"    what-if: AGBCC_NOTIE={us} (forbids this tie" + (f", here and in {len(twins)} inlined cop"
          f"{'ies' if len(twins) > 1 else 'y'} of the same code" if twins else "") + "; the copy should come back."
          " What differs after that is a separate cause: ask `why` again with the knob set)")


def move2add_address(lreg, greg, homes, uid):
    """Find a same-base address changed into a relative add during reload.

    Require the earlier physical copy/add and an uninterrupted register history;
    matching immediate differences alone are not evidence of address reuse.
    GREG includes labels/barriers as well as insns (jump2_input's sequence).
    """
    reg = r"\(reg(?:/\w)*:SI (\d+)(?: \w+)?\)"
    plus = re.compile(r"\(set " + reg + r" \(plus:SI " + reg + r" \(const_int (-?\d+)\)\)\)")
    copy = re.compile(r"\(set " + reg + " " + reg + r"\)")
    before = {u: plus.match(r or "") for u, _, r in lreg}
    original = before.get(uid)
    order = {u: i for i, (u, _, _) in enumerate(greg)}
    if not original or uid not in order:
        return None
    end = order[uid]
    changed = plus.match(greg[end][2] or "")
    if not changed:
        return None
    pseudo, base, offset = map(int, original.groups())
    dst, src, delta = map(int, changed.groups())
    hard_base = homes.get(base)
    if dst != src or homes.get(pseudo) != dst or hard_base is None or delta == offset:
        return None
    writes = re.compile(r"\((?:set|clobber) \(reg(?:/\w)*:\w+ (\d+)(?: \w+)?\)")
    implicit_write = re.compile(r"\((?:pre|post)_(?:inc|dec|modify)")
    for i in range(end - 1, -1, -1):
        old_uid, kind, text = greg[i]
        if kind != "insn" or implicit_write.search(text or ""):
            return None
        defined = {int(m) for m in writes.findall(text or "")}
        if hard_base in defined:
            return None
        if dst not in defined:
            # A partial or complex register write cannot be safely interpreted here.
            if re.search(r"\((?:set|clobber) \(subreg", text or ""):
                return None
            continue
        old = before.get(old_uid)
        physical = plus.match(text or "")
        if not old or not physical:
            return None
        old_dst, old_base, old_offset = map(int, old.groups())
        physical_dst, physical_src, physical_offset = map(int, physical.groups())
        if (old_base != base or homes.get(old_dst) != dst or
                (physical_dst, physical_src, physical_offset) != (dst, dst, old_offset) or
                old_offset + delta != offset):
            return None
        for _, prev_kind, prev_text in reversed(greg[:i]):
            if prev_kind != "insn" or implicit_write.search(prev_text or ""):
                return None
            defined = {int(m) for m in writes.findall(prev_text or "")}
            if hard_base in defined:
                return None
            if dst not in defined:
                if re.search(r"\((?:set|clobber) \(subreg", prev_text or ""):
                    return None
                continue
            prior_copy = copy.match(prev_text or "")
            if prior_copy and tuple(map(int, prior_copy.groups())) == (dst, hard_base):
                return dst, hard_base, old_offset, offset, old_uid
            return None
        return None
    return None


def explain_address_move2add(wd, uid, at):
    events = [(u, k, " ".join(r.split())) for u, k, r in jump2_input(wd, "")[2]]
    found = move2add_address(insn_list(wd, "lreg"), events, hard_of(wd), uid)
    if not found:
        return
    dst, base, old, new, previous = found
    operation = f"+ {new - old:#x}" if new >= old else f"- {old - new:#x}"
    print(f"  reload changed the address r{base} + {new:#x} into r{dst} {operation}:"
          f" r{dst} already held r{base} + {old:#x} from {at(previous)}. The pre/post-reload"
          " patterns and intervening register definitions identify same-base address reuse"
          " (reload_cse_move2add, reload1.c), rather than a different field offset. A CODE_LABEL"
          " makes move2add forget that address. A setup written in separate branches can keep"
          " such a label through reload even when jump2 later merges its tails; each setup path"
          " also needs a real join if cse must forget an earlier field address (README fact 130).")


def explain_move2add(wd, uid, row, at):
    """ROM loads a constant where the draft adds to a register: reload's move2add (reload1.c)."""
    md = re.match(r"(?:adds|subs) r(\d+), #(0x[0-9a-f]+|\d+)$", row["draft"] or "")
    mr = re.match(r"(?:ldr r(\d+), =|movs r(\d+), #)", row["rom"] or "")
    if not (md and mr):
        return
    reg = int(md.group(1))
    seq = insn_list(wd, "greg")
    idx = next((i for i, (u, _, _) in enumerate(seq) if u == uid), None)
    if idx is None:
        return
    src = None
    for u, _, r in reversed(seq[:idx]):
        if re.match(r"\(set \(reg:\w+ %d r%d\) \(const_int (-?\d+)" % (reg, reg), r):
            src = (u, int(re.match(r".*?\(const_int (-?\d+)", r).group(1)))
            break
    known = (f" An earlier greg assignment sets r{reg} to {src[1]:#x} at {at(src[0])};"
             " check intervening definitions before treating it as the retained value.") if src else ""
    print(f"  this add/subtract is consistent with reload's move2add (reload_cse_move2add, reload1.c)"
          f" reusing a known constant in r{reg}.{known} The optimization depends on physical-register"
          " contents and allocation, and forgets tracked constants at a CODE_LABEL. A ROM constant"
          " load can reflect different register history or allocation; an intervening label is only"
          " one possible cause. Compare the pre/post-reload instruction and preceding register"
          " definitions before changing source control flow.")


def norm_insn(text):
    """An instruction with its low registers blanked, so the same operation in other registers compares
    equal. High registers (r8, sb, ...) stay: there they name a role (a value kept across a call)."""
    return re.sub(r"\br[0-7]\b", "R", text or "")


def is_copy(text):
    """A register-to-register copy: what register allocation adds or removes, not the C's order."""
    return bool(re.match(r"(mov|movs) (r\d+|sb|sl|fp|ip), (r\d+|sb|sl|fp|ip)$|adds (r\d+), (r\d+), #0$", text or ""))


def hunk_spans(rows):
    """[(lo, hi)] row ranges of the diff's hunks (differing rows at most 4 apart), with up to 4 equal rows of
    context on each side (the same grouping as the diff view)."""
    real = [i for i, r in enumerate(rows) if r["tag"] != "="]
    spans = []
    for i in real:
        if spans and i - spans[-1][1] <= 4:
            spans[-1][1] = i
        else:
            spans.append([i, i])
    return [(max(0, a - 4), min(len(rows) - 1, b + 4)) for a, b in spans]


def order_moves(rows, lo, hi):
    """Instructions of rows[lo..hi] that both sides have, in different places. Compares the two sides with
    registers blanked: what the blanked sequences share in order is in place; a leftover ROM insn with a
    leftover draft twin moved. Returns ([(rom_index, draft_index, anchor)], [(rom_index, draft_index)] in
    place) (indexes into rows), anchor = (row of the nearest in-place insn before the ROM copy, row of the
    nearest one after), either None."""
    rom = [i for i in range(lo, hi + 1) if rows[i]["rom"]]
    dr = [i for i in range(lo, hi + 1) if rows[i]["draft"]]
    sm = difflib.SequenceMatcher(None, [norm_insn(rows[i]["rom"]) for i in rom],
                                 [norm_insn(rows[i]["draft"]) for i in dr], autojunk=False)
    kept = {}  # rom position -> draft position, in place
    for a, b, n in sm.get_matching_blocks():
        for k in range(n):
            kept[a + k] = b + k
    left_d = [j for j in range(len(dr)) if j not in set(kept.values())]
    moves = []
    for a in range(len(rom)):
        if a in kept:
            continue
        key = norm_insn(rows[rom[a]]["rom"])
        if is_copy(rows[rom[a]]["rom"]):
            continue  # a register copy (into a high register, or adds rX, rY, #0) is allocation, not order
        twin = next((j for j in left_d if norm_insn(rows[dr[j]]["draft"]) == key), None)
        if twin is None:
            continue
        left_d.remove(twin)
        before = max((k for k in kept if k < a), default=None)
        after = min((k for k in kept if k > a), default=None)
        moves.append((rom[a], dr[twin], (dr[kept[before]] if before is not None else None,
                                         dr[kept[after]] if after is not None else None)))
    return moves, [(rom[a], dr[b]) for a, b in sorted(kept.items())]


def rtl_origin(wd, uid):
    """The insn whose value UID copies, followed back through plain register/subreg copies in the rtl dump:
    (uid, rtl). For `(set (reg 44) (subreg (reg:HI 43)))` it is the insn that set 43."""
    seq = insn_list(wd, "rtl")
    pos = {u: i for i, (u, _, _) in enumerate(seq)}
    cur = uid
    for _ in range(8):
        if cur not in pos:
            return None
        r = seq[pos[cur]][2]
        m = re.match(r"\(set \(reg(?:/\w)*:\w+ \d+\) \((?:subreg:\w+ )?\(?reg(?:/\w)*:\w+ (\d+)\)", r)
        if not m:
            return cur, r
        src = int(m.group(1))
        prev = next((u for u, _, x in reversed(seq[:pos[cur]])
                     if re.match(r"\(set \(reg(?:/\w)*:\w+ %d\)" % src, x)), None)
        if prev is None:
            return cur, r
        cur = prev
    return cur, seq[pos[cur]][2]


def first_real_use(wd, uid):
    """The first insn after UID that uses UID's destination other than to copy it, following copies:
    (uid, rtl), or None."""
    seq = insn_list(wd, "rtl")
    pos = {u: i for i, (u, _, _) in enumerate(seq)}
    cur = uid
    for _ in range(8):
        if cur not in pos:
            return None
        m = re.match(r"\(set \(reg(?:/\w)*:\w+ (\d+)\)", seq[pos[cur]][2])
        if not m:
            return None
        pat = re.compile(r"\(reg(?:/\w)*:\w+ %s\)" % m.group(1))
        nxt = next(((u, r) for u, _, r in seq[pos[cur] + 1:] if pat.search(r)), None)
        if not nxt:
            return None
        if re.match(r"\(set \(reg(?:/\w)*:\w+ \d+\) \((?:subreg:\w+ )?\(?reg(?:/\w)*:\w+ %s\)" % m.group(1), nxt[1]):
            cur = nxt[0]
            continue
        return nxt
    return None


def removed_narrowing(before, after_uids, gone):
    """Shift pairs removed by combine: (source pseudo, width, left uid, right uid).

    Restrict this to an exact SI left/logical-right pair, both deleted. A surviving
    shift or a different amount can be arithmetic rather than a removed conversion.
    """
    result = []
    for g in gone:
        right = [(u, re.fullmatch(
            r"\(set \(reg(?:/\w)*:SI %d\) \(lshiftrt:SI "
            r"\(reg(?:/\w)*:SI (\d+)\) \(const_int (\d+)\)\)\)" % g, r))
                 for u, _, r in before]
        right = [(u, m) for u, m in right if m]
        if len(right) != 1:
            continue
        ru, rm = right[0]
        shift = int(rm.group(2))
        if ru in after_uids or shift not in (16, 24):
            continue
        left = [(u, re.fullmatch(
            r"\(set \(reg(?:/\w)*:SI %s\) \(ashift:SI "
            r"(?:\(subreg:SI )?\(reg(?:/\w)*:(?:SI|HI|QI) (\d+)\)"
            r"(?: 0\))? \(const_int %d\)\)\)" % (rm.group(1), shift), r))
                for u, _, r in before]
        left = [(u, m) for u, m in left if m]
        if len(left) == 1 and left[0][0] not in after_uids:
            result.append((int(left[0][1].group(1)), 32 - shift, left[0][0], ru))
    return result


def explain_substitution(wd, p, uid, gone, nm, at, func=None):
    """A pass took pseudos out of insn UID: say what each one held (its set in the previous dump) and whether
    the pass folded that set into this insn."""
    prev = PASSES[max(0, PASSES.index(p) - 1)]
    for k in range(PASSES.index(p) - 1, -1, -1):
        if os.path.exists(os.path.join(wd, "u.i." + PASSES[k])):
            prev = PASSES[k]
            break
    before = insn_list(wd, prev)
    after_uids = {u for u, _, _ in insn_list(wd, p)}
    for g in gone:
        st = next(((u, r) for u, _, r in before if re.match(r"\(set \(reg(?:/\w)*:\w+ %d\)" % g, r)), None)
        if not st:
            continue
        folded = st[0] not in after_uids
        what = {"combine": "combine merged it into this insn" if folded else "combine substituted its value here",
                "cse": "cse found the same value already in a register", "cse2": "cse2 found the same value"
                " already in a register", "loop": "loop moved or reduced it", "gcse": "gcse replaced it by an"
                " earlier copy of the same value"}.get(p, f"{p} substituted it")
        print(f"    {nm(g)} was set by {at(st[0])}: {st[1][:90]}; {what}"
              + (" (that insn is gone)." if folded else "."))
    if p == "gcse":
        explain_pre(wd, func, uid)
    narrowed = removed_narrowing(before, after_uids, gone) if p == "combine" else []
    for source, width, left, right in narrowed:
        print(f"    combine removed an unsigned {width}-bit conversion of {nm(source)}:"
              f" the left/right shift pair at {at(left)} and {at(right)} is gone.")
        print("    inspect combine.c nonzero_bits: known-zero upper bits can make this conversion"
              " redundant. The consumer then reads the original pseudo directly; a different"
              " consumer register need not be an allocation error.")
        left_dest = regs_of(next(r for u, _, r in before if u == left))[0]
        print(f"    diagnostic: AGBCC_COMBKEEP={left_dest}"
              " keeps the left-shift definition out of combinations; confirm before changing C.")
    return {source for source, _, _, _ in narrowed}


def explain_pre(wd, func, uid):
    """The PRE decisions insn UID takes part in (replaced, inserted by gcse, or a copy into a reaching register)."""
    recs = pre_records(wd, func)
    shared = []
    for r in recs:
        role = ("was replaced" if uid == r["redundant"] else "is gcse's own computation" if uid in r["inserted"]
                else "copies the value" if uid in (c for c, _ in r["copies"]) else None)
        if role:
            print(f"    insn {uid} {role}: " + pre_text(wd, func, r)
                  + f". AGBCC_NOPRE={r['k']} undoes it; `pre` scores every PRE decision")
            shared.append(r)
    lever = pre_shared_insertion(recs, shared)
    if lever:
        ks = ",".join(str(r["k"]) for r in lever)
        print(f"    PRE replacements {ks} share one insertion: the expression is computed on separate paths"
              " (both arms of an if, or two loops), so it is anticipatable above them and gcse computes it"
              f" once there (what-if: AGBCC_NOPRE={ks}). If the ROM computes it on each path, write one path"
              " through a different base, such as a local pointer to the array (`parts = group->parts;"
              " parts[i].flags`), so the two are different expressions (EffectGroup_Spawn, README fact 50).")


def pre_shared_insertion(recs, shown):
    """The PRE records among RECS that reuse one gcse insertion together with a record in SHOWN (two or
    more paths merged into a single computation); [] when there is no such group."""
    for r in shown:
        if not r["inserted"]:
            continue
        group = [x for x in recs if x["expr"] == r["expr"] and x["inserted"] == r["inserted"]]
        if len({x["redundant"] for x in group}) > 1:
            return group
    return []


def relative_order(wd, u, p):
    """[(pass, u_first)] for each dump where both insns appear, so a pass that reorders them shows."""
    out = []
    for ps in PASSES:
        seq = [x for x, _, _ in insn_list(wd, ps)]
        if u in seq and p in seq:
            out.append((ps, seq.index(u) < seq.index(p)))
    return out


def explain_order(wd, rows, lo, hi, at, srclines):
    """why for a hunk whose insns are the ROM's, in another order: which insns moved, where the ROM has them,
    which pass fixed the draft's order, and for a constant, the C use that put it there. Returns the number
    of moved rows explained."""
    moves, _ = order_moves(rows, lo, hi)
    if not moves:
        return 0
    lines = uid_lines(wd)
    code = lambda ln: srclines[ln - 1].strip() if ln and 0 < ln <= len(srclines) else ""
    # consecutive moved draft rows form one block (an address built in three insns moves as one)
    blocks = []
    for m in sorted(moves, key=lambda m: m[1]):
        if blocks and m[1] - blocks[-1][-1][1] <= 1:
            blocks[-1].append(m)
        else:
            blocks.append([m])
    print(f"  {len(moves)} insn(s) here are the ROM's own, in another place (registers aside):")
    notes = set()
    for blk in blocks:
        d_rows = [rows[m[1]] for m in blk]
        text = "; ".join(r["draft"] for r in d_rows)
        born = [r for r in d_rows if r["uid"] and r["born"] in PASSES]
        lead = min(born, key=lambda r: PASSES.index(r["born"])) if born else None
        bef, aft = blk[0][2][0], blk[-1][2][1]
        anchor = rows[bef] if bef is not None else None
        anchor2 = rows[aft] if aft is not None else None
        where = (f"after `{anchor['draft']}` (line {anchor['line']}" + (f", insn {anchor['uid']})" if anchor["uid"] else ")")
                 if anchor else "at the start")
        if anchor2:
            where += f", before `{anchor2['draft']}` (line {anchor2['line']})"
        print(f"   `{text}` (draft line {d_rows[0]['line'] or '?'}): the ROM has it {where}.")
        if not lead:
            continue
        u = lead["uid"]
        ref = anchor if anchor and anchor["uid"] else anchor2 if anchor2 and anchor2["uid"] else None
        if ref:
            rel = relative_order(wd, u, ref["uid"])
            if rel:
                first_pass, first = rel[0]
                flips = [ps for (ps, f), (_, g) in zip(rel[1:], rel) if f != g]
                if flips:
                    print(f"    {at(u)} and {at(ref['uid'])} change order in {flips[0]}: that pass moved it"
                          + {"combine": " (a merged insn takes the later insn's place)",
                             "loop": " (an invariant hoisted out of a loop)",
                             "gcse": " (a partially redundant expression moved to an earlier block)",
                             "greg": " (reload put a load or copy right before its use)"}.get(flips[0], ""))
                else:
                    print(f"    expansion order: {at(u)} comes {'before' if first else 'after'} {at(ref['uid'])}"
                          f" from {first_pass} on; no pass reorders them.")
                    notes.add("expand")
        # a constant: cse shares one register for every use of it in an extended block, set at the first use
        cse = next((r for x, _, r in insn_list(wd, "cse") if x == u), "")
        c = re.match(r"\(set \(reg(?:/\w)*:\w+ (\d+)\) \(const_int (-?\d+)\)\)", cse)
        if c:
            reg, val = int(c.group(1)), int(c.group(2))
            o = rtl_origin(wd, u)
            users = [(x, lines.get(x)) for x, _, r in insn_list(wd, "cse")
                     if x != u and re.search(r"\(reg(?:/\w)*:\w+ %d\)" % reg, r)]
            first = o[0] if o else u
            use = first_real_use(wd, first)
            print(f"    it is the constant {val}, which cse keeps in one register for all {len(users)} later"
                  f" use(s) (lines {', '.join(str(l) for _, l in users if l) or '?'}). Its set sits where the"
                  f" first use was expanded: {at(first)}: {code(lines.get(first)).rstrip(';')}" +
                  (f"; that first use is {at(use[0])} {use[1][:90]}" if use else ""))
            lo_l = anchor["line"] if anchor else None
            hi_l = anchor2["line"] if anchor2 else None
            span = (f"in line {lo_l}" if lo_l == hi_l or not hi_l else
                    f"after line {lo_l} and before line {hi_l}" if lo_l else f"before line {hi_l}")
            print(f"    so in the ROM's C the first use of {val} is expanded {span}"
                  + "".join(f"\n      {l}: {code(int(l))}" for l in dict.fromkeys(x for x in (lo_l, hi_l) if x and x.isdigit())))
            notes.add("const")
    if "expand" in notes:
        print("  levers: agbcc schedules nothing on Thumb, so expansion order is the C's order. Reorder the"
              " statements, or move the expression into the statement (or inline-call argument) that comes"
              " after the anchor.")
    if "const" in notes:
        print("  constants: the set is placed at the first use. Hidden first uses: a bitfield store's mask (an"
              " s16 :16 store clears with `and 0`), a zero-extension, an inline helper's parameter (bound before"
              " its body, in argument order). Make that use come at the ROM's place, or move the draft's first"
              " use later.")
    return sum(len(b) for b in blocks)


def rtl_constant_value(expr, symbols):
    """Known 32-bit value of a constant RTL expression; None is never evidence of equality."""
    m = re.fullmatch(r"\(const_int (-?\d+)\)", expr)
    if m:
        return int(m.group(1)) & 0xFFFFFFFF
    m = re.fullmatch(r'\(symbol_ref(?:/\w)*:SI \("([^"]+)"\)\)', expr)
    if m:
        return symbols[m.group(1)][0] & 0xFFFFFFFF if m.group(1) in symbols else None
    m = re.fullmatch(r"\(const:SI (.*)\)", expr)
    if m:
        return rtl_constant_value(m.group(1), symbols)
    m = re.match(r"\((plus|minus):SI ", expr)
    if m and expr[m.end():].startswith("("):
        end = _sexp_end(expr, m.end())
        a = rtl_constant_value(expr[m.end():end], symbols)
        rest = expr[end:].strip()
        if rest.startswith("(") and _sexp_end(rest, 0) == len(rest) - 1 and rest.endswith(")"):
            b = rtl_constant_value(rest[:-1], symbols)
            if a is not None and b is not None:
                return (a + b if m.group(1) == "plus" else a - b) & 0xFFFFFFFF
    return None


def pool_load_origin(wd, draft, line):
    """A pre-final SET of the same hard register with a positively equal constant value.
    Keep raw greg notes: one_line() deliberately strips REG_EQUAL/REG_EQUIV.
    Unknown pool symbols/expressions cannot establish an origin.
    """
    m = re.match(r"ldr r(\d+), =(0x[0-9A-Fa-f]+|\d+)$", draft or "")
    if not m:
        return None
    n, value = int(m.group(1)), int(m.group(2), 0) & 0xFFFFFFFF
    lines, symbols = uid_lines(wd), elf_syms()
    path = os.path.join(wd, "u.i.greg")
    text = open(path).read() if os.path.exists(path) else ""
    cands = []
    for m in re.finditer(r"^\(insn(?:/\w)* (\d+) .*?(?=^\(|\Z)", text, re.S | re.M):
        raw = m.group(0)
        st = re.fullmatch(r"\(set \(reg(?:/\w)*:SI %d(?: \w+)?\) (.*)\)" % n, one_line(raw))
        if not st:
            continue
        source = st.group(1)
        known = rtl_constant_value(source, symbols)
        if known is None and re.match(r"\(mem/u:SI \(symbol_ref", source):
            # A pseudo stored to memory carries REG_EQUIV (mem ...) before its constant one: try each note.
            for note in re.finditer(r"REG_EQU(?:IV|AL) ", raw):
                known = rtl_constant_value(" ".join(raw[note.end():_sexp_end(raw, note.end())].split()), symbols)
                if known is not None:
                    break
        if known == value:
            cands.append(int(m.group(1)))
    return min(cands, key=lambda u: abs((lines.get(u) or 0) - (line or 0))) if cands else None


def explain_moved(wd, rows, row, nm, at):
    """A '+' insn whose twin is a '-' nearby: say where the ROM has it and, for the register it writes,
    which instructions read each copy on each side, with how the passes rewrote the draft readers'
    operands (cse folding equal constants into one register is the usual cause)."""
    i = rows.index(row) if row in rows else None
    mv = moved_rows(rows)
    if i is None or i not in mv:
        return
    j = mv[i]
    k = sum(1 for q in rows[min(i, j) + 1:max(i, j)] if q["rom"]) if j > i else -sum(1 for q in rows[j + 1:i] if q["rom"])
    print(f"  moved: the ROM has this same instruction at {rows[j]['rom_addr']}, {abs(k)} ROM insn(s)"
          f" {'later' if k > 0 else 'earlier'}; nothing is missing, only the order differs")
    reg = asm_dest(row["draft"])
    if reg is None:
        return
    seen = set()
    for side, start in (("rom", j), ("draft", i)):
        rd = readers_after(rows, start, side, reg)
        txt = ", ".join(f"{rows[x][side]}" + (f" [{rows[x]['rom_addr']}]" if side == "rom" else f" (insn {rows[x]['uid']})")
                        for x in rd)
        if txt:
            print(f"  {side}: {rname(reg)} set here is read by {txt}")
        else:
            print(f"  {side}: no later read of {rname(reg)} found in the local listing")
        if side == "draft":
            seen.update(rows[x]["uid"] for x in rd if rows[x]["uid"])
    # the draft readers' operands through the passes
    for u in sorted(seen):
        last, steps = None, []
        for p in PASSES:
            path = os.path.join(wd, "u.i." + p)
            if not os.path.exists(path):
                continue
            m = re.search(r"^\((?:insn|jump_insn|call_insn)(?:/\w)* " + str(u) + r" .*?(?=^\(|\Z)", open(path).read(), re.S | re.M)
            regs = regs_of(one_line(m.group(0))) if m else None
            if regs and regs != last:
                steps.append(f"{PASS_NOTE.get(p, p)}: {', '.join(nm(r) for r in regs)}")
                last = regs
        if len(steps) > 1:
            print(f"    {at(u)} operands: " + "  ->  ".join(steps))
    print("  when a reader's value register changes in cse, cse swapped equal values (often two zeros or"
          " one constant in two modes); the ROM's order says which copy each reader should get")


def reload_move_pseudo(wd, uid, reg, order=None, pre=None, hmap=None):
    """For an insn reload made to move a value into or out of high register REG (thumb insns cannot use a
    high register directly), the pseudo allocated to REG that the next insns after UID mention before
    reload. None if there is not exactly one."""
    order = [u for u, _, _ in insn_list(wd, "greg")] if order is None else order
    pre = {u: r for u, _, r in insn_list(wd, "lreg")} if pre is None else pre
    hmap = hard_of(wd) if hmap is None else hmap
    if uid not in order:
        return None
    i = order.index(uid)
    for u in order[i + 1:i + 4] + order[max(i - 3, 0):i][::-1]:
        hits = {x for x in regs_of(pre.get(u)) if x >= 16 and hmap.get(x) == reg}
        if len(hits) == 1:
            return hits.pop()
    return None


def insn_shape(text):
    """An instruction with its registers blanked: `mov sl, r1` and `mov sb, r2` share one shape."""
    return re.sub(r"\b(?:r\d+|sb|sl|fp|ip|sp|lr)\b", "R", text or "").strip()


def pair_rom_only(rows, row):
    """A draft-only row (tag '+') that sits next to a ROM-only row ('-') of the same shape is really one
    insn whose registers differ: the aligner drew it as a delete plus an insert. Returns the row merged
    with that ROM line (tag '~'), or None."""
    if row.get("tag") != "+" or row.get("rom") or not row.get("draft"):
        return None
    try:
        i = rows.index(row)
    except ValueError:
        return None
    for j in (i - 1, i + 1):
        if 0 <= j < len(rows):
            o = rows[j]
            if o.get("tag") == "-" and o.get("rom") and insn_shape(o["rom"]) == insn_shape(row["draft"]):
                return dict(row, rom=o["rom"], rom_addr=o.get("rom_addr"), tag="~")
    return None


def select_why_trace(batch, uid):
    """Reproduce CSE_WHY=UID, including repeated visits, both passes and path events."""
    block = r"^cse_why insn (\d+) .*?^  \(equal cost order:[^\n]*(?:\n|\Z)"
    return re.sub(block, lambda m: m[0] if int(m[1]) == uid else "", batch, flags=re.M | re.S)


def cmd_why(src, func, uid, env, via=None, prepared=None):
    import contextlib
    import io
    if prepared is None:
        env = dict(env, CSE_WHY=str(uid), CSE_DEBUG="1", CSE_PATHS="1")
        mine, addr, info = compile_draft(src, func, env)
        _, _, sizes = inventory()
        rom_code = load_rom(verify=False)[off(addr):off(addr) + sizes[rom_name(src, func)]]
        with contextlib.redirect_stdout(io.StringIO()):
            report(src, func, rom_code, addr, mine, info, 0)
    else:
        info, batch = prepared
        with open(os.path.join(info["wd"], "stderr.txt"), "w") as stream:
            stream.write(select_why_trace(batch, uid))
    wd = info["wd"]
    names = pseudo_names(wd, info["obj_name"])
    lines = uid_lines(wd)
    hard = dispositions(wd)
    srclines = open(os.path.join(ROOT, src)).read().splitlines()

    def nm(r):
        return f"{r} ({names[r]})" if r in names else str(r)

    def at(u):
        ln = lines.get(u)
        return f"insn {u} (line {ln})" if ln else f"insn {u}"

    alloc_diffs = []
    rows = json.load(open(os.path.join(wd, "diff.json")))
    row = via or next((r for r in rows if r["uid"] == uid), None)
    paired = pair_rom_only(rows, row) if row and not via else None
    if paired:
        print(f"  (the listing shows this as an inserted line next to the ROM-only `{paired['rom']}`; the two"
              " differ only in registers, so they are compared as one insn)")
        row = paired
    if row and not via and uid not in {u for u, _, _ in insn_list(wd, "greg")}:
        v = pool_load_origin(wd, row["draft"], lines.get(uid))
        if v:
            print(f"insn {uid} ({row['draft']}) has the same constant value as pre-final insn {v}"
                  f" (nearest matching C line); explaining {v}:")
            return cmd_why(src, func, v, env, dict(row, uid=v), prepared=prepared)
        if re.match(r"ldr r\d+, =", row["draft"] or ""):
            print(f"insn {uid}: constant origin is unknown (no equal-valued pre-final SET found);"
                  " retaining the emitted insn rather than guessing from its register")
    location, code = source_statement(wd, src, uid)
    print(f"why insn {uid}  line {location}: {code}")
    if row:
        twin = register_twin(rows, row)
        rom_text = row["rom"] or (twin["rom"] if twin else None)
        print(f"  ROM: {rom_text or '(none)'}   draft: {row['draft']}   [{'same' if row['tag'] == '=' else 'differs'}]")
        if twin:
            print(f"  (the listing shows them as '-' and '+' because high registers count in its alignment; the"
                  f" ROM's {twin['rom']} at {twin['rom_addr']} is this insn with other registers)")
        rr, dr = reg_nums(rom_text), reg_nums(row["draft"])
        hmap = hard_of(wd)
        pre = next((r for u, _, r in insn_list(wd, "lreg") if u == uid), None)
        commuted = commuted_register_operands(rom_text, row["draft"])
        if commuted:
            print("  only the two commutative inputs exchanged places; the destination is unchanged."
                  " Follow operand order through the passes below; this does not call for swapping"
                  " the values' register allocations.")
        for a, b in ([] if commuted else zip(rr, dr)):
            if a == b:
                continue
            ps = [x for x, word in register_words(pre) if hmap.get(x, x) + word == int(b)]
            alloc_diffs.append((ps[0] if ps else None, int(a), int(b)))
            print(f"  ROM {rname(a)} where the draft has {rname(b)}" + (f" = pseudo {nm(ps[0])}" if ps else ""))
    if row and not via:
        explain_moved(wd, rows, row, nm, at)
    # operand through the passes
    trail, last, changes = [], None, []
    for p in PASSES:
        path = os.path.join(wd, "u.i." + p)
        if not os.path.exists(path):
            continue
        m = re.search(r"^\((?:insn|jump_insn|call_insn)(?:/\w)* " + str(uid) + r" .*?(?=^\(|\Z)", open(path).read(), re.S | re.M)
        rtl = one_line(m.group(0)) if m else None
        regs = regs_of(rtl)
        if rtl and regs != last:
            if last is not None:
                changes.append((p, [r for r in last if r not in regs], [r for r in regs if r not in last],
                                register_permutation(last, regs)))
            trail.append(f"{PASS_NOTE.get(p, p)}: {', '.join(nm(r) for r in regs)}")
            last = regs
    if row:
        explain_address_move2add(wd, uid, at)
    if row and row["tag"] == "→":
        rows_all = json.load(open(os.path.join(wd, "diff.json")))
        if all(r["tag"] in "=→" for r in rows_all):
            print("  same branch, and nothing else differs: this target is the whole difference (a label"
                  " sits before another insn). The plain scope run names both targets (loop head or jump"
                  " threading); `scope.py FILE.c probe` finds the cse decision behind it")
        else:
            print("  same branch; it lands somewhere else because the code between differs (see the other hunks)")
    if not trail:
        print(f"  insn {uid} is in no RTL dump: final emitted it while writing assembly (an output-time"
              " split or branch), so its cause is the insns around it")
    else:
        print("  registers through the passes: " + "  ->  ".join(trail))
    copied_operation = regmove_operand_copy_operation(wd, uid)
    if copied_operation is not None:
        explain_regmove(wd, copied_operation, [], [], nm, at)
        print("  allocation advice omitted for this inserted copy: establish which operand the"
              " two-address operation needs to copy first.")
        alloc_diffs = []
    if row and trail and trail[0].startswith("greg"):  # born in reload
        explain_slot_reload(wd, info["obj_name"], uid, rows, row, nm, at)
    if row and row["rom"] and row["draft"] and row["rom"].split()[0] != row["draft"].split()[0]:
        print(f"  this is a shape difference ({row['rom'].split()[0]} vs {row['draft'].split()[0]}), not a"
              " register choice: compare the RTL (`scope.py insn UID`) with what the ROM implies")
        explain_move2add(wd, uid, row, at)
    if trail and trail[0].startswith("gcse"):  # born in gcse: one of PRE's own computations or copies
        print("  gcse created this insn:")
        explain_pre(wd, info["obj_name"], uid)
    trace = parse_trace(open(os.path.join(wd, "stderr.txt")).read(), info["obj_name"])
    narrowed_sources = set()
    for p, gone, new, permuted in changes:
        if permuted:
            print(f"  {p} reordered the register operands; no pseudo was replaced.")
            if p in ("cse", "cse2"):
                print("    fold_rtx (cse.c) puts a known constant second in a commutative operation,"
                      " even when the operand is a register holding that constant. Check its earlier"
                      " definition; a source expression that becomes constant only after CSE can"
                      " preserve the other order. This is separate from class-head selection.")
            continue
        if p not in ("cse", "cse2") or not new:
            if p == "regmove":
                print(f"  regmove replaced {', '.join(nm(r) for r in gone)} by {', '.join(nm(r) for r in new)}.")
                explain_regmove(wd, uid, gone, new, nm, at)
            elif p not in ("greg", "lreg"):
                print(f"  {p} replaced {', '.join(nm(r) for r in gone)} by {', '.join(nm(r) for r in new) or 'nothing'}.")
                narrowed_sources.update(explain_substitution(wd, p, uid, gone, nm, at, info["obj_name"]))
            continue
        n = 1 if p == "cse" else 2
        t = trace.get(n, {"why": [], "eqv": []})
        print(f"  cse pass {n} replaced {', '.join(nm(r) for r in gone)} by {', '.join(nm(r) for r in new)}.")
        if t["why"]:
            b = t["why"][0]
            cls = []
            for r in b["rows"]:
                if r["kind"] != "class":
                    cls.append(f"{r['kind']} {r['exp']}")
                    continue
                mreg = re.match(r"\(reg(?:/[a-z]+)*:\w+ (\d+)\)$", r["exp"])
                if mreg:
                    g = int(mreg.group(1))
                    cls.append(nm(g) + (f"->{r['canon']}" if r["canon"] and r["canon"] != g else ""))
                else:
                    cls.append(r["exp"][:40])
            print(f"    values equal to the source here, cheapest first ({len(t['why'])} looks; first shown):")
            print("      " + " | ".join(cls))
            paths = t.get("paths", {})
            for w in t["why"][:5]:
                mc = re.search(r"block cuid (\d+)\.\.(\d+)", w["head"])
                pth = paths.get((int(mc.group(1)), int(mc.group(2)))) if mc else None
                if pth:
                    br = " ".join(f"{b}({lines.get(int(b[:-1]), '?')})" for b in pth[2]) or "none"
                    print(f"      look in the extended block from {at(pth[0])}, path {br}")
            print("      (path: branch uid + T taken / N not taken / A skipped around, with its C line; the first"
                  " look that substitutes wins, since it rewrites the insn)")
        first_look = t["why"][0]["seq"] if t["why"] else 1 << 30
        shown = 0
        for target in new:
            for g in gone:
                # the takeover: g's class merged with target's and target won the head (make_regs_eqv)
                evs = [e for e in t["eqv"] if e["head"] == target and g in (e["first"], e["old"])
                       and e["seq"] < first_look]
                if not evs:
                    continue
                e = evs[-1]
                print(f"    {nm(target)} became canonical over {nm(g)} at {at(e['at'])}: its last use,"
                      f" {at(e['newlastuid'])}, is later than {nm(g)}'s last use, {at(e['firstlastuid'])}."
                      " make_regs_eqv (cse.c) keeps the register that lives longest as the class head.")
                print(f"    lever: use {nm(g)} after line {lines.get(e['newlastuid'], '?')}, or stop using"
                      f" {nm(target)} after line {lines.get(e['firstlastuid'], '?')}, or keep the two values"
                      f" from being known equal at line {lines.get(e['at'], '?')}")
                shown += 1
        if not shown:
            print("    no class-head takeover found for these registers; see the raw trace")
    for ps, want, got in alloc_diffs:
        if ps in narrowed_sources:
            print(f"  allocation advice omitted for {nm(ps)}: combine removed the conversion result"
                  " the ROM may read here; establish that shape decision first.")
            continue
        # even when cse put this pseudo here, its register is allocation's choice: explain both
        if ps is None and got >= 8:
            ps = reload_move_pseudo(wd, uid, got)
            if ps is not None:
                print(f"  this is reload's move into {rname(got)}, the register global alloc gave {nm(ps)}:")
        if ps is not None:
            print(f"  allocation: {nm(ps)}")
            explain_alloc(wd, info["obj_name"], ps, want, got, nm, at)
            continue
        rel = reload_records(wd, info["obj_name"])
        order = [u for u, _, _ in insn_list(wd, "greg")]
        nxt = order[order.index(uid):][:4] if uid in order else []
        i = next((j for j, r in enumerate(rows) if row and r["uid"] == row["uid"]
                  and r.get("rom_addr") == row.get("rom_addr")), None)
        if i is None and row:  # a redirected row (a final-pass pool load explained via its origin)
            i = next((j for j, r in enumerate(rows) if r.get("rom_addr") == row.get("rom_addr")), None)
        if i is not None:  # an insn split after reload (mach) serves the next insns in the listing
            nxt += [r["uid"] for r in rows[i + 1:i + 4] if r["uid"]]
        rec = next((r for u in nxt for r in rel if r[1] == u and r[2] == got), None)
        if rec:
            k, u, reg, line, lab = rec
            served = "" if u == uid else f" for {at(u)}"
            d, short, detail = explain_spill(wd, info["obj_name"], k, want, got, nm, at)
            print(f"  reload: {rname(got)} is reload register choice #{k}{served} (value {lab})" + (short or
                  f". Reload hands out spill registers round-robin (last_spill_reg, reload1.c), so the ROM's"
                  f" {rname(want)} means a different rotation state here, or a different spill set."))
            if short:
                print("    reload hands out spill registers round-robin (last_spill_reg, reload1.c)")
            for ln in detail:
                print(ln)
            if d:
                print(f"    what-if: AGBCC_SPILL={k}:{d}")
            elif not spill_states(wd, info["obj_name"]):
                print(f"    what-if: AGBCC_SPILL={k}:D shifts the rotation before this choice;"
                      f" `scope.py FILE.c spill` searches all of them")
        else:
            inh = next((r for u in nxt for r in inherit_records(wd, info["obj_name"]) if r[0] == u), None)
            if inh:
                u, ps, si, f, kind = inh
                print(f"  reload: {rname(got)} for {at(u)} is inherited: reload reused the register that still"
                      f" held {nm(ps)} from the reload at {at(f)}, so no choice was made. The ROM's"
                      f" {rname(want)} means the ROM reloaded it afresh, or inherited from a reload that"
                      " took another register; a store, call or other reload between the two insns that"
                      " clobbers the register stops inheritance")
            else:
                eq = equiv_constant_inherit(insn_list(wd, "greg"), insn_list(wd, "lreg"), uid, got)
                if eq:
                    ps, c, lu, su = eq
                    print(f"  reload: {rname(got)} is inherited by find_equiv_reg (reload.c): {nm(ps)} is set"
                          f" once to {c} ({at(su)}), so it has a REG_EQUIV constant and reload replaces this use"
                          f" by {c}; {at(lu)} already loaded {c} into {rname(got)}, so reload copies nothing."
                          f" The ROM's {rname(want)} means it reloaded the value afresh: no constant equivalence"
                          " for that use, or one made in another mode (find_equiv_reg rejects a copy whose mode"
                          " differs, as with a 16-bit literal that cse shares as one HImode register; fact 43)")
                else:
                    print(f"  {rname(got)} is not a pseudo before allocation and no reload record names it here")
    print(f"  raw traces: {os.path.relpath(wd, ROOT)}/stderr.txt")
    return 0



def cmd_fastcheck(n):
    """Both of scope's object paths (the fork server, and the one-shot compile placed in Python) must give
    the bytes ld and objcopy give: check N units (drafts first)."""
    import random
    from source_layout import is_upstream, source_paths

    srcs = [p for p in source_paths() if not is_upstream(p)]
    drafts = [p for p in srcs if "#ifdef NONMATCHING" in open(p).read()]
    random.seed(1)
    pick = random.sample(drafts, min(n, len(drafts)))
    pick += random.sample([p for p in srcs if p not in drafts], min(max(0, n - len(pick)), len(srcs)))
    same = diff = skip = 0
    t_fast = t_full = 0.0
    for p in pick[:n]:
        src = os.path.relpath(p, ROOT)
        func = nonmatching_func(src) or next(iter(re.findall(r"^\w[^\n;=(]*\b(\w+)\s*\([^;{]*\)\s*\{",
                                                         open(p).read(), re.M)), None)
        if not func or rom_name(src, func) not in inventory()[1]:
            skip += 1
            continue
        try:
            os.environ["SCOPE_LINK"] = "1"  # the reference: ld, objcopy and objdump
            ref = compile_draft(src, func, {})[0]
            del os.environ["SCOPE_LINK"]
            t0 = time.perf_counter()
            mine = compile_draft(src, func, {})[0]
            t_full += time.perf_counter() - t0
        except SystemExit:
            os.environ.pop("SCOPE_LINK", None)
            skip += 1
            continue
        if mine != ref:
            diff += 1
            print(f"  FULL PATH DIFFERS FROM ld: {src} {func}")
            continue
        t0 = time.perf_counter()
        r = fast_compile(src, func, {})
        t_fast += time.perf_counter() - t0
        if r is None:
            skip += 1
            print(f"  not served: {src} {func}")
        elif r[0] == mine:
            same += 1
        else:
            diff += 1
            print(f"  DIFFERENT: {src} {func}")
    k = max(1, same + diff)
    print(f"{same} same, {diff} different, {skip} skipped; after the reference compile:"
          f" fast {t_fast / k * 1000:.0f} ms, full {t_full / k * 1000:.0f} ms per unit")
    return 1 if diff else 0


def code_status():
    """({name: 'matched' | 'draft' | 'undrafted'}, {name: source file}) from the source tree."""
    import progress
    from pathlib import Path
    funcs, _ = progress.load_functions()
    known = {n: n for n, _ in funcs}
    known.update({f"sub_{a:08X}": n for n, a in funcs})
    status = {n: "undrafted" for n, _ in funcs}
    files = {}
    # per-file parse results, reused while the file's mtime and size stay the same (9932 files: 1.6 s
    # to parse, 50 ms to stat)
    path = os.path.join(CACHE, "code_status.pickle")
    try:
        with open(path, "rb") as f:
            old = pickle.load(f)
    except (OSError, EOFError, pickle.UnpicklingError):
        old = {}
    new = {}
    for p in sorted(Path(ROOT, "src").rglob("*.c")):
        rel = str(p.relative_to(ROOT))
        st = p.stat()
        stamp = (st.st_mtime_ns, st.st_size)
        if old.get(rel, (None,))[0] == stamp:
            new[rel] = old[rel]
        else:
            new[rel] = (stamp, progress.c_functions(p, with_asm=False),
                        [n for n, _ in progress.nonmatching_functions(p)])
        _, exact, drafts = new[rel]
        for n in exact:
            if n in known:
                status[known[n]] = "matched"
                files[known[n]] = rel
        for n in drafts:
            if n in known and status[known[n]] != "matched":
                status[known[n]] = "draft"
                files[known[n]] = rel
    if new != old:
        os.makedirs(CACHE, exist_ok=True)
        write_cache(path, new)
    return status, files


def resolve_target(target, funcs):
    """A function name from a name, an address, or a sub_XXXXXXXX label renamed since."""
    m = re.fullmatch(r"(?:sub_|0x)?(0?8[0-9A-Fa-f]{6})", target)
    if m and target not in dict(funcs):
        a = int(m.group(1), 16)
        return next((n for n, x in funcs if x == a), target)
    return target


def cmd_rom(target):
    """FUNC's ROM listing (no draft needed): calls and literal words named from the ROM ELF."""
    import progress
    funcs, sizes = progress.load_functions()
    target = resolve_target(target, funcs)
    addr = dict(funcs).get(target)
    if addr is None:
        sys.exit(f"{target}: not in the function inventory")
    code = rom_bytes()[off(addr):off(addr) + sizes[target]]
    arm = is_arm(target, addr)
    data = rom_data(target, addr, code, arm)
    names = {a & ~1: n for n, a in funcs}
    for n, (v, _) in elf_syms().items():
        if not n.startswith(("_", "$")) and not n.endswith("__addr"):
            names.setdefault(v & ~1, n)
    status, files = code_status()
    print(f"{target} @ {addr:08X}, {len(code)} bytes, {status.get(target, '?')}"
          + (f" ({files[target]})" if target in files else "") + (", ARM" if arm else ""))
    if arm:
        print("  (ARM code. Use dump, why UID or preorder for ARM diagnostics and tools/check.py for stock validation.)")
    for o, n, text, _, tgt in decode(code, addr, data, arm):
        note = ""
        m = re.match(r"(bl|blx|b) #0x([0-9a-f]+)$", text)
        if m and int(m.group(2), 16) & ~1 in names:
            text = f"{m.group(1)} " + names[int(m.group(2), 16) & ~1]
        m = re.match(r"(ldr \w+, =)0x([0-9A-Fa-f]+)$", text)
        if m and int(m.group(2), 16) & ~1 in names:
            note = names[int(m.group(2), 16) & ~1]
        m = re.match(r"\.word 0x([0-9A-F]+)$", text)
        if m and int(m.group(1), 16) & ~1 in names:
            note = names[int(m.group(1), 16) & ~1]
        print(f"  {o:4X}  {text:36}" + (f"@ {note}" if note else ""))
    return 0


def rom_refs(name, funcs, sizes, names):
    """What FUNC's ROM refers to, as a Counter: ("call", callee) per bl, ("const", value) per literal-pool
    word and per immediate of a mov/cmp/add/sub (offsets, counts and masks a twin's C may have wrong)."""
    import collections
    addr = dict(funcs)[name]
    code = rom_bytes()[off(addr):off(addr) + sizes[name]]
    out = collections.Counter()
    for _, _, text, _, _ in decode(code, addr, rom_data(name, addr, code)):
        m = re.match(r"bl #0x([0-9a-f]+)$", text)
        if m:
            t = int(m.group(1), 16) & ~1
            out[("call", names.get(t, f"0x{t:08X}"))] += 1
            continue
        m = re.match(r"\.word 0x([0-9A-F]+)$", text)
        if m:
            v = int(m.group(1), 16)
            label = names.get(v & ~1)
            out[("const", (label + ("|1" if v & 1 else "")) if label else f"0x{v:X}")] += 1
            continue
        m = re.match(r"(?:movs|cmp|adds|subs) \w+, (?:\w+, )?#(0x[0-9a-f]+|\d+)$", text)
        if m:
            out[("const", f"#0x{int(m.group(1), 0):X}")] += 1
    return out


def twin_differences(twin, name, funcs, sizes):
    """Lines saying which calls and constants FUNC's ROM has that its twin's has not, and the reverse."""
    names = {a & ~1: n for n, a in funcs}
    a, b = rom_refs(name, funcs, sizes, names), rom_refs(twin, funcs, sizes, names)
    lines = []
    for kind in ("call", "const"):
        mine = sorted(f"{v}" + (f" x{n}" if n > 1 else "") for (k, v), n in (a - b).items() if k == kind)
        theirs = sorted(f"{v}" + (f" x{n}" if n > 1 else "") for (k, v), n in (b - a).items() if k == kind)
        if mine or theirs:
            lines.append(f"{kind}s only in {name}: {', '.join(mine[:12]) or '-'}; only in {twin}: "
                         f"{', '.join(theirs[:12]) or '-'}")
    return lines


def cmd_fields(offs, want):
    import glob
    import structure
    heads = sorted(glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True))

    def compile_c(text):
        r = subprocess.run(build.CPP + ["-nostdinc", "-undef"] + build.DEFINES + ["-I", "include", "-"],
                           input=text, capture_output=True, text=True, cwd=ROOT)
        if r.returncode:
            return None
        a = subprocess.run([build.AGBCC] + build.CFLAGS + ["-o", "-"], input=r.stdout, capture_output=True,
                           text=True, cwd=ROOT)
        return a.stdout if a.returncode == 0 and "error" not in a.stderr else None
    lay = cached("struct_layouts", heads, lambda: structure.layouts(ROOT, compile_c))
    return structure.fields(offs, lay, want)


def like_index():
    import structure
    import progress
    funcs, sizes = progress.load_functions()
    elf = os.path.join(ROOT, "build", "boktai3.elf")
    return cached("like_index", [elf, os.path.join(ROOT, "symbols", "functions.csv"),
                                  os.path.join(ROOT, "symbols", "progress_functions.csv")],
                  lambda: structure.build_index(funcs, sizes, rom_bytes(), decode, rom_pool_ranges))


def like_tables():
    import structure
    elf = os.path.join(ROOT, "build", "boktai3.elf")
    return cached("like_tables", [elf, os.path.join(ROOT, "symbols", "functions.csv"),
                                  os.path.join(ROOT, "symbols", "progress_functions.csv")],
                  lambda: structure.tables(like_index()))


def work_paths(name):
    d = os.path.join(WORK, "work")
    return os.path.join(d, name + ".c"), os.path.join(d, name + ".base.c")


def refresh_workspace(draft):
    """A unit workspace draft whose unit changed since `new` (a neighbour landed): three-way merge the
    unit's changes into the draft and move the base forward, so the draft compiles against today's unit."""
    import land
    if not draft.startswith(os.path.relpath(os.path.join(WORK, "work"), ROOT) + os.sep) or not draft.endswith(".c"):
        return
    name = os.path.basename(draft)[:-2]
    path, base = work_paths(name)
    if not (os.path.exists(path) and os.path.exists(base)):
        return
    import progress
    addr = dict(progress.load_functions()[0]).get(name)
    if addr is None:
        return
    kind, unit, _ = land.where(ROOT, name, addr)
    if kind != "unit":
        return
    if not unit or not unit.endswith(".c") or not os.path.exists(os.path.join(ROOT, unit)):
        return
    cur, old = open(os.path.join(ROOT, unit)).read(), open(base).read()
    if cur == old:
        return
    merged = land.merge(cur, old, open(path).read())
    if merged is None:
        print(f"{name}: {unit} changed since the workspace was made and the merge conflicts;"
              f" resolve by hand (base: {os.path.relpath(base, ROOT)})")
        return
    open(path, "w").write(merged)
    open(base, "w").write(cur)
    print(f"{name}: {unit} changed since the workspace was made; merged its changes into the draft")


def ghidra_c(addr):
    """Ghidra's pseudo-C for ADDR from the export at gen/ghidra/decomp.c (tools/ghidra/README.md), or None."""
    path = os.path.join(ROOT, "gen", "ghidra", "decomp.c")
    if not os.path.exists(path):
        return None
    out, take = [], False
    for ln in open(path, encoding="utf-8", errors="replace"):
        if ln.startswith("// ===== "):
            if take:
                break
            take = ln.startswith(f"// ===== {addr:08X} ")
        elif take:
            out.append(ln)
    return "".join(out) or None


SP_SLOT = re.compile(r"\[sp(?:, #(0x[0-9a-fA-F]+|\d+))?\]")


def physical_frame_slot_pairs(rows):
    """ROM slot -> draft slot only when the complete listings agree at each physical offset
    except for a bijective permutation of SP displacements. Ignore heuristic row alignment."""
    rom, draft = {}, {}
    for row in rows:
        for side, address, listing in (("rom", "rom_addr", rom), ("draft", "draft_off", draft)):
            text, at = row.get(side), row.get(address)
            if text is None:
                if at is not None:
                    return None
                continue
            if at is None:
                return None
            try:
                at = int(at, 16) if side == "rom" else int(at)
            except (TypeError, ValueError):
                return None
            if at in listing:
                return None
            listing[at] = text
    if not rom or not draft:
        return None
    start = min(rom)
    rom = {at - start: text for at, text in rom.items()}
    if rom.keys() != draft.keys():
        return None
    pair, reverse = {}, {}
    for at, a in rom.items():
        b = draft[at]
        if SP_SLOT.sub("[sp]", a) != SP_SLOT.sub("[sp]", b):
            return None
        for x, y in zip(SP_SLOT.finditer(a), SP_SLOT.finditer(b)):
            x, y = int(x.group(1) or "0", 0), int(y.group(1) or "0", 0)
            if (x in pair and pair[x] != y) or (y in reverse and reverse[y] != x):
                return None
            pair[x], reverse[y] = y, x
    return pair


def explain_slot_reload(wd, func, uid, rows, row, nm, at):
    """A reload insn that loads a spilled pseudo from its stack slot: name the pseudo, and follow its
    equivalence notes through the passes. A spilled pseudo with a REG_EQUIV to a frame address is
    recomputed where it is needed (`mov rN, sp` / `add rN, sp, #K`); without one reload reads the slot."""
    path = os.path.join(wd, "u.i.greg")
    text = open(path).read() if os.path.exists(path) else ""
    m = re.search(r"^\(insn(?:/\w)* %d .*?(?=^\(|\Z)" % uid, text, re.S | re.M)
    load = m and re.search(r"\(set \(reg:SI \d+ \w+\)\s+\(mem:SI \((?:plus:SI \(reg:SI 13 sp\)\s+"
                           r"\(const_int (\d+)\)|reg:SI 13 sp)\)", m.group(0))
    if not load:
        return
    offset = int(load.group(1) or 0)
    slot = frame_slots(wd, func).get(offset)
    if not slot:
        return
    pseudo = slot[0]
    print(f"  reload: {at(uid)} reloads pseudo {nm(pseudo)} from its stack slot sp+{offset}: the pseudo got no"
          " hard register, and reload reads the slot because the pseudo has no REG_EQUIV at allocation")
    trail, sets_at_lreg, kept = [], 0, None
    for p in PASSES[:PASSES.index("greg")]:
        dump = os.path.join(wd, "u.i." + p)
        if not os.path.exists(dump):
            continue
        sets, notes = 0, []
        for blk in re.split(r"\n(?=\()", open(dump).read()):
            if re.match(r"\((?:insn|call_insn|jump_insn)(?:/\w)* \d+ ", blk) and \
                    re.search(r"\(set \(reg(?:/\w)*:\w+ %d\)" % pseudo, blk):
                sets += 1
                flat = " ".join(blk.split())
                notes += [f"{k} {v}" for k, v in re.findall(r"expr_list:(REG_EQU(?:AL|IV)) (\((?:[^()]|\([^()]*\))*\))", flat)]
        if sets:
            state = ", ".join(sorted(set(notes))) or "no equivalence note"
            if not trail or trail[-1][1] != state:
                trail.append((p, state))
            if notes:
                kept = p
        if p == "lreg":
            sets_at_lreg = sets
    if trail:
        print("    its sets through the passes: " + "  ->  ".join(f"{p}: {s}" for p, s in trail))
    if kept and trail[-1][1] == "no equivalence note":
        lost = trail[-1][0]
        print(f"    {lost} dropped the equivalence note"
              + (" (combine's distribute_notes drops a note when it merges the insn that carried it)"
                 if lost == "combine" else ""))
    if sets_at_lreg > 1:
        print(f"    {sets_at_lreg} sets at local-alloc: update_equiv_regs (local-alloc.c) records REG_EQUIV only"
              " for a pseudo set once")
    i = rows.index(row) if row in rows else None
    near = [r["rom"] for r in (rows[max(0, i - 2):i + 3] if i is not None else []) if r.get("rom")]
    if any(re.match(r"(?:mov r\d+, sp|add r\d+, sp, #)", r) for r in near):
        print("    the ROM recomputes a stack address here instead: that is reload's code for a spilled pseudo"
              " whose REG_EQUIV is a frame address. Lever: keep the value's note alive to local-alloc, e.g."
              " a separate pointer for another use, so combine can't merge the set that carries it")


def frame_slots(wd, func):
    """draft sp offset -> (pseudo, bytes, order given out, spilled-from register) from scope's agbcc
    S lines (reload's stack slots; order -1 for a parameter passed on the stack)."""
    func = dump_func(wd, func)
    out = {}
    path = os.path.join(wd, "names.txt")
    for ln in open(path) if os.path.exists(path) else []:
        p = ln.split()
        if len(p) == 7 and p[0] == "S" and p[1] == func:
            out.setdefault(int(p[3]), (int(p[2]), int(p[4]), int(p[5]), int(p[6])))
    return out


def rom_constant_slots(rows):
    """ROM stack slots that hold a literal-pool constant: {sp offset: (value, store address, [load
    addresses])} for each slot stored once, by the insn right after an `ldr rN, =C` of the same register,
    and only read after that. Reload gives a constant such a slot only when its pseudo has no
    equivalence; with one (REG_EQUIV) it reloads the constant at each use instead."""
    rom = [r for r in rows if r["rom"]]
    stores, loads = {}, {}
    for k, r in enumerate(rom):
        m = re.match(r"(str|ldr) (\w+), " + SP_SLOT.pattern + "$", r["rom"])
        if m:
            o = int(m.group(3) or "0", 0)
            (stores if m.group(1) == "str" else loads).setdefault(o, []).append((k, m.group(2)))
    out = {}
    for o, st in stores.items():
        if len(st) != 1 or not loads.get(o) or st[0][0] == 0:
            continue
        k, reg = st[0]
        m = re.match(r"ldr %s, =0x([0-9A-Fa-f]+)$" % reg, rom[k - 1]["rom"])
        if m and all(j > k for j, _ in loads[o]):
            out[o] = (int(m.group(1), 16), rom[k]["rom_addr"], [rom[j]["rom_addr"] for j, _ in loads[o]])
    return out


def equiv_constants(wd, *, early=False):
    """[(pseudo, uid, value, note text)] for each set before allocation (lreg dump) whose REG_EQUIV is a
    constant: a const_int, or a symbol (its address from the ROM ELF).
    EARLY looks for REG_EQUAL before local allocation. A second assignment
    can invalidate the equivalence after live length was already doubled."""
    note = "REG_EQUAL" if early else "REG_EQUIV"
    syms = elf_syms()
    out = []
    path = os.path.join(wd, "u.i.regmove" if early else "u.i.lreg")
    if not os.path.exists(path):
        return out
    with open(path) as stream:
        text = stream.read()
    for blk in re.finditer(r"^\(insn(?:/\w)* (\d+) .*?(?=^\(|\Z)", text, re.S | re.M):
        r = " ".join(blk.group(0).split())
        u = int(blk.group(1))
        m = re.match(r"\(insn(?:/\w)* \d+ \d+ \d+ \(set \(reg(?:/\w)*:SI (\d+)\)", r)
        e = re.search(note + r" \((symbol_ref:SI \(\"(\w+)\"\)|const_int (-?\d+))", r)
        if not (m and e):
            continue
        if e.group(3) is not None:
            v = int(e.group(3)) & 0xFFFFFFFF
        elif e.group(2) in syms:
            v = syms[e.group(2)][0]
        else:
            continue
        out.append((int(m.group(1)), u, v, e.group(1)))
    return out


def equiv_copies(wd, holders):
    """[(copy, uid, holder)] for each register copy `(set (reg X) (reg P))` before allocation (lreg dump)
    whose source P is in HOLDERS and whose destination X has no REG_EQUIV. Reload rematerializes P at
    the copy and X, if it spills, gets a stack slot of its own: a slot that holds P's constant may be
    X's."""
    eq = {p for p, _, _, _ in equiv_constants(wd)}
    out = []
    for u, _, r in insn_list(wd, "lreg"):
        m = re.match(r"\(set \(reg(?:/\w)*:SI (\d+)\) \(reg(?:/\w)*:SI (\d+)\)\)$", r)
        if m and int(m.group(2)) in holders and int(m.group(1)) >= 16 and int(m.group(1)) not in eq:
            out.append((int(m.group(1)), u, int(m.group(2))))
    return out


def pseudo_value(wd, pseudo):
    """A short reading of what an unnamed pseudo holds: the source of its first set before allocation,
    with the C line."""
    lines = uid_lines(wd)
    for u, _, r in insn_list(wd, "lreg"):
        m = re.match(r"\(set \(reg(?:/\w)*:\w+ %d\) (.*)\)$" % pseudo, r)
        if m:
            v = re.sub(r"\(reg(?:/\w)*:\w+ (\d+)\)", r"r\1", m.group(1))
            v = re.sub(r"\(const_int (-?\d+)\)", r"\1", v)
            v = re.sub(r"\s*\[\s*\d+\s*\]|\(expr_list.*$", "", v)
            return (v[:60] + ("..." if len(v) > 60 else "")), lines.get(u)
    return None, None


def snippet_function(src, snippet):
    """The function a put SNIPPET.c replaces when no FUNC is given: the last function the snippet
    defines (not a static inline helper) that SRC defines too. None when there is none, so the
    usual default (the file's `scope:` line, the last function used) applies."""
    import land
    try:
        text = open(snippet).read()
    except OSError:
        return None
    unit = open(os.path.join(ROOT, src) if not os.path.isabs(src) else src).read()
    names = [m.group(1) for m in re.finditer(r"^(?!static\b)[A-Za-z_][\w \t\*]*?\b(\w+)\s*\([^;{]*\)\s*\{",
                                              text, re.M)]
    found = [n for n in names if land.definition_span(unit, n)]
    return found[-1] if found else None


def put_definition(src, snippet, func):
    """FILE.c with SNIPPET.c in place of FUNC's definition (the stub `new` wrote, or a draft). The snippet
    is FUNC's definition and whatever it needs above it (structs, prototypes, inline helpers); its
    #include lines that FILE.c has already are dropped. Comments above the old definition stay."""
    import land
    path = os.path.join(ROOT, src)
    text, new = open(path).read(), open(os.path.expanduser(snippet)).read()
    new_match = land.definition_match(new, func)
    if not new_match:
        sys.exit(f"{func}: {snippet} has no definition of it")
    sp = land.definition_span(text, func)
    if not sp:
        sys.exit(f"{func}: no definition in {src} to replace (`new` writes one)")
    # every prototype of FUNC in the unit (before or after it) takes the definition's signature
    # A snippet's alias macro may follow the unit's prototypes. Declare the
    # canonical symbol there so those declarations do not depend on macro order.
    header = (new[new_match.start():new_match.start("name")] + func
              + new[new_match.end("name"):new.index("{", new_match.start())])
    header = re.sub(r"\s+", " ", header).strip()
    spellings = "|".join(map(re.escape, land.definition_names(text, func)))
    proto = re.compile(r"^(?!static\b)[A-Za-z_][^\n;=(){}]*\b(?:%s)\s*\([^;{}]*\)\s*;" % spellings, re.M)
    text = proto.sub(lambda m: re.sub(r"^static\s+", "", header) + ";", text)
    sp = land.definition_span(text, func)
    start = land.definition_match(text, func).start()
    # what a put inserts sits between these markers, and the next put replaces exactly that
    begin, end = f"// scope: put {func} begin\n", f"// scope: put {func} end\n"
    a = text.find(begin)
    b = text.find(end, a) if a >= 0 else -1
    if a >= 0 and b >= 0 and a <= start < b:
        b += len(end)
        have = set(re.findall(r"^#(?!define\b).*$", text[:a] + text[b:], re.M))
        new = "".join(ln for ln in new.splitlines(True) if not (ln.startswith("#") and ln.rstrip("\n") in have))
        open(path, "w").write(text[:a] + begin + new.strip("\n") + "\n" + end + text[b:])
        print(f"{func}: {src}: the previous put replaced with {snippet}")
        return
    # #include and other directives the unit has already are dropped (a #define replaces the old one below)
    have = set(re.findall(r"^#(?!define\b).*$", text, re.M))
    new = "".join(ln for ln in new.splitlines(True) if not (ln.startswith("#") and ln.rstrip("\n") in have))
    # a macro the snippet #defines replaces an earlier put's #define of it
    macros = set(re.findall(r"^#define\s+(\w+)", new, re.M))
    # a helper or type the snippet defines replaces the same-named one an earlier put left between the
    # previous definition and FUNC (re-putting an edited snippet would otherwise redefine it)
    # the gap starts after the previous function definition that is not a static helper
    prev_end = 0
    head = text[:start]
    for a, b in top_level_spans(head):
        t = head[a:b]
        if t.rstrip().endswith("}") and not re.match(r"static\b", t) and re.search(r"\)\s*\{", t):
            prev_end = b
    names = {n for n, _ in item_names(new[:land.definition_match(new, func).start()])} - {None}
    kept, dropped = [], []
    gap = text[prev_end:start]
    pos = 0
    for (a, b), n in zip(top_level_spans(gap), [n for n, _ in item_names(gap)]):
        if n in names:
            kept.append(gap[pos:a])
            dropped.append(n)
            pos = b
    kept.append(gap[pos:])
    gap = "".join(kept)
    for name in macros:
        gap, n = re.subn(r"^#define\s+%s\b(?:[^\n]*\\\n)*[^\n]*\n?" % re.escape(name), "", gap, flags=re.M)
        dropped += [name] * bool(n)
    gap = re.sub(r"\n{3,}", "\n\n", gap)
    open(path, "w").write(text[:prev_end] + gap + begin + new.strip("\n") + "\n" + end + text[sp[1]:])
    print(f"{func}: {src}: definition replaced with {snippet}"
          + (f" (replacing the earlier {', '.join(sorted(set(dropped)))})" if dropped else ""))


def top_level_spans(text):
    """(start, end) of each top-level declaration or definition in TEXT. A function definition (its
    first '{' follows a ')') ends at its closing '}'; anything else ends at a ';' at brace depth 0
    (`struct X { ... };`, `typedef struct { ... } X;`, prototypes, externs). Comments and
    preprocessor lines are skipped."""
    spans, depth, start, brace, i = [], 0, None, None, 0
    while i < len(text):
        c = text[i]
        if c == "#" and (i == 0 or text[i - 1] == "\n"):  # a directive, with its continued lines
            j = text.find("\n", i)
            while j > 0 and text[j - 1] == "\\":
                j = text.find("\n", j + 1)
            i = len(text) if j < 0 else j
            continue
        if text.startswith("//", i):
            j = text.find("\n", i)
            i = len(text) if j < 0 else j
            continue
        if text.startswith("/*", i):
            j = text.find("*/", i + 2)
            i = len(text) if j < 0 else j + 2
            continue
        if start is None and not c.isspace():
            start, brace = i, None
        if c == "{":
            if depth == 0 and brace is None:
                brace = text[start:i].rstrip().endswith(")")
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0 and brace:
                spans.append((start, i + 1))
                start = None
        elif c == ";" and depth == 0 and start is not None:
            spans.append((start, i + 1))
            start = None
        i += 1
    return spans


def item_names(text):
    """[(name, kind)] for each top-level item of TEXT (in top_level_spans order): a struct/union/enum
    tag or typedef name, a function (definition or prototype), or an extern variable."""
    out = []
    for a, b in top_level_spans(text):
        t = text[a:b]
        m = (re.match(r"\s*typedef\b.*?(\w+)\s*;\s*$", t, re.S)
             or re.match(r"\s*(?:struct|union|enum)\s+(\w+)\s*\{", t)
             or re.match(r"[^=;{]*?\b(\w+)\s*\([^;{]*\)\s*[;{]", t, re.S)
             or re.match(r"\s*extern\b[^;]*?\b(\w+)\s*(?:\[[^\]]*\])?\s*;", t, re.S))
        out.append((m.group(1) if m else None, t))
    return out


def pre_records(wd, func):
    """gcse's PRE decisions for FUNC, from its own dump (u.i.gcse): [{k, expr, rtl, reaching, redundant: uid,
    bb, inserted: [uid], copies: [(uid, from_uid)]}], one per replaced insn in the order AGBCC_NOPRE counts
    them (pre_delete's pre_count; it restarts in each gcse pass, which -O2 runs once)."""
    path = os.path.join(wd, "u.i.gcse")
    if not os.path.exists(path):
        return []
    text = open(path).read()
    # only FUNC's section: the unit's other functions have their own (restarting) PRE counts
    own = [s for s in re.split(r"(?m)^(?=;; Function \w+)", text) if re.match(r";; Function " + re.escape(func) + r"\b", s)]
    if own:
        text = own[0]
    out, table, k = [], {}, 0
    ins, cop = {}, {}
    for blk in re.split(r"(?m)^(?=Expression hash table|PRE GCSE of)", text):
        if blk.startswith("Expression hash table"):
            table, ins, cop, k = {}, {}, {}, 0
            for m in re.finditer(r"^Index (\d+) \(hash value \d+\)\n((?:  .*\n)+)", blk, re.M):
                table[int(m.group(1))] = one_line(m.group(2))
        for m in re.finditer(r"^PRE/HOIST: end of bb (\d+), insn (\d+), copying expression (\d+) to reg (\d+)", blk, re.M):
            ins.setdefault(int(m.group(3)), []).append(int(m.group(2)))
        for m in re.finditer(r"^PRE: bb (\d+), insn (\d+), copying expression (\d+) in insn (\d+) to reg (\d+)", blk, re.M):
            cop.setdefault(int(m.group(3)), []).append((int(m.group(2)), int(m.group(4))))
        for m in re.finditer(r"^PRE: redundant insn (\d+) \(expression (\d+)\) in bb (\d+), reaching reg is (\d+)", blk, re.M):
            k += 1
            e = int(m.group(2))
            out.append({"k": k, "expr": e, "rtl": table.get(e, "?"), "reaching": int(m.group(4)),
                        "redundant": int(m.group(1)), "bb": int(m.group(3)), "inserted": ins.get(e, []),
                        "copies": cop.get(e, [])})
    # insertions and copies are printed after the replacements of their pass: attach them now
    for r in out:
        r["inserted"] = r["inserted"] or ins.get(r["expr"], [])
        r["copies"] = r["copies"] or cop.get(r["expr"], [])
    return out


@by_dumps("u.i.cse", "u.i.cse2")
def pool_values(wd):
    """.LCn -> what the literal-pool entry holds (`FlickerParticle_UpdateMotion`, `0x3FF`), from the REG_EQUAL
    note cse puts on a load of it; the pool's own labels are gone from the final assembly."""
    out = {}
    for p in ("cse", "cse2"):
        path = os.path.join(wd, "u.i." + p)
        if not os.path.exists(path):
            continue
        for m in re.finditer(r'\(symbol_ref/u:SI \("\*\.LC(\d+)"\)\) 0\)\)[^\n]*\n\s*\(expr_list:REG_EQU\w+ (.*)',
                             open(path).read()):
            v = m.group(2)
            s = re.match(r'\(symbol_ref(?:/\w)*:SI \("([^"]+)"\)\)', v)
            c = re.match(r"\(const_int (-?\d+)\)", v)
            out.setdefault(f".LC{m.group(1)}", s.group(1) if s else f"{int(c.group(1)) & 0xFFFFFFFF:#x}" if c
                           else v.rstrip(")")[:60])
    return out


def pre_parts(wd, func, r, srclines=None):
    """(expression in C terms, at(uid) formatter) for one PRE record: pseudos named, a pool load's value."""
    names, lines = pseudo_names(wd, func), uid_lines(wd)
    def at(u):
        ln = lines.get(u)
        c = srclines[ln - 1].strip() if srclines and ln and ln <= len(srclines) else ""
        return (f"insn {u} (line {ln}" + (f": `{c[:60]}`" if c else "") + ")") if ln else f"insn {u}"
    expr = re.sub(r"\(reg(?:/\w)*:(\w+) (\d+)\)", lambda m: f"(reg {m.group(2)}" + (
        f" `{names[int(m.group(2))]}`" if int(m.group(2)) in names else "") + ")", r["rtl"])
    lc = re.search(r'"\*(\.LC\d+)"', r["rtl"])
    if lc:
        expr = f"the literal-pool load of {pool_values(wd).get(lc.group(1), lc.group(1))} {expr}"
    return expr, at


def pre_text(wd, func, r, srclines=None):
    """One PRE record in one line (probe and why): the replaced insn, the expression, where gcse put its own copy."""
    expr, at = pre_parts(wd, func, r, srclines)
    s = f"PRE replacement {r['k']}: {at(r['redundant'])} reuses {expr} from reaching register {r['reaching']}"
    if r["copies"]:
        s += f", copied there after {', '.join(at(o) for _, o in r['copies'])}"
    if r["inserted"]:
        s += f", computed by gcse at the end of the block of {', '.join(at(u) for u in r['inserted'])}"
    return s


def pre_moved_above_loop(wd, r):
    """Whether PRE record R moved its computation above a whole loop: a loop begins and ends between an
    insertion gcse made and the insn it replaced, in the gcse dump's insn order (fact 50). A replaced
    insn inside the loop (a loop invariant PRE hoisted) does not count."""
    path = os.path.join(wd, "u.i.gcse")
    if not os.path.exists(path) or not r["inserted"]:
        return False
    text = open(path).read()
    end = text.find(f"(insn {r['redundant']} ")
    if end < 0:
        return False
    # the insertion that reaches it: the nearest one before it
    start = max((text.rfind(f"(insn {u} ", 0, end) for u in r["inserted"]), default=-1)
    if start < 0:
        return False
    seg = text[start:end]
    beg = seg.find("NOTE_INSN_LOOP_BEG")
    return beg >= 0 and seg.find("NOTE_INSN_LOOP_END", beg) >= 0


def cmd_pre(src, func, env):
    """gcse's PRE decisions in C terms, one block per expression, each replacement scored with AGBCC_NOPRE=k
    (the function without that one replacement)."""
    n, info = score(src, func, env, full=True)
    wd = info["wd"]
    rows = json.load(open(os.path.join(wd, "diff.json"))) if os.path.exists(os.path.join(wd, "diff.json")) else []
    recs = pre_records(wd, info["obj_name"])
    srclines = open(os.path.join(ROOT, src)).read().splitlines()
    print(f"{func}: {info.get('counts') or 'MATCH'}; {len(recs)} PRE replacement(s) of"
          f" {len({r['expr'] for r in recs})} expression(s)")
    gcse_path = os.path.join(wd, "u.i.gcse")
    if os.path.exists(gcse_path):
        dump = open(gcse_path).read()
        sections = re.split(r"(?m)^(?=;; Function \w+)", dump)
        for section in sections:
            if not re.match(r";; Function " + re.escape(info["obj_name"]) + r"\b", section):
                continue
            tables = re.findall(r"Expression hash table \((\d+) buckets, (\d+) entries\)", section)
            if tables:
                print("  expression hash table(s): " + "; ".join(
                    f"{b} buckets / {e} entries" for b, e in tables))
                print("    gcse.c alloc_expr_hash_table uses (real insns / 2) | 1; bucket order controls"
                      " reaching-register creation order (AGBCC_GCSE_T tests this decision).")
    differing = {r["uid"] for r in rows if r.get("uid") and r["tag"] != "="}
    trials = trial_counts(src, func, env, [("AGBCC_NOPRE", str(r["k"])) for r in recs])
    scores = {r["k"]: (m, text if m else "MATCH") for r, (m, text) in zip(recs, trials)}
    score(src, func, env, full=True)  # leave the workdir's dumps at the unmodified draft
    for e in dict.fromkeys(r["expr"] for r in recs):
        group = [r for r in recs if r["expr"] == e]
        expr, at = pre_parts(wd, info["obj_name"], group[0], srclines)
        print(f"  expression {e}: {expr} -> reaching register {group[0]['reaching']}")
        if group[0]["copies"]:
            print(f"    computed in C at: {', '.join(at(o) for _, o in group[0]['copies'])} (gcse copies each"
                  f" result into {group[0]['reaching']})")
        if group[0]["inserted"]:
            print(f"    gcse inserted its own computation at the end of the block of:"
                  f" {', '.join(at(u) for u in group[0]['inserted'])} (before the block's final compare or"
                  " jump, after any C there: fact 1)")
            hoisted = [r for r in group if pre_moved_above_loop(wd, r)]
            if hoisted:
                print(f"    moved above a loop: {', '.join(at(r['redundant']) for r in hoisted)} comes after a loop"
                      " that starts after the insertion (the old LCM stops delaying at every loop header, fact"
                      " 50). To keep it after the loop: an increment Thumb cannot encode inline, the same"
                      " expression again on every later path, or its operand set inside the loop (a no-op"
                      " `i = i + t - t` with t a loaded value: cse1 keeps it, combine folds it; a copy from"
                      " another variable leaves two pseudos global.c won't share)")
        for r in group:
            m, counts = scores[r["k"]]
            touched = differing & {r["redundant"], *r["inserted"], *(c for c, _ in r["copies"])}
            print(f"    replaces {at(r['redundant'])}: AGBCC_NOPRE={r['k']} gives {counts}"
                  + (" (better)" if m < n else " (worse)" if m > n else " (no change)")
                  + (f"; insn {', '.join(map(str, sorted(touched)))} of it differs" if touched else ""))
    if recs:
        print("  A replacement the ROM does not make (NOPRE better): the ROM computes that value again there. In C,"
              " make the occurrences different expressions to gcse (another base pointer; an offset Thumb"
              " encodes inline vs one from the pool, fact 2), or read the value from a variable set once. One"
              " the ROM makes and the draft does not: write both occurrences as the same expression.")
    return 0


def cmd_giv(src, func, env):
    """Loop strength reduction from loop.c's own dump (u.i.loop): each loop's induction variables (bivs:
    counters stepped by a constant) and the values computed from them (givs), with the C line, loop.c's
    benefit, lifetime and decision. A giv is reduced (given its own register, stepped each pass) when
    net benefit x lifetime x threshold >= the loop's insns, where net = the cost of computing it from
    the biv (2 per add or shift) minus 2 per biv increment (and a copy if it is not replaceable); a
    biv used only for counting can then be eliminated and the loop reversed (counting down to 0)."""
    n, info = score(src, func, env, full=True)
    wd = info["wd"]
    path = os.path.join(wd, "u.i.loop")
    if not os.path.exists(path):
        sys.exit(f"{func}: no loop dump (u.i.loop) in {os.path.relpath(wd, ROOT)}")
    lines = uid_lines(wd)
    fnames = {func, rom_name(src, func), info.get("obj_name")}
    text, keep = [], False
    for ln in open(path).read().splitlines():
        m = re.match(r";; Function (\w+)", ln)
        if m:
            keep = m.group(1) in fnames
            continue
        if keep:
            text.append(ln)
    if not text:
        sys.exit(f"{func}: not in the loop dump")
    ln_of = lambda u: lines.get(int(u), "?")
    loops, cur = [], None
    for ln in text:
        m = re.match(r"Loop from (\d+) to (\d+): (\d+) real insns", ln)
        if m:
            cur = dict(span=(int(m.group(1)), int(m.group(2))), insns=int(m.group(3)), bivs={}, givs={}, notes=[])
            loops.append(cur)
            continue
        if cur is None:
            continue
        m = re.match(r"Biv (\d+) initialized at insn (\d+): initial value (.*)", ln)
        if m:
            cur["bivs"][m.group(1)] = dict(init=m.group(3).strip(), fate="")
            continue
        m = re.match(r"(?:Cannot eliminate biv (\d+)(.*)|biv (\d+) can be eliminated)", ln)
        if m:
            r = m.group(1) or m.group(3)
            b = cur["bivs"].setdefault(r, dict(init="?", fate=""))
            if m.group(3):
                b["fate"] = "candidate for elimination"
            else:
                u = re.search(r"insn (\d+)", m.group(2) or "")
                b["fate"] = "kept" + (f": used at line {ln_of(u.group(1))} (insn {u.group(1)})" if u else "")
            continue
        m = re.match(r"Final biv value for (\d+), reversed biv\.", ln)
        if m:
            cur["bivs"].setdefault(m.group(1), dict(init="?", fate=""))["reversed"] = True
            continue
        m = re.match(r"Insn (\d+): (giv reg \d+|dest address|dest reg \d+) src reg (\d+) benefit (-?\d+) lifetime (\d+)"
                     r"(.*?)mult (\S+) add (.*)", ln)
        if m:
            uid = m.group(1)
            cur["givs"][uid] = dict(kind="address" if "address" in m.group(2) else "value", biv=m.group(3),
                                    benefit=int(m.group(4)), life=int(m.group(5)),
                                    repl="replaceable" in m.group(6), mult=m.group(7), add=m.group(8).strip(),
                                    fate="?")
            continue
        m = re.match(r"giv of insn (\d+) not worth while, (-?\d+) vs (\d+)", ln)
        if m and m.group(1) in cur["givs"]:
            cur["givs"][m.group(1)]["fate"] = f"kept, recomputed each pass ({m.group(2)} < {m.group(3)} insns)"
            continue
        m = re.match(r"giv at (\d+) reduced to", ln)
        if m and m.group(1) in cur["givs"]:
            cur["givs"][m.group(1)]["fate"] = "REDUCED: own register, stepped each pass"
            continue
        m = re.match(r"giv at (\d+) combined with giv at (\d+)", ln)
        if m and m.group(1) in cur["givs"]:
            cur["givs"][m.group(1)]["fate"] = f"combined with insn {m.group(2)} (line {ln_of(m.group(2))})"
    status = "MATCH" if n == 0 else info.get("counts", "")
    print(f"{func}: {status}; loop strength reduction, {len(loops)} loop scan(s) (loop.c runs twice)")
    for L in loops:
        ls = sorted({ln_of(u) for u in list(L["givs"]) if ln_of(u) != "?"})
        print(f"  loop insns {L['span'][0]}-{L['span'][1]} ({L['insns']} insns), givs on line(s) {', '.join(map(str, ls)) or '-'}:")
        for r, b in L["bivs"].items():
            print(f"    biv  pseudo {r} from {b['init'][:40]}: {b['fate'] or 'kept'}"
                  + ("; reversed counter" if b.get("reversed") else ""))
        for uid, g in L["givs"].items():
            if g["kind"] == "address" and g["benefit"] <= 0:
                continue  # an address used once: never worth it, never interesting
            add = re.sub(r"\s+", " ", g["add"])[:50]
            print(f"    giv  line {ln_of(uid):>4} insn {uid:>4}  {g['kind']} = biv {g['biv']} x {g['mult']} + {add}"
                  f"  benefit {g['benefit']} life {g['life']}{'' if g['repl'] else ' (not replaceable)'}: {g['fate']}")
    print("  A value the ROM recomputes from the counter each pass but the draft REDUCED: make its computation a\n"
          "  single add of the counter and one invariant register (benefit 2, net 0: never reduced), e.g. hold the\n"
          "  invariant part in a variable first. One the ROM steps but the draft recomputes: compute it with two\n"
          "  operations (counter * size + base, counter << k plus an offset). `probe` flips each with AGBCC_NOGIV/GIV.")
    return 0


def dump_sections(wd, func, names):
    """{pass: FUNC's section of u.i.PASS} for the dumps in WD."""
    import passdump
    out = {}
    for p in PASSES:
        path = os.path.join(wd, "u.i." + p)
        if os.path.exists(path):
            sec = None
            text = open(path).read()
            for n in names:
                sec = sec or passdump.function_section(text, n)
            if sec:
                out[p] = sec
    return out


def cmd_dump(src, func, env, args, grep=None):
    """FILE.c FUNC dump --list | PASS [--short] [--grep RE] | --diff [A.c] B.c [PASS] (tools/scope/passdump.py)."""
    import armdump
    import passdump
    arm = os.path.basename(build.compiler_for(src)) == "agbcc_arm"
    stages = armdump.PASSES if arm else PASSES
    if arm:
        armdump.require_plain(env)
    syntax = "FILE.c FUNC dump --list | PASS [--short] [--grep RE] | --diff [A.c] B.c [PASS]"
    if "--list" in args:
        print("passes, in compiler order (agbcc -d letter: what the pass decides):")
        for p in stages:
            letter, what = passdump.PASS_INFO[p]
            print(f"  {p:10} -d{letter}  {what}")
        print("loop: both loop passes are in one dump, one after the other (the second starts where the"
              " first loop's 'Loop from' line repeats). regmove's log (Could fix / Fixed) precedes its RTL.")
        return 0
    if "--diff" in args:
        if grep:
            cli_error(syntax, "--grep selects rows of one pass. Pipe a --diff report to grep instead.")
        files = [a for a in args if a.endswith(".c")]
        selected = [a for a in args if not a.endswith(".c") and a != "--diff"]
        if len(selected) > 1 or (selected and selected[0] not in stages):
            cli_error(syntax, "name at most one pass with --diff")
        if len(files) == 1:
            files = [src] + files
        if len(files) != 2:
            cli_error(syntax, "--diff needs one or two .c files")
        files = [os.path.relpath(os.path.join(ROOT, f) if not os.path.isabs(f) else f, ROOT) for f in files]
        secs = []
        for f in files:
            if arm:
                sections, _ = armdump.compile_sections(sys.modules[__name__], f, func)
                secs.append(sections)
                print(f"{'AB'[len(secs) - 1]} = {f}: stock ARM pass dumps, no ROM comparison")
                continue
            n, info = score(f, func, env, full=True)
            secs.append(dump_sections(info["wd"], func, (func, rom_name(f, func))))
            print(f"{'AB'[len(secs) - 1]} = {f}: {'MATCH' if n == 0 else info.get('counts', str(n) + ' differ')}")
        if selected:
            stage = selected[0]
            if any(not sec.get(stage) for sec in secs):
                cli_error(syntax, f"both drafts must emit the {stage} pass")
            first = armdump.FIRST_PSEUDO if arm else 16
            found = passdump.first_divergence(*secs, selected, first_pseudo=first)
            for line in passdump.divergence_report(found, "A", "B", selected=stage):
                print(line)
            return 0
        if arm:
            for line in armdump.diff(*secs, stages):
                print(line)
            return 0
        found = passdump.first_divergence(secs[0], secs[1], PASSES)
        counts = [(p, k) for p, k in passdump.diff_counts(secs[0], secs[1], PASSES) if k]
        for ln in passdump.divergence_report(found, "A", "B", counts):
            print(ln)
        return 0
    want = [a for a in args if a in stages]
    if len(want) != 1:
        cli_error(syntax, "name one pass (dump --list shows them)")
    if arm:
        secs, _ = armdump.compile_sections(sys.modules[__name__], src, func)
    else:
        _, _, info = compile_draft(src, func, env)
        secs = dump_sections(info["wd"], func, (func, rom_name(src, func)))
    sec = secs.get(want[0])
    if sec is None:
        sys.exit(f"no {want[0]} dump for {func}")
    if "--short" in args:
        rows = passdump.describe(passdump.items(sec))
    else:
        rows = sec.rstrip("\n").split("\n")
    for r in rows:
        if not grep or re.search(grep, r):
            print(r)
    return 0


def shape_decision(wd, func, target):
    """(holds, text) for a TARGET decision in WD's last compile: notie:A:B (regmove did not tie output A to
    input B), pri:A>B (A's global-alloc priority above B's), reg:A:rN (A ended in rN), pre:N (fewer PRE
    replacements of the expression of the as-written compile's replacement N). A and B are C names or
    pseudo numbers."""
    import regmovescan
    names = {**early_names(wd, func), **pseudo_names(wd, func)}

    def nm(x):
        return names.get(x, str(x))

    def same(x, want):
        n = names.get(x, "")  # an inline parameter copy is named param@Helper, a second pseudo name#1
        return str(x) == want or n == want or re.split(r"[@#]", n)[0] == want

    kind, _, rest = target.partition(":")
    if kind == "notie":
        a, _, b = rest.partition(":")
        before = {u: r for u, _, r in insn_list(wd, "combine")}
        after = {u: r for u, _, r in insn_list(wd, "regmove")}
        for k, u, op in regmove_fixes(wd):
            if k != "tie":
                continue
            o1, o2 = regmovescan.operands(before.get(u, "")), regmovescan.operands(after.get(u, ""))
            # an unnamed output (a temporary combine made for A's statement) counts as A
            if o1 and o2 and (same(o1[0], a) or o1[0] not in names) and same(o2[0], b):
                return False, f"regmove tied {nm(o1[0])} to {nm(o2[0])} at insn {u}"
        return True, f"no tie of {a} to {b}"
    if kind == "pri":
        a, _, b = rest.partition(">")
        recs = alloc_records(wd, func, global_order=True)
        pa = [r for x, r in recs.items() if same(x, a)]
        pb = [r for x, r in recs.items() if same(x, b)]
        if not pa or not pb:
            return False, f"{a if not pa else b} has no global-alloc record"
        return pa[0][2] > pb[0][2], f"priority {a} {pa[0][2]} vs {b} {pb[0][2]}"
    if kind == "reg":
        a, _, r = rest.partition(":")
        want = {"sb": 9, "sl": 10, "fp": 11, "ip": 12}.get(r, int(r.lstrip("r")) if r.lstrip("r").isdigit() else -1)
        recs = alloc_records(wd, func)
        got = [rec[-1] for x, rec in recs.items() if same(x, a)]
        return bool(got) and got[0] == want, f"{a} in {('r' + str(got[0])) if got else 'no register'}"
    if kind == "pre":
        # pre:N: gcse's PRE replacement N of the as-written compile (the first call, as `pre` numbers them) is
        # gone. A variant renumbers pseudos and PRE records, so N is followed by its expression in C terms:
        # the target holds when the variant makes fewer replacements of that expression than the base did.
        recs = pre_records(wd, func)
        sigs = [pre_signature(wd, func, r) for r in recs]
        if target not in _PRE_TARGETS:
            k = int(rest) if rest.isdigit() else -1
            mine = [s for r, s in zip(recs, sigs) if r["k"] == k]
            if not mine:
                sys.exit(f"shapes: {target}: the as-written compile has no PRE replacement {rest}"
                         f" ({len(recs)} replacements; `scope.py FILE.c FUNC pre` lists them)")
            _PRE_TARGETS[target] = (mine[0], sigs.count(mine[0]))
        sig, count = _PRE_TARGETS[target]
        now = sigs.count(sig)
        return now < count, f"{now} of {count} PRE replacement(s) of {sig}"
    sys.exit(f"shapes: unknown target {target!r} (notie:A:B, pri:A>B, reg:A:rN, pre:N)")


_PRE_TARGETS = {}  # pre:N target -> (expression signature, replacements of it as written)


def pre_signature(wd, func, r):
    """A PRE record's expression in C terms with pseudo numbers dropped: comparable across variants."""
    expr, _ = pre_parts(wd, func, r)
    expr = re.sub(r"\(reg \d+ (`[^`]*`)\)", r"(reg \1)", expr)
    return re.sub(r"\(reg \d+\)", "(reg ?)", expr)


def cmd_shapes(src, func, env, where, target=None):
    """FILE.c FUNC shapes LINE|TEXT [TARGET]: the catalog of tools/scope/shapes.py around one statement,
    each variant scored, flips of TARGET first."""
    import shapes
    text = open(os.path.join(ROOT, src)).read()
    if where.isdigit():
        line = int(where)
    else:
        body = shapes.function_body(text, func)
        if body is None:
            sys.exit(f"shapes: {func} is not defined in {src}")
        at = text.find(where, body[0], body[1])
        if at < 0:
            at = text.find(where)  # a statement of an inline helper
        if at < 0:
            sys.exit(f"shapes: {where!r} is not in {func} or the file")
        line = text.count("\n", 0, at) + 1
    variants = shapes.rewrites(text, func, line)
    if not variants:
        sys.exit(f"shapes: line {line} is not a simple statement of {func} the catalog can rewrite"
                 " (an assignment, ++/--, or a call; not a brace, declaration or control header)")
    full = bool(target)
    base, info = score(src, func, env, full=full)
    head = f"{func} line {line}: {text.split(chr(10))[line - 1].strip()}"
    print(head)
    base_dec = shape_decision(info["wd"], func, target) if target else None
    print(f"  as written: {info.get('counts', 'MATCH') if base else 'MATCH'}"
          + (f"; {target}: {'holds' if base_dec[0] else 'does not hold'} ({base_dec[1]})" if target else ""))
    outdir = os.path.join(WORK, "work")
    os.makedirs(outdir, exist_ok=True)
    rows = []
    for k, (name, new, caveat) in enumerate(variants):
        var = os.path.join(os.path.relpath(outdir, ROOT),
                           os.path.basename(src)[:-2] + f".shape{k}-{re.sub(r'\W+', '_', name)}.c")
        with open(os.path.join(ROOT, var), "w") as f:
            f.write(new)
        try:
            n, inf = score(var, func, env, full=full)
        except SystemExit as error:
            rows.append((name, None, None, None, f"does not compile: {str(error).splitlines()[0][:100]}", var,
                         caveat))
            continue
        dec = shape_decision(inf["wd"], func, target) if target else None
        rows.append((name, n, inf.get("shape", 0), dec, inf.get("counts", "MATCH") if n else "MATCH", var, caveat))
    ok = [r for r in rows if r[1] is not None]
    ok.sort(key=lambda r: (not (r[3] and r[3][0]) if target else 0, r[1], r[2]))
    for name, n, shp, dec, counts, var, caveat in ok + [r for r in rows if r[1] is None]:
        flag = ""
        if target and dec:
            flag = ("FLIPS " if dec[0] != base_dec[0] else "same  ") + f"({dec[1]}) "
        rel = "" if n is None else ("better" if n < base else "same" if n == base else "worse")
        print(f"  {name:10} {flag}{counts}" + (f" shape {shp}" if n else "") + (f" [{rel}]" if rel else "")
              + (f"  [{caveat}]" if caveat else "") + f"  {var}")
    print("  each variant changes only the statement (or its loop or declaration); stack two that help by"
          " editing the file and running shapes again")
    return 0


def cmd_hoist(src, func, env):
    """Loop-invariant motion, pass by pass: every invariant set loop.c saw in each loop, whether it
    moved it out (threshold x savings x lifetime >= insns in the loop; the threshold starts at 13 in
    a loop with a call, 26 without, and drops by 3 after each hoist; loop.c runs twice), and why the
    others stayed: set in two blocks or set again after a use (may_not_optimize), set after a branch
    or read before its set while used across blocks (maybe_never / used_before), or the move test."""
    n, info = score(src, func, env, full=True)
    wd = info["wd"]
    # Keep resolved overrides, but always enable the trace this diagnostic requires.
    trace_env = {**os.environ, **info["env"], "AGBCC_LOOP_TRACE": "1"}
    _event("trace")
    tr = subprocess.run([INSTR] + build.cflags_for(src) + ["-g", "u.i", "-o", "/dev/null"], cwd=wd,
                        capture_output=True, text=True,
                        env=trace_env).stderr
    fnames = (func, rom_name(src, func))
    names, lines = pseudo_names(wd, info["obj_name"]), uid_lines(wd)
    passes, cur = [], None
    merged = {}  # (pass, uid) -> [uids of equal invariants combine_movables folded into it]
    for ln in tr.splitlines():
        m = re.match(r"loopopt fn=(\w+)", ln)
        if m:
            cur = {} if m.group(1) in fnames else None
            if cur is not None:
                passes.append(cur)
            continue
        if cur is None:
            continue
        m = re.match(r"match fn=\w+ insn=(\d+) regno=\d+ into=(\d+) savings=(\d+) lifetime=(\d+)", ln)
        if m:
            merged.setdefault((len(passes), int(m.group(2))), []).append(tuple(map(int, (m.group(1), m.group(3),
                                                                                        m.group(4)))))
            continue
        m = re.match(r"cand fn=\w+ loop=(\d+) insn=(\d+) regno=(\d+) may_not=(\d) maybe_never=(\d) used_before=(\d)"
                     r" in_block=(\d) set_in_loop=(\d+) invariant=(\d)", ln)
        if m:
            loop, uid, reg, mn, never, before, blk, sets, inv = map(int, m.groups())
            last = cur.setdefault(loop, {})  # move_movables runs right after this loop's scan
            if inv:
                cur.setdefault(loop, {})[uid] = dict(reg=reg, why=(
                    f"set {sets} times in the loop, in two blocks or again after a use (may_not_optimize)" if mn else
                    ("set after a branch in the body" if never else "read before its set") +
                    " and used across blocks" if (never or before) and not blk else None), move=None)
            continue
        m = re.match(r"move fn=\w+ insn=(\d+) regno=\d+ threshold=(-?\d+) savings=(\d+) lifetime=(\d+)"
                     r" insn_count=(\d+) moved_once=(\d) already_moved=(\d)", ln)
        if m:
            uid, t, sv, life, cnt, once, done = map(int, m.groups())
            if uid in last:
                need = cnt * (2 if once else 1)
                ok = done or t * sv * life >= need
                test = f"{t} x {sv} x {life} {'>=' if ok else '<'} {need}"
                also = merged.get((len(passes), uid), [])
                if also:  # combine_movables summed them: what the first set scores alone
                    sv1, life1 = sv - sum(a[1] for a in also), life - sum(a[2] for a in also)
                    test += f"; alone {t} x {sv1} x {life1} {'>=' if t * sv1 * life1 >= need else '<'} {need}"
                last[uid]["move"] = (ok, test, life)
    if not passes:
        sys.exit(f"no loop trace for {func}: rebuild scope's agbcc (sh tools/scope/build_agbcc.sh), or it has no loop")
    print(f"{func}: {info.get('counts') or 'MATCH'}; loop invariants, {len(passes)} loop pass(es)"
          " (threshold x savings x lifetime >= insns moves it)")
    joined = False
    import loopdump
    dumped = []
    path = os.path.join(wd, "u.i.loop")
    if os.path.exists(path):
        text = open(path).read()
        sec = next((x for x in (loopdump.function_section(text, f) for f in fnames) if x), None)
        dumped = loopdump.parse(sec) if sec else []
    for i, ps in enumerate(passes, 1):
        in_dump = {lp["start"]: lp for lp in (dumped[i - 1] if i <= len(dumped) else [])}
        order = list(ps) + [s for s, lp in in_dump.items() if s not in ps and not lp["phony"]]
        for loop in order:
            cands = ps.get(loop, {})
            lp = in_dump.get(loop)
            first = min(cands, key=lambda u: lines.get(u, 1 << 30)) if cands else None
            print(f"  pass {i}, loop {loop} (from line {lines.get(first, lines.get(loop, '?'))}):")
            if lp:
                print("    " + loopdump.header(lp))
                rev = loopdump.reversal(lp)
                if rev:
                    print("    reversal: " + rev)
                for g in lp["givs"]:
                    print(f"    giv    line {lines.get(g['insn'], '?'):>4}  insn {g['insn']:>5}  {g['verdict']}"
                          + (f" ({g['detail']})" if g["detail"] else ""))
                traced = {u for u, c in cands.items() if c["move"]}
                folded = {u for (q, _), sets in merged.items() if q == i for u, _, _ in sets}
                for mv in lp["movables"]:
                    if mv["insn"] in traced or mv["insn"] in folded or {"done", "matches"} <= set(mv["flags"]):
                        continue  # printed below with the trace's numbers, or folded into an equal set
                    name = names.get(mv["regno"], "")
                    test = ""
                    if mv["savings"] is not None and lp["insns"]:
                        t = loopdump.MOVE_THRESHOLD[lp["call"]]
                        test = f"; at threshold {t}: {t} x {mv['savings']} x {mv['life']} = {t * mv['savings'] * mv['life']} vs {lp['insns']}"
                    print(f"    {'moved' if mv['verdict'] == 'moved' else 'kept '}  line {lines.get(mv['insn'], '?'):>4}"
                          f"  insn {mv['insn']:>5}  pseudo {mv['regno']}" + (f" `{name}`" if name else "")
                          + f"  ({mv['verdict']}, life {mv['life']}, savings {mv['savings']}"
                          + (", " + ", ".join(mv["flags"]) if mv["flags"] else "") + test + ")")
                if not lp["movables"] and not any(c["move"] for c in cands.values()):
                    print("    nothing was a movable candidate in this loop")
            quiet = 0
            for uid, c in cands.items():
                name = names.get(c["reg"], "")
                what = f"line {lines.get(uid, '?'):>4}  insn {uid:>5}  pseudo {c['reg']}" + (f" `{name}`" if name else "")
                also = merged.get((i, uid), [])
                if also:  # the same invariant set again later: its savings and lifetime are in this test
                    what += "  + equal set" + "s" * (len(also) > 1) + " " + ", ".join(
                        f"insn {u} line {lines.get(u, '?')}" for u, _, _ in also)
                if c["move"]:
                    print(f"    {'moved' if c['move'][0] else 'kept '}  {what}  ({c['move'][1]})")
                    joined |= bool(also) and c["move"][0]
                elif c["why"]:
                    print(f"    stays  {what}  ({c['why']})")
                else:
                    quiet += 1
            if quiet:
                print(f"    ({quiet} more used once or twice: kept, or folded into the use)")
    print("  probe flips each hoist (AGBCC_NOMOVE=UID or UID:LOOP). A set the ROM keeps in the loop needs one of the"
          " 'stays' reasons in C (see probe's note).")
    if joined:
        print("  '+ equal set': combine_movables added a later set of the same invariant to this one's savings"
              " and lifetime; apart, each may fail the test. To keep both in the loop, give the later one a"
              " variable set before the loop and again before its use, after a branch in the body"
              " (HealthRestoreEffect_StartParticleBurst's byteMask; docs/REGALLOC.md item 10).")
    if n:
        hoist_levers(src, func, env, passes, names, lines, n, info)
    return 0


def hoist_levers(src, func, env, passes, names, lines, base, info):
    """For each named variable loop.c hoisted, write the variant that stores it again (dead) just
    before the closing brace of its block in the loop and score it: the second set makes it
    may_not_optimize, and flow deletes the dead store (EffectManager_SpawnParticles and
    EffectManager_SpawnParticlesAt matched this way)."""
    with open(os.path.join(ROOT, src)) as source:
        text = source.read()
    rows = text.split("\n")
    code_rows = re.sub(r"""/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'""",
                       lambda m: re.sub(r"[^\n]", " ", m[0]), text, flags=re.S).split("\n")
    locations = uid_locations(info["wd"])
    tried = set()
    for ps in passes:
        for cands in ps.values():
            for uid, c in cands.items():
                name, ln = names.get(c["reg"], ""), lines.get(uid)
                if not (c["move"] and c["move"][0] and re.fullmatch(r"[A-Za-z_]\w*", name) and ln) or name in tried:
                    continue
                file, _ = locations.get(uid, (None, 0))
                if not 1 <= ln <= len(rows) or not file or os.path.abspath(os.path.join(ROOT, file)) != os.path.abspath(os.path.join(ROOT, src)):
                    continue
                tried.add(name)
                m = re.search(rf"\b{name}\s*=\s*([^;=][^;]*);", rows[ln - 1])
                head = next((i for i in range(ln - 1, -1, -1)
                             if re.search(r"\b(for|while)\s*\(|\bdo\b", code_rows[i])), None)
                if not m or head is None:
                    continue
                depth, close = 0, None
                for i in range(head, len(rows)):
                    for ch in code_rows[i]:
                        depth += (ch == "{") - (ch == "}")
                    if depth == 0 and "{" in "".join(code_rows[head:i + 1]) and i > head:
                        close = i
                        break
                if close is None or close < ln:
                    continue
                # A loop-local assignment can sit in a nested block whose variables expire
                # earlier. Keep the probe in that block, even when a closing brace opens an else.
                block = "\n".join(code_rows[ln - 1:close + 1])
                depth = 0
                for brace in re.finditer(r"[{}]", block[m.end():]):
                    depth += 1 if brace[0] == "{" else -1
                    if depth < 0:
                        pos = m.end() + brace.start()
                        close = ln - 1 + block.count("\n", 0, pos)
                        break
                if close < ln or not code_rows[close].lstrip().startswith("}"):
                    continue
                indent = re.match(r"\s*", rows[close]).group(0) + "    "
                out = rows[:close] + [f"{indent}{name} = {m.group(1).strip()}; /* dead: keeps loop.c from hoisting {name} */"] + rows[close:]
                var = os.path.join(os.path.relpath(os.path.join(WORK, "work"), ROOT),  # the run's own (SCOPE_RUN)
                                   os.path.basename(src)[:-2] + f".lever-{name}.c")
                os.makedirs(os.path.dirname(os.path.join(ROOT, var)), exist_ok=True)
                with open(os.path.join(ROOT, var), "w") as f:
                    f.write("\n".join(out))
                k, inf = score(var, func, env)
                res = "MATCH" if k == 0 else inf.get("counts", f"{k} differ")
                print(f"  lever: `{name} = {m.group(1).strip()};` again before line {close + 1}: {res}"
                      f" ({'better' if k < base else 'same' if k == base else 'worse'}; {var})")
                view = union_view_variant(rows, ln, name)
                if view is None:
                    continue
                var = var[:-len(f".lever-{name}.c")] + f".lever-{name}-view.c"
                with open(os.path.join(ROOT, var), "w") as f:
                    f.write("\n".join(view))
                k, inf = score(var, func, env)
                res = "MATCH" if k == 0 else inf.get("counts", f"{k} differ")
                print(f"  lever: set {name} through a one-member union (`union RandomTableView` in ram.h is"
                      f" one) at line {ln}: {res} ({'better' if k < base else 'same' if k == base else 'worse'};"
                      f" {var})")


UNION_VIEW_TYPE = r"((?:(?:const|volatile|unsigned|signed|struct|union)\s+)*[A-Za-z_]\w*(?:\s*\*+\s*|\s+))"


def union_view_variant(rows, ln, name):
    """Rows with line LN's `name = expr;` routed through a one-member union initializer, or None.
    A union initializer expands to a CLOBBER of the union's register before the set (expr.c
    store_constructor), so loop.c counts two sets, may_not_optimize, and leaves the value in the
    loop even when the body is one basic block, where the dead re-set lever does nothing because cse
    deletes the repeat (SceneActorEffects_EmitRandomOffsets and the random-table loops)."""
    row = rows[ln - 1]
    m = re.fullmatch(rf"(\s*){UNION_VIEW_TYPE}{name}\s*=\s*([^;]+);\s*", row)
    if m:  # a declaration: keep it, initialized from the view
        ind, typ, expr = m.group(1), m.group(2).strip(), m.group(3).strip()
        return rows[:ln - 1] + [f"{ind}union {{ {typ} v; }} {name}View = {{{expr}}};",
                                f"{ind}{typ} {name} = {name}View.v;"] + rows[ln:]
    m = re.fullmatch(rf"(\s*){name}\s*=\s*([^;=][^;]*);\s*", row)
    if not m:
        return None
    for i in range(ln - 2, -1, -1):  # the declaration's type, when it declares only NAME
        d = re.fullmatch(rf"\s*{UNION_VIEW_TYPE}{name}\s*(?:=[^;]*)?;\s*", rows[i])
        if d:
            typ = d.group(1).strip()
            ind, expr = m.group(1), m.group(2).strip()
            return rows[:ln - 1] + [f"{ind}{{ union {{ {typ} v; }} view = {{{expr}}}; {name} = view.v; }}"] + rows[ln:]
    return None


def frame_slot_pairs(rows):
    """(ROM sp offset -> draft sp offset, the physical pairing or None, every ROM offset used). The
    physical pairing holds when the listings agree everywhere but in SP displacements; otherwise each
    ROM slot pairs with the draft slot most often aligned with it, breaking ties by how often the
    complete instruction agrees apart from the displacement."""
    off = lambda t: [int(m.group(1) or "0", 0) for m in SP_SLOT.finditer(t or "")]
    votes, rom_seen = {}, set()
    for r in rows:
        a, b = off(r["rom"]), off(r["draft"])
        rom_seen.update(a)
        if len(a) == 1 and len(b) == 1:
            counts = votes.setdefault(a[0], {}).setdefault(b[0], [0, 0])
            counts[0] += 1
            counts[1] += SP_SLOT.sub("[sp]", r["rom"]) == SP_SLOT.sub("[sp]", r["draft"])
    physical = physical_frame_slot_pairs(rows)
    pair = physical if physical is not None else {a: max(v, key=v.get) for a, v in votes.items()}
    return pair, physical, rom_seen


# hash_expr_1's code and mode terms for (plus:SI (reg:SI R) (const_int O)) in this agbcc: such an
# expression lands in bucket (PRE_HASH_BASE + R + O) % T of gcse's table (tools/scope/PRE_STACK_ORDER.md)
PRE_HASH_BASE = 13772


def dump_section(text, func):
    """FUNC's part of a multi-function RTL dump; the whole text when it holds one function."""
    heads = list(re.finditer(r"^;; Function (\S+)", text, re.M))
    for i, m in enumerate(heads):
        if len(heads) > 1 and m.group(1) == func:
            return text[m.start():heads[i + 1].start() if i + 1 < len(heads) else len(text)]
    return text


def gcse_input_insns(wd, func):
    """N, the real insns (insn, jump_insn, call_insn) gcse numbers with cuids, counted in its input
    (u.i.addressof). Its expression table gets pre_table_size(N) buckets."""
    path = os.path.join(wd, "u.i.addressof")
    if not os.path.exists(path):
        return None
    text = dump_section(open(path).read(), dump_func(wd, func))
    return len(re.findall(r"^\((?:insn|jump_insn|call_insn)(?:/[a-z]+)? ", text, re.M))


def body_offset_loads(wd, func):
    """Offsets the function body loads into a register before adding them to a pointer, by source line:
    {(file, line): count}, counted in gcse's input. expand_binop (optabs.c) forces a constant outside
    -255..255 into a register when expensive optimizations are on, so `p->field` at a large offset is two
    insns there. In an inline copy integrate.c's try_constants folds the constant back into the add (one
    insn, fact 31), so each one moved into an inline helper lowers N by one with the same final code."""
    path = os.path.join(wd, "u.i.addressof")
    if not os.path.exists(path):
        return {}
    text = dump_section(open(path).read(), dump_func(wd, func))
    loads, used, where = {}, set(), None
    for blk in re.split(r"\n(?=\()", text):
        m = re.match(r'\(note(?:/[a-z]+)* \d+ \d+ \d+ \("([^"]*)"\) (\d+)\)', blk)
        if m:
            where = (os.path.basename(m.group(1)), int(m.group(2)))
            continue
        m = re.match(r"\(insn (\d+) ", blk)  # an inline copy's insns print as insn/i
        if not m:
            continue
        one = " ".join(blk.split())
        c = re.search(r"\(set \(reg:SI (\d+)\) \(const_int (-?\d+)\)\)", one)
        if c and abs(int(c.group(2))) > 255:
            loads[int(c.group(1))] = where
            continue
        a = re.search(r"\(set \(reg(?:/v)?:SI \d+\) \(plus:SI \(reg(?:/v)?:SI \d+\) \(reg:SI (\d+)\)\)\)", one)
        if a and int(a.group(1)) in loads:
            used.add(int(a.group(1)))
    out = {}
    for r in used:
        if loads[r]:
            out[loads[r]] = out.get(loads[r], 0) + 1
    return out


def pre_table_size(n):
    """The bucket count alloc_expr_hash_table (gcse.c) picks for N insns."""
    return max(11, n // 2) | 1


def pre_table_insns(t):
    """(lo, hi): the insn counts N that give table size T, or None when no N does."""
    if t < 11 or t % 2 == 0:
        return None
    return (0, 23) if t == 11 else (2 * t - 2, 2 * t + 1)


def pre_plus_const(rtl):
    """(R, O) for (plus:SI (reg:SI R) (const_int O)), the shape whose hash the model knows; else None."""
    m = re.fullmatch(r"\(plus:SI \(reg(?:/\w)*:SI (\d+)(?: [\w-]+)?\) \(const_int (-?\d+)\)\)", rtl.strip())
    return (int(m.group(1)), int(m.group(2))) if m else None


def pre_raw_hash(r, o):
    return (PRE_HASH_BASE + r + o) & 0xFFFFFFFF


@by_dumps("u.i.gcse", "names.txt")
def pre_table(wd, func):
    """gcse's PRE expression table for FUNC: {"T": buckets, "entries": {index: (bucket, rtl)},
    "reaching": {pseudo: index}}. pre_delete makes one reaching pseudo per replaced expression while
    it walks the buckets in order, and each bucket's chain in index (first-discovery) order."""
    path = os.path.join(wd, "u.i.gcse")
    if not os.path.exists(path):
        return None
    text = dump_section(open(path).read(), dump_func(wd, func))
    return parse_pre_table(text)


def parse_pre_table(text):
    """Read expression buckets and PRE replacement registers from a single function."""
    for blk in re.split(r"(?m)^(?=Expression hash table|SET hash table|PRE GCSE of)", text):
        head = re.match(r"Expression hash table \((\d+) buckets, (\d+) entries\)", blk)
        if not head:
            continue
        entries = {int(m.group(1)): (int(m.group(2)), one_line(m.group(3)))
                   for m in re.finditer(r"^Index (\d+) \(hash value (\d+)\)\n((?:  .*\n)+)", blk, re.M)}
        reaching = {}
        for m in re.finditer(r"^PRE: redundant insn \d+ \(expression (\d+)\) in bb \d+, reaching reg is (\d+)",
                             blk, re.M):
            reaching.setdefault(int(m.group(2)), int(m.group(1)))
        return {"T": int(head.group(1)), "entries": entries, "reaching": reaching}
    return None


@by_dumps("u.i.rtl")
def pseudo_births(wd, func):
    """pseudo -> where expand first sets it: 'line L', or 'line L of FILE' inside an inline helper from
    another file (an inline copy's parameters are set where the helper starts)."""
    path = os.path.join(wd, "u.i.rtl")
    if not os.path.exists(path):
        return {}
    out, where = {}, None
    for blk in re.split(r"\n(?=\()", dump_section(open(path).read(), dump_func(wd, func))):
        m = re.match(r'\(note(?:/[a-z]+)* \d+ \d+ \d+ \("([^"]*)"\) (\d+)\)', blk)
        if m:
            f = os.path.basename(m.group(1))
            where = (m.group(2), f)
            continue
        if where and re.match(r"\((?:insn|jump_insn|call_insn)(?:/\w)* ", blk):
            for q in re.findall(r"\(set \(reg(?:/\w)*:\w+ (\d+)\)", blk):
                out.setdefault(int(q), where)
    return out


def parameter_pseudos(wd, func):
    """Pseudos set before NOTE_INSN_FUNCTION_BEG in the first RTL dump: the incoming parameters, whose
    numbers no change to the body moves."""
    path = os.path.join(wd, "u.i.rtl")
    if not os.path.exists(path):
        return set()
    head = dump_section(open(path).read(), dump_func(wd, func)).split("NOTE_INSN_FUNCTION_BEG")[0]
    return {int(p) for p in re.findall(r"\(set \(reg(?:/\w)*:\w+ (\d+)\)", head)}


def pre_order_ok(items, t, shift=None):
    """True when ITEMS [(raw hash, index, base)] in ROM slot order have strictly rising (bucket, index)
    keys at table size T, each raw hash moved by SHIFT[base] (pseudos renumbered)."""
    prev = (-1, -1)
    for raw, e, b in items:
        k = ((raw + (shift[b] if shift else 0)) % t, e)
        if k <= prev:
            return False
        prev = k
    return True


def pre_receiver_shifts(items, t):
    """Modular raw-hash deltas on exactly one receiver that recover the requested slot order.

    The field offsets, discovery indices, table size and other receivers stay fixed.
    A delta represents a changed address expression, including one based on a different
    component of the same object. It does not require renumbering an incoming parameter.
    """
    keys = [(raw % t, index) for raw, index, _ in items]
    inversions = [{left[2], right[2]} for left, right, a, b in
                  zip(items, items[1:], keys, keys[1:]) if a >= b]
    if not inversions:
        return {}
    candidates = set.intersection(*inversions)
    shifts = [0] * (max(base for _, _, base in items) + 1)
    result = {}
    for base in sorted(candidates):
        deltas = []
        for delta in range(1, t):
            shifts[base] = delta
            if pre_order_ok(items, t, shifts):
                deltas.append(delta)
        shifts[base] = 0
        if deltas:
            result[base] = deltas
    return result


def pre_order_search(items, bases, fixed, t0, t_window=60, d_window=200):
    """The ways the ROM's slot order can come out of the draft's PRE expressions.
    ITEMS: [(raw hash, index, base position)] in ROM slot order; BASES: the base pseudos, rising;
    FIXED: base positions that cannot move (parameters). Returns {"t_only": [T...] in T0 +- 4 * t_window,
    "tail": the T from which on every larger table keeps the order (or None), "cuts": [(position, d, T)]}
    for one renumbering cut: every base from BASES[position] on moved by d pseudos, T within t_window."""
    raws = [raw for raw, _, _ in items]
    span = range(max(11, t0 - 4 * t_window) | 1, t0 + 4 * t_window + 1, 2)
    t_only = [t for t in span if pre_order_ok(items, t)]
    top = max(raws) + 1 if raws else 11
    tail = (top | 1) if pre_order_ok(items, top | 1) else None
    cuts = []
    movable = [i for i in range(len(bases)) if i not in fixed]
    if movable:
        lo = movable[0]
        ts = range(max(11, t0 - t_window) | 1, t0 + t_window + 1, 2)
        for c in range(lo, len(bases)):
            for d in range(-d_window, d_window + 1):
                if d == 0 or bases[c] + d <= (bases[c - 1] if c else 0):
                    continue
                shift = [0 if i < c else d for i in range(len(bases))]
                for t in ts:
                    if pre_order_ok(items, t, shift):
                        cuts.append((c, d, t))
    return {"t_only": t_only, "tail": tail, "cuts": cuts}


def pre_order_report(wd, func, chain, src=None, full=False):
    """Explain the ROM's order of the draft's spilled PRE pseudos (CHAIN: draft pseudos in ROM slot
    order) with gcse's hash table, and search the table sizes and pseudo renumberings that give it.
    Returns the printed lines."""
    out = []
    table = pre_table(wd, func)
    if not table:
        return ["  no PRE expression table in u.i.gcse (no PRE replacements in this function)"]
    t0, entries, reaching = table["T"], table["entries"], table["reaching"]
    n0 = gcse_input_insns(wd, func)
    names = pseudo_names(wd, func)
    shape_ok = shape_all = 0
    for b, rtl in entries.values():
        rc = pre_plus_const(rtl)
        if rc:
            shape_all += 1
            shape_ok += pre_raw_hash(*rc) % t0 == b
    made = sorted(reaching, key=lambda p: (entries.get(reaching[p], (1 << 30,))[0], reaching[p]))
    order_ok = made == sorted(reaching)
    nline = (f"N = {n0} real insns into gcse, " if n0 is not None else "") + f"T = {t0} buckets"
    if n0 is not None and pre_table_size(n0) != t0:
        nline += f" (but N gives {pre_table_size(n0)}: the insn count is off; T is read from the dump)"
    out.append(f"  draft: {nline}")
    out.append(f"  model: {shape_ok}/{shape_all} (plus:SI reg const) entries in bucket (13772 + reg + offset) % T;"
               f" PRE made its {len(reaching)} reaching pseudos in (bucket, index) order: "
               + ("yes" if order_ok else "NO, so the order below is not explained by the table"))

    births = pseudo_births(wd, func)

    unit = os.path.basename(src) if src else None

    def label(p, line=False):
        nm = names.get(p)
        s = f"r{p} `{nm}`" if nm else f"r{p}" + (f" [{pseudo_value(wd, p)[0]}]" if pseudo_value(wd, p)[0] else "")
        if line and p in births:
            ln, f = births[p]
            s += f" (line {ln}" + ("" if f == unit else f" of {f}") + ")"
        return s

    items, skipped, unmodeled = [], [], []
    for p in chain:
        e = reaching.get(p)
        if e is None:
            skipped.append(p)
            continue
        b, rtl = entries.get(e, (None, "?"))
        rc = pre_plus_const(rtl)
        if not rc:
            unmodeled.append((p, e, b, rtl))
            continue
        items.append((p, rc[0], rc[1], e, b))
    if not items:
        out.append("  none of the reordered slots holds a (plus:SI reg const) PRE pseudo")
        return out
    bases = sorted({r for _, r, _, _, _ in items})
    pos = {r: i for i, r in enumerate(bases)}
    params = parameter_pseudos(wd, func)
    fixed = {pos[r] for r in bases if r in params}
    keyed = [(pre_raw_hash(r, o), e, pos[r]) for _, r, o, e, _ in items]
    breaks = []
    prev = None
    for (p, r, o, e, b), (raw, _, _) in zip(items, keyed):
        k = (raw % t0, e)
        if prev is not None and k <= prev[0]:
            breaks.append((prev[1], p))
        prev = (k, p)
    out.append(f"  ROM slot order of the draft's PRE pseudos: {len(items)} with a modeled hash"
               + (f", {len(unmodeled)} of another shape (left out)" if unmodeled else "")
               + (f", {len(skipped)} not made by PRE (left out)" if skipped else ""))
    if full or breaks:
        out.append(f"    {'pseudo':>6}  {'base':28} {'offset':>6} {'raw':>6} {'bucket':>6} {'index':>5}")
        bad = {q for pair in breaks for q in pair}
        for (p, r, o, e, b), (raw, _, _) in zip(items, keyed):
            if full or p in bad:
                out.append(f"  {'!' if p in bad else ' '} {p:>6}  {label(r)[:28]:28} {o:>6} {raw:>6} {raw % t0:>6} {e:>5}")
    if not breaks:
        out.append(f"  at T = {t0} the keys already rise in ROM order: the slots' order is not this table's doing")
        return out
    out.append(f"  at T = {t0}: {len(breaks)} adjacent pair(s) out of (bucket, index) order: "
               + ", ".join(f"{a} before {b}" for a, b in breaks[:6]) + (" ..." if len(breaks) > 6 else ""))
    if full:
        for position, deltas in pre_receiver_shifts(keyed, t0).items():
            first = next(raw for raw, _, base in keyed if base == position)
            buckets = sorted((first + delta) % t0 for delta in deltas)
            out.append(f"  changing only the field-address hashes based on {label(bases[position])}"
                       f" can give the slot order at T {t0}. The first such expression's bucket"
                       f" {first % t0} must move to {fmt_ranges(buckets)}"
                       f" (common hash delta {fmt_ranges(deltas)} modulo {t0}).")
    res = pre_order_search(keyed, bases, fixed, t0)

    def ns(t):
        lo, hi = pre_table_insns(t)
        return f"N {lo}..{hi}" + (f" ({lo - n0:+d}..{hi - n0:+d})" if n0 is not None else "")
    if res["t_only"]:
        near = sorted(res["t_only"], key=lambda t: abs(t - t0))[:6]
        out.append("  the same pseudos at another table size: T = " + ", ".join(f"{t} [{ns(t)}]" for t in sorted(near))
                   + (f" ({len(res['t_only'])} in all within {t0}+-240)" if len(res["t_only"]) > len(near) else ""))
    else:
        out.append(f"  no table size within {t0}+-240 gives the order with these pseudo numbers")
    if res["tail"]:
        out.append(f"  every T >= {res['tail']} gives it too (no bucket wraps there)")
    def left_out():
        lines = []
        if full and (unmodeled or skipped):
            for p, e, b, rtl in unmodeled:
                lines.append(f"  left out: {p} (expression {e}, bucket {b}) {rtl[:70]}: hash not modeled")
            if skipped:
                lines.append(f"  left out: {', '.join(label(p) for p in skipped)}: not PRE's (expand-time"
                             " variables, numbered before every PRE pseudo, or evicted later)")
        return lines

    if res["t_only"]:
        t = min(res["t_only"], key=lambda t: abs(t - t0))
        out.append(f"  smallest: no renumbering, only the insn count: {ns(t)} at gcse gives T {t}."
                   " Compile it before trusting it: a change moves N, the expression indices and the"
                   " bases at once.")
        movable = [i for i in range(len(bases)) if i not in fixed]
        if movable:
            lo = movable[0]
            ds = [d for d in range(-200, 201) if bases[lo] + d > (bases[lo - 1] if lo else 0)
                  and pre_order_ok(keyed, t, [0 if i < lo else d for i in range(len(bases))])]
            if ds:
                out.append(f"    at T {t} the bases from {label(bases[lo])} on may all move by d {fmt_ranges(ds)}"
                           " (C before them all renumbers them together)")
        out.extend(pre_n_levers(wd, func, unit, n0, pre_table_insns(t)))
        # a cut is only news at a table size the same pseudos cannot use
        res["cuts"] = [x for x in res["cuts"] if x[2] not in res["t_only"]]
        if not res["cuts"] or not full:
            return out + left_out()
    if not res["cuts"]:
        out.append("  no single renumbering (one base and all later ones moved by up to 200, T within +-60)"
                   " gives it: the order needs two changes or a different expression index order")
        return out + left_out()
    by_cut = {}
    for c, d, t in res["cuts"]:
        by_cut.setdefault(c, []).append((d, t))
    best = sorted(res["cuts"], key=lambda x: (abs(x[1]) + abs(x[2] - t0) // 2, abs(x[1])))
    out.append("  one renumbering cut (each base from the named one on gets d more pseudos), T within"
               f" {t0}+-60" + (", at the table sizes the same pseudos cannot use:" if res["t_only"] else ":"))
    shown = 0
    for c in sorted(by_cut, key=lambda c: min(abs(d) + abs(t - t0) // 2 for d, t in by_cut[c])):
        per_t = {}
        for d, t in by_cut[c]:
            per_t.setdefault(t, []).append(d)
        ts = sorted(per_t, key=lambda t: (min(abs(d) for d in per_t[t]) + abs(t - t0) // 2))
        prev = f", after {label(bases[c - 1], True)}" if c else ""
        out.append(f"    from {label(bases[c], True)}{prev}:")
        for t in ts[:None if full else 3]:
            out.append(f"      T {t} [{ns(t)}]: d {fmt_ranges(per_t[t])}")
        if len(ts) > 3 and not full:
            out.append(f"      ... {len(ts) - 3} more table sizes")
        shown += 1
        if not full and shown >= 4:
            break
    c, d, t = best[0]
    if not res["t_only"]:
        out.append(f"  smallest: the C before {label(bases[c], True)} makes {abs(d)} {'more' if d > 0 else 'fewer'}"
                   f" pseudos, with {ns(t)} insns at gcse (T {t}). Compile it before trusting it: a change"
                   " moves N, the expression indices and the bases at once.")
        out.extend(pre_n_levers(wd, func, unit, n0, pre_table_insns(t)))
    return out + left_out()


def pre_n_levers(wd, func, unit, n0, want):
    """Lines saying how to reach WANT (lo, hi) insns into gcse without changing the final code: the
    function body's large field offsets, each one insn fewer inside an inline helper (fact 31)."""
    if n0 is None or not want or want[1] >= n0:
        return []
    need = n0 - want[1]
    loads = {k: v for k, v in body_offset_loads(wd, func).items() if not unit or k[0] == unit}
    if not loads:
        return []
    total = sum(loads.values())
    lines = sorted(loads.items(), key=lambda kv: kv[0][1])
    shown = ", ".join(f"{ln}" + (f" ({v})" if v > 1 else "") for (_, ln), v in lines[:40])
    return [f"  fewer insns, the same code: the function body loads {total} large field offset(s) into a"
            " register before the add, two insns each into gcse; in an inline helper integrate.c folds the"
            f" offset into the add (one insn, fact 31). {need} or more fewer reach it. Lines: {shown}"
            + (" ..." if len(lines) > 40 else "")]


def fmt_ranges(values):
    """[-3, -2, 5, 6, 7] -> '-3..-2, +5..+7' (sorted, runs joined)."""
    vs = sorted(set(values))
    runs, start = [], None
    for i, v in enumerate(vs):
        if start is None:
            start = v
        if i + 1 == len(vs) or vs[i + 1] != v + 1:
            runs.append(f"{start:+d}" if start == v else f"{start:+d}..{v:+d}")
            start = None
    return ", ".join(runs[:8]) + (" ..." if len(runs) > 8 else "")


def frame_pre_chain(wd, func, rows):
    """The draft pseudos of the slots global alloc's spills got, in ROM slot order (the pairing frame
    prints), and whether the pairing is physical."""
    slots = frame_slots(wd, func)
    pair, physical, _ = frame_slot_pairs(rows)
    order = [pair[a] for a in sorted(pair) if pair[a] in slots and slots[pair[a]][2] > 0]
    # a pseudo reload evicts from a hard register gets its slot later, out of pseudo order
    return [slots[b][0] for b in order if slots[b][3] < 0], physical is not None


def cmd_preorder(src, func, env):
    """The ROM's stack-slot order of PRE's spilled field addresses against gcse's hash table: the model
    check on the draft, the slots out of order, and the table sizes and pseudo renumberings that give
    the ROM's order (tools/scope/PRE_STACK_ORDER.md)."""
    n, info = score(src, func, env, full=True)
    if n == 0:
        print(f"{func}: MATCH")
        return 0
    wd = info["wd"]
    rows = json.load(open(os.path.join(wd, "diff.json")))
    chain, physical = frame_pre_chain(wd, func, rows)
    if not chain:
        sys.exit(f"{func}: reload gave no pseudo a stack slot in the draft (see `frame`)")
    print(f"{func}: PRE stack-slot order"
          + ("" if physical else " (slots paired by aligned uses, not physically: confirm with `frame`)"))
    for ln in pre_order_report(wd, func, chain, src, full=True):
        print(ln)
    return 1


def use_only_pseudos(before, after):
    """Pseudos whose real operations disappeared, leaving only standalone USEs.

    A surviving SET, CLOBBER, subreg use, or executable operand disqualifies the
    pseudo. Do not infer an eliminated value from an absent or incomplete dump.
    """
    reg = re.compile(r"\(reg(?:/[a-z]+)*:\w+ (\d+)\)")
    direct_use = re.compile(r"^\(use \(reg(?:/[a-z]+)*:\w+ (\d+)\)\)$")
    real_before = set()
    for _, _, rtl in before:
        if not direct_use.fullmatch(rtl or ""):
            real_before.update(int(x) for x in reg.findall(rtl or ""))
    uses, other = {}, set()
    for uid, _, rtl in after:
        match = direct_use.fullmatch(rtl or "")
        if match:
            uses.setdefault(int(match.group(1)), []).append(uid)
        else:
            other.update(int(x) for x in reg.findall(rtl or ""))
    return {p: uids for p, uids in uses.items()
            if p >= 22 and p in real_before and p not in other}


def cmd_frame(src, func, env):
    """The stack frame side by side: each ROM stack slot, the corresponding draft slot, and the pseudo
    (C variable) reload put there, in the order reload gave the slots out. Use physical offsets when
    only SP displacements differ; otherwise infer correspondence from aligned insns. Reload gives
    a slot to each pseudo global alloc left without a register, in pseudo-number order (the order the
    variables and temporaries were created), at rising offsets; pseudos it evicts later come after."""
    n, info = score(src, func, env, full=True)
    if n == 0:
        print(f"{func}: MATCH")
        return 0
    wd = info["wd"]
    with open(os.path.join(wd, "diff.json")) as stream:
        rows = json.load(stream)
    slots, names = frame_slots(wd, func), pseudo_names(wd, func)
    if not slots:
        path = os.path.join(wd, "names.txt")
        any_s = os.path.exists(path) and any(ln.startswith("S ") for ln in open(path))
        uses_sp = any(SP_SLOT.search(r[k] or "") for r in rows for k in ("rom", "draft"))
        if not any_s and uses_sp and not os.path.exists(path):
            sys.exit("no names.txt from this compile: rebuild scope's agbcc (sh tools/scope/build_agbcc.sh)")
        if rom_constant_slots(rows):
            print(f"{func}: reload gave no pseudo a stack slot in the draft; the ROM spills a constant:")
            frame_constant_slots(src, func, env, wd, rows, {}, {})
            return 1
        sys.exit(f"{func}: reload gave no pseudo a stack slot in the draft"
                 + ("; the sp accesses are locals that live in memory (arrays, structs, address-taken"
                    " variables: their order is declaration order) or outgoing call arguments, not spills"
                    if uses_sp else "; neither side uses the stack beyond pushes"))
    size = lambda side: next((int(m.group(1), 0) for r in rows for m in [re.match(r"sub sp, #(\S+)$", r[side] or "")] if m), 0)
    pair, physical_pair, rom_seen = frame_slot_pairs(rows)

    def who(o):
        if o not in slots:
            return "", ""
        ps, _, seq, frm = slots[o]
        nm = names.get(ps)
        if not nm:
            v, ln = pseudo_value(wd, ps)
            nm = f"[{v}]" + (f" line {ln}" if ln else "") if v else "-"
        return f"{ps}", nm + ("" if seq != -1 else " (stack parameter)") + (f" (evicted from r{frm})" if seq > 0 and frm >= 0 else "")
    print(f"{func}: frame {size('rom'):#x} in the ROM, {size('draft'):#x} in the draft (sub sp)")
    if physical_pair is not None:
        print("  Slot correspondence uses identical instruction offsets; only SP displacements differ.")
    print(f"  {'ROM':9} {'draft':9} {'pseudo':>6}  value (slots are given out in pseudo order)")
    for a in sorted(rom_seen):
        b = pair.get(a)
        ps, nm = who(b) if b is not None else ("", "")
        mark = " " if b == a else "!"
        print(f"{mark} sp+{a:<#6x} {('sp+%#x' % b) if b is not None else '?':9} {ps:>6}  {nm}")
    extra = sorted(set(slots) - set(pair.values()))
    for b in extra:
        ps, nm = who(b)
        print(f"+ {'':9} sp+{b:<#6x} {ps:>6}  {nm}  (the ROM has no slot for this)")
    use_only = use_only_pseudos(insn_list(wd, "flow"), insn_list(wd, "lreg"))
    for b in extra:
        ps = slots[b][0]
        if ps not in use_only or slots[b][2] == -1:
            continue
        print(f"  sp+{b:#x}: pseudo {ps} has no executable read or write before allocation;"
              f" only standalone USE insns {', '.join(map(str, use_only[ps]))} remain.")
        print("    Its real operations disappeared after flow. combine's distribute_notes can"
              " preserve a deleted input this way, keeping it live and giving it an unused spill"
              " slot. Compare flow/combine/lreg; split-half union construction is one known"
              " source (README facts 48 and 173). Initializing the union can remove the USE but"
              " also restore constant equivalence, changing allocation.")
    order = [pair[a] for a in sorted(pair) if pair[a] in slots and slots[pair[a]][2] > 0]
    want = [slots[b][0] for b in order]
    if want != sorted(want):
        if physical_pair is not None:
            print("\nPhysical slot correspondence gives this pseudo order:")
        else:
            print("\nAligned slot uses suggest this pseudo creation order; confirm the slot identities"
                  " when instruction structure differs:")
        print("  " + " < ".join(f"{slots[b][0]} {names.get(slots[b][0], '')}".strip() for b in order))
        print("\nPRE makes its field-address pseudos in gcse hash-table order, (bucket, index): for"
              " (plus:SI reg const) the bucket is (13772 + reg + offset) % T, T = max(11, N // 2) | 1"
              " (tools/scope/PRE_STACK_ORDER.md). Against the draft's table:")
        for ln in pre_order_report(wd, func, [slots[b][0] for b in order if slots[b][3] < 0], src):
            print(ln)
        print("  `scope.py FILE.c preorder` lists every slot's key and every cut.")
    if extra:
        print(f"\n{len(extra)} draft slot(s) the ROM does not have: those values need a register in the ROM's"
              " allocation, or do not exist there (a temporary the ROM's C does not make).")
    frame_constant_slots(src, func, env, wd, rows, pair, slots)
    return 1


def frame_constant_slots(src, func, env, wd, rows, pair, slots):
    """For each ROM slot that holds a pool constant (stored once, right after its `ldr rN, =C`) and that
    the draft gives no slot: the draft pseudos with that constant as REG_EQUIV, and whether the build
    matches when they have none (AGBCC_NOEQUIV, a diagnostic knob). Reload rematerializes a spilled
    pseudo with a constant equivalence; only one without gets a stack slot."""
    consts = rom_constant_slots(rows)
    todo = {o: c for o, c in consts.items() if pair.get(o) not in slots}
    if not todo:
        return
    eq = equiv_constants(wd)
    pn = pseudo_names(wd, func)
    by_addr = {}
    for n, (a, _) in elf_syms().items():
        if not n.startswith(("_", "$")) and not n.endswith("__addr"):
            by_addr.setdefault(a & ~1, n)
    for o in sorted(todo):
        v, at, reads = todo[o]
        label = f" ({by_addr[v]})" if v in by_addr else ""
        print(f"\nsp+{o:#x} holds the constant {v:#x}{label}: the ROM stores it once, at {at} right after"
              f" loading it, and reads it back at {', '.join(reads)}.")
        holders = [(p, u, t) for p, u, vv, t in eq if vv == v]
        if not holders:
            print("  No draft pseudo has it as REG_EQUIV; the draft computes or rematerializes it some other way.")
            continue
        print("  In the draft, " + ", ".join(f"pseudo {p} (" + (f"{pn[p]}, " if pn.get(p) else "") + f"set at insn {u})"
                                              for p, u, _ in holders)
              + (" has" if len(holders) == 1 else " have") + " it as REG_EQUIV, so reload loads the constant"
              " again at each use when it spills, and gives it no slot.")
        hard = dispositions(wd)
        copies = equiv_copies(wd, {p for p, _, _ in holders})
        for x, u, p in copies:
            where = (f"has a slot at sp+{next(o for o, s in slots.items() if s[0] == x):#x}"
                     if any(s[0] == x for s in slots.values())
                     else f"keeps r{hard[x]}" if hard.get(x, -1) >= 0 else "has no register")
            print(f"  Pseudo {x}" + (f" ({pn[x]})" if pn.get(x) else "") + f" is a copy of pseudo {p} (insn {u})"
                  f" with no equivalence, so when it spills it gets a slot of its own. The ROM's slot may be"
                  f" this copy's, evicted by reload, with {p} rematerialized into it (`ldr rN, =CONST` right"
                  f" before the store). In the draft it {where}; if it keeps a register, the slot is a"
                  " register-pressure difference rather than an equivalence one (080BF0E4).")
        knob = ",".join(str(p) for p, _, _ in holders)
        base = fast_score(src, func, env)
        base_shape = getattr(fast_score, "shape", None)
        r = fast_score(src, func, dict(env or {}, AGBCC_NOEQUIV=knob))
        if r is not None:
            n, text = r
            was = f" (without it: {base[1]}, shape {base_shape})" if base is not None and base[0] else ""
            print(f"  With AGBCC_NOEQUIV={knob} (diagnostic only): "
                  f"{text if n == 0 else text + f', shape {fast_score.shape}'}{was}.")
        print("  A constant gets a slot only when update_equiv_regs gives it no equivalence: a non-constant set"
              " of the same variable first (README fact 20), or a union initializer's CLOBBER that a loop keeps"
              " alive (fact 21; in straight-line code flow deletes the dead CLOBBER first).")
        if copies:
            continue
        print("  Try first: a local `union { const u16 *table; u16 halves[2]; }` with the halves stored"
              " separately (`u.halves[0] = (u16)ADDR; u.halves[1] = ADDR >> 16;`), read through an inline"
              " that takes `&u` (`return source->table;`). Only combine folds the halves into the constant,"
              " and it adds no REG_EQUAL note, so there is nothing to make a REG_EQUIV from (fact 48;"
              " 081EEECC, 082335F0, 08234868).")


def cmd_shape(src, func, env):
    """The diff with low registers blanked: only hunks where the order or the instructions themselves
    differ, each with its C lines. Register choice is set aside; `why all` explains what is left."""
    n, info = score(src, func, env, full=True)
    if n == 0:
        print(f"{func}: MATCH")
        return 0
    rows = json.load(open(os.path.join(info["wd"], "diff.json")))
    rom = [r for r in rows if r["rom"]]
    dr = [r for r in rows if r["draft"]]
    key = lambda t: re.sub(r"func\+0x[0-9A-F]+", "->", norm_insn(t))
    sm = difflib.SequenceMatcher(None, [key(r["rom"]) for r in rom], [key(r["draft"]) for r in dr], autojunk=False)
    ops = [o for o in sm.get_opcodes() if o[0] != "equal"]
    nr = sum(i2 - i1 for _, i1, i2, _, _ in ops)
    nd = sum(j2 - j1 for _, _, _, j1, j2 in ops)
    print(f"{func}: shape {nr + nd} ({nr} ROM / {nd} draft insns out of place or different, low registers"
          f" blanked) in {len(ops)} hunk(s); {count_text(rows)} with registers")
    for tag, i1, i2, j1, j2 in ops:
        lines = sorted({r["line"] for r in dr[j1:j2] if r["line"]} | {r["line"] for r in dr[max(0, j1 - 1):j1 + 1] if r["line"]},
                       key=lambda x: int(x) if str(x).isdigit() else 0)
        at = rom[i1]["rom_addr"] if i1 < len(rom) else "end"
        print(f"\n@ ROM {at}  C line(s) {', '.join(map(str, lines)) or '?'}  ({tag})")
        for k in range(max(i2 - i1, j2 - j1)):
            a = rom[i1 + k]["rom"] if i1 + k < i2 else ""
            b = dr[j1 + k]["draft"] if j1 + k < j2 else ""
            ln = dr[j1 + k]["line"] if j1 + k < j2 else ""
            print(f"  {a:34} {b:34} {ln}")
    print(f"\nnext: FILE.c why all (registers and moves) | try V.c...")
    return 1


def tree_prototype(name):
    """(definition head, file) from the first declaration of NAME in include/, else in src/ (a caller's
    own prototype); (None, None) when nothing declares it."""
    import land
    files = sorted(land.sources(ROOT), key=lambda p: not p.endswith(".h"))
    pat = re.compile(r"\b%s\s*\(" % re.escape(name))
    for p in files:
        text = open(p).read()
        if pat.search(text):
            head = land.prototype([text], name)
            if head:
                return head, os.path.relpath(p, ROOT)
    return None, None


def cmd_new(target):
    """Open FUNC for writing: a draft in build/scope/work/ that compiles and scores right away. A function
    in a unit gets a copy of the unit with an empty definition in place of its INCLUDE_ASM (landing merges
    it back); a function with no file gets the C of the matched function most like it (`like`, when that
    covers at least half its rare windows), renamed, or an empty definition."""
    import land
    import progress
    import structure
    funcs, sizes = progress.load_functions()
    name = resolve_target(target, funcs)
    addr = dict(funcs).get(name)
    if addr is None:
        sys.exit(f"{target}: not in the function inventory")
    status, files = code_status()
    if status.get(name) != "undrafted":
        sys.exit(f"{name} is {status.get(name)} in {files.get(name)}: work on that file")
    kind, dest, asm_name = land.where(ROOT, name, addr)
    draft, base = work_paths(name)
    if os.path.exists(draft):
        refresh_workspace(os.path.relpath(draft, ROOT))
        print(f"{name}: {os.path.relpath(draft, ROOT)} exists; continuing it (delete it to start over)")
        # Harvest also visits existing workspaces: their current bytes, not the
        # mere presence of a workspace, decide whether a worker is necessary.
        r = fast_score(os.path.relpath(draft, ROOT), name, {})
        if r is not None:
            print(f"  now: {r[1]}, shape {fast_score.shape if r[0] else 0}")
        return 0
    os.makedirs(os.path.dirname(draft), exist_ok=True)
    seed = "an empty definition"
    if kind == "unit":
        text = open(os.path.join(ROOT, dest)).read()
        open(base, "w").write(text)
        incs = re.findall(r'^#include "([^"]+)"', text, re.M)
        hdrs = [open(os.path.join(ROOT, "include", h)).read() for h in incs if os.path.exists(os.path.join(ROOT, "include", h))]
        out = land.stub_unit(text, asm_name, name, hdrs)
        if re.search(r"^void %s\(void\)\n\{\n\}" % re.escape(name), out, re.M):
            # nothing in the unit or its headers declares it: a caller elsewhere may
            head, where_ = tree_prototype(name)
            if head and head != f"void {name}(void)":
                out = re.sub(r"^void %s\(void\)\n" % re.escape(name), head + "\n", out, count=1, flags=re.M)
                seed += f" with the signature {where_} declares"
    else:
        out = None
        best = next(iter(structure.similar(name, like_index(), status, like_tables())), None)
        if best and best[1] >= 0.5 and files.get(best[2]):
            twin, tfile = best[2], files[best[2]]
            ttext = open(os.path.join(ROOT, tfile)).read()
            defined = progress.c_functions(os.path.join(ROOT, tfile), with_asm=False)
            tname = twin if twin in defined else next((d for d in defined if d == f"sub_{dict(funcs)[twin]:08X}"), None)
            if tname:
                out = land.seed_from_twin(ttext, tname, name, [d for d in defined if d != tname])
                seed = f"{twin}'s C ({tfile}, covers {best[1]:.0%} of its rare windows), renamed"
                diffs = twin_differences(twin, name, funcs, sizes)
                pins_ = len(re.findall(r'\basm\("(?:r\d+|sb|sl|fp|ip)"\)', out))
                note = ([f"/* scope: seeded from {twin} ({tfile}); its ROM and {name}'s differ in:"]
                        + [f"   {d}" for d in diffs or ["nothing scope compares (calls, literals, immediates)"]]
                        + ([f"   The twin's C has {pins_} register pin(s): try without them (`pins`)."] if pins_ else [])
                        + ["   The twin's comments and #define alias describe the twin, not this function. */"])
                sp = land.definition_span(out, name)
                if sp is None:  # many matched twins define FriendlyName via a sub_ADDR alias
                    aliases = re.findall(r"^#define[ \t]+(\w+)[ \t]+%s[ \t]*(?://[^\n]*)?$"
                                         % re.escape(name), out, re.M)
                    sp = next((p for a in aliases if (p := land.definition_span(out, a))), None)
                at = sp[0] if sp else 0
                out = (out[:at] + "\n".join(note) + f"\n// scope: write {name} here (`scope.py rom {name}`)\n"
                       + out[at:])
                for d in diffs:
                    print(f"  twin difference: {d}")
        if out is None:
            head, where_ = tree_prototype(name)
            if where_:
                seed += f" with the signature {where_} declares"
            out = (f'#include "global.h"\n\n// scope: write {name} here (`scope.py rom {name}`)\n'
                   f"{head or f'void {name}(void)'}\n{{\n}}\n")
    g = ghidra_c(addr)
    if g:  # a reading aid inside the stub: Ghidra's types and control flow, never matching C
        out = out.replace(f"// scope: write {name} here", "/* Ghidra's pseudo-C (a reading aid):\n"
                          + g.replace("*/", "* /") + "*/\n" + f"// scope: write {name} here", 1)
        seed += " (with Ghidra's pseudo-C as a comment)"
    open(draft, "w").write(out)
    rel = os.path.relpath(draft, ROOT)
    print(f"{name} @ {addr:08X}, {sizes[name]} bytes, {kind}: lands in {dest}"
          + ("; ARM: scope cannot compile it (Thumb agbcc only), use tools/check.py" if is_arm(name, addr) else ""))
    print(f"  draft {rel}: {seed}")
    r = fast_score(rel, name, {})
    if r is not None:
        print(f"  now: {r[1]}, shape {fast_score.shape if r[0] else 0}")
    print(f"next: scope.py {rel}  |  rom {name}  |  {rel} try V.c...  |  land {name} [--name NEW]")
    return 0


def cmd_land(target, draft=None, new_name=None, rom=False, note=None, nonmatching=False, allow_pins=False):
    """Put a matching draft into the source tree: merged into its unit, or a new single-function file (a hidden
    function also gets its replacement end). Then the concession marker, clang-format, a check of
    every C function in the landed file, and optionally the name and a whole-ROM build.
    NONMATCHING: a draft that does not match yet goes in as `#ifdef NONMATCHING` C with its fuzzy
    score, and the default build keeps the INCLUDE_ASM (docs/WORKER.md); the function counts as drafted."""
    import land
    import progress
    funcs, sizes = progress.load_functions()
    name = resolve_target(target, funcs)
    addr = dict(funcs).get(name)
    if addr is None:
        sys.exit(f"{target}: not in the function inventory")
    wdraft, base = work_paths(name)
    draft = draft or wdraft
    text0 = open(draft).read()
    if new_name and not land.definition_span(text0, name) and land.definition_span(text0, new_name):
        # a draft that already spells FUNC by its proposed --name: land it under FUNC, then rename
        draft = os.path.splitext(os.path.abspath(draft))[0] + ".as_func.c"
        open(draft, "w").write(re.sub(r"\b%s\b" % re.escape(new_name), name, text0))
        print(f"{name}: the draft defines it as {new_name}; landing it under {name}, then renaming")
    rel = os.path.relpath(os.path.abspath(draft), ROOT)
    registered = register_draft_functions(name, addr, sizes, draft)
    if registered:
        funcs, sizes = progress.load_functions()
    try:
        n, info = score(rel, name, {})
        if n != 0 and not nonmatching:
            sys.exit(f"{name}: {rel} does not match ({info.get('counts')}); nothing landed"
                     " (`land FUNC --nonmatching` lands it as a draft)")
    except BaseException:
        for p, t in registered.items():
            open(p, "w").write(t)
        raise
    if n == 0 and nonmatching:
        nonmatching = False
        print(f"{name}: the draft matches; landing it as exact C")
    kind, dest, asm_name = land.where(ROOT, name, addr)
    if new_name:  # a name that cannot be applied fails before anything is written
        try:
            land.rename(ROOT, addr, name, new_name, dry=True)
        except ValueError as e:
            sys.exit(f"{name}: {e}; nothing landed")
    path = os.path.join(ROOT, dest)
    text = open(os.path.abspath(draft)).read()
    # a draft that kept FUNC's NONMATCHING wrapper (a blocked submission) lands as plain C, wrapped again below
    text = land.unwrap(text, name, f"{addr:08X}") or text
    before = {path: open(path).read() if os.path.exists(path) else None}
    before.update(registered)  # the inventory as it was before the draft's hidden functions were registered
    if kind == "unit":
        cur = before[path]
        if not os.path.exists(base):
            # no record of the unit the draft started from: take the draft whole only if, outside
            # FUNC, it is the unit as it is now (else it would undo neighbors that landed since)
            rest = land.without_definition(text, name)
            now = re.sub(r'^INCLUDE_ASM\("[^"]*", %s\);\n' % re.escape(asm_name or name), "", cur, flags=re.M)
            if asm_name is None:  # FUNC matches already (a depin): its current C is what the draft replaces
                now = land.without_definition(now, name)
            import split
            alone = split.c_functions(path) == [name] and split.c_functions(os.path.abspath(draft)) == [name]
            if alone and land.context_key(rest) != land.context_key(now):
                # a unit that holds FUNC alone (a single-function file): no neighbor can be undone, so a depin
                # draft that also rewrote the file's helpers, types or marker lands whole
                print(f"{name}: {dest} holds {name} alone; the draft replaces the whole file")
            elif land.context_key(rest) != land.context_key(now):
                added = land.only_additions(now, rest)
                if added is None:
                    sys.exit(f"{name}: no workspace base for {rel}, and outside {name} it differs from {dest};"
                             " land by hand (or reopen with `new`)")
                print(f"{name}: the draft adds {added} line(s) outside {name} (a new helper or declaration);"
                      " everything else there is the unit as it is now")
        else:
            alone = False
        merged = text if alone else land.merge(cur, open(base).read() if os.path.exists(base) else cur, text)
        if merged is None:
            sys.exit(f"{name}: {dest} changed since `new` in a way that conflicts with the draft; land by hand")
        text = merged
    elif before[path] is not None:
        sys.exit(f"{name}: {dest} exists already")
    else:
        # a new file holds FUNC (and any hidden neighbor written alongside it). A body of a function that
        # already has a file (a stale twin seed's neighbors) would define it twice and break split.py
        status, _ = code_status()
        names = {a: f for f, a in funcs}
        def owned(f):
            m = re.fullmatch(r"sub_([0-9A-F]{8})", f)
            return status.get(names.get(int(m.group(1), 16), f) if m else f, "undrafted") != "undrafted"
        stale = [f for f in progress.c_functions(os.path.abspath(draft), with_asm=False) if f != name and owned(f)]
        if stale:
            text = land.seed_from_twin(text, name, name, stale)
            print(f"{name}: dropped {', '.join(stale)} from the draft (defined in other files already)")
    text = re.sub(r"^// scope: (?:write|put) .*\n", "", text, flags=re.M)
    text = re.sub(r"/\* Ghidra's pseudo-C \(a reading aid\):\n.*?\*/\n", "", text, flags=re.S)
    text = re.sub(r"/\* scope: seeded from .*?\*/\n", "", text, flags=re.S)
    if nonmatching:
        text = land.wrap_nonmatching(text, name, asm_name or name, info.get("fuzzy", 0.0), info.get("shape"))
        if text is None:
            sys.exit(f"{name}: no definition of {name} in {rel}")
    text, pins, bars = land.concessions(text, path)
    if not nonmatching and not allow_pins:
        added = land.added_concessions(open(path).read() if os.path.exists(path) else "", text, path)
        if any(added):
            sys.exit(land.pin_refusal(name, *added, dest))
    new_warnings, warning_comparison_error = land.added_warnings(
        open(path).read() if os.path.exists(path) else "", text, path)
    if new_warnings:
        print(land.warning_note(name, new_warnings), file=sys.stderr)
    if warning_comparison_error:
        print(f"{name}: compiler warning comparison unavailable. The {warning_comparison_error} "
              "source could not compile with the current headers.", file=sys.stderr)

    def remember(p):
        if p not in before:
            before[p] = open(p).read() if os.path.exists(p) else None

    def restore():
        if getattr(restore, "committed", False):  # validated and named: later steps (the ROM build) keep it
            return
        for p, t in before.items():
            if t is None:
                if os.path.exists(p):
                    os.remove(p)
            elif not os.path.exists(p) or open(p).read() != t:
                open(p, "w").write(t)
    restore.remember = remember
    try:
        return land_write(name, addr, kind, dest, path, text, info, nonmatching, funcs, sizes, restore,
                          pins, bars, new_name, note, rom, wdraft, base, draft, old_text=before[path])
    except BaseException:
        # any failure after the first write (a compile error in the check, a format crash, ^C) puts the
        # tree back as it was; land_write restores and exits itself for a plain mismatch
        restore()
        raise


def register_draft_functions(name, addr, sizes, draft):
    """A draft can define functions the inventory does not list yet, inside FUNC's extent (code the
    disassembler left in one block): `sub_ADDR`, or a `#define NAME sub_ADDR` alias. Each one that starts
    with a `push {..., lr}` is added to the inventory (tools/add_function.py). Returns {csv path: text before}."""
    import progress
    at = {a for _, a in progress.load_functions()[0]}
    rom = rom_bytes()
    found = []
    for f in progress.c_functions(os.path.abspath(draft), with_asm=False):
        m = re.fullmatch(r"sub_([0-9A-F]{8})", f)
        a = int(m.group(1), 16) if m else None
        if f == name or a is None or a in at or not addr < a < addr + sizes.get(name, 0) or a % 2:
            continue
        if rom[off(a) + 1] == 0xB5:  # push {..., lr}
            found.append(a)
    if not found:
        return {}
    path = str(progress.INVENTORY)
    before = {path: open(path).read()}
    subprocess.run([sys.executable, os.path.join(ROOT, "tools", "add_function.py")] + [f"{a:08X}" for a in found],
                   cwd=ROOT, check=True)
    print(f"{name}: registered " + ", ".join(f"sub_{a:08X}" for a in found) + f" in {name}'s block")
    return before


def land_write(name, addr, kind, dest, path, text, info, nonmatching, funcs, sizes, restore, pins, bars,
               new_name, note, rom, wdraft, base, draft, old_text=None):
    import land
    import progress
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, "w").write(text)
    fmt = os.path.join(ROOT, "build", "venv", "bin", "clang-format")
    # only the lines the landing changed (the whole file when it is new): the unit's other functions
    # keep their hand formatting
    cmd = land.format_command(fmt if os.path.exists(fmt) else "clang-format", path,
                              land.changed_line_ranges(old_text, text))
    if cmd:
        subprocess.run(cmd, cwd=ROOT, check=True)
    bad = []
    names = progress.c_functions(path, with_asm=False)
    if len(names) > 1 and not nonmatching:
        import unit_check
        addresses = dict(funcs)
        expected = {f: (addresses[rom_name(dest, f)], sizes[rom_name(dest, f)]) for f in names}
        if unit_check.stock_match(dest, expected, elf_syms(), rom_bytes()):
            names = []
    for f in names:
        k, inf = score(dest, f, {})
        if k != 0:
            bad.append(f"{f}: {inf.get('counts')}")
    if bad:
        restore()
        sys.exit(f"{name}: after landing, {dest} has functions that do not match ({'; '.join(bad[:4])});"
                 " restored")
    if nonmatching:  # the project's fuzzy figure (progress.py reads it); the system python3, as check.py runs in CI
        subprocess.run(["python3", "tools/check.py", dest, "--nonmatching", "--record"], cwd=ROOT,
                       capture_output=True)
        m = re.search(r"#ifdef NONMATCHING\n// fuzzy: ([\d.]+)%\n(?:.*\n){0,3}?[^\n]*\b" + re.escape(name) + r"\(",
                      open(path).read())
        info["fuzzy"] = float(m.group(1)) if m else info.get("fuzzy", 0.0)
    print(f"{name}: landed in {dest} ({kind}; {pins} pins, {bars} barriers in the file)"
          + (f"; NONMATCHING draft, fuzzy {info.get('fuzzy', 0.0):.1f}%" if nonmatching else ""))
    if new_name:
        # The landed draft may add local aliases absent during early validation.
        # Discover every actual rename write now, and journal it before mutation.
        for rel, _ in land.rename(ROOT, addr, name, new_name, note=note, dry=True):
            restore.remember(os.path.join(ROOT, rel))
        cmd_rename(name, new_name, note)
        name = new_name
    restore.committed = True
    if rom:
        r = subprocess.run(["make", "-j8"], cwd=ROOT, capture_output=True, text=True)
        ok = "build/boktai3.gba: OK" in r.stdout.splitlines()
        print("build/boktai3.gba: OK" if ok else "ROM build FAILED:\n" + "\n".join((r.stdout + r.stderr).splitlines()[-12:]))
        if not ok:
            return 1
    for p in (wdraft, base):
        if os.path.exists(p) and os.path.abspath(draft) == wdraft:
            os.replace(p, p + ".landed")
    return 0


def cmd_rename(target, new, note=None):
    """Name a function: its functions.csv row and every spelling of the old name or label in src/ and
    include/. Hidden functions work too (split.py names them from the csv)."""
    import land
    import progress
    funcs, _ = progress.load_functions()
    name = resolve_target(target, funcs)
    addr = dict(funcs).get(name)
    if addr is None:
        sys.exit(f"{target}: not in the function inventory")
    mode = "arm" if any(a == addr and m == "arm" for a, m in arm_starts()) else "thumb"
    try:
        changed = land.rename(ROOT, addr, name, new, mode=mode, note=note)
    except ValueError as e:
        sys.exit(str(e))
    print(f"{name} -> {new}: " + ", ".join(f"{f} ({k})" for f, k in changed))
    print("  names reach the ROM link: run `make` (or `land ... --rom`) before committing")
    return 0


def arm_starts():
    """[(addr, 'arm')] from functions.csv, read once per command."""
    if "arm_starts" not in _MEMO:
        import csv as _csv
        with open(os.path.join(ROOT, "symbols", "functions.csv"), newline="") as f:
            _MEMO["arm_starts"] = [(int(r["addr"], 16), r["mode"]) for r in _csv.DictReader(f) if r["mode"] == "arm"]
    return _MEMO["arm_starts"]


def cmd_todo(show, order):
    """Phase-1 work list: undrafted functions, most matched prior art first."""
    import structure
    import progress
    funcs, sizes = progress.load_functions()
    status, _ = code_status()
    import land
    index = land.include_asm_index(ROOT)
    arm = {n for n, a in funcs if status.get(n) == "undrafted" and is_arm(n, a, index)}
    return structure.todo(like_index(), status, funcs, sizes, progress.load_asm_ranges(), show, order,
                          like_tables(), arm)


def cmd_twins(show, everything):
    """Functions not yet exact, each with its closest matched relative: where a twin's C may carry over."""
    import structure
    import progress
    funcs, sizes = progress.load_functions()
    status, files = code_status()
    try:
        pinned = progress.collect_pinned(funcs, os.path.join(ROOT, "src"))
    except Exception:  # the pin marks are a convenience; the ranking stands without them
        pinned = set()
    return structure.twins(like_index(), status, funcs, sizes, files, pinned, show, everything, like_tables())


def cmd_like(target, show):
    import structure
    import progress
    funcs, sizes = progress.load_functions()
    elf = os.path.join(ROOT, "build", "boktai3.elf")
    index = cached("like_index", [elf, os.path.join(ROOT, "symbols", "functions.csv"),
                                  os.path.join(ROOT, "symbols", "progress_functions.csv")],
                   lambda: structure.build_index(funcs, sizes, rom_bytes(), decode, rom_pool_ranges))
    target = resolve_target(target, funcs)
    status, files = code_status()
    return structure.like(target, index, status, files, show, like_tables())


def cmd_serve():
    """The resident scope: warm caches in this process, one forked child per command (children can run
    side by side and borrow idle agbcc prefixes). Restarts after implementation or compiler changes.
    Exits after SCOPE_SERVE_IDLE seconds (default 1800) without a command."""
    global _PREFIX_POOL
    import signal
    import traceback
    import prefix_pool
    code_files = [os.path.abspath(__file__), os.path.join(HERE, "fast.py"),
                  os.path.join(HERE, "artifacts.py"), os.path.join(HERE, "prefix_pool.py"), INSTR]  # INSTR: a rebuilt compiler
    def versions():
        return [(st.st_ino, st.st_mtime_ns, st.st_ctime_ns, st.st_size)
                for st in map(os.stat, code_files)]

    stamp = versions()
    if os.path.exists(SOCK):
        probe_sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        try:
            probe_sock.connect(SOCK)
            print("a scope server is already running")
            return 0
        except OSError:
            os.remove(SOCK)
        finally:
            probe_sock.close()
    srv = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    srv.bind(SOCK)
    try:
        srv.listen(16)
        elf_syms(), inventory(), rom_bytes()  # warm only after this process owns the listener
    except BaseException:
        srv.close()
        os.remove(SOCK)
        raise
    try:
        _PREFIX_POOL, _ = prefix_pool.start(INSTR, CACHE, listener=srv)
    except OSError:  # a private server per command still works
        _PREFIX_POOL = None
    # Import the array library once. All alignment computations remain
    # in the command children, after the fork.
    import numpy  # noqa: F401
    srv.settimeout(int(os.environ.get("SCOPE_SERVE_IDLE", "1800")))
    signal.signal(signal.SIGCHLD, signal.SIG_IGN)  # children are never waited for
    print(f"scope server {os.getpid()} on {SOCK}", flush=True)
    while True:
        try:
            conn, _ = srv.accept()
        except socket.timeout:
            break
        if versions() != stamp:
            conn.sendall(b"\0SCOPE-EXIT RESTART\n")
            conn.close()
            srv.close()
            os.remove(SOCK)
            os.execv(sys.executable, [sys.executable, os.path.abspath(__file__), "serve"])
        if os.fork():
            conn.close()
            continue
        srv.close()
        signal.signal(signal.SIGCHLD, signal.SIG_DFL)  # this command waits for its own subprocesses
        code = 1
        try:
            f = conn.makefile("rb")
            req = json.loads(f.readline())
            os.chdir(req["cwd"])
            for k in [k for k in os.environ if k.startswith(FORWARD)]:
                del os.environ[k]
            os.environ.update(req["env"])
            os.environ["SCOPE_IN_SERVER"] = "1"
            global WORK
            WORK = os.path.join(ROOT, "build", "scope", os.environ.get("SCOPE_RUN", ""))
            _FAST.clear()  # the parent's agbcc servers are not this child's
            sys.stdout.flush()
            os.dup2(conn.fileno(), 1)
            os.dup2(conn.fileno(), 2)
            sys.stdout = os.fdopen(1, "w", buffering=1, closefd=False)
            sys.stderr = sys.stdout
            sys.argv = [os.path.abspath(__file__)] + req["argv"]
            try:
                code = _run() or 0
            except SystemExit as e:
                if isinstance(e.code, int) or e.code is None:
                    code = e.code or 0
                else:
                    print(e.code)
                    code = 1
            except Exception:
                traceback.print_exc()
            sys.stdout.flush()
            for fs in _FAST.values():
                fs.close()
        finally:
            try:
                os.write(1, f"\0SCOPE-EXIT {code}\n".encode())
            except OSError:
                pass
            os._exit(0)
    srv.close()
    if _PREFIX_POOL is not None:
        _PREFIX_POOL.close()
    if os.path.exists(SOCK):
        os.remove(SOCK)
    return 0


def c_change(base_lines, path):
    """'lines 105-112 (+3 -1)': where a variant's text differs from the base file."""
    other = open(path).read().splitlines()
    sm = difflib.SequenceMatcher(None, base_lines, other, autojunk=False)
    ops = [o for o in sm.get_opcodes() if o[0] != "equal"]
    if not ops:
        return "same text"
    plus = sum(j2 - j1 for _, _, _, j1, j2 in ops)
    minus = sum(i2 - i1 for _, i1, i2, _, _ in ops)
    lo, hi = ops[0][3] + 1, max(ops[-1][4], ops[-1][3] + 1)
    return f"lines {lo}-{hi} (+{plus} -{minus})" if lo != hi else f"line {lo} (+{plus} -{minus})"


def is_snippet(base_lines, text, func, canonical_names=None):
    """Is TEXT a `put` snippet rather than a whole copy of the workspace: it lacks a function or
    INCLUDE_ASM the workspace has besides FUNC, or the workspace's #include lines. A static helper
    (`static inline` or `inline static`) the variant drops, e.g. for a shared header's, does not count.
    Known address labels and their inventory names refer to the same function."""
    base = "\n".join(base_lines)
    canonical_names = canonical_names or {}

    def defined(t):
        names = (set(re.findall(r"^(?!(?:inline\s+|__inline__\s+)*static\b)[A-Za-z_][^\n;=(){}]*?\b(\w+)\s*\([^;{}]*\)\s*\{", t, re.M))
                 | set(re.findall(r"INCLUDE_ASM\([^,]+,\s*(\w+)\)", t)))
        return {canonical_names.get(name, name) for name in names}

    if (defined(base) - {canonical_names.get(func, func)}) - defined(text):
        return True
    return bool(re.search(r"^#include", base, re.M)) and not re.search(r"^#include", text, re.M)


def try_row(mark, counts, name, change):
    """One `try` result row. Rows are sorted best first, so the variant is named at the front (its
    file's base name, or the knob): with the full path only at the end of a long line, a reader who
    cut the line short took the first row for the first variant given and landed the wrong one."""
    short = name if change == "knob" else os.path.basename(name)
    tail = "" if change == "knob" else f"  [{change}]  {name}"
    return f"  {mark:6} {short:18} {counts:44}{tail}".rstrip()


def cmd_try(src, func, variants, env):
    """Score each variant (a whole-file .c, or one KNOB=V) through the fork server, best first."""
    import progress

    t0 = time.perf_counter()
    base_n, base_info = score(src, func, env)
    rows = []
    base_lines = open(os.path.join(ROOT, src)).read().splitlines()
    functions, _ = progress.load_functions()
    canonical_names = {f"sub_{addr:08X}": name for name, addr in functions}
    for v in variants:
        if "=" in v and not v.endswith(".c"):
            k, val = v.split("=", 1)
            prev = env.get(k)
            try:
                n, info = score(src, func, dict(env, **{k: f"{prev},{val}" if prev else val}))
            except SystemExit as e:
                n, info = None, {"counts": str(e.code).splitlines()[0][:60]}
            rows.append((n, v, info.get("counts", "MATCH" if n == 0 else "?"), "knob", info))
            continue
        path = v if os.path.isabs(v) else os.path.join(os.getcwd(), v)
        if not os.path.exists(path):
            path = os.path.join(ROOT, v)
        rel = os.path.relpath(path, ROOT)
        if not os.path.isfile(path):
            rows.append((None, rel, "source file not found", "missing file", {}))
            continue
        if is_snippet(base_lines, open(path).read(), func, canonical_names):
            # a snippet (FUNC and what it needs, as `put` takes) is scored as the workspace with it put in
            import contextlib
            import io
            full = os.path.splitext(path)[0] + ".full.c"
            open(full, "w").write("\n".join(base_lines) + "\n")
            try:
                with contextlib.redirect_stdout(io.StringIO()):
                    put_definition(os.path.relpath(full, ROOT), path, func)
            except SystemExit as e:
                rows.append((None, rel, "snippet: " + str(e.code).splitlines()[0][:80], "put failed", {}))
                continue
            rel = os.path.relpath(full, ROOT)
        try:
            n, info = score(rel, func, env)
        except (SystemExit, RuntimeError) as e:
            msg = str(e.code if isinstance(e, SystemExit) else e).splitlines() or ["?"]
            # the first diagnostic that is an error, as LINE: text (the last line is often only a summary)
            err = next((re.sub(r"^.*?\.c:(\d+):", r"line \1:", ln).strip() for ln in msg
                        if re.search(r"\.c:\d+: (?!warning)", ln)), msg[-1].strip())
            n, info = None, {"counts": "compile fails: " + err[:90]}
        rows.append((n, rel, info.get("counts", "MATCH" if n == 0 else "?"), c_change(base_lines, path), info))
    dt = time.perf_counter() - t0
    knobs = " ".join(f"{k}={v}" for k, v in env.items())
    print(f"{func}: base {src}{' [' + knobs + ']' if knobs else ''}: {base_info.get('counts', 'MATCH')}"
          f"{', shape ' + str(base_info['shape']) if base_n else ''}."
          f" {len(variants)} variants in {dt:.2f}s ({dt / max(1, len(variants) + 1) * 1000:.0f} ms each)")
    def key(n, info):
        """Rank: order and shape first (register choice set aside), then the larger side, the total, rows."""
        m = re.match(r"(\d+) ROM / (\d+) draft", info.get("counts") or "")
        if n is None:
            return None
        if n == 0:
            return (0, 0, 0, 0)
        sh = info.get("shape", n)
        return (sh, max(int(m[1]), int(m[2])), int(m[1]) + int(m[2]), n) if m else (sh, n, n, n)
    base_k = key(base_n, base_info)
    rows.sort(key=lambda r: (r[0] is None, key(r[0], r[4]) or (0,)))
    def total(info):
        m = re.match(r"(\d+) ROM / (\d+) draft", info.get("counts") or "")
        return int(m[1]) + int(m[2]) if m else None
    base_total = total(base_info) if base_n else 0
    for n, name, counts, change, info in rows:
        k = key(n, info)
        mark = ("-g" if info.get("g_only") else "MATCH") if n == 0 else ("better" if k is not None and k < base_k else
                                       "same" if k == base_k else "worse" if k is not None else "")
        t = total(info) if n else None
        if mark == "worse" and t is not None and base_total and t < base_total:
            mark = "mixed"  # fewer differing insns, larger shape distance: often a step worth keeping
        if n:
            counts = f"{counts}, shape {info.get('shape', '?')}"
        else:
            counts = f"{counts} {func}"  # a MATCH row names what matched, even when the header is cut off
        print(try_row(mark, counts, name, change))
    best = rows[0] if rows else None
    if any(r[0] and base_total and (total(r[4]) or base_total) < base_total and key(r[0], r[4]) >= base_k
           for r in rows if r[0] is not None):
        print("  mixed: fewer differing insns but a larger shape distance (ranked by shape). A change `why` or a\n"
              "  knob asked for is often worth keeping and stacking on (WORKER.md step 5).")
    if best and best[0] is not None and best[3] != "knob":
        print(f"\nnext: scope.py {best[1]} {func}   (the best variant's listing)")
    if any(r[4].get("g_only") for r in rows):
        print("  [-g compile]: a knob that names insn uids is compiled with -g, and -g changes this function's"
              " code; its count is the -g compile's, not the build's.")
    return 0 if any(r[0] == 0 and not r[4].get("g_only") for r in rows) else 1


def last_func():
    p = os.path.join(WORK, "LAST")
    return open(p).read().strip() if os.path.exists(p) else None


def source_function(src, explicit=None):
    """Select a file command's function once; explicit names must identify a definition.
    Accept a C spelling, its file-local asm alias, or a renamed sub_ADDR spelling.
    """
    if explicit is None:
        func = nonmatching_func(src)
        if not func:
            sys.exit(f"name the function: scope.py {src} COMMAND ... FUNC")
        return func
    import land
    text = open(os.path.join(ROOT, src)).read()
    _, addr, _ = inventory()
    aliases = dict(re.findall(r"^#define[ \t]+(\w+)[ \t]+(\w+)[ \t]*(?://[^\n]*)?$", text, re.M))
    spellings = [explicit]
    target = resolve_target(explicit, list(addr.items()))
    if target in addr:
        spellings.extend((target, f"sub_{addr[target]:08X}"))
    spellings.extend(n for n, target in aliases.items() if target in spellings)
    func = next((n for n in spellings if land.definition_span(text, n)), None)
    if func is None or rom_name(src, func) not in addr:
        sys.exit(f"{explicit}: no ROM function definition by that name in {src}")
    return func


def cli_error(syntax, message=None):
    sys.exit((message + "\n" if message else "") + f"usage: scope.py {syntax}")


def cli_number(value, syntax):
    try:
        n = int(value)
    except ValueError:
        cli_error(syntax, f"{value!r}: expected a nonnegative decimal integer")
    if n < 0:
        cli_error(syntax, f"{value!r}: expected a nonnegative decimal integer")
    return n


def validate_cli(args):
    """Check argument shapes before indexing argv or starting a compile/mutation."""
    cmd, tail = args[0], args[1:]
    fixed = {"rom": (1, 1, "rom FUNC|ADDR"), "new": (1, 1, "new FUNC"),
             "like": (1, 2, "like FUNC|ADDR [N]"), "insn": (1, 2, "insn UID [FUNC]"),
             "fastcheck": (0, 1, "fastcheck [N]"), "census": (0, 1, "census [CALLEE]"),
             "serve": (0, 0, "serve")}
    if cmd in fixed:
        lo, hi, syntax = fixed[cmd]
        if not lo <= len(tail) <= hi:
            cli_error(syntax)
        if cmd == "insn":
            cli_number(tail[0], syntax)
        elif cmd == "like" and len(tail) == 2:
            cli_number(tail[1], syntax)
        elif cmd == "fastcheck" and tail:
            cli_number(tail[0], syntax)
        return
    if cmd == "fields":
        return  # offsets and optional struct name are validated together in main
    if cmd == "rename":
        syntax = "rename FUNC NEW [--note TEXT]"
        if len(tail) not in (2, 4) or len(tail) == 4 and tail[2] != "--note":
            cli_error(syntax)
        return
    if cmd == "land":
        syntax = "land FUNC [DRAFT.c] [--name NEW] [--note TEXT] [--rom] [--nonmatching] [--allow-pins]"
        if not tail or tail[0].startswith("--"):
            cli_error(syntax)
        i, drafts = 1, 0
        while i < len(tail):
            a = tail[i]
            if a in ("--name", "--note"):
                if i + 1 == len(tail) or tail[i + 1].startswith("--"):
                    cli_error(syntax, f"{a} needs a value")
                i += 2
            elif a in ("--rom", "--nonmatching", "--allow-pins"):
                i += 1
            elif a.startswith("--"):
                cli_error(syntax, f"unknown option: {a}")
            else:
                drafts += 1
                i += 1
        if drafts > 1:
            cli_error(syntax)
        return
    if cmd == "todo":
        if len(tail) > 2 or any(a not in ("addr", "prior", "size") and not a.isdigit() for a in tail):
            cli_error("todo [N] [addr|prior|size]")
        return
    if cmd == "twins":
        if len(tail) > 2 or any(a != "all" and not a.isdigit() for a in tail):
            cli_error("twins [N] [all]")
        return
    if cmd == "uses":
        if not any(a.isdigit() for a in tail):
            cli_error("uses REG... [PASS...] [FUNC]")
        return
    rest = [a for a in tail if "=" not in a]
    if "try" in rest:
        i = tail.index("try")
        if not tail[i + 1:] or all("=" not in a and not a.endswith(".c") for a in tail[i + 1:]):
            cli_error("FILE.c [FUNC] try VARIANT.c...|KNOB=V... [FUNC]")
    elif "why" in rest:
        i = rest.index("why")
        syntax = "FILE.c why UID|all [RANGE] [FUNC]   (RANGE: 0xLO-0xHI ROM, +0xA-+0xB offsets, A-B C lines)"
        if i + 1 >= len(rest):
            cli_error(syntax)
        has_rng = rest[i + 1] == "all" and i + 2 < len(rest) and re.fullmatch(r"[^-]*-[^-]*", rest[i + 2])
        if len(rest) not in ((3, 4) if has_rng else (2, 3)):
            cli_error(syntax)
        if rest[i + 1] != "all":
            cli_number(rest[i + 1], syntax)
    elif rest and rest[0] == "insn":
        if len(rest) not in (2, 3):
            cli_error("FILE.c insn UID [FUNC]")
        cli_number(rest[1], "FILE.c insn UID [FUNC]")
    elif rest and rest[0] in ("life", "uses"):
        if len(rest) < 2 or rest[0] == "uses" and not any(a.isdigit() or hard_reg_arg(a) is not None
                                                           for a in rest[1:]):
            cli_error("FILE.c " + rest[0] + " NAME|REG... [FUNC]")
    elif "dump" in rest or "shapes" in rest:
        pass  # cmd_dump and cmd_shapes check their own arguments
    elif rest and rest[0] == "vs":
        if len(rest) not in (2, 3):
            cli_error("FILE.c vs OTHER.c [FUNC]")
    elif rest and rest[0] == "put":
        if len(rest) not in (2, 3):
            cli_error("FILE.c put SNIPPET.c [FUNC]")
    elif rest and rest[0] == "pins":
        if len([a for a in rest if a != "--all"]) > 2:
            cli_error("FILE.c pins [FUNC] [--all]")
    elif "inverse" in rest:
        words = rest[:-2] if rest[-2:-1] == ["--against"] and rest[-1].endswith(".c") else rest
        if "inverse" not in words or len(words) > 2 or "--against" in words:
            cli_error("FILE.c inverse [FUNC] [--against EXACT.c]")
    elif any(a in rest for a in ("probe", "shape", "frame", "preorder", "hoist", "giv", "spill", "pre", "calls")):
        if len(rest) > 2:
            cli_error("FILE.c COMMAND [FUNC]")
    elif len(rest) > 1:
        cli_error("FILE.c [FUNC] [KNOB=V...]")


FUNC_LAST_COMMANDS = ("vs", "insn", "uses", "life", "put", "pins")


def func_first_args(args):
    """FILE.c FUNC insn UID (likewise vs/uses/life/put): these subcommands take FUNC last;
    accept it before the subcommand too, as why/probe/frame do, by moving it to the end."""
    words = [i for i, a in enumerate(args) if "=" not in a]
    if (len(words) >= 3 and args[0].endswith(".c") and words[0] == 0
            and args[words[2]] in FUNC_LAST_COMMANDS
            and re.fullmatch(r"[A-Za-z_]\w*", args[words[1]])
            and args[words[1]] not in FUNC_LAST_COMMANDS):
        func = args[words[1]]
        return [a for i, a in enumerate(args) if i != words[1]] + [func]
    return args


def main():
    global _SHARED_MACROS
    # Even when a library reuses this Python process, a new command
    # re-runs cpp to see header edits and changed include resolution.
    _PRE.clear()
    _HEADS.clear()
    _SHARED_MACROS = None  # also refresh between invocations in a single Python process
    for key in tuple(_MEMO):
        if isinstance(key, tuple) and key and key[0] == "g":
            _MEMO.pop(key)
    args = sys.argv[1:]
    if not args or args[0] in ("-h", "--help"):
        print(__doc__)
        return 0
    args = func_first_args(args)
    validate_cli(args)
    if args[0] == "fields":  # fields OFF... [STRUCT]: which structs have members at these offsets
        offs, names = [], []
        for a in args[1:]:
            if re.fullmatch(r"(?:0[xX])?[0-9a-fA-F]+", a):
                offs.append(int(a, 16 if a.lower().startswith("0x") or re.search(r"[a-fA-F]", a) else 10))
            else:
                names.append(a)
        if not offs or len(names) > 1 or names and not re.fullmatch(r"[A-Za-z_]\w*", names[0]):
            cli_error("fields OFF... [STRUCT]", "offsets: decimal, 0xHEX, or bare hex containing A-F")
        return cmd_fields(offs, names[0] if names else None)
    if args[0] == "rom":  # rom FUNC|ADDR: the ROM listing, no draft needed
        return cmd_rom(args[1])
    if args[0] == "new":  # new FUNC: a draft in build/scope/work/ seeded from the unit or a twin
        return cmd_new(args[1])
    if args[0] == "land":  # land FUNC [DRAFT.c] [--name NEW] [--note TEXT] [--rom] [--nonmatching] [--allow-pins]
        opt = {}
        rest = []
        it = iter(args[2:])
        for a in it:
            if a in ("--name", "--note"):
                opt[a[2:]] = next(it)
            elif a in ("--rom", "--nonmatching", "--allow-pins"):
                opt[a[2:]] = True
            else:
                rest.append(a)
        return cmd_land(args[1], rest[0] if rest else None, opt.get("name"), opt.get("rom", False), opt.get("note"),
                        opt.get("nonmatching", False), opt.get("allow-pins", False))
    if args[0] == "rename":  # rename FUNC NEW [--note TEXT]
        note = args[args.index("--note") + 1] if "--note" in args else None
        return cmd_rename(args[1], args[2], note)
    if args[0] == "todo":  # todo [N] [prior|size|addr]: undrafted functions, most matched prior art first
        n = next((int(a) for a in args[1:] if a.isdigit()), 20)
        order = next((a for a in args[1:] if a in ("prior", "size", "addr")), "addr")
        return cmd_todo(n, order)
    if args[0] == "like":  # like FUNC|ADDR: matched functions whose ROM looks like this one's
        return cmd_like(args[1], int(args[2]) if len(args) > 2 else 8)
    if args[0] == "twins":  # twins [N] [all]: drafts (all: also no C) by their closest matched relative
        return cmd_twins(next((int(a) for a in args[1:] if a.isdigit()), 60), "all" in args[1:])
    if args[0] == "census":  # census [CALLEE]: concessions across src/ grouped by the call they serve
        import structure
        return structure.census(ROOT, want=args[1] if len(args) > 1 else None)
    if args[0] == "serve":
        return cmd_serve()
    if args[0] == "fastcheck":
        return cmd_fastcheck(int(args[1]) if len(args) > 1 else 40)
    if args[0] == "uses":
        regs = [int(a) for a in args[1:] if a.isdigit()]
        names = [a for a in args[1:] if not a.isdigit()]
        passes = [a for a in names if a in PASSES] or ["cse", "cse2", "combine", "lreg"]
        func = next((a for a in names if a not in PASSES), None) or last_func()
        if not func:
            cli_error("uses REG... [PASS...] FUNC", "no previous function in this SCOPE_RUN")
        cmd_uses(regs, func, passes)
        return 0
    if args[0] == "insn":
        func = args[2] if len(args) > 2 else last_func()
        if not func:
            cli_error("insn UID FUNC", "no previous function in this SCOPE_RUN")
        cmd_insn(int(args[1]), func)
        return 0
    try:
        src = resolve(args[0])
    except ValueError as error:
        sys.exit(str(error))
    if not os.path.isfile(os.path.join(ROOT, src)):
        sys.exit(f"{src}: source file not found (run scope.py --help for commands)")
    refresh_workspace(src)
    env = dict(a.split("=", 1) for a in args[1:] if "=" in a)
    rest = [a for a in args[1:] if "=" not in a]
    why_uid = None
    if rest and rest[0] == "vs":  # FILE.c vs OTHER.c: allocation side by side
        other = rest[1]
        other = os.path.relpath(os.path.join(ROOT, other) if not os.path.isabs(other) else other, ROOT)
        if not os.path.isfile(os.path.join(ROOT, other)):
            cli_error("FILE.c vs OTHER.c [FUNC]", f"{other}: source file not found")
        func = source_function(src, rest[2] if len(rest) > 2 else None)
        return cmd_vs(src, other, func, env)
    if rest and rest[0] in ("insn", "uses", "life"):  # FILE.c insn UID / uses REG... / life NAME... [FUNC]
        params = rest[1:]
        explicit = None
        if rest[0] == "insn":
            explicit = params[1] if len(params) > 1 else None
            params = params[:1]
        elif rest[0] == "uses":
            if params and not params[-1].isdigit() and params[-1] not in PASSES \
                    and hard_reg_arg(params[-1]) is None:
                explicit = params.pop()
        elif params:
            import land
            last = params[-1]
            text = open(os.path.join(ROOT, src)).read()
            if last in inventory()[1] or land.definition_span(text, last) or re.fullmatch(r"sub_[0-9A-Fa-f]{8}", last):
                explicit = params.pop()
        func = source_function(src, explicit)
        if not params:
            cli_error("FILE.c " + rest[0] + " NAME|REG... [FUNC]")
        rest = [rest[0], *params]
        os.makedirs(WORK, exist_ok=True)
        open(os.path.join(WORK, "LAST"), "w").write(func)
        compile_draft(src, func, env)
        if rest[0] == "insn":
            cmd_insn(int(rest[1]), func)
        elif rest[0] == "life":
            cmd_life(rest[1:], func)
        else:
            names = [a for a in rest[1:] if not a.isdigit()]
            for a in names:
                if hard_reg_arg(a) is not None:
                    cmd_uses_hard(hard_reg_arg(a), func)
            pseudos = [int(a) for a in rest[1:] if a.isdigit()]
            if pseudos:
                cmd_uses(pseudos, func, [a for a in names if a in PASSES] or ["cse", "cse2", "combine", "lreg"])
        return 0
    if rest and rest[0] == "put":  # FILE.c put SNIPPET.c [FUNC]: the snippet's C in place of FUNC's, then the score
        if len(rest) < 2:
            cli_error("FILE.c put SNIPPET.c [FUNC]")
        func = source_function(src, rest[2] if len(rest) > 2 else snippet_function(src, rest[1]))
        put_definition(src, rest[1], func)
        rest = [func]
    if rest and rest[0] == "pins":  # FILE.c pins: cost of removing each pin / barrier, greedy removal
        rest = [a for a in rest if a != "--all"]
        func = source_function(src, rest[1] if len(rest) > 1 else None)
        return cmd_pins(src, func, env)
    if "try" in rest:  # FILE.c [KNOB=V...] try VARIANT... [FUNC]: whole-file variants or single knobs
        i = args.index("try")
        before = [a for a in args[1:i] if "=" not in a]
        env = dict(a.split("=", 1) for a in args[1:i] if "=" in a)
        variants = args[i + 1:]
        func = before[0] if before else None
        if variants and not variants[-1].endswith(".c") and "=" not in variants[-1]:
            func = variants.pop()
        if func is None:
            func = nonmatching_func(src, strict=True)
            if func is None:
                sys.exit(f"{src} defines several functions: name the one to score, "
                         f"scope.py {src} try VARIANT... FUNC")
        func = source_function(src, func)
        return cmd_try(src, func, variants, env)
    if "probe" in rest:
        rest.remove("probe")
        func = source_function(src, rest[0] if rest else None)
        return cmd_probe(src, func, env)
    if "shape" in rest:  # FILE.c shape [FUNC]: only the order / instruction differences, registers blanked
        rest.remove("shape")
        func = source_function(src, rest[0] if rest else None)
        return cmd_shape(src, func, env)
    if "pre" in rest:  # FILE.c pre [FUNC]: gcse's PRE replacements in C terms, each scored with AGBCC_NOPRE
        rest.remove("pre")
        func = source_function(src, rest[0] if rest else None)
        return cmd_pre(src, func, env)
    if "giv" in rest:  # FILE.c giv [FUNC]: loop strength reduction, each induction value and loop.c's decision
        rest.remove("giv")
        func = source_function(src, rest[0] if rest else None)
        return cmd_giv(src, func, env)
    if "shapes" in rest:  # FILE.c [FUNC] shapes LINE|TEXT [TARGET]: semantics-preserving rewrites, scored
        i = args.index("shapes")
        before = [a for a in args[1:i] if "=" not in a]
        after = args[i + 1:]  # LINE|TEXT may hold '=' (a statement): not a knob
        if not after:
            cli_error("FILE.c [FUNC] shapes LINE|TEXT [notie:A:B|pri:A>B|reg:A:rN|pre:N]")
        for a in after[:2]:
            if "=" in a:
                env.pop(a.split("=", 1)[0], None)
        target = after[1] if len(after) > 1 and re.match(r"(notie|pri|reg|pre):", after[1]) else None
        func = source_function(src, before[0] if before else None)
        return cmd_shapes(src, func, env, after[0], target)
    if "dump" in rest:  # FILE.c [FUNC] dump PASS|--list|--diff [A.c] B.c: one function's RTL after one pass
        i = rest.index("dump")
        before, after = rest[:i], rest[i + 1:]
        g = None
        if "--grep" in after:  # its pattern is the word after --grep, not a function name
            g = args[args.index("--grep") + 1] if args.index("--grep") + 1 < len(args) else None
            if g is None:
                cli_error("FILE.c FUNC dump PASS [--short] --grep RE")
            if "=" in g:
                env.pop(g.split("=", 1)[0], None)
            after.remove("--grep")
            if g in after:
                after.remove(g)
        func = source_function(src, before[0] if before else None)
        return cmd_dump(src, func, env, after, grep=g)
    if "hoist" in rest:  # FILE.c hoist [FUNC]: loop-invariant motion pass by pass, and why each stayed
        rest.remove("hoist")
        func = source_function(src, rest[0] if rest else None)
        return cmd_hoist(src, func, env)
    if "inverse" in rest:
        import inverse
        rest.remove("inverse")
        against = None
        if "--against" in rest:
            against = rest[-1]
            rest = rest[:-2]
            if not os.path.isfile(os.path.join(ROOT, against)):
                cli_error("FILE.c inverse [FUNC] [--against EXACT.c]", f"{against}: source file not found")
        func = source_function(src, rest[0] if rest else None)
        return inverse.run(sys.modules[__name__], src, func, env, against)
    if "preorder" in rest:  # FILE.c preorder [FUNC]: PRE register order against gcse's hash table
        rest.remove("preorder")
        func = source_function(src, rest[0] if rest else None)
        if os.path.basename(build.compiler_for(src)) == "agbcc_arm":
            import arm_pre
            return arm_pre.run(sys.modules[__name__], src, func, env)
        return cmd_preorder(src, func, env)
    if "frame" in rest:  # FILE.c frame [FUNC]: stack slots, ROM against draft, with the pseudo in each
        rest.remove("frame")
        func = source_function(src, rest[0] if rest else None)
        return cmd_frame(src, func, env)
    if "spill" in rest:
        rest.remove("spill")
        func = source_function(src, rest[0] if rest else None)
        return cmd_spill(src, func, env)
    if "calls" in rest:  # FILE.c calls [FUNC]: the ROM's call sequence against the draft's
        rest.remove("calls")
        func = source_function(src, rest[0] if rest else None)
        return cmd_calls(src, func, env)
    if "why" in rest:
        i = rest.index("why")
        why_uid = -1 if rest[i + 1] == "all" else int(rest[i + 1])
        why_rng = None
        if why_uid == -1 and i + 2 < len(rest) and re.fullmatch(r"[^-]*-[^-]*", rest[i + 2]):
            why_rng = rest.pop(i + 2)
        rest = rest[:i] + rest[i + 2:]
    func = source_function(src, rest[0] if rest else None)
    if not func:
        sys.exit("name the function: scope.py FILE.c FUNC")
    os.makedirs(WORK, exist_ok=True)
    open(os.path.join(WORK, "LAST"), "w").write(func)
    if why_uid == -1:
        rng = None
        if why_rng:
            _, addr_all, _ = inventory()
            rng = parse_why_range(why_rng, addr_all[rom_name(src, func)])
            if rng is None:
                sys.exit(f"why all {why_rng}: not a range (0xLO-0xHI ROM, +0xA-+0xB offsets, A-B C lines)")
        return cmd_why_all(src, func, env, rng)
    if why_uid is not None:
        if os.path.basename(build.compiler_for(src)) == "agbcc_arm":
            import armdump
            return armdump.why(sys.modules[__name__], src, func, env, why_uid)
        return cmd_why(src, func, why_uid, env)
    t0 = time.time()
    mine, addr, info = compile_draft(src, func, env)
    t1 = time.time() - t0
    _, _, sizes = inventory()
    rom_code = load_rom(verify=False)[off(addr):off(addr) + sizes[rom_name(src, func)]]
    return report(src, func, rom_code, addr, mine, info, t1)


if __name__ == "__main__":
    sys.exit(_run())
