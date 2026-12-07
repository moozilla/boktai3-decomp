"""Per-kind writer sets for an actor field (wk-dead5, notes/unreachable_2026-12-07.md).

The monster state tables (Ghoul 08605C9C / 08605CF0, Bee 08605D64 / 08605D9C, ...) are installed
into an actor's callback slots (+0x284, +0x288, +0x28C, +0x294, +0x29C) and indexed by `behavior2AA` (actor +0x2AA).
Game-wide some writer stores every value 0-24 and 64, so a row is dead only if no writer that
can run on an actor holding that table stores its index. This module computes, for every
function, the set of table kinds whose actor it may run on as its first argument, and attributes
every store to the field to those kinds.

Rules (each one conservative; ALL means "any actor, any kind"):

* A table is found from code: a constant ROM address stored into a slot (SLOTS) of an actor;
  a store of any other value into a slot is a problem (it could move a table, and the field
  value with it, onto another actor).
  Each table is its own kind (named by its address; the installers' name prefixes are only
  printed). Its rows, for the report, run to the next table start or the first word that is
  neither 0 nor a Thumb pointer into the code; for entry attribution a word at L counts as a row
  of every table that starts at most 255 words before L (the index is a byte, and nothing bounds
  it before the proof).
* kinds(F) is the union over every way F is entered:
  - a ROM word (any byte offset) equal to F's address: the kind of the table whose row it is,
    ALL elsewhere (literal pools and tables the rule above did not find included);
  - a `bl` / tail `b` from G: kinds(G) if r0 holds G's own first argument at the call
    (`field_accesses(selves=True)` tracks it through copies, offsets 0 only, and callee-saved
    registers), else ALL;
  - a literal-pool load of F's address in any function: ALL (a callback installed somewhere).
  A function nothing enters may be entered in a way the rules do not see: ALL.
* Carried and shared values: an install of table K by F on its own actor links K with each kind
  of kinds(F) (the actor brings its field value into K, and keeps its tables in the other
  slots, so writers attributed to either run while it holds both); an install on another base
  links K with ALL. The writers of K are those of every kind linked to K, transitively and in
  both directions (`predecessors`).
* A store to the field whose base is the function's first argument (offset 0) writes to
  kinds(F); any other base (another actor, a loaded pointer, a loop-forgotten register) writes
  to ALL. A store whose value is not a set of constants is UNKNOWN for its kinds, as is an
  escape of the field's address. An unknown store blocks every table of its kinds.
* The dispatch: the table slots must be read only by REVIEWED_READERS (by hand from the matched
  C: `callbacks284[behavior2AA]` in SceneActorBehavior_DispatchPrimaryOrEnterState2, ...); any
  other load of a slot is a blocker. Callback_InvokeActor(actor, fn) is assumed (by hand, from
  its C) to call fn(actor), so a row runs with r0 = the actor that holds the table.

What it does not see (by construction of field_accesses): an address of the field computed
without its offset in the same function, through a loop or in another function; ARM code; the
decompressed resource words (no state-table address occurs there today, not checked here).
"""
from collections import defaultdict
from pathlib import Path
import re
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import dead_code

ROM = 0x08000000
ALL = 'ALL'
FIELD = 0x2AA
# Every callback slot of struct RoomActor the matched C indexes by behavior2AA (the others, +0x27C,
# +0x280, +0x290, +0x298, +0x2A0, are indexed by state2A8 or phase2A9).
SLOTS = (0x284, 0x288, 0x28C, 0x294, 0x29C)
# Functions that read a state-table slot. Each reviewed by hand from the matched C: the slot is
# indexed by behavior2AA of the same actor and the row called with that actor.
REVIEWED_READERS = {
    'SceneActorBehavior_DispatchPrimaryOrEnterState2': 'callbacks284[behavior2AA], Callback_InvokeActor(actor, ...)',
    'SceneActorState_DispatchTable29CState': 'callbacks29C[behavior2AA], Callback_InvokeActor(actor, ...)',
    'SceneActorBehavior_DispatchAlternateOrEnterState2': 'alternateBehaviorCallbacks[behavior2AA] (+0x288)',
    'SceneActorBehavior_DispatchOrEnterState2': 'behaviorCallbacks[behavior2AA] (+0x28C)',
    'SceneActorState_InvokeBehaviorCallback': 'callbacks294[behavior2AA]',
}


# Functions whose loads or stores at a slot offset are to another structure: read BY HAND from the
# matched C (no C type is checked by a tool). A listed function that no longer touches a slot
# offset is a problem (a stale review).
OTHER_STRUCTS = {
    'SceneActorProfiles_Add': 'struct SceneActorProfile (Heap_Alloc, a registry profile list entry)',
    'ActorMotion_AdvanceTowardScreenTarget': 'struct DepartureActor (Vanargand departure display)',
    'SceneMover_ApproachScreenX': 'struct DepartureActor (Vanargand departure display)',
    'VanargandHead_UpdatePlayerFollowingDisplay': 'struct DepartureActor (Vanargand departure display)',
    'VanargandHead_UpdatePastEdgeDeparture': 'struct DepartureActor (Vanargand departure display)',
}


def _prefix(name):
    return name.split('_')[0]


def tables(code, rom):
    """{table address: (kind, slot offset, [row words])} for every constant ROM address stored
    into a slot, and a list of problems."""
    found, problems = {}, []
    installs = defaultdict(set)    # table -> {(installing function, True if stored to its own actor)}
    for slot in SLOTS:
        for function, line, kind, offset, width, value, *rest in dead_code.field_accesses(
                code, slot, slot + 4, selves=True):
            if kind != 'store' or offset != slot or width != 4:
                continue
            if value is None and function not in OTHER_STRUCTS:   # a table chosen at run time
                problems.append(f'{function}: stores a table not known statically into slot +0x{slot:X}: {line}')
                continue
            for v in value or ():
                if ROM <= v < ROM + len(rom):
                    found.setdefault(v, set()).add((_prefix(function), slot))
                    installs[v].add((function, rest[0] == 'self'))
    starts = sorted(found)
    out = {}
    for i, start in enumerate(starts):
        owners = found[start]
        if len({s for _, s in owners}) != 1:
            problems.append(f'table {start:08X} installed into several slots {sorted(owners)}')
        slot = sorted(owners)[0][1]
        kind = f'{start:08X}'
        end = starts[i + 1] if i + 1 < len(starts) else start + 0x400
        rows = []
        for at in range(start, end, 4):
            word = struct.unpack_from('<I', rom, at - ROM)[0]
            if word != 0 and not (word & 1 and ROM <= word < ROM + 0x0024DAFC):
                break
            rows.append(word)
        out[start] = (kind, slot, rows, frozenset(installs[start]))
    return out, problems


def kinds(code, rom, table_map, names):
    """{function: set of kinds or {ALL}} by the entry rules above. `names` maps function name to
    address."""
    row_kind = defaultdict(set)
    for start, (kind, _, rows, _) in table_map.items():
        for i in range(256):
            row_kind[start + 4 * i].add(kind)
    entries = defaultdict(set)     # function -> {('kind', K) | ('from', G) | ALL}
    wanted = {v for n in code if n in names for v in (names[n], names[n] | 1)}
    words = defaultdict(list)      # every byte offset, as dead_code._words searches
    for shift in range(4):
        for i, (value,) in enumerate(struct.iter_unpack('<I', rom[shift:len(rom) - (len(rom) - shift) % 4])):
            if value in wanted:
                words[value].append(ROM + shift + 4 * i)
    for function in code:
        address = names.get(function)
        if address is None:
            entries[function].add(ALL)
            continue
        for value in (address, address | 1):
            for at in words.get(value, ()):
                if at in row_kind:
                    entries[function] |= {('kind', k) for k in row_kind[at]}
                else:
                    entries[function].add(ALL)
    for function, line, kind, target, _, extra, *_ in dead_code.field_accesses(code, FIELD, FIELD + 1, selves=True):
        if kind == 'invoke':
            entries[target].add(('from', function) if extra else ALL)
        elif kind == 'literal':
            entries[target].add(ALL)
    result = {f: set() for f in code}
    changed = True
    while changed:
        changed = False
        for function, ways in entries.items():
            new = set()
            for way in ways:
                if way == ALL:
                    new.add(ALL)
                elif way[0] == 'kind':
                    new.add(way[1])
                else:
                    new |= result.get(way[1], set())
            if ALL in new:
                new = {ALL}
            if not new <= result.setdefault(function, set()):
                result[function] = {ALL} if ALL in new | result[function] else new | result[function]
                changed = True
    # A function no way of entry was found for, or one entered only from such functions, may be
    # entered in a way the rules do not see (ARM code, a computed address): any kind.
    return {f: k or {ALL} for f, k in result.items()}


def predecessors(table_map, kind_of):
    """{kind: kinds linked to it}: an install of table K by F on its own actor links K with each
    kind of kinds(F); any other install (another actor's slot, an unattributed F) links K with
    ALL. Closed transitively, in both directions (see the module docstring)."""
    direct = defaultdict(set)
    for kind, _, _, installs in table_map.values():
        for function, own in installs:
            for other in kind_of.get(function, {ALL}) if own else {ALL}:
                direct[kind].add(other)
                direct[other].add(kind)
    closed = {}
    for kind in direct:
        seen, todo = set(), [kind]
        while todo:
            k = todo.pop()
            for p in direct.get(k, ()):
                if p not in seen:
                    seen.add(p)
                    todo.append(p)
        closed[kind] = seen
    return closed


def writers(code, kind_of):
    """[(function, line, kinds, values or None)] of every store to the field (and escapes as
    values None), attributed by the rules above."""
    out = []
    for function, line, kind, offset, width, value, *rest in dead_code.field_accesses(
            code, FIELD, FIELD + 1, selves=True):
        if kind not in ('store', 'escape'):
            continue
        ident = rest[0] if rest else None
        to = kind_of.get(function, {ALL}) if ident == 'self' else {ALL}
        if kind == 'escape' or value is None:
            byte = None
        else:
            byte = frozenset((v >> 8 * (FIELD - offset)) & 0xFF for v in value)
        out.append((function, line, frozenset(to), byte))
    return out


def readers(code):
    """Functions that load a word from a state-table slot."""
    found = set()
    for slot in SLOTS:
        for function, line, kind, offset, width, *_ in dead_code.field_accesses(code, slot, slot + 4):
            if kind == 'load' and offset == slot and width == 4:
                found.add(function)
    return found


def report(code, rom, names, carry=True):
    """({table: {'kind', 'slot', 'rows', 'stored', 'unknown', 'open', 'proven', ...}}, problems,
    kinds). A row is open when no writer that may run on an actor holding the table stores its
    index; it is proven never selected only if, besides, no such store has an unknown value and
    there is no global problem. With carry=False the value an actor brings into the table from
    an earlier one is ignored (a what-if for the hand-off; never a proof)."""
    table_map, problems = tables(code, rom)
    kind_of = kinds(code, rom, table_map, names)
    stores = writers(code, kind_of)
    read = readers(code)
    problems += [f'{f}: reads a state-table slot, not reviewed' for f in sorted(read - set(REVIEWED_READERS) - set(OTHER_STRUCTS))]
    problems += [f'{f}: reviewed as a slot reader but no longer loads a slot' for f in sorted(set(REVIEWED_READERS) - read)
                 if f in code]
    touched = read | {f for slot in SLOTS for f, _, k, o, *_ in dead_code.field_accesses(code, slot, slot + 4)
                      if k == 'store' and o == slot}
    problems += [f'{f}: reviewed as another structure but no longer touches a slot' for f in sorted(set(OTHER_STRUCTS) - touched)
                 if f in code]
    before = predecessors(table_map, kind_of) if carry else {}
    out = {}
    for start, (kind, slot, rows, installs) in table_map.items():
        carried = before.get(kind, set())
        mine = [s for s in stores if ALL in s[2] or ALL in carried or s[2] & ({kind} | carried)]
        stored = set().union(*(s[3] for s in mine if s[3] is not None))
        unknown = [(f, line) for f, line, _, v in mine if v is None]
        open_rows = [i for i, w in enumerate(rows) if w and i not in stored]
        out[start] = {'kind': kind, 'owners': sorted({_prefix(f) for f, _ in installs}), 'slot': slot, 'rows': rows, 'stored': stored, 'unknown': unknown,
                      'open': open_rows, 'carried': carried,
                      'installs': sorted(installs),
                      'writers': {i: sorted({f for f, _, k, v in stores if v and i in v}) for i in open_rows},
                      'proven': [] if unknown or problems or not carry else open_rows}
    return out, problems, kind_of


def summary(code, rom, names):
    """Printable lines: the sound result, then the what-if without carried-in values."""
    out = []
    for carry in (True, False):
        result, problems, kind_of = report(code, rom, names, carry)
        every = sum(1 for k in kind_of.values() if k == {ALL})
        proven = sum(len(r['proven']) for r in result.values())
        mode = 'sound' if carry else 'what-if: values carried in from an earlier table ignored, not a proof'
        out.append(f'kind writers of +0x{FIELD:X} ({mode}): {len(result)} state tables; {every} of '
                   f'{len(kind_of)} functions may run on any kind; {proven} rows proven never selected')
        if carry:
            by_function = defaultdict(list)
            for p in problems:
                by_function[p.split(':')[0]].append(p.split(': ', 1)[1].split(':')[0])
            out.append(f'  ! {len(problems)} problems in {len(by_function)} functions (each blocks every '
                       f'proof; most are other structures at a slot offset, to be shown by C type):')
            out += [f'    {f}: {sorted(set(v))[0]}{f" (x{len(v)})" if len(v) > 1 else ""}' for f, v in sorted(by_function.items())]
        for start, r in sorted(result.items()):
            if not r['open']:
                continue
            out.append(f'  {start:08X} {"/".join(r["owners"])} +0x{r["slot"]:X}: {len(r["rows"])} rows; {len(r["unknown"])} '
                       f'stores of unknown value; carried in from {"ALL" if ALL in r["carried"] else sorted(r["carried"]) or "none"}')
            for i in r['open']:
                out.append(f'    row {i} ({r["rows"][i]:08X}) stored by no writer of this kind; writers of '
                           f'other kinds: {r["writers"][i]}')
    return out


def load():
    code = dead_code._code_functions(Path('gen/code.s'))
    rom = Path('baserom.gba').read_bytes()
    names = {}
    for line in Path('symbols/functions.csv').read_text().splitlines()[1:]:
        parts = line.split(',')
        names[parts[1]] = int(parts[0], 16)
    return code, rom, names


def main():
    print('\n'.join(summary(*load())))


if __name__ == '__main__':
    main()
