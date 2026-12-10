"""Rank concrete replay and staging opportunities for unreached functions."""
import bisect
from collections import Counter, defaultdict, deque
import csv
from dataclasses import dataclass
from functools import lru_cache
import heapq
import io
from pathlib import Path
import re
import struct
import sys

from rebuild import atomic_write, read_json

ROM = 0x08000000
START = re.compile(r'^\s*(?:thumb|arm|non_word_aligned_thumb)_func_start\s+\w+')
LABEL = re.compile(r'^(\w+): @ 0x([0-9A-F]{8})')
BRANCH = re.compile(r'^\s*(blx?|b(?:eq|ne|cs|cc|hs|lo|mi|pl|vs|vc|hi|ls|ge|lt|gt|le|al)?)\s+(\w+)(?:\s|$)')
LITERAL = re.compile(r'@ =(0x[0-9A-Fa-f]+|\w+)')
ADDRESS = re.compile(r'(?:^|_)([0-9A-F]{8})(?:__addr)?$')
HARDWARE = re.compile(r'^(?:Rfu|RFU|STWI|Wireless|Sio|SIO|Serial|MultiSio|LinkCable|RtcGpio|EEPROM|Eeprom|SIIRTC)')
CREATE = re.compile(r'_(?:Create(?:FromScript)?|ScriptCreate|Open(?:FromScript)?|StartFromScript|InitializeFromScript)$')
# Reviewed: functions outside the link units that only link play reaches (a peer), with the
# argument. Classed "needs a peer or hardware" instead of by distance.
PEER_ONLY = {
    # ledger 16 (notes/ledger16_2026-12-09.md, task 2): the puddle's upper states. Every puddle
    # (`command 1DBE`, procedure 1167 from slots 3273/4062/4096/4127) starts in state 0 with
    # behavior 1 or 3 and no `-m`, so TickNeutral's sun branch and InitState/TickEntry's state-2
    # paths never run; HandleContact acts only on an attacker whose collider +0x34 has bit 4, set
    # only by Player_InitTetherThrowContact (the link hammer, reached through
    # Player_BeginDirectionalCue's gEngineFlags 0x800 branch and gLinkPlayerActionCallbacks).
    'RepeatedEffect_TickUpperTransition': 'puddle raised by the link hammer only',
    'RepeatedEffect_TickUpperState': 'puddle raised by the link hammer only',
    'RepeatedEffect_TickUpperRecovery': 'puddle raised by the link hammer only',
}


def needs_peer(fn):
    """The "needs a peer or hardware" class by name and unit (link, RFU, cartridge hardware)."""
    return bool(fn.name in PEER_ONLY or HARDWARE.match(fn.name) or fn.unit.startswith('RFU SDK') or
                fn.category == 'Link and wireless' and re.search(
                    r'(?:Handshake|Peer|Exchange|SendPacket|RecvPacket|Disconnect)', fn.name))


def rows(path):
    with path.open(newline='') as source:
        return list(csv.DictReader(source))


def disassembly(path):
    names, code = {}, defaultdict(list)
    current = None
    awaiting = False
    with path.open() as source:
        for line in source:
            if START.match(line):
                awaiting = True
                current = None
            elif match := LABEL.match(line):
                address = int(match[2], 16)
                names[match[1]] = address
                if awaiting:
                    current, awaiting = address, False
            elif current is not None and ('@ =' in line or BRANCH.match(line)):
                code[current].append(line)
    return names, code


DATA_LABEL = re.compile(r'^\w*?_?([0-9A-F]{8}):')
C_RODATA = re.compile(r'^@ c_rodata ([0-9A-F]{8}) ([0-9A-F]{8}) ')


def data_starts(path, named=()):
    """Sorted start addresses of the ROM data objects: every address-named label and every
    `@ c_rodata START END` range of gen/data.s, plus the symbols/data.csv rows in `named`. A
    candidate table never runs into the next one (ledger 19: the two-entry Ivy array 08606434 ran
    on through the Sword's into sAxeActionHandlers at 08606444)."""
    starts = set(named)
    if path.exists():
        with path.open() as source:
            for line in source:
                if match := C_RODATA.match(line):
                    starts.update((int(match[1], 16), int(match[2], 16)))
                elif match := DATA_LABEL.match(line):
                    starts.add(int(match[1], 16))
    return sorted(starts)


def table_slots(address, pointers, starts, limit=0x400):
    """The word slots of an unsized candidate callback array at `address`: flat words or keyed
    records, to the first gap beyond one record, and never past the next data object's start."""
    if address not in pointers and address + 4 not in pointers:
        return range(0)
    following = starts[bisect.bisect_right(starts, address):]
    bound = min(address + limit, following[0] if following else address + limit)
    end = address + (4 if address not in pointers else 0)
    while end < bound and (end in pointers or end + 4 in pointers):
        end += 4
    return range(address, min(end, bound), 4)


def graph(functions):
    """Potential edges from direct branches and address-taking evidence."""
    names, code = disassembly(Path('gen/code.s'))
    names.update((f.name, a) for a, f in functions.items())
    rom = Path('baserom.gba').read_bytes()
    pointers = set()
    for path in map(Path, ('gen/pointers.txt', 'symbols/pointers.txt')):
        with path.open() as source:
            pointers.update(int(line, 16) for line in map(str.strip, source) if re.fullmatch(r'[0-9A-Fa-f]{8}', line))

    def target(label):
        if label in names:
            return names[label]
        if label.startswith('0x'):
            return int(label, 16)
        if match := ADDRESS.search(label):
            return int(match[1], 16)
        return 0

    def word(address):
        return struct.unpack_from('<I', rom, address - ROM)[0] if ROM <= address <= ROM + len(rom) - 4 else 0

    named = {int(row['addr'], 16): row for row in rows(Path('symbols/data.csv')) if row['kind'] == 'table'}
    # The keyed script registry has exact dispatcher edges below.
    script_registry = 0x08603300
    held = {(word(p) & ~1) for p in pointers} & functions.keys()

    starts = data_starts(Path('gen/data.s'), named)

    @lru_cache(maxsize=None)
    def table_entries(address):
        if address == script_registry:
            return ()
        entry = named.get(address)
        size = int(entry['size'] or '0', 16) if entry else 0
        slots = range(address, address + size, 4) if size else table_slots(address, pointers, starts)
        if not slots:
            return ()
        targets = tuple(sorted({word(p) & ~1 for p in slots if p in pointers} & functions.keys()))
        label = entry['name'] if entry else f'{address:08X}'
        return tuple((t, f'table {label}') for t in targets)

    edges = defaultdict(dict)

    def add(caller, callee, order, evidence):
        if caller != callee and callee in functions:
            before = edges[caller].get(callee)
            if before is None or (order, evidence) < before:
                edges[caller][callee] = (order, evidence)

    for caller, lines in code.items():
        for line in lines:
            if match := BRANCH.match(line):
                add(caller, target(match[2]) & ~1, 0, f'direct {match[1]}')
            if match := LITERAL.search(line):
                value = target(match[1])
                if value & ~1 in functions:
                    add(caller, value & ~1, 2, 'code address load')
                else:
                    for callee, evidence in table_entries(value):
                        add(caller, callee, 3, evidence)
    registry = rows(Path('data/actor_registry.csv'))
    for row in registry:
        callee = int(row['callback'], 16) & ~1
        for dispatcher in ('Script_CreateActorFromRegistry', 'Script_InvokeRegistryCommand'):
            if dispatcher in names:
                add(names[dispatcher], callee, 1, f'GCL registry {row["key"]}')
    return edges, held


def dead_functions(functions, ran=frozenset(), staged=frozenset()):
    """Functions proven dead (dead_code.py: reviewed groups and the static closure), checked against
    the ROM; `ran` (functions with an ordinary-play ROM agreement) must not be among them, nor
    `staged` (the ROM entered them in a staged recipe) dead with every script row a root."""
    import dead_code
    names, code = disassembly(Path('gen/code.s'))
    names.update((f.name, a) for a, f in functions.items())
    return dead_code.proven(functions, names, code, Path('baserom.gba').read_bytes(), ran=ran, staged=staged)


def ordinary(agreed, measurements):
    """Functions whose ROM agreement witness is an ordinary-play recipe."""
    return {a for a, witness in agreed.items()
            if measurements.get(witness.rsplit('@', 1)[0], {}).get('kind') == 'play'}


def nearest_paths(edges, reached):
    """Multi-source shortest paths, preferring direct evidence in a tie."""
    distances = {address: (0, 0, address) for address in reached}
    parents = {}
    queue = [(*key, address) for address, key in distances.items()]
    heapq.heapify(queue)
    while queue:
        hops, weight, source, caller = heapq.heappop(queue)
        if distances[caller] != (hops, weight, source):
            continue
        for callee, (rank, reason) in sorted(edges.get(caller, {}).items()):
            key = (hops + 1, weight + rank, source)
            if callee not in distances or key < distances[callee]:
                distances[callee] = key
                parents[callee] = (caller, reason)
                heapq.heappush(queue, (*key, callee))
    return distances, parents


@dataclass(frozen=True)
class Origin:
    key: str
    name: str
    kind: str
    address: int
    scenes: tuple = ()
    procedures: tuple = ()
    stage: str = ''


def origins(functions, edges, case_ids):
    """Attribute nearby functions to a catalog creator or a same-unit initializer."""
    entries = read_json(Path('tools/testbench/catalog.json'))['entries']
    names = {fn.name: address for address, fn in functions.items()}
    initial = {}
    for entry in entries:
        address = int(entry['address'], 16)
        fn = functions.get(address)
        if not fn:
            continue
        case = f'actor/{entry["key"]}'
        kind = 'menu' if fn.category == 'Menus, HUD and dialogue' else 'actor' if entry['role'] == 'spawn' else 'script'
        scenes = set(entry['scenes'])
        if (entry.get('stageFixture') or {}).get('scene'):
            scenes.add(entry['stageFixture']['scene'])
        origin = Origin(entry['key'], entry['name'], kind, address, tuple(sorted(scenes)),
                        tuple(sorted(entry['procedures'])), case if case in case_ids else '')
        for entry_point in {address, names.get(entry.get('init'))}:
            if entry_point is None or functions[entry_point].unit != fn.unit:
                continue
            known = initial.get(entry_point)
            if known is None or (not origin.stage, origin.key) < (not known.stage, known.key):
                initial[entry_point] = origin

    # Keep shared engine helpers out of actor groups. Prefer a registered
    # creator over a name-based guess for its private initializer.
    units = {a: (f.category, f.unit) for a, f in functions.items()}
    local = {caller: {a: edge for a, edge in links.items() if units.get(a) == units[caller]}
             for caller, links in edges.items() if caller in units}

    def nearby(seeds):
        paths, _ = nearest_paths(local, seeds)
        return {address: seeds[source] for address, (hops, _, source) in paths.items() if hops <= 6}

    registered = nearby(initial)
    inferred = {}
    for address, fn in functions.items():
        if address not in registered and CREATE.search(fn.name):
            kind = 'menu' if fn.category == 'Menus, HUD and dialogue' else 'scene' if fn.category == 'Scene actors and NPCs' else 'initializer'
            inferred[address] = Origin(f'{address:08X}', fn.name, kind, address)
    return nearby(inferred) | registered


def nearest_scenes(doors, seeds):
    """Shortest outgoing door route from each scene to a documented target."""
    reverse = defaultdict(set)
    for start, destinations in doors.items():
        for target in destinations:
            reverse[target].add(start)
    routes = {scene: (scene,) for scene in sorted(seeds)}
    pending = deque(routes)
    while pending:
        scene = pending.popleft()
        for prev in sorted(reverse[scene]):
            if prev not in routes:
                routes[prev] = (prev, *routes[scene])
                pending.append(prev)
    return routes


def agreement_gaps(functions, entered, agreed, dead=frozenset()):
    """Rank units missing strict witnesses and find their strongest port case."""
    units = defaultdict(list)
    for address, recipes in entered.items():
        if address not in agreed and address not in dead:
            fn = functions[address]
            units[fn.category, fn.unit].append(recipes)
    result = []
    for (category, unit), cases in sorted(units.items(), key=lambda item: (-len(item[1]), item[0])):
        reached = Counter(recipe for recipes in cases for recipe in set(recipes))
        recipe = min(reached, key=lambda name: (-reached[name], name))
        result.append((category, unit, len(cases), recipe, reached[recipe]))
    return result


def write_frontier(out, functions, measurements, entered, agreed, bank, recipes, original_bodies):
    sys.path.insert(0, str(Path('tools/assets').resolve()))
    import stages

    edges, _ = graph(functions)
    ran = ordinary(agreed, measurements)
    dead = dead_functions(functions, ran, set(agreed) - ran)
    distances, parents = nearest_paths(edges, entered)
    case_ids = {r['id'] for r in recipes}
    owner = origins(functions, edges, case_ids)
    doors = {stage['scene']: {d['scene'] for d in stage['doors'] if d['scene']} for stage in stages.build()}
    places = {int(r['scene']): r['label'] for r in rows(Path('data/labels/scenes.csv'))}
    observed = defaultdict(set)
    for name, data in measurements.items():
        for scene, _ in data.get('scenes', []):
            observed[scene].add(name)

    @lru_cache(maxsize=None)
    def nearest_start(scenes):
        routes = nearest_scenes(doors, scenes)
        candidates = [(len(routes[spec['scene']]), False, f'bank/{key}', routes[spec['scene']])
                      for key, spec in bank.items() if spec['scene'] in routes]
        candidates.extend((len(routes[scene]), True, name, routes[scene])
                          for scene in routes for name in observed[scene])
        if not candidates:
            return '', ()
        _, _, recipe, route = min(candidates)
        return recipe, route

    def path_to(address):
        steps = []
        while address in parents:
            caller, reason = parents[address]
            steps.append(f'{reason} → {address:08X}')
            address = caller
        return '; '.join(reversed(steps))

    groups = defaultdict(list)
    counts = Counter()
    unavailable = 0
    table = []
    for address, fn in functions.items():
        if address in entered and (address in agreed or address not in dead):
            continue
        origin = owner.get(address)
        scenes = origin.scenes if origin else ()
        recipe, route = nearest_start(scenes)
        nearest = distances.get(address)
        source = nearest[2] if nearest else None
        if not recipe and origin and origin.stage:
            recipe = origin.stage
        if not recipe and source:
            recipe = min(entered[source], key=lambda r: (r.startswith('auto/'), r.startswith('actor/'), r))
        if address in dead:
            category = 'never called'
        elif needs_peer(fn):
            category = 'needs a peer or hardware'
        elif route and len(route) <= 3:
            category = 'near a save'
        elif origin and (origin.stage or origin.kind in {'actor', 'menu', 'script'}):
            category = 'stageable'
        # "Never called" only when proven (dead_code.proven(): the strict any-offset word scan).
        # The weaker rule here (no edge in this graph, no pointer-map word) called 16 functions
        # never called that a word or an IWRAM veneer keeps reachable (notes/audit-reach_2026-12-07.md).
        else:
            category = 'needs real play'
        label = origin.name if origin else fn.unit or fn.category
        trigger = origin.key if origin else f'{recipe} at {source:08X}' if source else 'unattributed'
        available = address in original_bodies
        key = f'{category} / {fn.unit or fn.category} / {trigger}' if available else ''
        counts[category] += 1
        creator = f'{origin.name} [{origin.key}]' if origin else ''
        creator_witness = agreed.get(origin.address, '') if origin else ''
        row = [f'{address:08X}', fn.name, fn.category, fn.unit,
               f'{source:08X} {functions[source].name}' if source and source in functions else '',
               nearest[0] if nearest else '', path_to(address), origin.kind if origin else '', creator,
               ','.join(map(str, origin.procedures)) if origin else '', ','.join(map(str, scenes)),
               recipe, ' → '.join(map(str, route)), origin.stage if origin else '', category,
               'available' if available else 'unavailable']
        table.append((row, key, creator_witness))
        if available:
            groups[key].append((address, fn, label, origin, recipe, route, category, source, creator_witness))
        else:
            unavailable += 1

    ranked = sorted(groups.items(), key=lambda item: (
        item[1][0][6] == 'never called', -len(item[1]), item[0]))
    ranks = {key: index for index, (key, _) in enumerate(ranked, 1)}
    stream = io.StringIO(newline='')
    writer = csv.writer(stream, delimiter='\t', lineterminator='\n')
    writer.writerow(['address', 'function', 'category', 'unit', 'nearest_reached_caller', 'hops',
                     'evidence_path', 'creator_kind', 'creator', 'procedures', 'target_scenes',
                     'closest_recipe', 'door_route', 'existing_stage_recipe', 'class', 'original_body',
                     'creator_witness', 'group', 'group_rank'])
    writer.writerows([*row, witness, key, ranks.get(key, '—')] for row, key, witness in table)
    atomic_write(out / 'frontier.tsv', stream.getvalue().encode())

    lines = ['# Source port coverage frontier', '', 'Tags: #port #coverage #tooling #scripts #actors', '',
             f'{sum(counts.values()):,} functions have no ROM agreement and no port entry in the ledger'
             + (f', or are entered on the port only and proven dead in the ROM ({len(dead & entered.keys() - agreed.keys()):,}; '
                '[dead_code.py](../tools/portcov/dead_code.py)).' if dead & entered.keys() - agreed.keys() else '.'),
             f'{unavailable:,} need an original body in the port build before a recipe can earn coverage.',
             'Each group assigns a function to one candidate recipe. Counts are potential gains and need a replay.',
             'A creator witness is the shortest strict replay that entered the attributed creator on both engines.',
             'A code address load or table edge shows a possible callback. A door route is static and may require flags, an item, or a fight.',
             '“Never called” means the scan found no inbound branch, recorded pointer, or known creator, '
             'or the function belongs to a reviewed dead-code group whose only callers are each other '
             'or sit behind a reviewed condition that never holds (docs/BUGS.md).',
             'An empty caller or creator indicates missing static evidence.', '',
             '| Class | Functions |', '|---|---:|',
             *[f'| {category} | {count:,} |' for category, count in counts.most_common()]]
    gaps = agreement_gaps(functions, entered, agreed, dead)
    if gaps:
        lines += ['', '## Port entries awaiting ROM agreement', '',
                  f'{sum(count for _, _, count, _, _ in gaps):,} entered originals still need a strict witness. '
                  'Each listed recipe reaches the most gaps on the port for its unit.',
                  'Find the individual functions in [ledger.tsv](ledger.tsv) by filtering to rows with '
                  'a port recipe and an empty ROM agreement cutoff.', '',
                  '| Category | Unit | Functions awaiting agreement | Port recipe and its entries |',
                  '|---|---|---:|---|',
                  *[f'| {category} | {unit or category} | {count:,} | `{recipe}` ({hits:,}) |'
                    for category, unit, count, recipe, hits in gaps[:12]]]
    lines += ['', '## Highest-yield groups', '',
              'Filter [frontier.tsv](frontier.tsv) to available original bodies and sort by group rank '
              'for the complete recipe queue.']
    for index, (key, group) in enumerate(ranked[:40], 1):
        address, fn, label, origin, recipe, route, category, source, creator_witness = group[0]
        lines += ['', f'### {index}. {label} · {len(group)} candidates', '',
                  f'{fn.category} / {fn.unit}. {category.capitalize()}.']
        if creator_witness:
            witness, poll = creator_witness.rsplit('@', 1)
            lines += [f'`{witness}` entered `{functions[origin.address].name}` on both engines '
                      f'with agreement through poll {int(poll):,}.']
        if route:
            scene = route[-1]
            room = f' ({places[scene]})' if scene in places else ''
            lines += [f'Start with `{recipe}` and reach scene {scene}{room}. '
                      f'Route `{" → ".join(map(str, route))}`.']
        elif recipe:
            lines += [f'Closest recorded recipe is `{recipe}`.']
        if category == 'needs a peer or hardware':
            lines += ['Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.']
        elif category == 'never called':
            lines += ['Check the listed addresses for computed or external callbacks before planning a play recipe.']
        elif route and origin and origin.kind == 'actor':
            lines += [f'Trigger `{origin.name}` through its native encounter and record inputs for the missing state or reaction.']
        elif route and origin and origin.kind in {'menu', 'script'}:
            lines += [f'Use the native menu or story trigger for registry key `{origin.key}` and record the inputs that select the missing path.']
        elif origin and origin.stage:
            lines += [f'Extend `{origin.stage}` and assert a missing update, reaction, or teardown entry.']
        elif category == 'stageable' and origin:
            lines += [f'Add a fixture for `{origin.key}` with its recorded arguments and assert one of the missing handlers.']
        elif source and source in functions:
            lines += [f'Replay the nearest reached call site `{functions[source].name}` and vary the input or state guarding the missing path.']
        else:
            lines += ['Trace the first missing state or caller and record the input that selects it.']
        if origin and origin.procedures:
            lines += ['Recorded GCL procedures ' + ', '.join(f'`{p}`' for p in origin.procedures[:8]) + '.']
        example = ', '.join(f'`{f.name}` ({a:08X})' for a, f, *_ in group[:4])
        lines += [f'Entries to check include {example}.', f'TSV group `{key}`.']
    atomic_write(out / 'FRONTIER.md', ('\n'.join([*lines, ''])).encode())
