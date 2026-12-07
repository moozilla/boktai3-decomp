"""The remaining playable work: what must happen in the game for each live function without agreement.

    build/venv/bin/python tools/portcov/targets.py                    # summary
    build/venv/bin/python tools/portcov/targets.py --tsv OUT.tsv      # one row per function
    build/venv/bin/python tools/portcov/targets.py --story 73         # the playthrough's story value

reach.py classes every function the ledger has no agreement for. Two of its classes are live
and need play: `code-reachable` (a code path leads to it from code the game already ran) and
`data-selected` (only a data word leads to it). For each such function this finds the nearest
function with agreement in ordinary play (`rom_agreement_kind` play) above it in the call graph
(reverse search over reach.Graph's edges, shortest first) and names, where the data allows, the
gate between them: what the game must do to take the last step. Static only; no emulator.

Gate kinds, first that applies:

* `boss kind`, `enemy kind`, `script actor`: a script registry callback (data/actor_registry.csv,
  the `chara`/`command` keys) sits on the chain, or holds the data word for a data-selected
  function, or (for a code-reachable branch) shares the function's unit. The value names the key,
  its callback and the scenes whose scripts spawn it (tools/assets/actors.py), and the earliest
  story value set in those scenes (tools/assets/story.py). Kind follows the callback's category.
* `cutscene`: as above, but every script procedure that spawns the key belongs to a cutscene
  (story.cutscene_of).
* `menu or panel`: the function is menu, HUD or dialogue code; the value is its unit.
* `table row`: a data-selected function whose data word sits in a gen/data.s table that no
  registry row holds; the value is the table and row, and the nearest agreed caller is a function
  with agreement that loads the table's address (the row index is a value that code selects).
* `branch in agreed caller`: a code-reachable function whose nearest agreed caller calls it (or
  stores its address) directly or through functions without agreement, with no registry key on the
  way; the value is the first edge kind (call, load, word). The condition inside the caller is not
  decoded.
* `new game+ or difficulty`: a name on the chain says so (none today; kept so the rule is visible).
* `unknown`: none of the above.

Gates are tried in this order: a cutscene message handler on the chain (`cutscene`: the
cutscenes of gEventBytecodePtrs that send the command and the scenes that start them; script
`command DDD0` packet command numbers count as sent), then the registry rules above, menus,
`library input` and `clock or save state` (a libgcc/libc or time/save path below an agreed
caller), `branch in agreed caller`, `table row`.

Buckets for the summary (`bucket` column), first that applies:

* `no scene places it`: a registry key on the chain (not a same-unit inference) that no script
  spawns, or a cutscene command no cutscene or packet sends: a dead-code-lane candidate, not a proof;
* `run was in a gate scene, not taken`: the continuous run (tools/pilot/continuous/chain.json) has
  been in one of the gate's scenes; a behavior or state there did not happen;
* `beyond story S`: the gate's earliest story value (scene, else area) is above S: the run reaches
  it by playing on;
* `gate scenes by story S, run not in them`: optional rooms the run skipped;
* `gate scenes without story value`: placed only in scenes and areas that set no story value;
* `branch or state of agreed code, condition not decoded`: no scene, but an agreed caller exists;
* `unknown`.
"""
from bisect import bisect_right
from collections import Counter, defaultdict, deque
import argparse
import csv
from pathlib import Path
import re
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE))

CURRENT_STORY = 73      # notes/pilot-continuous_2026-12-07.md: head at story 73, scene 3413
LIVE = ('code-reachable', 'data-selected')
NEW_GAME_PLUS = re.compile(r'NewGamePlus|NewGame2|Difficulty|HardMode|SecondLoop', re.I)
MENU_CATEGORY = 'Menus, HUD and dialogue'
KIND_BY_CATEGORY = {'Bosses': 'boss kind', 'Monsters': 'enemy kind'}
# Tables whose row index the repository has named (dead_code.SEQUENCE_TABLES: the player's motion
# sequence, selected by the byte at Player +0x457 that the action mode sets).
KNOWN_TABLES = {(0x08610B70, 0x08610C0C): 'player motion sequence, Player +0x457',
                (0x08610C0C, 0x08610D88): 'player motion sequence, Player +0x457',
                (0x08610D88, 0x08610E88): 'player motion sequence, Player +0x457'}
CLOCK = re.compile(r'^(?:Time_|Rtc|RTC|SIIRTC|Save_|Eeprom|EEPROM)')
# Shared code: a registry callback in the same unit says nothing about which actor runs it.
NO_UNIT_RULE = ('Player', 'Engine core', 'Libraries', MENU_CATEGORY, 'Hardware, time and save')


def reverse_edges(edges):
    """{callee: {caller: kind}} of reach.Graph.edges."""
    out = defaultdict(dict)
    for caller, callees in edges.items():
        for callee, kind in callees.items():
            out[callee][caller] = kind
    return out


def nearest_agreed(redges, agreed, target, limit=5000):
    """(agreed caller, [agreed caller, ..., target], first edge kind) of the shortest reverse path
    from target to a function in agreed, or (None, [target], None). Ties go to the lower address."""
    parent = {target: None}
    queue = deque([target])
    while queue and len(parent) < limit:
        node = queue.popleft()
        for caller in sorted(redges.get(node, ())):
            if caller in parent:
                continue
            parent[caller] = node
            if caller in agreed:
                path = [caller]
                while path[-1] != target:
                    path.append(parent[path[-1]])
                return caller, path, redges[path[1]][caller]
            queue.append(caller)
    return None, [target], None


def scene_story(beats):
    """{scene: earliest story value a script of that scene sets} from story.beats()."""
    out = {}
    for beat in beats:
        for setter in beat['setters']:
            scenes = [setter['scene']] if setter.get('scene') is not None else []
            for scene in scenes:
                out[scene] = min(out.get(scene, beat['value']), beat['value'])
    return out


def area_story(stories, scene_area):
    """{area: earliest story value set in any scene of the area}."""
    out = {}
    for scene, value in stories.items():
        area = scene_area.get(scene)
        if area is not None:
            out[area] = min(out.get(area, value), value)
    return out


def key_story(scenes, stories, scene_area=None, areas=None):
    """(earliest story value set in any of scenes, 'scene'), else the same over the scenes' areas
    ('area'), else (None, None)."""
    values = [stories[s] for s in scenes if s in stories]
    if values:
        return min(values), 'scene'
    values = [areas[scene_area[s]] for s in scenes if scene_area and s in scene_area and scene_area[s] in (areas or {})]
    return (min(values), 'area') if values else (None, None)


BEYOND = 'beyond story {}'
VISITED = 'run was in a gate scene, not taken'
SKIPPED = 'gate scenes by story {}, run not in them'
NO_SCENE = 'no scene places it'      # or no cutscene sends the command
NO_STORY = 'gate scenes without story value'
NGP = 'new game+ or difficulty'
UNKNOWN = 'unknown'
# No scene can be named, but the nearest agreed caller is known: a state, branch or argument value
# of code the run already executes. The condition is not decoded.
REACHED_SYSTEM = 'branch or state of agreed code, condition not decoded'


def bucket(gate, current, visited=frozenset()):
    """Where the gate sits relative to the playthrough (story value current, scenes visited)."""
    kind, scenes, story = gate['kind'], gate.get('scenes') or [], gate.get('story')
    if gate.get('unsent') or (gate.get('key') and not scenes and not gate.get('inferred')):
        return NO_SCENE
    if kind == NGP:
        return NGP
    if any(s in visited for s in scenes):
        return VISITED
    if story is not None:
        return BEYOND.format(current) if story > current else SKIPPED.format(current)
    if scenes:
        return NO_STORY
    return UNKNOWN


class Context:
    """Everything a gate needs, built once (main) or by hand (tests)."""
    def __init__(self, functions, registry, keys, stories, cutscene_procs, tables=None, loaders=None,
                 scene_area=None, cues=None):
        self.functions = functions                  # {address: rebuild.Function}
        self.registry = registry                    # {callback address: key text}
        self.keys = keys                            # {key: {'scenes': [...], 'procs': [...], 'name': str}}
        self.stories = stories                      # {scene: earliest story value set there}
        self.cutscene_procs = cutscene_procs        # {proc: cutscene}
        self.tables = tables                        # reach.Tables
        self.loaders = loaders or {}                # {table start: {function addresses that load it}}
        self.scene_area = scene_area or {}          # {scene: area}
        self.areas = area_story(stories, self.scene_area)
        self.cues = cues or {}                      # {handler address: Cue}
        self.by_unit = defaultdict(list)
        for callback in registry:
            fn = functions.get(callback)
            if fn:
                self.by_unit[(fn.category, fn.unit)].append(callback)

    def key_gate(self, callback, how):
        key = self.registry[callback]
        info = self.keys.get(key, {'scenes': [], 'procs': []})
        fn = self.functions.get(callback)
        category = fn.category if fn else ''
        kind = KIND_BY_CATEGORY.get(category, 'script actor')
        procs = info.get('procs', [])
        cutscenes = sorted({self.cutscene_procs[p] for p in procs if p in self.cutscene_procs})
        if procs and len(cutscenes) and all(p in self.cutscene_procs for p in procs):
            kind = 'cutscene'
        scenes = info.get('scenes', [])
        story, source = key_story(scenes, self.stories, self.scene_area, self.areas)
        shown = ','.join(str(s) for s in scenes[:6]) + (',...' if len(scenes) > 6 else '')
        value = (f'key {key} {fn.name if fn else callback}; {how}; scenes {shown or "none"}'
                 + (f'; story {story} ({source})' if story is not None else '')
                 + (f'; cutscene {",".join(map(str, cutscenes))}' if cutscenes else ''))
        return {'kind': kind, 'value': value, 'key': key, 'scenes': scenes, 'story': story}

    def cue_gate(self, cue, handler):
        story, source = key_story(cue.scenes, self.stories, self.scene_area, self.areas)
        shown = ','.join(map(str, cue.cutscenes[:6])) + (',...' if len(cue.cutscenes) > 6 else '')
        scenes = ','.join(map(str, cue.scenes[:6])) + (',...' if len(cue.scenes) > 6 else '')
        value = (f'{cue.receiver} command {cue.command} ({handler}); cutscenes {shown or "none"}; '
                 f'scenes {scenes or "none"}' + (f'; story {story} ({source})' if story is not None else '')
                 + ('; script packets (command DDD0) send this command number to an undecoded receiver'
                    if cue.packet else ''))
        return {'kind': 'cutscene', 'value': value, 'scenes': cue.scenes, 'story': story,
                'unsent': not cue.cutscenes and not cue.packet}

    def gate(self, target, klass, path, first_kind, data_root=None, data_words=()):
        names = [self.functions[a].name for a in path if a in self.functions]
        if any(NEW_GAME_PLUS.search(n) for n in names):
            return {'kind': 'new game+ or difficulty', 'value': next(n for n in names if NEW_GAME_PLUS.search(n))}
        # A cutscene message handler on the chain (the dispatcher is the agreed caller).
        for a in reversed(path[1:] if klass == 'code-reachable' else path):
            if a in self.cues:
                return self.cue_gate(self.cues[a], self.functions[a].name if a in self.functions else f'{a:08X}')
        # A registry callback on the chain, nearest the target first (the agreed caller itself is
        # excluded: its key already ran).
        for a in reversed(path[1:] if klass == 'code-reachable' else path):
            if a in self.registry:
                return self.key_gate(a, 'on the chain')
        if klass == 'data-selected' and self.tables is not None:
            for word in sorted(data_words):
                label = self.tables.name(word)
                if label.startswith('registry key '):
                    key = label.split()[-1]
                    callback = next((c for c, k in self.registry.items() if k == key), None)
                    if callback is not None:
                        return self.key_gate(callback, 'registry row')
        fn = self.functions.get(target)
        if fn and fn.category == MENU_CATEGORY:
            return {'kind': 'menu or panel', 'value': fn.unit}
        unit = (fn.category, fn.unit) if fn else None
        callbacks = self.by_unit.get(unit, [])
        if fn and fn.category not in NO_UNIT_RULE and callbacks:
            gates = [self.key_gate(c, 'same unit') for c in sorted(callbacks)]
            gates.sort(key=lambda g: (not g['scenes'], g['story'] is None, g['story'] or 0))
            return dict(gates[0], inferred=True)
        if klass == 'code-reachable' and first_kind is None:
            return {'kind': 'unknown', 'value': 'code root (cartridge entry or boot overlay) with no agreed caller'}
        if klass == 'code-reachable' and fn and fn.category == 'Libraries':
            return {'kind': 'library input', 'value': f'{first_kind} from {names[0] if names else "?"}'}
        if klass == 'code-reachable' and (fn and fn.category == 'Hardware, time and save' or CLOCK.match(names[0])):
            return {'kind': 'clock or save state', 'value': f'{first_kind} from {names[0]}'}
        if klass == 'code-reachable':
            return {'kind': 'branch in agreed caller', 'value': f'{first_kind} from {names[0] if names else "?"}'}
        if klass == 'data-selected' and self.tables is not None and data_words:
            word = min(data_words)
            label = self.tables.name(word)
            for (table, end), meaning in KNOWN_TABLES.items():
                if table <= word < end and (word - table) % 4 == 0:
                    label += f' ({meaning}, row {(word - table) // 4})'
            return {'kind': 'table row', 'value': label}
        return {'kind': 'unknown', 'value': ''}


def table_loaders(code_path, tables, graph):
    """{table start: {function start}} of every `ldr rX, =label` of a gen/data.s label in code."""
    import reach
    _, refs, _, _ = reach.parse_code(code_path)
    out = defaultdict(set)
    for caller, items in refs.items():
        for kind, label in items:
            if kind not in ('load', 'word') or not isinstance(label, str):
                continue
            if label.startswith('0x'):
                value = int(label, 16)
            elif match := reach.ADDRESS.search(label):
                value = int(match[1], 16)
            else:
                continue
            if value < graph.code_end:
                continue
            i = bisect_right(tables.starts, value) - 1
            if i >= 0:
                out[tables.starts[i]].add(caller)
    return out


def analyze(result, graph, agreed, ctx, current=CURRENT_STORY, dead_rows=(), visited=frozenset()):
    """[(address, row dict)] for every live function of reach.classify's result."""
    import reach
    redges = reverse_edges(graph.edges)
    ranges = [(s, e) for s, e, *_ in dead_rows]

    def live(word):
        return not any(s <= word < e for s, e in ranges) and not graph.is_excluded(word)
    holders = {t for t, where in graph.data_refs.items() if any(live(w) for w in where)}
    rows = []
    for address, (klass, _) in sorted(result.items()):
        if klass not in LIVE:
            continue
        caller, path, first = nearest_agreed(redges, agreed, address)
        words = ()
        if klass == 'data-selected':
            # The data-held root of the shortest path from the roots, and its data words.
            root, child = _data_root(graph, redges, address, holders)
            path = [root]
            while path[-1] != address:
                path.append(child[path[-1]])
            words = sorted(w for w in graph.data_refs.get(root, ()) if live(w))
            caller = None
        gate = ctx.gate(address, klass, path, first, data_words=words)
        depth = len(path) - 1 if caller else None
        if klass == 'data-selected' and gate['kind'] == 'table row' and ctx.tables is not None:
            start = ctx.tables.starts[bisect_right(ctx.tables.starts, min(words)) - 1] if ctx.tables.starts else None
            loading = sorted(a for a in ctx.loaders.get(start, ()) if a in agreed)
            if loading:
                caller, depth = loading[0], len(path)
                gate['value'] += f'; loaded by agreed {graph.names.get(loading[0], "")}'
            elif ctx.loaders.get(start):
                loader = min(ctx.loaders[start])
                gate['value'] += f'; loaded by {graph.names.get(loader, "")} (no agreement)'
                above, chain, _ = nearest_agreed(redges, agreed, loader)
                if above is not None:
                    caller, depth = above, len(path) + len(chain) - 1
        gate['bucket'] = bucket(gate, current, visited)
        if gate['bucket'] == UNKNOWN and caller is not None:
            gate['bucket'] = REACHED_SYSTEM
        rows.append((address, {'function': ctx.functions[address].name, 'class': klass, 'gate': gate['kind'],
                               'value': gate['value'], 'caller': graph.names.get(caller, '') if caller else '',
                               'depth': '' if depth is None else depth, 'bucket': gate['bucket'],
                               'category': ctx.functions[address].category, 'story': gate.get('story')}))
    return rows


def _data_root(graph, redges, target, holders=None, limit=5000):
    """(nearest data-held function above target, {node: the node below it toward target}) of a
    reverse search; (target, {}) when none is found."""
    child = {target: None}
    queue = deque([target])
    while queue and len(child) < limit:
        node = queue.popleft()
        if node in (graph.data_refs if holders is None else holders):
            return node, child
        for caller in sorted(redges.get(node, ())):
            if caller not in child:
                child[caller] = node
                queue.append(caller)
    return target, {}


def summarize(rows, current):
    lines = []
    by_gate = Counter(r['gate'] for _, r in rows)
    lines.append(f'{len(rows)} live functions without agreement '
                 f'({sum(r["class"] == "code-reachable" for _, r in rows)} code-reachable, '
                 f'{sum(r["class"] == "data-selected" for _, r in rows)} data-selected)')
    lines.append('\nfunctions per gate kind')
    lines.append('| gate kind | functions | code-reachable | data-selected |')
    lines.append('|---|---:|---:|---:|')
    for kind, n in by_gate.most_common():
        cr = sum(1 for _, r in rows if r['gate'] == kind and r['class'] == 'code-reachable')
        lines.append(f'| {kind} | {n} | {cr} | {n - cr} |')
    lines.append('\nfunctions per bucket')
    lines.append('| bucket | functions |')
    lines.append('|---|---:|')
    for b, n in Counter(r['bucket'] for _, r in rows).most_common():
        lines.append(f'| {b} | {n} |')
    lines.append('\nbucket by gate kind')
    kinds = [k for k, _ in by_gate.most_common()]
    lines.append('| bucket | ' + ' | '.join(kinds) + ' |')
    lines.append('|---|' + '---:|' * len(kinds))
    cross = Counter((r['bucket'], r['gate']) for _, r in rows)
    for b, _ in Counter(r['bucket'] for _, r in rows).most_common():
        lines.append(f'| {b} | ' + ' | '.join(str(cross[(b, k)] or '') for k in kinds) + ' |')
    beyond = sorted({r['story'] for _, r in rows if r['bucket'] == BEYOND.format(current)})
    if beyond:
        lines.append(f'\nbeyond story {current}, in the order the playthrough meets them (earliest story of a gate scene)')
        lines.append('| story | functions | gates |')
        lines.append('|---:|---:|---|')
        for value in beyond:
            here = [r for _, r in rows if r['bucket'] == BEYOND.format(current) and r['story'] == value]
            names = Counter(r['value'].split(';')[0] for r in here)
            lines.append(f'| {value} | {len(here)} | ' + ', '.join(f'{v} ({n})' for v, n in names.most_common(4))
                         + (', ...' if len(names) > 4 else '') + ' |')
    lines.append('\nlargest gates (functions behind one gate value, key or table)')
    lines.append('| functions | gate kind | gate | bucket |')
    lines.append('|---:|---|---|---|')
    groups = Counter()
    for _, r in rows:
        value = r['value'].split(';')[0] if r['gate'] != 'branch in agreed caller' else r['value']
        groups[(r['gate'], value, r['bucket'])] += 1
    for (kind, value, b), n in groups.most_common(40):
        lines.append(f'| {n} | {kind} | {value} | {b} |')
    return '\n'.join(lines)


def build_context(functions, graph):
    sys.path[:0] = [str(ROOT / 'tools' / 'assets'), str(ROOT / 'tools')]
    import actors
    import reach
    import story
    registry = {int(r['callback'], 16) & ~1: r['key'].upper() for r in actors.registry().values()}
    keys = {a['key']: a for a in actors.actors()}
    stories = scene_story(story.beats())
    tables = reach.Tables(rom=graph.rom)
    loaders = table_loaders(Path('gen/code.s'), tables, graph)
    cues = cutscene_cues(functions)
    scene_area = {scene: area for _, scene, area in story.places().values() if scene is not None and area is not None}
    return Context(functions, registry, keys, stories, story.cutscene_of(), tables, loaders, scene_area, cues)


class Cue:
    """A cutscene message: receiver kind and command, the cutscenes that send it and their scenes."""
    def __init__(self, receiver, command, cutscenes=(), scenes=(), packet=False):
        self.receiver, self.command = receiver, command
        self.cutscenes, self.scenes = sorted(cutscenes), sorted(scenes)
        self.packet = packet        # a script `command DDD0` packet sends this command number


def cutscene_cues(functions):
    """{handler address: Cue} of every receiver dispatcher's command handlers (cutscenes.handlers),
    with the cutscenes of gEventBytecodePtrs that send that kind and command, and the scenes whose
    scripts start those cutscenes (cutscenes.scan starters, actors.proc_scenes). A handler that
    serves several commands keeps the one with the most cutscenes."""
    import actors
    import cutscenes
    by_name = {f.name: a for a, f in functions.items()}
    sent = defaultdict(set)
    for index, steps in enumerate(cutscenes.table()):
        for step in steps or ():
            for message in step:
                sent[(message['kind'], message['cmd'])].add(index)
    starters = defaultdict(set)
    proc_scenes = actors.proc_scenes()
    for start in cutscenes.scan()['starts']:
        starters[start['event']].update(proc_scenes.get(start['proc'], ()))
    handlers = cutscenes.handlers()
    import dead_code
    packets, problems = dead_code.option_values(cutscenes.rom(), dead_code.PACKET_COMMAND, 'a')
    packets = set(packets)
    out = {}
    for kind, (label, _, dispatcher) in cutscenes.KINDS.items():
        for command, names in (handlers.get(dispatcher, {}) if dispatcher else {}).items():
            for name in (names or '').split('+'):
                address = by_name.get(name)
                if address is None:
                    continue
                events = sent.get((kind, command), set())
                cue = Cue(label, command, events, {s for e in events for s in starters.get(e, ())},
                          bool(problems) or command in packets)
                if address not in out or len(cue.cutscenes) > len(out[address].cutscenes):
                    out[address] = cue
    return out


def visited_scenes(path=ROOT / 'tools' / 'pilot' / 'continuous' / 'chain.json'):
    """Scenes the continuous playthrough has been in: every segment's from, to and rooms."""
    import json
    try:
        chain = json.loads(path.read_text())
    except (OSError, ValueError):
        return set()
    out = set()
    for segment in chain.get('segments', []):
        for end in ('from', 'to'):
            if isinstance(segment.get(end), dict) and segment[end].get('scene') is not None:
                out.add(segment[end]['scene'])
        for room in (segment.get('score') or {}).get('rooms', []):
            out.add(room[0])
    return out


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('--tsv')
    parser.add_argument('--story', type=int, default=CURRENT_STORY)
    args = parser.parse_args(argv)
    import reach
    functions, graph, proven, dead_rows, *_ = reach.load()
    ledger_rows = reach.ledger()
    result = reach.classify(functions, graph, ledger_rows, proven, dead_rows, reach.Tables(rom=graph.rom))
    agreed = {a for a, r in ledger_rows.items() if r['rom_agreement_kind'] == 'play'}
    ctx = build_context(functions, graph)
    rows = analyze(result, graph, agreed, ctx, args.story, dead_rows, visited_scenes())
    print(summarize(rows, args.story))
    if args.tsv:
        with open(args.tsv, 'w') as out:
            out.write('address\tfunction\tclass\tgate_kind\tgate_value\tnearest_agreed_caller\tdepth\tbucket\tcategory\n')
            for address, r in rows:
                out.write(f'{address:08X}\t{r["function"]}\t{r["class"]}\t{r["gate"]}\t{r["value"]}\t'
                          f'{r["caller"]}\t{r["depth"]}\t{r["bucket"]}\t{r["category"]}\n')


if __name__ == '__main__':
    main()
