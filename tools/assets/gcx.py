#!/usr/bin/env python3
"""Disassemble the compiled script image (the `gcx` resource, 08D5A85C).

  gcx.py info                 image layout
  gcx.py dis [ID...]          disassemble procedures (default: all), with
                              recovered names (gcl/names) and English comments
  gcx.py dis --slot [SLOT...] the same, selected by raw table slot (ID - 1)
  gcx.py chara                every `chara` command: procedure id, key, callback
                              (from the script command table, data/actor_registry.csv)

Procedure numbers. A call `proc_N`, a script id (`-D 0x4BA`) and gclview.py all
use the call id N; Script_GetProcedure (0821ACDC) reads table slot N - 1. The
`dis` header prints the call id first and the slot after it:
`proc 1212 (slot 1211, flag 0):` is the body `proc_1212` runs. (Until
2026-12-10 the header printed the slot alone, one less than the id; notes
older than that quote slots.) The Python API (`disassemble`, `print_args`,
`Image.proc_address`) still takes the slot.

Layout (loaded by sub_0821AE04): a u32 timestamp, a procedure table of u32
words ending in 0xFFFFFFFF (slot = procedure id - 1; low 24 bits = block offset
from the body, top byte = local count). The first procedure, called by scene
entries, starts at offset zero and has no locals. Other zero slots point to
the same block at runtime but do not define more procedures. Next come four
u32 offsets: body, string offsets (Text_LookupString's table), string data,
and a fourth. The body starts with its u32 size.

Instructions and operands follow Script_DecodeOperand (0821A6F0) and the block
dispatcher (0821AF2C): the high nibble of the first byte selects the kind and
the low nibble the payload length (13/14/15: a 1/2/3-byte little-endian length
follows, sub_0821A66C). Command ids are hashes of command names
(gcl/names/command.csv; tools/assets/gclnames.py). Inline strings are EUC-JP. Output is ROM-derived; keep dumps under build/.
"""
import csv
import os
import re
import struct
import sys
import threading

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gclnames  # noqa: E402
from romlib import ROOT, load_rom  # noqa: E402

ROM_BASE = 0x08000000
IMAGE = 0x08D5A85C
COMMANDS = {k: r["name"] for k, r in gclnames.best("command").items()}
KEYED = {"chara": 0, "command": 0, "trap": 1}  # operand that is a registry key (gcl/names/chara.csv)
_keys = None  # {key: name row} while disassembling with names
_opts = None  # (registry key schemas, command schemas, {key: callback name}) with names
_prints = {}  # {print text: English} while disassembling with names
_collect = None  # a list that gets each print's operand texts (print_args)


class Image:
    def __init__(self, rom):
        self.rom = rom
        o = IMAGE - ROM_BASE
        self.timestamp, = struct.unpack_from("<I", rom, o)
        o += 4
        self.procs = []
        while True:
            w, = struct.unpack_from("<I", rom, o)
            o += 4
            if w == 0xFFFFFFFF:
                break
            self.procs.append(w)
        self.base = o
        self.sections = struct.unpack_from("<4I", rom, o)
        body = o + self.sections[0]
        self.body_size, = struct.unpack_from("<I", rom, body)
        self.body = body + 4

    def proc_address(self, pid):
        w = self.procs[pid]
        return self.body + (w & 0xFFFFFF) if w or pid == 0 else None


def length(b, p):
    """(payload start, payload length) of the item at p (sub_0821A66C)."""
    n = b[p] & 15
    if n == 13:
        return p + 2, b[p + 1]
    if n == 14:
        return p + 3, b[p + 1] | b[p + 2] << 8
    if n == 15:
        return p + 4, b[p + 1] | b[p + 2] << 8 | b[p + 3] << 16
    return p + 1, n


def operand(b, p):
    """(text, next position) for one operand (Script_DecodeOperand)."""
    op = b[p]
    fam = op & 0xF0
    if (fam & 0xC0) == 0xC0:
        return str((op & 0x3F) - 1), p + 1
    if fam == 0:
        if op == 0:
            return "<end>", p + 1
        if op in (8, 6):
            return f"{b[p + 1] | b[p + 2] << 8:#x}", p + 3
        if op == 1:
            v = b[p + 1] | b[p + 2] << 8
            return str(v - 0x10000 if v & 0x8000 else v), p + 3
        if op in (9, 10, 13):
            return f"{struct.unpack_from('<I', b, p + 1)[0]:#x}", p + 5
        if op in (2, 3, 4):
            return str(b[p + 1]), p + 2
        if op == 7:
            n = b[p + 1]
            s = bytes(b[p + 2:p + 2 + n]).split(b"\0")[0].decode("euc_jp", "backslashreplace")
            return "'" + s.replace("\\", "\\\\").replace("'", "\\'").replace("\n", "\\n") + "'", p + 2 + n
        if op == 14:
            return f"text#{b[p + 1] | b[p + 2] << 8}", p + 3
        return f"?{op:02x}", p + 1
    if fam in (0x10, 0x20):
        d = b[p] << 24 | b[p + 1] << 16 | b[p + 2] << 8 | b[p + 3]
        region = {0x800000: "gs", 0x100000: "r700"}.get(d & 0xF00000, "r708")
        t = (d >> 24) & 15
        bit = f".{(d >> 16) & 15}" if t == 4 else ""  # type 4 is one bit: bits 16-19 give its number
        text = f"{region}[{d & 0xFFFF:#x}{bit}]:t{t}"
        q = p + 4
        if fam == 0x20:
            a, q = operand(b, q)
            i, q = operand(b, q)
            text += f"({a},{i})"
        return text, q
    if fam == 0x40:
        if op & 15 == 15:
            return f"arg{b[p + 1] + 15}", p + 2
        return f"arg{op & 15}", p + 1
    if fam == 0x90:
        return f"local{op & 15}", p + 1
    start, n = length(b, p)
    if fam == 0x50:
        inner = operands(b, start + 1, start + n)
        return f"{chr(b[start])}:{' '.join(inner)}", start + n
    if fam == 0x30:
        return f"({expression(b, start, start + n)})", start + n
    if fam == 0x80:  # a nested block used as an operand (switch cases, keyword values)
        inner = [t.split("  # ", 1) for _, t in instructions(b, start, start + n)]
        return "{ " + "; ".join(t[0] + (f" /* {t[1]} */" if len(t) > 1 else "") for t in inner) + " }", start + n
    return f"?{op:02x}", start + n


OPS = {4: "+", 5: "-", 6: "*", 7: "/", 8: "%", 9: "<<", 10: ">>", 11: "==", 12: "!=",
       13: "<", 14: "<=", 15: ">", 16: ">=", 17: "|", 18: "&", 19: "^", 20: "||", 21: "&&",
       22: "="}
UNARY = {1: "-", 2: "!", 3: "~"}
KEYWORDS = {"e": "else", "i": "elif", "c": "case", "d": "default"}


def expression(b, p, end):
    """Infix text of an expression (sub_0821BA5C): operands are pushed, a byte
    0xA0 | op pops two and pushes the result (sub_0821B938), 0xA0 ends it.
    Unary operators (1-3) use only the top of the stack; 22 assigns."""
    stack = []
    while p < end:
        op = b[p]
        if op & 0xE0 == 0xA0:
            o = op & 0x1F
            if o == 0:
                break
            r = stack.pop() if stack else "?"
            if o in UNARY:
                stack.append(f"{UNARY[o]}{r}")
            else:
                left = stack.pop() if stack else "?"
                text = f"{left} {OPS.get(o, f'op{o}')} {r}"
                stack.append(text if o == 22 else f"({text})")
            p += 1
            continue
        t, p = operand(b, p)
        stack.append(t)
    text = " ".join(stack)
    return text[1:-1] if text.startswith("(") and text.endswith(")") and text.count("(") == 1 else text


def arglist(b, p):
    """(start, length) of a native command's argument list (sub_0821A6C0): one
    byte below 0x80, else two big-endian bytes masked with 0x7FFF."""
    if b[p] & 0x80:
        return p + 2, ((b[p] << 8) | b[p + 1]) & 0x7FFF
    return p + 1, b[p]


def operands(b, p, end):
    out = []
    while p is not None and p < end:
        t, p = operand(b, p)
        out.append(t)
        if t == "<end>":
            break
    return out


def instructions(b, p, end, depth=0, out=None):
    """Decode a block body into (depth, text) lines; nested blocks are expanded."""
    out = [] if out is None else out
    while p < end:
        op = b[p]
        kind = op >> 4
        if op == 0:
            break
        start, n = length(b, p)
        if kind == 6:
            cid = b[start] | b[start + 1] << 8
            name = COMMANDS.get(cid, f"cmd_{cid:04X}")
            q, alen = arglist(b, start + 2)  # the argument list has its own length
            args, aend, note, first, line0 = [], q + alen, "", True, len(out)
            ai, owner, used = 0, (_opts[1].get(name) if _opts else None), []
            while q < aend:
                if b[q] & 0xF0 == 0x80:
                    s2, n2 = length(b, q)
                    args.append("{")
                    out.append((depth, f"{name} {' '.join(args)}"))
                    args = []
                    instructions(b, s2, s2 + n2, depth + 1, out)
                    out.append((depth, "}"))
                    q = s2 + n2
                    continue
                t, q = operand(b, q)
                if q is None:
                    break
                if KEYED.get(name) == ai and _keys is not None and t.startswith("0x"):
                    key = int(t, 16)
                    r = _keys.get(key)
                    if r:
                        note = f"{key:04X}" + (f" {r['english']}" if r["english"] else "")
                        t = r["name"]
                    elif key in _opts[2]:
                        note = f"{key:04X} {_opts[2][key]}"
                    if key in _opts[2] and name != "trap":
                        owner = _opts[0].get(key)
                elif first and name == "print" and t[:1] == "'" and _prints.get(t[1:-1]):
                    note = _prints[t[1:-1]]
                first = False
                ai += 1
                args.append(t)
            if name == "print" and _collect is not None:
                _collect.append(list(args))
            if args or not out or out[-1] != (depth, "}"):
                out.append((depth, f"{name} {' '.join(args)}".rstrip()))
            # Keyword items after the argument list: `if` takes `e` (else) and
            # `i` (else if: condition, block); `switch` takes `c` (case: value,
            # block) and `d` (default).
            while q < start + n and b[q] & 0xF0 == 0x50:
                s2, n2 = length(b, q)
                k = chr(b[s2])
                konami = _opts is not None and not (name in ("if", "switch") and k in KEYWORDS)
                label, r = [KEYWORDS[k] if name in ("if", "switch") and k in KEYWORDS else ("-" + k if konami else k + ":")], s2 + 1
                used.append(k)
                while r < s2 + n2:
                    if b[r] & 0xF0 == 0x80:
                        s3, n3 = length(b, r)
                        out.append((depth, " ".join(label + ["{"])))
                        label = []
                        instructions(b, s3, s3 + n3, depth + 1, out)
                        out.append((depth, "}"))
                        r = s3 + n3
                        continue
                    t, r = operand(b, r)
                    label.append(t)
                if konami and len(label) > 2 and label[0] == "-" + k:  # values of an option: -p x,y,z
                    label = [label[0], ",".join(label[1:])]
                if label and out[-1][0] == depth and out[-1][1] != "}":
                    out[-1] = (depth, out[-1][1] + " " + " ".join(label))
                elif label:
                    out.append((depth, " ".join(label)))
                q = s2 + n2
            if owner and used:
                import gcloptions
                desc = gcloptions.describe(owner, list(dict.fromkeys(used)))
                if desc:
                    note = (note + ": " if note else "") + desc
            if note:
                out[line0] = (out[line0][0], out[line0][1] + "  # " + note)
        elif kind == 7:
            pid = b[start] | b[start + 1] << 8
            out.append((depth, f"proc_{pid} {' '.join(operands(b, start + 2, start + n))}".rstrip()))
        elif kind == 3:
            out.append((depth, expression(b, start, start + n)))
        else:
            out.append((depth, f".byte {bytes(b[p:start + n]).hex()}"))
        p = start + n
    return out


VARIABLE = re.compile(r"\b(gs|r700|r708)\[(0x[0-9a-f]+(?:\.\d+)?)\]:t(\d+)(?:\((\d+),(\([^()]*\)|[^(),]*)\))?"
                      r"|\b(arg\d+|local\d+)\b")


def name_variables(text, cid):
    """Konami-style names for the variables in one line (gcl/names/var.csv,
    param.csv), the raw storage and English added to a trailing comment.
    Quoted strings and comments are left alone."""
    vars_, params = gclnames.var_names(), gclnames.param_names()
    code, sep, note = text.partition("  # ")
    notes = []

    def sub(m):
        if m[6]:
            r = params.get((cid, m[6]))
            if not r:
                return m[0]
            notes.append(f"{m[6]}" + (f" {r['english']}" if r["english"] else ""))
            return r["name"]
        key = f"{m[1]}:{m[2]}:t{m[3]}" + (f"({m[4]})" if m[4] else "")
        r = vars_.get(key)
        if not r:
            return m[0]
        notes.append(f"{m[0] if not m[4] else key.replace(':', '[', 1).replace(':t', ']:t', 1)}"
                     + (f" {r['english']}" if r["english"] else ""))
        if not m[4]:
            return r["name"]
        i = m[5]
        d = gclnames.index_define(key, i, cid)
        if d:
            return f"{r['name']}[{d}]"
        a = re.fullmatch(r"\(?(arg\d+|local\d+)\)?", i)
        if a and (cid, a[1]) in params:
            p = params[cid, a[1]]
            notes.append(a[1] + (f" {p['english']}" if p["english"] else ""))
            i = p["name"]
        return f"{r['name']}[{i}]"

    parts = re.split(r"('(?:[^'\\]|\\.)*')", code)
    code = "".join(p if p[:1] == "'" else VARIABLE.sub(sub, p) for p in parts)
    if notes:
        seen = list(dict.fromkeys(notes))
        note = note + ("; " if note else "") + "; ".join(seen)
        sep = "  # "
    return code + sep + note


_callbacks = None
_lock = threading.RLock()  # the module globals above are per call (the studio serves threads)


def callback_names():
    """{registry key: its callback's current function name}."""
    global _callbacks
    if _callbacks is None:
        fn = {}
        with open(os.path.join(ROOT, "symbols", "functions.csv")) as f:
            for r in csv.DictReader(f):
                fn[int(r[next(iter(r))], 16)] = r["name"]
        callbacks = {}
        with open(os.path.join(ROOT, "data", "actor_registry.csv")) as f:
            for r in csv.DictReader(f):
                cb = int(r["callback"], 16) & ~1
                callbacks[int(r["key"], 16)] = fn.get(cb, f"sub_{cb:08X}")
        _callbacks = callbacks
    return _callbacks


_texts = None


def text_excerpts():
    """{string id: short English (or Japanese) excerpt} from the extracted text
    bank (build/text/bank.tsv) and the fan translation (build/text/english.tsv)
    when they exist; ROM- and translation-derived, shown only, never stored."""
    global _texts
    if _texts is None:
        texts = {}
        for f in ("bank.tsv", "english.tsv"):  # English overrides Japanese
            try:
                with open(os.path.join(ROOT, "build", "text", f), encoding="utf-8") as bank:
                    for ln in bank:
                        p = ln.rstrip("\n").split("\t")
                        if len(p) > 2 and p[1] == "T" and p[0].isdigit():
                            t = re.sub(r"<[^>]*>", "", p[2].replace("<NAME>", "Django")).replace("\\n", " ").strip()
                            if t:
                                texts[int(p[0])] = t if len(t) <= 48 else t[:47] + "…"
            except OSError:
                pass
        _texts = texts
    return _texts


def name_texts(text):
    """Add the excerpt of each text#N in a line's code to its comment."""
    code, sep, note = text.partition("  # ")
    ex = [f'text#{n} "{text_excerpts()[int(n)]}"' for n in re.findall(r"text#(\d+)", code) if int(n) in text_excerpts()]
    if not ex:
        return text
    return code + "  # " + "; ".join(([note] if note else []) + ex)


def disassemble(img, pid, names=False):
    """(depth, text) lines of procedure slot pid. With names, registry keys
    after chara/command print as their GCL names (gcl/names/chara.csv), the
    key and English in a trailing comment, Japanese print strings get their
    translation (gcl/prints.csv), and variables, parameters and locals named
    by the debug prints (gcl/names/var.csv, param.csv) print Konami-style
    (`$f:NAME`, `$:P_NAME`) with the storage in the comment; without, keys
    and storage stay raw (for tools that parse the text)."""
    with _lock:
        return _disassemble(img, pid, names)


def _disassemble(img, pid, names):
    global _keys, _prints, _opts
    a = img.proc_address(pid)
    if a is None:
        return []
    b = img.rom
    start, n = length(b, a)
    _keys = gclnames.best("chara") if names else None
    _prints = gclnames.prints() if names else {}
    if names:
        import gcloptions
        _opts = (gcloptions.registry_schemas(), gcloptions.command_schemas(), callback_names())
    try:
        out = instructions(b, start, start + n)
        return [(d, name_texts(name_variables(t, pid + 1))) for d, t in out] if names else out
    finally:
        _keys, _prints, _opts = None, {}, None


def print_args(img, pid):
    """The operand texts of every print in procedure slot pid (names off)."""
    global _collect
    a = img.proc_address(pid)
    if a is None:
        return []
    start, n = length(img.rom, a)
    with _lock:
        _collect = []
        try:
            instructions(img.rom, start, start + n)
            return _collect
        finally:
            _collect = None


def dis_lines(img, ids=None, names=True):
    """Text of `gcx.py dis`: for each call id (default: all), a header
    `proc ID (slot ID-1, flag F):` and the indented body."""
    out = []
    for cid in ids if ids is not None else range(1, len(img.procs) + 1):
        slot = cid - 1
        if not 0 <= slot < len(img.procs):
            continue
        lines = disassemble(img, slot, names=names)
        if img.proc_address(slot) is not None:
            out.append(f"proc {cid} (slot {slot}, flag {img.procs[slot] >> 24}):")
            out += ["    " * (d + 1) + t for d, t in lines]
    return out


def main():
    rom = load_rom()
    img = Image(rom)
    cmd = sys.argv[1] if len(sys.argv) > 1 else "info"
    if cmd == "info":
        used = sum(img.proc_address(i) is not None for i in range(len(img.procs)))
        print(f"timestamp {img.timestamp:#x}; {len(img.procs)} procedure slots, {used} used; "
              f"body {img.body + ROM_BASE:08X} ({img.body_size:#x} bytes); sections "
              + ", ".join(f"{img.base + s + ROM_BASE:08X}" for s in img.sections))
    elif cmd == "dis":
        args = sys.argv[2:]
        slots = "--slot" in args
        nums = [int(x, 0) for x in args if x != "--slot"]
        ids = [n + 1 for n in nums] if slots else nums
        for line in dis_lines(img, ids or None):
            print(line)
    elif cmd == "chara":
        reg = {}
        with open(os.path.join(ROOT, "data", "actor_registry.csv")) as f:
            for r in csv.DictReader(f):
                reg[int(r["key"], 16)] = (r["callback"], r["name"])
        for pid in range(len(img.procs)):
            for d, t in disassemble(img, pid):
                for m in re.finditer(r"\bchara (\S+)( [^;}]*)?", t):
                    k = m.group(1)
                    key = int(k, 0) if k.startswith("0x") or k.isdigit() else None
                    cb = reg.get(key, ("?", "?")) if key is not None else ("?", "?")
                    print(f"{pid + 1}\t{m.group(0).strip()}\t{cb[0]}\t{cb[1]}")


if __name__ == "__main__":
    main()
