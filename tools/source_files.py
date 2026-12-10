#!/usr/bin/env python3
"""What the ROM data proves about the original source-file boundaries.

  source_files.py                    every finding, by the first unit it touches, ROM order
  source_files.py --unit FILE.c      the findings that touch one unit, and what it owns
  source_files.py --dump START END   the evidence objects between two addresses (either section)
  source_files.py --validate         each code-side evidence kind against the known boundaries

The original link put every object's `.rodata`, then every object's `.data`, in the order of
the objects' code (docs/DATA_TRACKING.md 2.3). So each original file owns one contiguous run of
`.rodata` and one of `.data`, both in code order. The evidence:

* **Readers.** A word in a function's literal pool that points into `.rodata`
  (`0824DAFC-08250674`, `08602C8C-08603300`) or `.data` (`08603300-08614DCC`) makes that
  function a reader of the object there. A string literal lives in the file of every function
  that reads it (literals are file-local and agbcc keeps one copy per file). A table lives in
  the file of at least one reader; which one is unknown, since another file may read it through
  `extern`.
* **File-start markers.** Each file that included `eneexin.h` (any path) left one copy of the
  header's `__FILE__` where its `.rodata` begins (`notes/eneexin_runs_2026-12-09.md`). Two
  different `__FILE__` names (`"vonthk.c"`, `"voncom.c"`) are two files.
* **Order.** Object X before object Y in one section means file(X) <= file(Y).

What follows, at function granularity:

* `one file A..B`: functions A through B were one file: a string literal read by both ends
  (overlapping ranges joined). When A and B lie in different units, those units merge.
* `order A..B`: functions A through B were one file if every table's file reads it: X lies
  before Y in a section, but the reader that must own Y comes before the one that must own X.
  An `extern` table only later files read gives a false (typically long) range, so these are
  merge candidates to check, not proofs, and they do not narrow the file starts below. Here
  a table inside a `symbols/c_rodata.csv` range belongs to that unit's file.
* `N file starts`: N files begin after function A and at or before function B (N markers or a
  name change separate the objects A and B read). Function starts inside a `one file` range
  are not candidates. When the units start fewer than N files among the candidates, the finding
  is a `split`, otherwise a `bound`; fewer candidates than N is a `conflict`.
* `owner order`: two units' `symbols/c_rodata.csv` ranges in a section are in the opposite
  order from their code (a misassigned table, or one file).

Code-side evidence:

* **`__LINE__` numbers.** The enemy code reports with a `__FILE__` name and a line
  (`"bokucom.c", 146`); `call_lines` finds each call in the ROM (27 calls, 11 names). Within one
  name the lines rise with the code address (a fall is a `line order` finding). The code between
  two calls of one file, at least LINE_SPAN lines apart, measures how many bytes a line compiles
  to (4.2 to 12.1). A call on line L at A has L - 1 lines before it, so with no line above
  LINE_MARGIN times the most measured, the file starts at or after A - (L - 1) * that rate, and
  after the reader of what precedes its name in `.rodata`. `line budget split`: no unit starts
  in that window, so the unit holding the call starts before its file does and holds two files;
  the text gives the rate at which it would be one file. `line budget bound` otherwise. Lines
  bound a file's start from below only (a line can compile to nothing).
* **Measured and not used** (`--validate` prints the numbers): identical functions (one copy of
  a header's static helper per file) also occur twice within one file, a copy and paste;
  padding: every function is word-aligned and padded with zeros, so a file start looks like any
  other function start; RAM order: one-unit RAM objects lie in code order only about three
  times in four.

Library units (`src/lib/`, whose float constants look like pointers) and the data-only ranges
(`data/manifest.csv`, and units without functions in `symbols/c_rodata.csv`) are left out.
"""
import argparse
import bisect
import csv
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from romlib import ROOT  # noqa: E402

ROM_BASE = 0x08000000
RODATA = ((0x0824DAFC, 0x08250674), (0x08602C8C, 0x08603300))
DATA = ((0x08603300, 0x08614DCC),)
STRING = re.compile(rb"[\x20-\x7e]{2,}\x00")
FILE_NAME = re.compile(r"^[A-Za-z0-9_]+\.c$")
CODE_END_RAM = 0x0824DAFA  # progress.CODE_END: the code scanned for RAM addresses
LONG_ORDER = 40
LINE_MARGIN = 2.0  # a line may compile to this many times the most code measured per line
LINE_SPAN = 20  # rates are measured over at least this many lines (a few lines can be one macro)  # an order range over more units than this is listed only with --all


def section_of(addr):
    if any(lo <= addr < hi for lo, hi in RODATA):
        return ".rodata"
    if any(lo <= addr < hi for lo, hi in DATA):
        return ".data"
    return None


@dataclass
class Unit:
    path: str
    functions: list  # function addresses, ROM order
    index: int = 0

    @property
    def start(self):
        return self.functions[0]


@dataclass
class Item:
    """An object start in a data section: an address code reads, or a marker string."""
    addr: int
    kind: str  # 'ref' (read by code), 'copy' (an eneexin.h copy), 'name' (a __FILE__ string)
    readers: set = field(default_factory=set)  # function addresses
    text: str = ""  # set when the object is a string literal
    owner: tuple = ()  # (first, last function) of the unit c_rodata.csv says owns it

    @property
    def section(self):
        return section_of(self.addr)

    @property
    def literal(self):
        return bool(self.text)

    def owner_after(self, owners=False):
        """A file that starts after this object starts after this function. With OWNERS, a
        table's c_rodata.csv unit is taken as its file (which assumes the unit is one file)."""
        if owners and self.owner and not self.literal:
            return self.owner[1]
        return max(self.readers) if self.literal else min(self.readers)

    def owner_before(self, owners=False):
        """A file that ends before this object starts at or before this function."""
        if owners and self.owner and not self.literal:
            return self.owner[0]
        return min(self.readers) if self.literal else max(self.readers)


@dataclass
class Model:
    units: list  # Unit, ROM order
    starts: list  # every function start, sorted
    names: dict  # function address -> name
    unit_of: dict  # function address -> unit index
    items: list  # Item, by address
    owned: list = field(default_factory=list)  # (start, end, unit index) from c_rodata.csv
    lines: list = field(default_factory=list)  # LineCall, by address

    def name(self, addr):
        return self.names.get(addr, f"sub_{addr:08X}")


@dataclass
class Finding:
    kind: str  # 'one file', 'one file (one unit)', 'split', 'bound', 'conflict', 'owner order'
    lo: int  # first function the finding touches
    hi: int  # last function
    count: int  # file starts (for split/bound)
    text: str
    units: tuple = ()  # the units it is about, when not every unit from lo to hi


def string_at(rom, addr):
    """The NUL-terminated printable string starting at ADDR and zero-padded to a word, or
    None. (agbcc emits each literal word-aligned.)"""
    m = STRING.match(rom, addr - ROM_BASE)
    if not m or any(rom[m.end():m.end() + (-m.end() & 3)]):
        return None
    return m.group()[:-1].decode()


def scan_items(rom, starts, code_end, skip=()):
    """Objects in both sections: literal-pool targets with their readers, and marker strings.
    SKIP: (lo, hi) address ranges of objects to leave out."""
    items = {}
    for off in range(starts[0] - ROM_BASE, code_end - ROM_BASE - 3, 4):
        word = int.from_bytes(rom[off:off + 4], "little")
        if section_of(word) is None or any(lo <= word < hi for lo, hi in skip):
            continue
        i = bisect.bisect_right(starts, off + ROM_BASE) - 1
        item = items.setdefault(word, Item(word, "ref"))
        item.readers.add(starts[i])
    for lo, hi in RODATA:
        inside = 0  # the end of the last string found: no new one starts before it
        for addr in range(lo + (-lo & 3), hi, 4):
            text = string_at(rom, addr) if addr >= inside else None
            if not text:
                continue
            inside = addr + len(text) + 1
            if text.endswith("eneexin.h"):
                kind = "copy"
            elif FILE_NAME.match(text):
                kind = "name"
            else:
                continue
            item = items.setdefault(addr, Item(addr, kind))
            item.kind = kind
    for item in items.values():
        if item.section == ".rodata" and rom[item.addr - ROM_BASE - 1] == 0:
            item.text = string_at(rom, item.addr) or ""
    return sorted(items.values(), key=lambda item: item.addr)


@dataclass
class LineCall:
    """A call that passes a __FILE__ name and a __LINE__ constant (an assert-like report)."""
    func: int  # the calling function
    addr: int  # the BL
    name: str  # the file name
    line: int


def _thumb_writes(h):
    """The registers a Thumb instruction may write, as a set; None when every register is lost
    (an unconditional branch, swi, or a form not decoded here)."""
    if h < 0x2000:  # shift by immediate, add/sub
        return {h & 7}
    if h < 0x4000:  # mov/cmp/add/sub #imm8
        return set() if (h >> 11) & 3 == 1 else {(h >> 8) & 7}
    if h < 0x4400:  # ALU; tst, cmp, cmn write nothing
        return set() if (h >> 6) & 0xF in (8, 0xA, 0xB) else {h & 7}
    if h < 0x4800:  # hi-register add/cmp/mov/bx
        op, rd = (h >> 8) & 3, ((h >> 4) & 8) | (h & 7)
        if op == 3 or rd == 15:
            return None
        return {rd} if op != 1 else set()
    if h < 0x5000:  # ldr rd, [pc, #imm]
        return {(h >> 8) & 7}
    if h < 0x6000:  # register offset; loads are the upper five
        return {h & 7} if (h >> 9) & 7 >= 3 else set()
    if h < 0x9000:  # immediate offset; bit 11 is load
        return {h & 7} if h & 0x800 else set()
    if h < 0xA000:  # sp-relative
        return {(h >> 8) & 7} if h & 0x800 else set()
    if h < 0xB000:  # add rd, pc/sp, #imm
        return {(h >> 8) & 7}
    if h < 0xC000:  # misc: pop writes its list, pop {pc} returns
        if (h >> 8) == 0xBD:
            return None
        return {r for r in range(8) if h >> r & 1} if (h >> 9) == 0x5E else set()
    if h < 0xD000:  # ldm/stm: the base, and ldm's list
        return {(h >> 8) & 7} | ({r for r in range(8) if h >> r & 1} if h & 0x800 else set())
    if h < 0xDF00:  # conditional branch
        return set()
    return None


def call_lines(rom, funcs, code_end):
    """Every BL whose argument registers hold a pointer to a `.rodata` file-name string and,
    in the next register, a constant: [LineCall]. FUNCS: [(name, address)]. A linear scan
    over each function tracks constants set by mov, ldr from the pool, lsl, add and mov
    between registers; it forgets everything after an unconditional branch."""
    addrs = sorted(a for _, a in funcs)
    out = []
    for start, end in zip(addrs, addrs[1:] + [code_end]):
        regs = {}
        off, stop = start - ROM_BASE, end - ROM_BASE
        while off < stop - 1:
            h = int.from_bytes(rom[off:off + 2], "little")
            pc = off + ROM_BASE
            if h >> 11 == 0x1E and off + 3 < stop:  # BL prefix
                low = int.from_bytes(rom[off + 2:off + 4], "little")
                if low >> 11 == 0x1F:
                    for r in range(3):
                        text = (string_at(rom, regs[r]) if r in regs and regs[r] is not None
                                and section_of(regs[r]) == ".rodata" else None)
                        if text and FILE_NAME.match(text) and regs.get(r + 1) is not None:
                            out.append(LineCall(start, pc, text, regs[r + 1]))
                    for r in range(4):
                        regs.pop(r, None)
                    off += 4
                    continue
            top = h >> 11
            if top == 0x04:  # mov rd, #imm
                regs[(h >> 8) & 7] = h & 0xFF
            elif top == 0x09:  # ldr rd, [pc, #imm]
                at = ((pc + 4) & ~3) + (h & 0xFF) * 4 - ROM_BASE
                regs[(h >> 8) & 7] = int.from_bytes(rom[at:at + 4], "little")
            elif top == 0x00 and regs.get((h >> 3) & 7) is not None:  # lsl rd, rs, #imm
                regs[h & 7] = (regs[(h >> 3) & 7] << ((h >> 6) & 31)) & 0xFFFFFFFF
            elif top == 0x06 and regs.get((h >> 8) & 7) is not None:  # add rd, #imm
                regs[(h >> 8) & 7] += h & 0xFF
            elif (h >> 9) == 0x0E and regs.get((h >> 3) & 7) is not None:  # add rd, rs, #imm3
                regs[h & 7] = regs[(h >> 3) & 7] + ((h >> 6) & 7)
            elif (h >> 8) == 0x46 and not h & 0x80 and not h & 0x40:  # mov rd, rs (low regs)
                regs[h & 7] = regs.get((h >> 3) & 7)
            else:
                written = _thumb_writes(h)
                if written is None:
                    regs = {}
                else:
                    for r in written:
                        regs.pop(r, None)
            off += 2
    return out


def twin_families(rom, funcs, code_end, min_size=12):
    """[[function address...]]: functions whose code is identical with each BL resolved to its
    target and trailing alignment dropped, so the same calls and the same pool words. A static
    helper a header defines is compiled once per file that uses it, so its copies would lie in
    different files; but a file can also hold two copies of one function under two names."""
    addrs = sorted(a for _, a in funcs)
    families = {}
    for start, end in zip(addrs, addrs[1:] + [code_end]):
        if end - start < min_size:
            continue
        body = rom[start - ROM_BASE:end - ROM_BASE]
        while body.endswith(b"\0\0"):
            body = body[:-2]
        key, off = [], 0
        while off + 1 < len(body):
            h = int.from_bytes(body[off:off + 2], "little")
            low = int.from_bytes(body[off + 2:off + 4], "little") if off + 3 < len(body) else 0
            if h >> 11 == 0x1E and low >> 11 == 0x1F:
                rel = ((h & 0x7FF) << 12) | ((low & 0x7FF) << 1)
                key.append(("bl", start + off + 4 + rel - (rel & 0x400000) * 2))
                off += 4
            else:
                key.append(h)
                off += 2
        families.setdefault(tuple(key), []).append(start)
    return [f for f in families.values() if len(f) > 1]


def extra_padding(rom, starts):
    """[(function, bytes)]: function starts with more than two zero bytes right before them.
    Every function here is word-aligned and agbcc pads each one to a word with zeros, so only
    zeros beyond the two an odd halfword needs could mark the end of an object's .text."""
    out = []
    for f in starts:
        off, k = f - ROM_BASE, 0
        while off - k - 2 >= 0 and rom[off - k - 2:off - k] == b"\0\0":
            k += 2
        if k > 2:
            out.append((f, k))
    return out


def load_units(funcs, root=ROOT):
    """Every C unit with the functions it covers (C definitions and INCLUDE_ASM)."""
    from split import c_functions
    addr = {n: a for n, a in funcs}
    addr.update({f"sub_{a:08X}": a for _, a in funcs})
    units = []
    for path in sorted(Path(root, "src").rglob("*.c")):
        found = sorted({addr[n] for n in c_functions(path) if n in addr})
        if found:
            units.append(Unit(str(path.relative_to(root)), found))
    return units


def load_owned(units, root=ROOT):
    index = {u.path: u.index for u in units}
    out = []
    with open(Path(root, "symbols", "c_rodata.csv")) as f:
        for row in csv.DictReader(line for line in f if not line.startswith("#")):
            if row["unit"] in index:
                out.append((int(row["start"], 16), int(row["end"], 16), index[row["unit"]]))
    return sorted(out)


def data_only_ranges(units, root=ROOT):
    """Ranges no code file owns: data/manifest.csv, and c_rodata.csv's data-only units."""
    with open(Path(root, "data", "manifest.csv")) as f:
        out = [(int(r["start"], 16), int(r["end"], 16)) for r in csv.DictReader(f)]
    coded = {u.path for u in units}
    with open(Path(root, "symbols", "c_rodata.csv")) as f:
        for row in csv.DictReader(line for line in f if not line.startswith("#")):
            if row["unit"] not in coded:
                out.append((int(row["start"], 16), int(row["end"], 16)))
    return out


def build_model(units, funcs, items, owned=()):
    """FUNCS: [(name, address)]. Units under src/lib/ are left out, and so are their readers."""
    units = sorted((u for u in units if not u.path.startswith("src/lib/")), key=lambda u: u.start)
    for i, unit in enumerate(units):
        unit.index = i
    unit_of = {a: u.index for u in units for a in u.functions}
    for item in items:
        item.readers = {r for r in item.readers if r in unit_of}
    items = [i for i in items if i.readers or i.kind != "ref"]
    return Model(units, sorted(a for _, a in funcs), {a: n for n, a in funcs}, unit_of, items,
                 list(owned))


def load_model():
    import progress
    from romlib import load_rom
    funcs, _ = progress.load_functions()
    starts = sorted(a for _, a in funcs)
    units = load_units(funcs)
    rom = load_rom(verify=False)
    model = build_model(units, funcs, scan_items(rom, starts, progress.CODE_END,
                                                 data_only_ranges(units)))
    set_owned(model, load_owned(model.units))
    model.lines = [c for c in call_lines(rom, funcs, progress.CODE_END) if c.func in model.unit_of]
    return model


def set_owned(model, owned):
    """Record c_rodata.csv's owners: an owned object's file is its unit's."""
    model.owned = sorted(owned)
    for item in model.items:
        for start, end, u in model.owned:
            if start <= item.addr < end:
                unit = model.units[u]
                item.owner = (unit.start, unit.functions[-1])


def describe(model, item):
    what = f"{item.addr:08X}"
    if item.text:
        what += f' "{item.text}"'
    if item.readers:
        what += " (read by " + ", ".join(model.name(r) for r in sorted(item.readers)) + ")"
    return what


def join(raw):
    """Join overlapping (lo, hi, why) ranges into (lo, hi, [why])."""
    joined = []
    for lo, hi, why in sorted(raw):
        if joined and lo <= joined[-1][1]:
            plo, phi, whys = joined[-1]
            joined[-1] = (plo, max(phi, hi), whys + [why])
        else:
            joined.append((lo, hi, [why]))
    return joined


def one_file_ranges(model):
    """[(lo, hi, [evidence])]: function ranges a string literal proves to be one file."""
    return join((min(i.readers), max(i.readers), f"one copy of the literal {describe(model, i)}")
                for i in model.items if i.literal and len(i.readers) > 1)


def order_ranges(model):
    """[(lo, hi, [evidence])]: ranges one file, if each table's file reads it. X lies before Y
    in a section, but the reader that must own Y comes before the one that must own X. A table
    only other files read (extern) gives a false range, typically a long one."""
    raw = []
    for section in (".rodata", ".data"):
        refs = [i for i in model.items if i.section == section and i.readers]
        for a, x in enumerate(refs):
            rx = x.owner_after(owners=True)
            for y in refs[a + 1:]:
                if x.owner and x.owner == y.owner:
                    continue  # one unit's objects, in any order
                ry = y.owner_before(owners=True)
                if ry < rx:
                    lo = min(y.readers) if y.literal else ry
                    hi = max(x.readers) if x.literal else rx
                    raw.append((lo, hi, f"{describe(model, x)} lies before {describe(model, y)}"))
    # Joining would let one extern table chain everything; keep each range, once.
    seen = {}
    for lo, hi, why in raw:
        seen.setdefault((lo, hi), []).append(why)
    return [(lo, hi, whys) for (lo, hi), whys in sorted(seen.items())]


def start_findings(model, joined):
    """File starts the markers and name changes require, as split, bound or conflict findings."""
    out = []
    prev, copies = None, []
    for item in (i for i in model.items if i.section == ".rodata"):
        if item.kind == "copy":  # a copy some code reads is a marker and an object
            copies.append(item)
        if not item.readers:
            continue
        count = len(copies)
        if not count and prev is not None and prev.kind == "name" and item.kind == "name" \
                and prev.text != item.text:
            count = 1
        if count and prev is not None:
            out.append(starts_between(model, joined, prev, item, count, copies))
        prev, copies = item, []
    return out


def starts_between(model, joined, before, after, count, copies):
    lo, hi = before.owner_after(), after.owner_before()
    where = (f"eneexin.h copies {copies[0].addr:08X}-{copies[-1].addr:08X}" if copies else
             "a new __FILE__ name")
    evidence = f"Before: {describe(model, before)}. After: {describe(model, after)}"
    if lo >= hi:
        return Finding("conflict", min(lo, hi), max(lo, hi), count,
                       f"{count} file start(s) ({where}), but {model.name(hi)} does not follow "
                       f"{model.name(lo)}. {evidence}")
    i, j = bisect.bisect_right(model.starts, lo), bisect.bisect_right(model.starts, hi)
    candidates = [f for f in model.starts[i:j] if not any(a < f <= b for a, b, _ in joined)]
    unit_starts = {u.start for u in model.units}
    starting = sum(1 for f in candidates if f in unit_starts)
    if len(candidates) < count:
        kind = "conflict"
    elif starting < count:
        kind = "split"
    else:
        kind = "bound"
    shown = ", ".join(model.name(f) for f in candidates[:6])
    if len(candidates) > 6:
        shown += f", ... ({len(candidates)} candidates)"
    return Finding(kind, lo, hi, count,
                   f"{count} file start(s) ({where}) after {model.name(lo)}, at or before "
                   f"{model.name(hi)}: at {shown}; the units start {starting} there. {evidence}")


def owner_findings(model):
    out = []
    for section in (".rodata", ".data"):
        rows = [r for r in model.owned if section_of(r[0]) == section]
        for (s1, _, u1), (s2, _, u2) in zip(rows, rows[1:]):
            if u2 < u1:
                a, b = model.units[u2], model.units[u1]
                out.append(Finding("owner order", a.start, b.functions[-1], 0,
                                   f"{b.path} owns {s1:08X} before {a.path}'s {s2:08X}, "
                                   f"but its code comes after", (u2, u1)))
    return out


def line_rates(model):
    """[(bytes per line, name, first call, second call)] between consecutive calls that pass
    the same file name and at least LINE_SPAN lines apart: how much code one source line of
    these files compiles to on average. (Over a few lines the rate says little: dogcom.c's lines
    130 and 135 are 162 bytes apart, a macro's expansion.)"""
    out = []
    by_name = {}
    for c in sorted(model.lines, key=lambda c: c.addr):
        by_name.setdefault(c.name, []).append(c)
    for name, calls in by_name.items():
        for a, b in zip(calls, calls[1:]):
            if b.line - a.line >= LINE_SPAN:
                out.append(((b.addr - a.addr) / (b.line - a.line), name, a, b))
    return out


def line_budget(model, rate):
    """{name: (earliest, call)}: the earliest address the file NAME can start at if no line of
    it compiles to more than RATE bytes. A call on line L at address A has lines 1..L-1 before
    it, so the file starts at or after A - (L - 1) * RATE; the tightest call counts."""
    out = {}
    for c in model.lines:
        e = c.addr - (c.line - 1) * rate
        if c.name not in out or e > out[c.name][0]:
            out[c.name] = (e, c)
    return out


def name_order_bound(model, name):
    """The function the file NAME starts after, from `.rodata` order: the reader of the last
    object before the name string that any code reads (as start_findings uses it); None if the
    name string is not in the model."""
    ro = [i for i in model.items if i.section == ".rodata"]
    for k, item in enumerate(ro):
        if item.kind == "name" and item.text == name:
            for prev in reversed(ro[:k]):
                if prev.readers:
                    return prev.owner_after()
            return None
    return None


def line_findings(model, joined, margin=LINE_MARGIN):
    """`line order` conflicts (a name whose line numbers fall as the code goes on: a second
    file of that name, or a header inline), and `line budget` ranges: where each named file
    can start, given that no line compiles to more than MARGIN times the most code measured
    between two calls of one file. `split` when no unit starts in that range."""
    out = []
    by_name = {}
    for c in sorted(model.lines, key=lambda c: c.addr):
        by_name.setdefault(c.name, []).append(c)
    for name, calls in by_name.items():
        for a, b in zip(calls, calls[1:]):
            if b.line < a.line:
                out.append(Finding("line order", a.func, b.func, 1,
                                   f'"{name}" line {a.line} in {model.name(a.func)} but line '
                                   f"{b.line} later in {model.name(b.func)}: a file starts "
                                   f"between them, or one is a header's inline"))
    rates = line_rates(model)
    if not rates:
        return out
    top = max(r[0] for r in rates)
    rate = top * margin
    unit_starts = {u.start for u in model.units}
    for name, (earliest, call) in sorted(line_budget(model, rate).items(),
                                         key=lambda kv: kv[1][1].addr):
        first = min(c.func for c in by_name[name])
        after = name_order_bound(model, name)
        if after is not None:  # the file starts after the reader of what precedes its name
            earliest = max(earliest, after + 1)
        i = bisect.bisect_left(model.starts, earliest)
        j = bisect.bisect_right(model.starts, first)
        candidates = [f for f in model.starts[i:j]
                      if not any(a < f <= b for a, b, _ in joined)]
        unit = model.units[model.unit_of[first]]
        starting = [f for f in candidates if f in unit_starts]
        flip = (call.addr - unit.start) / max(call.line - 1, 1)
        kind = "split" if not starting else "bound"
        shown = ", ".join(model.name(f) for f in candidates[:6])
        if len(candidates) > 6:
            shown += f", ... ({len(candidates)} candidates)"
        text = (f'"{name}" starts at {shown} (line {call.line} in {model.name(call.func)}, '
                f"at most {rate:.1f} bytes per line); the units start {len(starting)} there")
        if kind == "split":
            text += (f". {unit.path} starts at {model.name(unit.start)}: one file unless "
                     f'"{name}" averaged {flip:.1f} bytes per line, {flip / top:.1f}x the most '
                     f"measured ({top:.1f})")
        out.append(Finding(f"line budget {kind}", candidates[0] if candidates else first,
                           first, 1, text))
    return out


def findings(model):
    joined = one_file_ranges(model)
    out = []
    for kind, ranges in (("one file", joined), ("order", order_ranges(model))):
        for lo, hi, whys in ranges:
            if model.unit_of[lo] == model.unit_of[hi]:
                kind_here = kind + " (one unit)"
            else:
                kind_here = kind
            more = f"; and {len(whys) - 3} more" if len(whys) > 3 else ""
            units = model.unit_of[hi] - model.unit_of[lo] + 1
            if kind == "order" and units > LONG_ORDER:
                kind_here = "order (long: an extern table?)"
            out.append(Finding(kind_here, lo, hi, 0, f"{model.name(lo)} .. {model.name(hi)}: "
                               + "; ".join(whys[:3]) + more))
    out += start_findings(model, joined)
    out += owner_findings(model)
    out += line_findings(model, joined)
    return sorted(out, key=lambda f: (f.lo, f.hi))


def touched(model, finding):
    """Unit indices whose functions lie in the finding's range."""
    if finding.units:
        return list(finding.units)
    i = bisect.bisect_left(model.starts, finding.lo)
    j = bisect.bisect_right(model.starts, finding.hi)
    return sorted({model.unit_of[f] for f in model.starts[i:j] if f in model.unit_of})


def dump(model, lo, hi):
    for item in model.items:
        if lo <= item.addr < hi:
            units = sorted({model.units[model.unit_of[r]].path.split("/")[-1] for r in item.readers})
            readers = " ".join(model.name(r) for r in sorted(item.readers))
            text = f' "{item.text}"' if item.text else ""
            print(f"{item.addr:08X} {item.kind:4}{text} {', '.join(units)}: {readers}")


def validate(model):
    """Each code-side evidence kind against what is known for certain; prints hit rates."""
    import progress
    from romlib import load_rom
    rom = load_rom(verify=False)
    funcs, _ = progress.load_functions()
    joined = one_file_ranges(model)
    proven = [(lo, hi) for lo, hi, _ in joined]
    # 1. __LINE__ numbers
    by_name = {}
    for c in sorted(model.lines, key=lambda c: c.addr):
        by_name.setdefault(c.name, []).append(c)
    falls = sum(1 for calls in by_name.values() for a, b in zip(calls, calls[1:])
                if b.line < a.line)
    print(f"__LINE__: {len(model.lines)} calls pass a file name and a line, {len(by_name)} "
          f"names; lines fall {falls} times within a name (0 means every name is one file "
          f"with lines rising through its code)")
    rates = sorted(line_rates(model), key=lambda r: -r[0])
    for rate, name, a, b in rates:
        print(f"  {rate:5.1f} bytes/line  {name} lines {a.line}-{b.line} "
              f"({model.name(a.func)} .. {model.name(b.func)})")
    top = rates[0][0] if rates else 0
    unit_starts = {u.start for u in model.units}
    for name, (earliest, call) in line_budget(model, top * LINE_MARGIN).items():
        after = name_order_bound(model, name)
        first = min(c.func for c in by_name[name])
        exact = [f for f in model.starts
                 if max(earliest, (after or 0) + 1) <= f <= first]
        status = ("conflict" if not exact else
                  f"{len(exact)} candidate(s), {sum(f in unit_starts for f in exact)} unit "
                  f"start(s)")
        print(f"  budget {name}: {status}")
    # 2. twins
    families = twin_families(rom, funcs, progress.CODE_END)
    pairs = [(a, b) for fam in families for a, b in zip(fam, fam[1:])]
    inside = [(a, b) for a, b in pairs if any(lo <= a and b <= hi for lo, hi in proven)]
    same_unit = [(a, b) for a, b in pairs
                 if a in model.unit_of and model.unit_of.get(b) == model.unit_of[a]]
    near = [(a, b) for a, b in pairs
            if bisect.bisect_left(model.starts, b) - bisect.bisect_left(model.starts, a) <= 2]
    print(f"twins: {len(families)} families of identical code, {len(pairs)} consecutive pairs; "
          f"{len(inside)} pairs inside a proven one-file range (each refutes "
          f"'copies are in different files'); {len(same_unit)} in one current unit; "
          f"{len(near)} at most one function apart (copy and paste within a file looks the "
          f"same), so twins alone do not place a boundary")
    for a, b in inside[:5]:
        print(f"  {model.name(a)} = {model.name(b)}")
    # 3. padding
    lib = sorted(u.functions[0] for u in build_lib_units(funcs))
    pads = dict(extra_padding(rom, model.starts))
    at_lib = [f for f in lib[1:] if f in pads]
    print(f"padding: {len(pads)} function starts follow more than the two zero bytes word "
          f"alignment needs; {len(at_lib)} of {len(lib) - 1} library object starts do "
          f"(known file starts); the rest of the zeros are pool constants, so padding does "
          f"not mark file starts")
    for f, k in sorted(pads.items()):
        print(f"  {f:08X} {k} bytes before {model.name(f)}")
    # 4. RAM order
    inversions, single = ram_order(model, rom)
    print(f"RAM: {single} RAM objects read by one unit only; {inversions} lie in the opposite "
          f"order to their readers' code (the original placed common variables apart from "
          f"each file's statics), so RAM order is not used")
    return 0


def build_lib_units(funcs):
    return [u for u in load_units(funcs) if u.path.startswith("src/lib/")]


def ram_order(model, rom):
    """(inversions, objects): RAM objects (EWRAM, IWRAM) read by one unit only, and how often
    one lies after the next in address but its unit comes later in code."""
    readers = {}
    for off in range(model.starts[0] - ROM_BASE, CODE_END_RAM - ROM_BASE - 3, 4):
        word = int.from_bytes(rom[off:off + 4], "little")
        if 0x02000000 <= word < 0x02040000 or 0x03000000 <= word < 0x03008000:
            f = model.starts[bisect.bisect_right(model.starts, off + ROM_BASE) - 1]
            if f in model.unit_of:
                readers.setdefault(word, set()).add(model.unit_of[f])
    inversions = total = 0
    for base in (0x02000000, 0x03000000):
        seq = [min(r) for a, r in sorted(readers.items())
               if base <= a < base + 0x1000000 and len(r) == 1]
        total += len(seq)
        inversions += sum(1 for x, y in zip(seq, seq[1:]) if y < x)
    return inversions, total


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--unit", help="only findings touching this unit (path or basename)")
    parser.add_argument("--dump", nargs=2, metavar=("START", "END"))
    parser.add_argument("--validate", action="store_true",
                        help="check each code-side evidence kind against known boundaries")
    parser.add_argument("--all", action="store_true",
                        help="also list one-file ranges inside one unit")
    args = parser.parse_args(argv)
    model = load_model()
    if args.validate:
        return validate(model)
    if args.dump:
        dump(model, int(args.dump[0], 16), int(args.dump[1], 16))
        return 0
    want = None
    if args.unit:
        want = {u.index for u in model.units
                if u.path == args.unit or u.path.endswith("/" + args.unit)}
        if not want:
            parser.error(f"no unit {args.unit}")
        for u in sorted(want):
            unit = model.units[u]
            print(f"{unit.path}: {model.name(unit.start)} .. {model.name(unit.functions[-1])}")
            for start, end, owner in model.owned:
                if owner == u:
                    print(f"  owns {section_of(start)} {start:08X}-{end:08X}")
    last = None
    for f in findings(model):
        units = touched(model, f)
        if want is not None and not want & set(units):
            continue
        if f.kind.endswith("extern table?)") and not args.all:
            continue
        if f.kind.endswith("(one unit)") and not args.all and want is None:
            continue
        head = model.units[units[0]].path if units else "?"
        if head != last:
            print(head)
            last = head
        span = f" ({len(units)} units)" if len(units) > 1 and not f.units else ""
        print(f"  {f.kind}{span}: {f.text}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
