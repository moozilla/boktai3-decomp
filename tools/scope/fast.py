"""Milliseconds per compile: scope's agbcc fork server and object bytes without ld.

The instrumented agbcc (tools/scope/agbcc.patch, AGBCC_SERVER) parses a unit's
declarations once, stops at a marker byte and forks a child for each request; the
child parses only the rest of the unit (from FUNC's definition on) with that
request's knobs set. `as` assembles the result and Resolver places FUNC's bytes at
its ROM address from the unlinked object (Thumb BL and absolute words), so no ld,
objcopy, readelf or objdump runs. About 3 ms of compile and 5 ms of `as` per
variant, against ~80 ms for the one-shot path with its ten subprocesses.

The children share the parent's dump files, so this path gives bytes only: RTL
dumps, -dp uids and DWARF lines come from scope.py's full compile.

Adapted from tools/agbserve.py (another thread's tool) so scope owns its copy.
"""
from collections.abc import Callable
from dataclasses import dataclass
import hashlib
import os
import re
import select
import shutil
import struct
import subprocess
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
MARK = "\x01"  # right after the prefix's last newline: no extra line


COMPILE_TIMEOUT = float(os.environ.get("SCOPE_COMPILE_TIMEOUT", 300))  # seconds per compile
HELPER_CHARS = 12000  # longest unit-local stretch before FUNC sent with every request


def split_source(text, func_names):
    """(prefix, suffix): the suffix starts at the definition of one of FUNC_NAMES.
    None when the text has no such definition or contains the marker byte."""
    if MARK in text:
        return None
    first_definition = None
    body_start = re.compile(r"\s*\{")
    ends = []
    for name in func_names:
        head = r"^[^\n;#{}()=!&|]*\b" + re.escape(name) + r"\s*\("
        for match in re.finditer(head, text, re.M):
            parameters_end = delimiter_end(text, match.end() - 1, "(", ")")
            # A call on the continuation line of an if condition has an extra
            # closing parenthesis before the opening brace.
            body = body_start.match(text, parameters_end)
            if body is None:
                continue
            if first_definition is None:
                first_definition = match.start()
            ends.append(body_end(text, body.end() - 1))
    if first_definition is None:
        return None
    # start at the line holding the definition, so line numbers stay the same
    start = first_definition
    # Cut instead where the last #include ends (cpp's `# N "file" 2` return marker) when what follows is
    # small: the unit's own structs and inline helpers then go with each request, so a variant that edits
    # a helper reuses the server instead of parsing every header again. A long stretch (earlier
    # functions of a big unit) stays in the prefix, where it is parsed and compiled once.
    back = None
    for b in re.finditer(r'^# \d+ "[^"]*" 2[^\n]*\n', text[:start], re.M):
        back = b
    if back and start - back.end() <= HELPER_CHARS:
        start = back.end()
    # and end the suffix with FUNC's body: agbcc compiles a function at a time, so what follows cannot
    # change FUNC's code, and a big unit's later functions would otherwise compile with every variant
    end = max(ends)
    return text[:start], text[start:end]


def body_end(text, brace):
    """Index just past the } closing the { at BRACE, skipping strings, chars and comments."""
    return delimiter_end(text, brace, "{", "}")


def delimiter_end(text, start, opening, closing):
    """Index just past the delimiter paired with TEXT[START], or the end of TEXT."""
    depth, i, n = 0, start, len(text)
    while i < n:
        c = text[i]
        if c in "\"'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            i = j + 1
            continue
        if text.startswith("/*", i):
            i = text.find("*/", i + 2) + 2 or n
            continue
        if text.startswith("//", i):
            i = text.find("\n", i) + 1 or n
            continue
        if c == opening:
            depth += 1
        elif c == closing:
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    return n


def canonical_prefix(prefix):
    """PREFIX with the main file's name in cpp's line markers replaced by a fixed one, so drafts of one
    unit saved under different paths share a server (the fork server returns bytes only; the name is
    only debug information)."""
    m = re.match(r'# 1 "([^"]+)"', prefix)
    if not m:
        return prefix
    return re.sub(r'^(# \d+ )"%s"' % re.escape(m.group(1)), r'\1"unit.c"', prefix, flags=re.M)


class CompilerPipe:
    """One exclusive client of a compiler stopped after parsing a prefix."""
    def __init__(self, directory, request, response):
        self.dir, self.req_w, self.rep_r = directory, request, response
        self.prefix_s = os.path.join(directory, "prefix.s")
        self.stderr_path = os.path.join(directory, "stderr.txt")
        self.reply = os.fdopen(response)
        self.last_error = ""
        self.n = 0
        self._prefix_asm = None
        self.pending = None

    def prefix_asm(self):
        if self._prefix_asm is None:
            with open(self.prefix_s) as stream:
                self._prefix_asm = stream.read()
        return self._prefix_asm

    def compile(self, suffix, env=None):
        """Assembly for prefix + SUFFIX, or None on a compile error."""
        self.submit(suffix, env)
        return self.receive()

    def submit(self, suffix, env=None):
        """There is at most one outstanding request per compiler pipe."""
        if self.pending is not None:
            raise RuntimeError("compiler already has a pending request")
        self.n += 1
        src = os.path.join(self.dir, f"s{self.n & 7}.c")
        out = os.path.join(self.dir, f"s{self.n & 7}.s")
        with open(src, "w") as stream:
            stream.write(suffix)
        if os.path.exists(out):
            os.remove(out)
        env = {k: str(v) for k, v in (env or {}).items() if str(v)}
        if any(re.search(r"\s", v) for v in env.values()):
            raise ValueError("knob values may not contain whitespace")
        line = (f"{src} {out} " + " ".join(f"{k}={v}" for k, v in env.items()) + "\n").encode()
        if len(line) >= 8192 or b"\n" in line[:-1]:
            raise ValueError("invalid compiler request line")
        self.pending = out
        if os.write(self.req_w, line) != len(line):
            self.abort()
            raise RuntimeError("short write to compiler")

    def receive(self):
        out = self.pending
        if out is None:
            raise RuntimeError("compiler has no pending request")
        if not select.select([self.rep_r], [], [], COMPILE_TIMEOUT)[0]:
            self.abort()  # do not give another client a pending response
            self.last_error = f"agbcc ran past {COMPILE_TIMEOUT:.0f} s (SCOPE_COMPILE_TIMEOUT sets the limit)"
            return None
        status = self.reply.readline()
        if not status:
            raise RuntimeError("agbcc server exited")
        failed = int(status) != 0
        self.pending = None
        if failed:
            with open(self.stderr_path) as stderr:
                self.last_error = "\n".join(stderr.read().splitlines()[-12:])
            return None
        with open(out) as stream:
            return self.prefix_asm() + stream.read()

    def close(self):
        os.close(self.req_w)
        self.reply.close()


class Server(CompilerPipe):
    """Own a local agbcc that parses PREFIX once and forks per compile."""

    def __init__(self, compiler, flags, prefix, workdir):
        directory = tempfile.mkdtemp(prefix="srv-", dir=workdir)
        pre_path = os.path.join(directory, "prefix.c")
        with open(pre_path, "w") as stream:
            stream.write(prefix + MARK)
        req_r, req_w = os.pipe()
        rep_r, rep_w = os.pipe()
        super().__init__(directory, req_w, rep_r)
        env = dict(os.environ, AGBCC_SERVER=f"{req_r}:{rep_w}")
        for k in list(env):
            if k.startswith(("AGBCC_", "CSE_")) and k != "AGBCC_SERVER":
                del env[k]  # knobs go with each request, never with the prefix
        try:
            with open(self.stderr_path, "a") as stderr:
                self.proc = subprocess.Popen([compiler, *flags, "-o", self.prefix_s, pre_path],
                                             env=env, pass_fds=(req_r, rep_w),
                                             stdout=subprocess.DEVNULL, stderr=stderr)
        except BaseException:
            super().close()
            shutil.rmtree(directory, ignore_errors=True)
            raise
        finally:
            os.close(req_r)
            os.close(rep_w)

    def active(self):
        return self.pending is None and self.proc.poll() is None

    def abort(self):
        self.proc.kill()

    def close(self):
        super().close()
        try:
            self.proc.wait(timeout=1)
        except subprocess.TimeoutExpired:
            self.abort()
            self.proc.wait()
        shutil.rmtree(self.dir, ignore_errors=True)


def elf_sections(data):
    shoff, = struct.unpack_from("<I", data, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", data, 0x2E)
    secs = []
    for i in range(shnum):
        name, typ, flags, addr, off, size, link, info, align, entsize = \
            struct.unpack_from("<IIIIIIIIII", data, shoff + i * shentsize)
        secs.append(dict(name=name, type=typ, off=off, size=size, link=link, info=info))
    strtab = secs[shstrndx]
    for s in secs:
        end = data.index(b"\0", strtab["off"] + s["name"])
        s["name"] = data[strtab["off"] + s["name"]:end].decode()
    return secs


def elf_symbols(obj, secs):
    """[(name, value, shndx, type)] of an object's symbol table."""
    symtab = next(s for s in secs if s["type"] == 2)
    strtab = secs[symtab["link"]]
    syms = []
    for i in range(symtab["size"] // 16):
        name, value, size, info, other, shndx = struct.unpack_from("<IIIBBH", obj, symtab["off"] + i * 16)
        end = obj.index(b"\0", strtab["off"] + name)
        syms.append((obj[strtab["off"] + name:end].decode(), value, shndx, info & 0xF))
    return syms


def data_matches(data, expected):
    """check.rodata_verdict allows up to three trailing zero bytes of padding."""
    pad = len(expected) - len(data)
    return 0 <= pad < 4 and data + bytes(pad) == expected


def place(obj, own, rom_syms, address, sections=None, *, used=None):
    """Bytes of the function named in OWN (its names) from object OBJ, placed at ADDRESS.
    Calls to other functions of the unit go to their ROM addresses (where the ROM has them),
    so drafts of other sizes before or after FUNC do not move FUNC's call targets.
    SECTIONS maps owned section names to (ROM address, expected bytes).
    Verify every referenced owned section and add its name to USED.
    Returns (code, start offset in .text, the unit's function starts, unresolved names)."""
    if used is None:
        used = set()
    referenced = set()
    secs = elf_sections(obj)
    text_i = next(i for i, s in enumerate(secs) if s["name"] == ".text")
    sec = secs[text_i]
    text = bytearray(obj[sec["off"]:sec["off"] + sec["size"]])
    syms = elf_symbols(obj, secs)
    funcs = sorted({(v & ~1, n) for n, v, sh, t in syms if sh == text_i and t == 2})
    start = next((v for v, n in funcs if n in own), None)
    if start is None:
        return None, None, funcs, ["no " + "/".join(own)]
    end = next((v for v, n in funcs if v > start and n not in own), len(text))
    base = address - start  # address of .text offset 0
    local = {n: base + (v & ~1) + (v & 1) for n, v, sh, t in syms if sh == text_i and n}
    local_funcs = {n for _, n in funcs} - set(own)
    absolute = {n: v for n, v, sh, t in syms if sh == 0xFFF1 and n}
    missing = []

    def value_of(name):
        if name in local_funcs and name in rom_syms:
            return rom_syms[name][0]
        if name in local:
            return local[name]
        if name in absolute:
            return absolute[name]
        if name in rom_syms:
            return rom_syms[name][0]
        if name.endswith("__addr") and name[:-6] in rom_syms:
            return rom_syms[name[:-6]][0] & ~1
        m = re.search(r"_([0-9A-Fa-f]{8})$", name)
        if m:
            return int(m.group(1), 16)
        missing.append(name)
        return 0

    def resolve(index, section, offset):
        name, value, shndx, _ = syms[index]
        if shndx == text_i:
            return value_of(name) if name else base + value
        if sections and 0 < shndx < len(secs) and secs[shndx]["name"] in sections:
            # A string can be an anonymous STT_SECTION plus an addend,
            # or a named local that must override a stale ELF binding.
            key = secs[shndx]["name"]
            referenced.add(shndx)
            used.add(key)
            return sections[key][0] + value
        if not name:
            missing.append(f"section {shndx} at {section}+0x{offset:x}")
            return 0
        return value_of(name)

    for s in secs:
        if s["type"] != 9 or s["info"] != text_i:  # SHT_REL for .text
            continue
        for i in range(s["size"] // 8):
            off, info = struct.unpack_from("<II", obj, s["off"] + i * 8)
            sym_i, typ = info >> 8, info & 0xFF
            # The prefix can contain other functions, including references to
            # unnamed .rodata section symbols. Only follow relocations
            # affecting the requested function and its referenced data.
            width = 2 if typ in (102, 103) else 4
            if off >= end or off + width <= start:
                continue
            if off < start or off + width > end:
                missing.append(f"reloc at .text+0x{off:x} crosses function boundary")
                continue
            target = resolve(sym_i, ".text", off)
            at = base + off
            if typ == 2:  # R_ARM_ABS32
                addend, = struct.unpack_from("<I", text, off)
                struct.pack_into("<I", text, off, (target + addend) & 0xFFFFFFFF)
            elif typ == 10:  # R_ARM_THM_CALL (BL pair)
                hi, lo = struct.unpack_from("<HH", text, off)
                addend = ((hi & 0x7FF) << 12) | ((lo & 0x7FF) << 1)
                if addend & 0x400000:
                    addend -= 0x800000
                rel = (((target & ~1) + addend - at) >> 1) & 0x3FFFFF
                struct.pack_into("<HH", text, off, 0xF000 | (rel >> 11), 0xF800 | (rel & 0x7FF))
            elif typ in (102, 103):  # R_ARM_THM_PC11 (b) / R_ARM_THM_PC9 (b<cond>): offset in the insn
                bits = 11 if typ == 102 else 8
                h, = struct.unpack_from("<H", text, off)
                field = h & ((1 << bits) - 1)
                addend = (field - (1 << bits) if field >> (bits - 1) else field) << 1
                rel = (((target & ~1) + addend - at) >> 1) & ((1 << bits) - 1)
                struct.pack_into("<H", text, off, (h & ~((1 << bits) - 1)) | rel)
            else:
                missing.append(f"reloc type {typ}")
    # Handle R_ARM_ABS32 in owned data. A matching pool word is insufficient if its destination
    # changed. Verify the referenced sections, including function tables
    # and cross-references. A cycle visits each section only once.
    checked = set()
    while referenced - checked:
        index = min(referenced - checked)
        checked.add(index)
        section = secs[index]
        key = section["name"]
        pos, size = section["off"], section["size"]
        payload = bytearray(obj[pos:pos + size])
        valid = section["type"] == 1 and len(payload) == size
        for reloc in secs:
            if reloc["type"] not in (4, 9) or reloc["info"] != index:
                continue
            if reloc["type"] != 9 or reloc["size"] % 8:
                valid = False
                break
            for i in range(reloc["size"] // 8):
                off, info = struct.unpack_from("<II", obj, reloc["off"] + i * 8)
                if (info & 0xFF) != 2 or off + 4 > len(payload) or (info >> 8) >= len(syms):
                    valid = False
                    break
                target = resolve(info >> 8, key, off)
                addend, = struct.unpack_from("<I", payload, off)
                struct.pack_into("<I", payload, off, (target + addend) & 0xFFFFFFFF)
        if not valid:
            missing.append(f"unsupported relocation or payload in {key}")
        elif not data_matches(payload, sections[key][1]):
            missing.append(f"owned {key} differs from ROM or is incomplete")
    marks = sorted((v, n) for n, v, sh, t in syms if sh == text_i and n in ("$d", "$t"))
    data, cur, at = [], "$t", start
    for v, k in marks + [(end, "$end")]:
        if v <= start:
            cur = k
            continue
        v = min(v, end)
        if cur == "$d" and v > at:
            data.append((at - start, v - start))
        at, cur = v, k
        if v >= end:
            break
    place.data = data  # FUNC's literal-pool ranges, for decoding
    return bytes(text[start:end]), start, funcs, missing


def assemble(assembler, asm, workdir, tag=None):
    """Assemble ASM in a private directory, including when callers share a tag or PID."""
    asm = re.sub(r"^(\w+):\n", lambda m: f"{m[1]}:\n\t.global {m[1]}__addr\n{m[1]}__addr:\n"
                 if not m[1].startswith(".") else m[0], asm, flags=re.M)
    with tempfile.TemporaryDirectory(prefix=(tag or "as") + "-", dir=workdir) as staging:
        s_path = os.path.join(staging, "unit.s")
        o_path = os.path.join(staging, "unit.o")
        with open(s_path, "w") as source:
            source.write(asm + "\t.text\n\t.align\t2, 0\n")
        result = subprocess.run(assembler + ["-o", o_path, s_path], capture_output=True, text=True)
        if result.returncode:
            return None, result.stderr
        with open(o_path, "rb") as obj:
            return obj.read(), ""


def self_contained(asm):
    lower = asm.lower()
    return ".include" not in lower and ".incbin" not in lower


def binary_id(command):
    """Invalidate a resident compiler or assembler when the executable is replaced."""
    path = os.fspath(command) if os.path.dirname(command) else shutil.which(command)
    if not path:
        return None
    try:
        st = os.stat(path)
    except OSError:
        return None
    return path, st.st_dev, st.st_ino, st.st_size, st.st_mtime_ns, st.st_ctime_ns


@dataclass
class _Build:
    """The compiler can run one request ahead of assembly and placement."""
    key: bytes | None = None
    recheck: Callable[[], bytes | None] | None = None
    obj: bytes | None = None
    asm: str | None = None
    pipe: CompilerPipe | None = None
    error: str = ""

    def receive(self):
        if self.pipe:
            self.asm = self.pipe.receive()
            self.error = self.pipe.last_error
            self.pipe = None


class Fast:
    """Fork servers by unit prefix, shared by variants in one process.
    bytes(pre, own, env) -> (code or None, error text)."""

    def __init__(self, compiler, flags, assembler, rom_syms, address, workdir, fixup=None, sections=None):
        self.compiler, self.flags, self.assembler = compiler, flags, assembler
        self.rom_syms, self.address, self.workdir = rom_syms, address, workdir
        self.fixup = fixup or (lambda text: text)
        self.sections = sections
        self.servers = {}
        self._split = None
        self.event = lambda stage: None
        self.acquire = None  # a resident process can lend an already parsed prefix
        self.products = None  # scope opts in only for its known assembler and fixup
        self._objects = {}
        self._bytes_used = 0
        self.server_limit = int(os.environ.get("SCOPE_PREFIX_SERVERS", 8))
        if self.server_limit < 1:
            raise ValueError("SCOPE_PREFIX_SERVERS must be at least one")

    def server(self, prefix):
        stamp = binary_id(self.compiler), tuple(self.flags)
        if getattr(self, "stamp", stamp) != stamp:  # the compiler was rebuilt: never answer with the old one
            self.close()
        self.stamp = stamp
        key = prefix
        s = self.servers.pop(key, None)
        if s is not None and not s.active():
            s.close()
            s = None
        if s is None:
            if len(self.servers) >= self.server_limit:
                self.servers.pop(next(iter(self.servers))).close()
            if self.acquire:
                s = self.acquire(self.flags, prefix)
            if s is None:
                self.event("prefix")
                s = Server(self.compiler, self.flags, prefix, self.workdir)
        self.servers[key] = s
        return s

    def _assemble(self, asm, reuse):
        """Many diagnostic changes leave identical assembly. Reuse the object,
        then place it afresh for the selected names, addresses and symbols."""
        if (not reuse or not self.assembler or not self_contained(asm)
                or any(os.fspath(arg).startswith("@") for arg in self.assembler)):
            self.event("assembly")
            return assemble(self.assembler, asm, self.workdir)
        stamp = binary_id(self.assembler[0])
        if stamp is None:
            self.event("assembly")
            return assemble(self.assembler, asm, self.workdir)
        key = stamp, tuple(self.assembler), hashlib.sha256(asm.encode()).digest()
        obj = self._objects.pop(key, None)
        if obj is not None:
            self._objects[key] = obj
            self.event("assembly_hit")
            return obj, ""
        self.event("assembly")
        obj, err = assemble(self.assembler, asm, self.workdir)
        limit = 8 * 1024 * 1024
        if obj is not None and len(obj) <= limit:
            while self._bytes_used + len(obj) > limit or len(self._objects) >= 96:
                self._bytes_used -= len(self._objects.pop(next(iter(self._objects))))
            self._bytes_used += len(obj)
            self._objects[key] = obj
        return obj, err

    def _start(self, pre, own, env, reuse, pipeline):
        product_key = recheck = None
        if reuse and self.products:
            import artifacts
            store, macros = self.products

            def recheck(controls=env):
                return artifacts.key("bytes", pre, [self.flags, self.assembler, own], controls,
                                     [self.compiler, self.assembler[0], macros])

            product_key = recheck()
            product = store.get(product_key, 1)
            if product and product[0]:
                self.event("bytes_hit")
                return _Build(obj=product[0])
        key = (pre, own)
        if reuse and self._split and self._split[0] == key:
            prefix, suffix = self._split[1]
        else:
            parts = split_source(pre, own)
            if parts is None:
                return _Build(error="the fork server needs FUNC's definition in the unit")
            prefix, suffix = canonical_prefix(parts[0]), parts[1]
            if reuse:
                self._split = key, (prefix, suffix)
        server = self.server(prefix)
        if reuse and "-g" in self.flags:
            env = {**(env or {}), "AGBCC_BYTES_ONLY": "1"}
        self.event("bytes")
        if pipeline:
            server.submit(suffix, env)
            return _Build(key=product_key, recheck=recheck, pipe=server)
        asm = server.compile(suffix, env)
        return _Build(key=product_key, recheck=recheck, asm=asm, error=server.last_error)

    def _finish(self, job, own, reuse):
        obj = job.obj
        if obj is None:
            if job.asm is None:
                return None, job.error or "compile failed"
            asm = self.fixup(job.asm)
            obj, err = self._assemble(asm, reuse)
            if obj is None:
                return None, "as failed: " + err[:300]
            if job.key is not None and self_contained(asm) and job.key == job.recheck():
                self.products[0].put(job.key, [obj])
        if self.sections:
            code, _, _, missing = place(obj, own, self.rom_syms, self.address, self.sections)
        else:
            code, _, _, missing = place(obj, own, self.rom_syms, self.address)
        if code is None or missing:
            return None, "unresolved: " + ", ".join(missing[:5])
        self.data = place.data
        return code, ""

    def bytes(self, pre, own, env=None):
        reuse = os.environ.get("SCOPE_REUSE") != "0"
        own = tuple(own)
        return self._finish(self._start(pre, own, env, reuse, False), own, reuse)

    def variants(self, pre, own, environments):
        """Ordered byte results for independent changes to one exact source.
        After reading each reply in full, send the next request before running
        the assembler and scoring. No threads or additional compiler servers.
        A caller stopping early must close the iterator before using us again."""
        own = tuple(own)
        reuse = os.environ.get("SCOPE_REUSE") != "0"
        pipeline = reuse and os.environ.get("SCOPE_PIPELINE") != "0"
        job = None
        try:
            for env in environments:
                previous = job
                if previous:
                    previous.receive()
                job = self._start(pre, own, env, reuse, pipeline)
                if previous:
                    code, error = self._finish(previous, own, reuse)
                    yield code, self.data if code is not None else None, error
            if job:
                job.receive()
                code, error = self._finish(job, own, reuse)
                yield code, self.data if code is not None else None, error
        finally:
            if job and job.pipe:
                job.pipe.abort()  # never lend a compiler with an unread reply

    def close(self):
        for s in self.servers.values():
            s.close()
        self.servers.clear()
        self._split = None
        self._objects.clear()
        self._bytes_used = 0


def _uleb(b, i):
    v = shift = 0
    while True:
        x = b[i]
        i += 1
        v |= (x & 0x7F) << shift
        shift += 7
        if not x & 0x80:
            return v, i


def _sleb(b, i):
    v = shift = 0
    while True:
        x = b[i]
        i += 1
        v |= (x & 0x7F) << shift
        shift += 7
        if not x & 0x80:
            if x & 0x40:
                v -= 1 << shift
            return v, i


def dwarf_lines(obj):
    """{.text offset: (file name, line)} from the object's DWARF 2 line program (what
    `objdump --dwarf=decodedline` prints; a later row at the same address wins)."""
    secs = elf_sections(obj)
    li = next((i for i, s in enumerate(secs) if s["name"] == ".debug_line"), None)
    if li is None:
        return {}
    sec = secs[li]
    b = bytearray(obj[sec["off"]:sec["off"] + sec["size"]])
    syms = elf_symbols(obj, secs)
    for s in secs:  # apply .rel.debug_line (DW_LNE_set_address operands)
        if s["type"] == 9 and s["info"] == li:
            for k in range(s["size"] // 8):
                off, info = struct.unpack_from("<II", obj, s["off"] + k * 8)
                if info & 0xFF == 2:
                    addend, = struct.unpack_from("<I", b, off)
                    struct.pack_into("<I", b, off, (syms[info >> 8][1] + addend) & 0xFFFFFFFF)
    rows = {}
    i = 0
    while i + 4 <= len(b):
        unit_len, = struct.unpack_from("<I", b, i)
        end = i + 4 + unit_len
        hdr_len, = struct.unpack_from("<I", b, i + 6)
        prog = i + 10 + hdr_len
        min_inst, _, line_base, line_range, op_base = struct.unpack_from("<BBbBB", b, i + 10)
        lens = b[i + 15:i + 15 + op_base - 1]
        j = i + 15 + op_base - 1
        while b[j]:  # include directories
            j = b.index(0, j) + 1
        j += 1
        files = []
        while b[j]:
            z = b.index(0, j)
            files.append(b[j:z].decode())
            j = z + 1
            for _ in range(3):
                _, j = _uleb(b, j)
        j = prog
        addr, fileno, line = 0, 1, 1

        def emit():
            rows[addr] = (files[fileno - 1] if 0 < fileno <= len(files) else "?", line)
        while j < end:
            op = b[j]
            j += 1
            if op >= op_base:
                adj = op - op_base
                addr += (adj // line_range) * min_inst
                line += line_base + adj % line_range
                emit()
            elif op == 0:
                n, j = _uleb(b, j)
                sub = b[j]
                if sub == 1:
                    addr, fileno, line = 0, 1, 1
                elif sub == 2:
                    addr, = struct.unpack_from("<I", b, j + 1)
                j += n
            elif op == 1:
                emit()
            elif op == 2:
                n, j = _uleb(b, j)
                addr += n * min_inst
            elif op == 3:
                n, j = _sleb(b, j)
                line += n
            elif op == 4:
                fileno, j = _uleb(b, j)
            elif op == 5:
                _, j = _uleb(b, j)
            elif op in (6, 7):
                pass
            elif op == 8:
                addr += ((255 - op_base) // line_range) * min_inst
            elif op == 9:
                n, = struct.unpack_from("<H", b, j)
                j += 2
                addr += n
            else:
                for _ in range(lens[op - 1]):
                    _, j = _uleb(b, j)
        i = end
    return rows
