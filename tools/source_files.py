#!/usr/bin/env python3
"""What the ROM data proves about the original source-file boundaries.

  source_files.py                    every finding, by the first unit it touches, ROM order
  source_files.py --unit FILE.c      the findings that touch one unit, and what it owns
  source_files.py --dump START END   the evidence objects between two addresses (either section)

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
LONG_ORDER = 40  # an order range over more units than this is listed only with --all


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
    model = build_model(units, funcs, scan_items(load_rom(verify=False), starts,
                                                 progress.CODE_END, data_only_ranges(units)))
    set_owned(model, load_owned(model.units))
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


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--unit", help="only findings touching this unit (path or basename)")
    parser.add_argument("--dump", nargs=2, metavar=("START", "END"))
    parser.add_argument("--all", action="store_true",
                        help="also list one-file ranges inside one unit")
    args = parser.parse_args(argv)
    model = load_model()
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
