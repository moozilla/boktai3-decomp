"""Static reachability of every function from the ROM's own references.

    build/venv/bin/python tools/portcov/reach.py              # counts per class
    build/venv/bin/python tools/portcov/reach.py --list       # one line per no-evidence function
    build/venv/bin/python tools/portcov/reach.py --groups     # unreachable groups, largest first
    build/venv/bin/python tools/portcov/reach.py --tsv OUT    # the per-function table

The question it answers for each function the ledger has no agreement for: can the shipped
game ever run it? The graph is built from the ROM and `gen/code.s` only, conservatively, so that
an edge too many can hide dead code but an edge too few cannot invent it:

* nodes are every function start (`gen/code.s` func_start labels and the C progress inventory),
  a function's body running to the next start;
* a `b`/`bl` or a code address load (`ldr rX, =label`, `add rX, pc, =label`) in a body is an edge
  to the function whose body holds the target, mid-body targets included;
* every four-byte word anywhere in the ROM, at any byte offset, equal to a function start with
  or without the Thumb bit, and every aligned word that points anywhere inside a function body,
  is a reference: from the function whose body holds the word, or else from data;
* a body whose last instruction can continue falls through into the next function (an edge);
* roots: the cartridge entry (08000000), the IWRAM and sound-mixer overlays copied to RAM at
  boot, and every function that a data word outside the code references (a data word is assumed
  live; `dead_code.py` groups name the tables they prove dead);
* functions in a group that `dead_code.py` proves (its recheck runs here too) and their edges are
  removed before the search, and the guarded call sites a group reviews are removed with them.

A function that no root reaches is statically unreachable. The rule is checked against the
ledger: a function with ROM agreement in ordinary play (the game ran it) must be reachable, or the
tool fails. That check, an independent decode of every live body's bytes and a mode check are
`dead_code.proven()`, which the ledger build (frontier.py) runs too.

Each no-evidence function (C progress inventory, `rom_agreement_kind` none) gets one class:

* `proven: <group>`: a reviewed `dead_code.py` group (dead by data or by a guarded caller);
* `unreachable: static`: no root reaches it;
* `unreachable: only from data`: reachable only through data words whose holder the tool cannot
  see used; listed with the data address so a reviewer can name the table in a dead_code group;
* `link: needs link hardware or a partner`: every path from the roots to it passes through link
  or wireless code (category "Link and wireless" or the hardware name rule of frontier.py), so
  it runs only with a link cable or Wireless Adapter attached, some of it only with a connected
  second console; not dead. `link_split()` separates it (printed, wk-dead4): "needs link hardware
  only" for what direct calls reach from reviewed adapter-reset and search entry points without
  entering a reviewed partner gate (connect, recovery, data transfer, received-packet analysis),
  "needs a partner (upper bound)" for the rest. The save EEPROM and the RTC are not link code;
* `reachable`: a static path exists. With `--list`, the first hop of the shortest path and its
  kind (direct call, address load, data word) say where a selecting value would have to come from.
"""
from bisect import bisect_right
from collections import Counter, defaultdict, deque
import argparse
import csv
from pathlib import Path
import re
import sys

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

ROM = 0x08000000
CODE_END = 0x0824DAFC   # first byte of gen/data.s
START = re.compile(r'^\s*(?:thumb|arm|non_word_aligned_thumb)_func_start\s+(\w+)')
LABEL = re.compile(r'^(\w+): @ 0x([0-9A-F]{8})')
LOCAL = re.compile(r'^(_[0-9A-F]{8}):')
BRANCH = re.compile(r'^\s*(blx?|b(?:eq|ne|cs|cc|hs|lo|mi|pl|vs|vc|hi|ls|ge|lt|gt|le|al)?)\s+(\w+)(?:\s|$)')
LITERAL = re.compile(r'@ =(0x[0-9A-Fa-f]+|\w+)')
# Thumb `add rN, pc, #imm`: a code address only when used as one (the IWRAM call veneers at
# 08219624 enter ARM state with `add r1, pc, #4; bx r1`); gbadisasm prints no target for it.
ADD_PC = re.compile(r'^add (r[0-7]), pc, #(0x[0-9a-fA-F]+|\d+)$')
ADDRESS = re.compile(r'(?:^|_)([0-9A-F]{8})$')
# A body's last instruction that cannot continue into the next function.
TERMINAL = re.compile(r'^\s*(?:b|bx|b\.n|bal)\s|^\s*pop\s*\{[^}]*pc\}|^\s*mov\s+pc,|^\s*ldm\w*\s+[^,]+,\s*\{[^}]*pc\}'
                      r'|^\s*ldr\s+pc,|^\s*(?:sub|add)s?\s+pc,|^\s*movs\s+pc,')
HARDWARE = re.compile(r'^(?:Rfu|RFU|STWI|Wireless|Sio|SIO|Serial|MultiSio|LinkCable|RtcGpio|EEPROM|Eeprom|SIIRTC)')
OVERLAYS = ((0x08000350, 0x08000350 + 0x110C), (0x0822F248, 0x0822F248 + 0x400))


def parse_code(path):
    """(starts {address: name}, edges {caller: {callee address: kind}}, fallthrough set, labels)."""
    starts, labels = {}, {}
    refs = defaultdict(list)      # caller -> [(kind, label text)]
    last = {}                     # caller -> its last instruction line
    current = None
    awaiting = None
    for line in path.read_text().splitlines(True):
        if match := START.match(line):
            awaiting = match[1]
            continue
        if match := LABEL.match(line):
            address = int(match[2], 16)
            labels[match[1]] = address
            if awaiting:
                current, awaiting = address, None
                starts[address] = match[1]
            continue
        if match := LOCAL.match(line):
            labels[match[1]] = int(match[1][1:], 16)
            rest = line[len(match[0]):]
            if not rest.strip():
                continue
            line = '\t' + rest.strip()
        if current is None or not line.startswith('\t'):
            continue
        text = line.strip()
        if not text or text.startswith('.') or text.startswith('@'):
            if text.startswith('.4byte'):
                refs[current].append(('word', text.split()[1]))
            continue
        if match := ADD_PC.match(text):
            refs[current].append(('add pc', [match[1], int(match[2], 0), False]))
        elif text.startswith('bx ') and (previous := last.get(current)) and (match := ADD_PC.match(previous)) \
                and text == f'bx {match[1]}':
            refs[current][-1][1][2] = True      # add rN, pc; bx rN enters ARM state at the target
        last[current] = text
        if match := BRANCH.match(line):
            refs[current].append(('call' if match[1].startswith('bl') else 'branch', match[2]))
        if match := LITERAL.search(line):
            refs[current].append(('load', match[1]))
    falls = {a for a, text in last.items() if not TERMINAL.match('\t' + text)}
    return starts, refs, falls, labels


class Graph:
    def __init__(self, functions, code_path=Path('gen/code.s'), rom_path=Path('baserom.gba'), rom=None,
                 code_end=CODE_END, single=None):
        self.functions = functions
        self.code_end = code_end
        self.single_entry = single_entry(functions) if single is None else single
        starts, refs, falls, labels = parse_code(code_path)
        for address, fn in functions.items():
            labels.setdefault(fn.name, address)
        self.names = {**starts, **{a: f.name for a, f in functions.items()}}
        self.starts = sorted(a for a in set(starts) | set(functions) if ROM <= a < code_end)
        self.rom = rom if rom is not None else rom_path.read_bytes()
        self.edges = defaultdict(dict)       # caller -> {callee: kind}
        self.data_refs = defaultdict(set)    # callee -> {data word locations}

        def resolve(label):
            if label in labels:
                return labels[label]
            if label.startswith('0x'):
                return int(label, 16)
            if match := ADDRESS.search(label):
                return int(match[1], 16)
            return None

        for caller, items in refs.items():
            for kind, label in items:
                if kind == 'add pc':
                    self._add_pc(caller, *label)
                    continue
                target = resolve(label)
                owner = self.owner(target) if target is not None else None
                if owner is not None and owner != caller:
                    self._add(caller, owner, kind)
        # A fallthrough reaches the next start.
        for caller in falls:
            i = bisect_right(self.starts, caller)
            if i < len(self.starts):
                self._add(caller, self.starts[i], 'fallthrough')
        self._scan_words()

    def owner(self, address):
        """The function start whose body holds address (None outside code)."""
        address &= ~1
        if not ROM <= address < self.code_end:
            return None
        i = bisect_right(self.starts, address) - 1
        return self.starts[i] if i >= 0 else None

    def _add(self, caller, callee, kind):
        rank = ('call', 'branch', 'fallthrough', 'load', 'word')
        before = self.edges[caller].get(callee)
        if before is None or rank.index(kind) < rank.index(before):
            self.edges[caller][callee] = kind

    def body_end(self, start):
        i = bisect_right(self.starts, start)
        return self.starts[i] if i < len(self.starts) else self.code_end

    def _add_pc(self, caller, register, imm, enters_arm):
        """Edges of a Thumb `add rN, pc, #imm` of caller's body (every position holding its
        encoding, since gen/code.s prints no address). When `bx rN` follows, the target is ARM code
        (the IWRAM call veneers): its branches and pc-relative addresses become edges too."""
        import dead_code
        encoding = (0xA000 | int(register[1]) << 8 | imm >> 2).to_bytes(2, 'little')
        end = self.body_end(caller)
        for p in range(caller & ~1, end, 2):
            if self.rom[p - ROM:p - ROM + 2] != encoding:
                continue
            target = ((p + 4) & ~3) + imm
            owner = self.owner(target)
            if owner is None:
                continue
            if owner != caller:
                self._add(caller, owner, 'load')
            if enters_arm:
                for _, t, kind in dead_code.decoded_targets(self.rom, target, self.body_end(owner), 'arm'):
                    if (callee := self.owner(t)) is not None and callee != owner:
                        self._add(owner, callee, 'call' if kind == 'arm b' else 'load')

    def apply_resources(self, excluded, blobs):
        """dead_code.resource_rules(): data words wholly inside an excluded (start, end) range are
        not references; every word of a decompressed blob (entry address, bytes) is data."""
        self.excluded = sorted((s, e) for s, e, *_ in excluded)
        self.blob_refs = defaultdict(set)
        for entry, data in blobs:
            for location, value in self._windows(data, aligned_inside=True):
                target = self.owner(value)
                if target is None or (value != target and target in self.single_entry):
                    continue
                self.blob_refs[target].add((entry, location))

    def is_excluded(self, location):
        i = bisect_right(self.excluded, (location, 1 << 40)) - 1
        return i >= 0 and self.excluded[i][0] <= location and location + 4 <= self.excluded[i][1]

    def _windows(self, data, aligned_inside):
        """(offset, value without the Thumb bit) of every four-byte window of data equal to a
        function start, and (if aligned_inside) every aligned one pointing into the code."""
        rom = np.frombuffer(data, dtype=np.uint8)
        starts = np.array(self.starts, dtype=np.uint64)
        for offset in range(4):
            usable = (len(rom) - offset) // 4 * 4
            if usable <= 0:
                continue
            words = rom[offset:offset + usable].view('<u4').astype(np.uint64)
            even = words & ~np.uint64(1)
            exact = np.isin(even, starts)
            inside = (even >= ROM) & (even < self.code_end) & (offset == 0) & aligned_inside
            for index in np.nonzero(exact | inside)[0]:
                yield offset + 4 * int(index), int(even[index])

    def _scan_words(self):
        self.excluded, self.blob_refs = [], {}
        for offset, value in self._windows(self.rom, aligned_inside=True):
            location = ROM + offset
            target = self.owner(value)
            if target is None:
                continue
            holder = self.owner(location) if location < self.code_end else None
            if holder is None and value != target and target in self.single_entry:
                continue    # a data word into the middle of a C function is no entry
            if holder is not None and offset % 4 and holder in self.single_entry:
                continue    # unaligned bytes of a C body are instructions; ldr reads aligned words
            if holder is None:
                self.data_refs[target].add(location)
            elif holder != target:
                self._add(holder, target, 'word')

    def code_roots(self):
        """The cartridge entry and the code copied to RAM at boot."""
        return {self.owner(ROM)} | {a for a in self.starts if any(s <= a < e for s, e in OVERLAYS)}

    def roots(self, dead_data=(), blobs=True):
        """Code roots and every function a data word outside the code points at, except words
        inside the (start, end) ranges of dead_data, data that a rule proves the game never reads,
        and words wholly inside the resource rule's excluded bytes; plus every function a word of
        decompressed resource data points at (apply_resources)."""
        return self.code_roots() | (set(self.blob_refs) if blobs else set()) | {
            t for t, where in self.data_refs.items()
            if any(not any(s <= w < e for s, e in dead_data) and not self.is_excluded(w) for w in where)}

    def search(self, roots, removed=frozenset()):
        """Shortest-path parents from roots, never entering removed functions."""
        parent = {r: None for r in roots if r not in removed}
        queue = deque(parent)
        while queue:
            caller = queue.popleft()
            for callee, kind in self.edges.get(caller, {}).items():
                if callee in parent or callee in removed:
                    continue
                parent[callee] = (caller, kind)
                queue.append(callee)
        return parent


def single_entry(functions):
    """Functions compiled from C by the stock compiler: one entry each, so control can enter
    them only at their start (agbcc emits no computed-goto labels and keeps jump tables in the
    body). Library units and INCLUDE_ASM placeholders are left out: hand assembly may have more
    entries than symbols."""
    placeholders = set()
    for path in Path('src').rglob('*.c'):
        placeholders.update(re.findall(r'INCLUDE_ASM\("[^"]*", (\w+)\)', path.read_text(errors='replace')))
    return {a for a, fn in functions.items()
            if fn.progress and fn.category != 'Libraries' and fn.name not in placeholders}


def is_link(fn):
    # The save EEPROM and the cartridge clock are not link hardware (wk-dead4): the name rule's
    # EEPROM/RTC prefixes are for frontier.py's hardware list, not for this class.
    if CARTRIDGE.match(fn.name) or fn.unit.startswith('EEPROM SDK'):
        return False
    return fn.category == 'Link and wireless' or bool(HARDWARE.match(fn.name)) or fn.unit.startswith('RFU SDK')


CARTRIDGE = re.compile(r'^(?:EEPROM|Eeprom|RtcGpio|SIIRTC)')

# The link class split (wk-dead4). Entry points that run on one console with link hardware and no
# connected peer (read from the names and the RFU SDK's documented flow, by hand): adapter
# detection and reset, and the wireless parent/child search screens before anyone is chosen.
LINK_HARDWARE_SEEDS = (
    'AgbRFU_checkID', 'rfu_REQBN_softReset_and_checkID', 'rfu_REQ_reset', 'rfu_CB_reset', 'rfu_initializeAPI',
    'Wireless_InitRfuApi', 'RfuManager_Init', 'Wireless_StartParentSearch', 'Wireless_StartChildSearch',
    'Wireless_SelectParentFromInput', 'Wireless_UpdateParentSearchDelay', 'Wireless_UpdateSearchRestartDelay',
    'RfuManager_StartConnect',      # starts the parent or child search (Wireless_Start*Search)
    'RfuManager_Update',            # the per-frame request driver: search start, poll and end
)
# Functions that run only once a peer has answered (a connection request to a found parent,
# connection recovery, and the analysis of a received packet); the search does not enter them.
LINK_PARTNER_GATES = (
    'rfu_REQ_startConnectParent', 'rfu_REQ_pollConnectParent', 'rfu_CB_pollConnectParent', 'rfu_REQ_endConnectParent',
    'rfu_REQ_CHILD_startConnectRecovery', 'rfu_REQ_CHILD_pollConnectRecovery', 'rfu_CB_CHILD_pollConnectRecovery',
    'rfu_REQ_CHILD_endConnectRecovery','rfu_STC_PARENT_analyzeRecvPacket', 'rfu_STC_CHILD_analyzeRecvPacket',
    'rfu_STC_NI_receive_Sender', 'rfu_STC_NI_receive_Receiver', 'rfu_STC_UNI_receive',
    'RfuManager_StartChildConnect',     # only with availablePeerCount (Wireless_SelectParentFromInput)
    'RfuManager_UpdateLinkRecovery', 'rfu_REQ_sendData', 'rfu_REQ_recvData', 'rfu_REQ_changeMasterSlave',
)
LINK_HARDWARE = 'link: needs link hardware only'
LINK_PARTNER = 'link: needs a partner (upper bound)'


def link_split(graph, result, names, removed=frozenset()):
    """{address: LINK_HARDWARE or LINK_PARTNER} for every function `result` classes LINK: hardware
    only if direct calls from LINK_HARDWARE_SEEDS reach it without entering LINK_PARTNER_GATES (or
    removed functions); an address load counts only for an RFU request's own `rfu_CB_` callback
    (the API's callback tables and the HUD's link branches are not followed). Partner is an upper
    bound: a seed the list misses would move functions to hardware only. Raises if a seed or gate
    name is unknown."""
    unknown = [n for n in LINK_HARDWARE_SEEDS + LINK_PARTNER_GATES if n not in names]
    if unknown:
        raise SystemExit(f'link split: unknown names {unknown}')
    blocked = set(removed) | {names[n] for n in LINK_PARTNER_GATES}
    reached = {names[n] for n in LINK_HARDWARE_SEEDS}
    queue = deque(reached)
    while queue:
        caller = queue.popleft()
        for callee, kind in graph.edges.get(caller, {}).items():
            name = graph.names.get(callee, '')
            if callee in reached or callee in blocked or \
                    not (kind in ('call', 'branch', 'fallthrough', 'add pc') or name.startswith('rfu_CB_')):
                continue
            reached.add(callee)
            queue.append(callee)
    return {a: LINK_HARDWARE if a in reached else LINK_PARTNER
            for a, (kind, _) in result.items() if kind == LINK}


def ledger(path=Path('coverage/ledger.tsv')):
    with path.open(newline='') as source:
        return {int(r['address'], 16): r for r in csv.DictReader(source, delimiter='\t')}


def classify(functions, graph, ledger_rows, proven_groups, dead_rows=(), tables=None):
    """{address: (class, detail)} for every C progress function without agreement.

    dead_rows: (start, end, reason) of data rows a rule proves the game never selects."""
    # Ordinary play only: a staged witness forces state the game may never reach by itself.
    agreed = {a for a, r in ledger_rows.items() if r['rom_agreement_kind'] == 'play'}
    dead = {a: g for g, members in proven_groups.items() for a in members}
    removed = set(dead)    # a proven group's guarded call sites lead only into removed functions
    plain = graph.search(graph.roots() - removed, removed)
    rows = [(s, e) for s, e, _ in dead_rows]
    reach = graph.search(graph.roots(rows) - removed, removed)
    # The play check (a function the game ran must be reachable) is dead_code.play_audit, run by
    # dead_code.proven() on every ledger build and by main() here.
    # From code alone, starting at the entry, the overlays and every function the game ran.
    by_code = graph.search(graph.code_roots() | (agreed & set(graph.starts)), removed)
    link = {a for a, fn in functions.items() if is_link(fn)}
    solo = graph.search(graph.roots(rows) - link - removed, removed | link)
    # A word in decompressed resource data keeps a function alive (it is a root for the dead
    # proofs) but is no selecting path when classing live functions: a function whose only
    # non-link path starts at such a word is classed by its other paths
    # (notes/audit-reach-2_2026-12-07.md, SaveMenu_UpdateSaveFailure).
    solo_rom = graph.search(graph.roots(rows, blobs=False) - link - removed, removed | link)
    reach_rom = graph.search(graph.roots(rows, blobs=False) - removed, removed)
    result = {}
    for address, fn in functions.items():
        row = ledger_rows.get(address)
        if not fn.progress or row is None or row['rom_agreement_kind'] != 'none':
            continue
        if address in dead:
            result[address] = ('proven', dead[address])
        elif address not in plain:
            result[address] = (UNREACHABLE, 'debug' if 'Debug' in fn.name else '')
        elif address not in reach:
            result[address] = (UNUSED_ROW, _row_detail(graph, plain, address, dead_rows))
        elif address in link:
            result[address] = (LINK, 'link or wireless code')
        elif address not in solo:
            result[address] = (LINK, 'only through link code: ' + _hop(graph, reach, address))
        elif address not in solo_rom and address in reach_rom:
            result[address] = (LINK, 'only through link code (and decompressed-data words): '
                               + _hop(graph, reach_rom, address))
        elif address not in by_code:
            result[address] = ('data-selected', _data_detail(graph, reach, address, tables or Tables()))
        else:
            result[address] = ('code-reachable', _hop(graph, by_code, address))
    return result


UNREACHABLE = 'unreachable: static'
# Link code, or reachable only through it. Some of it runs on one console with a Wireless Adapter
# attached (adapter reset, the parent-search screen); the partner-bound share is not separated.
LINK = 'link: needs link hardware or a partner'
UNUSED_ROW = 'unreachable: unused script command'


def _row_detail(graph, plain, address, dead_rows):
    a = address
    while plain.get(a):
        a = plain[a][0]
    reasons = sorted({r for w in graph.data_refs.get(a, ()) for s, e, r in dead_rows if s <= w < e})
    return f'{a:08X} {graph.names.get(a, "")}: ' + ', '.join(reasons)


def _hop(graph, reach, address):
    step = reach.get(address)
    if not step:
        return 'data word' if address in graph.data_refs else 'root'
    caller, kind = step
    return f'{kind} from {caller:08X} {graph.names.get(caller, "")}'


def entry_of(reach, address):
    """The first function on address's shortest path from the roots (a data-held root)."""
    while reach.get(address):
        address = reach[address][0]
    return address


class Tables:
    """Names data words by the gen/data.s label that holds them, and registry rows by key."""
    def __init__(self, path=Path('gen/data.s'), rom=b''):
        self.starts, self.labels = [], []
        if path.exists():
            for line in path.read_text().splitlines():
                if match := re.match(r'^(\w+):$', line):
                    if m := ADDRESS.search(match[1]):
                        self.starts.append(int(m[1], 16))
                        self.labels.append(match[1])
        import dead_code
        self.registry = {row: key for row, key, _ in dead_code.registry_rows(rom)} if rom else {}

    def name(self, location):
        row = location - (location - 0x08603300) % 8
        if row in self.registry:
            return f'registry key {self.registry[row]:04X}'
        i = bisect_right(self.starts, location) - 1
        if i < 0:
            return f'{location:08X}'
        offset = location - self.starts[i]
        return self.labels[i] + (f'[{offset // 4}]' if offset % 4 == 0 else f'+{offset:#x}')


def _data_detail(graph, reach, address, tables):
    a = entry_of(reach, address)
    where = sorted(graph.data_refs.get(a, ()))
    shown = ' '.join(tables.name(w) for w in where[:4]) + (' ...' if len(where) > 4 else '')
    return f'via {a:08X} {graph.names.get(a, "")} in {shown}'


def components(graph, members):
    """Weakly connected groups of members over the graph's edges."""
    members = set(members)
    links = defaultdict(set)
    for caller, callees in graph.edges.items():
        for callee in callees:
            if caller in members and callee in members:
                links[caller].add(callee)
                links[callee].add(caller)
    seen, groups = set(), []
    for start in sorted(members):
        if start in seen:
            continue
        group, queue = [], [start]
        seen.add(start)
        while queue:
            a = queue.pop()
            group.append(a)
            for b in links[a] - seen:
                seen.add(b)
                queue.append(b)
        groups.append(sorted(group))
    return sorted(groups, key=lambda g: (-len(g), g[0]))


def load():
    from rebuild import inventory
    import frontier
    functions = inventory()
    graph = Graph(functions)
    names, code = frontier.disassembly(Path('gen/code.s'))
    names.update((f.name, a) for a, f in functions.items())
    import dead_code
    resources = dead_code.resource_rules(graph.rom)
    if resources[2]:
        raise SystemExit(f'resource rule no longer holds: {resources[2][:3]}')
    graph.apply_resources(*resources[:2])
    proven = {}
    for group, addresses, failures in dead_code.check(functions, names, code, graph.rom, excluded=resources[0],
                                                      blobs=resources[1]):
        if failures:
            raise SystemExit(f'dead-code group {group!r} no longer proven: {failures[:3]}')
        proven[group] = addresses
    return functions, graph, proven, dead_code.unused_script_rows(graph.rom), names, code, resources


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('--list', action='store_true')
    parser.add_argument('--groups', action='store_true')
    parser.add_argument('--tsv')
    args = parser.parse_args(argv)
    functions, graph, proven, dead_rows, names, code, resources = load()
    rows = ledger()
    import dead_code
    # The ledger build's recheck: groups, closure, play agreement, call decoder, modes.
    dead_code.proven(functions, names, code, graph.rom,
                     ran={a for a, r in rows.items() if r['rom_agreement_kind'] == 'play'}, graph=graph,
                     resources=resources,
                     staged={a for a, r in rows.items() if r['rom_agreement_kind'] not in ('play', 'none')})
    tables = Tables(rom=graph.rom)
    result = classify(functions, graph, rows, proven, dead_rows, tables)
    counts = Counter(kind for kind, _ in result.values())
    print(f'{len(result)} functions in the C progress inventory without ROM agreement')
    for kind, n in counts.most_common():
        print(f'  {n:5d}  {kind}')
    split = Counter(link_split(graph, result, {f.name: a for a, f in functions.items()},
                               {a for members in proven.values() for a in members}).values())
    print(f'  link split: {split[LINK_HARDWARE]} {LINK_HARDWARE}; {split[LINK_PARTNER]} {LINK_PARTNER}')
    if args.list:
        for address, (kind, detail) in sorted(result.items()):
            print(f'{address:08X}\t{functions[address].name}\t{kind}\t{detail}')
    if args.groups:
        for kind in (UNREACHABLE, UNUSED_ROW):
            members = [a for a, (k, _) in result.items() if k == kind]
            print(f'\n{kind}: {len(members)} functions')
            for group in components(graph, members):
                print(f'  {len(group):4d}  ' + ', '.join(functions[a].name for a in group[:6])
                      + (' ...' if len(group) > 6 else ''))
    if args.groups:
        # Which tables hold the only references: what a data-value proof would have to bound.
        held = Counter()
        for address, (kind, detail) in result.items():
            if kind == 'data-selected':
                for name in set(re.findall(r'(registry key \w+|\w+)(?:\[\d+\]|\+0x\w+)?(?: |$)',
                                           detail.split(' in ', 1)[1])):
                    held[name] += 1
        print(f'\ndata-selected: tables holding the only references, by functions behind them')
        for name, n in held.most_common(40):
            print(f'  {n:4d}  {name}')
    if args.tsv:
        with open(args.tsv, 'w') as out:
            out.write('address\tfunction\tcategory\tunit\tclass\tdetail\n')
            for address, (kind, detail) in sorted(result.items()):
                fn = functions[address]
                out.write(f'{address:08X}\t{fn.name}\t{fn.category}\t{fn.unit}\t{kind}\t{detail}\n')


if __name__ == '__main__':
    main()
