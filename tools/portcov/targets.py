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

Buckets for the summary (`bucket` column): `beyond story S` (the gate's scenes are first set
after the playthrough's story value: the continuous run reaches them by playing on), `reached
story, not taken` (a gate scene sets a story value at or below S: optional room, enemy behavior or
branch the run did not take), `no scene places it` (a registry key no script spawns: a
dead-code-lane candidate, not a proof), `scene without story value`, `unknown`.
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


def key_story(scenes, stories):
    """Earliest story value set in any of scenes, or None."""
    values = [stories[s] for s in scenes if s in stories]
    return min(values) if values else None


def bucket(gate, current):
    kind, scenes, story = gate['kind'], gate.get('scenes'), gate.get('story')
    if gate.get('key') and not scenes:
        return 'no scene places it'
    if kind == 'new game+ or difficulty':
        return 'new game+ or difficulty'
    if story is not None:
        return f'beyond story {current}' if story > current else 'reached story, not taken'
    if scenes:
        return 'scene without story value'
    return 'unknown'


class Context:
    """Everything a gate needs, built once (main) or by hand (tests)."""
    def __init__(self, functions, registry, keys, stories, cutscene_procs, tables=None, loaders=None):
        self.functions = functions                  # {address: rebuild.Function}
        self.registry = registry                    # {callback address: key text}
        self.keys = keys                            # {key: {'scenes': [...], 'procs': [...], 'name': str}}
        self.stories = stories                      # {scene: earliest story value set there}
        self.cutscene_procs = cutscene_procs        # {proc: cutscene}
        self.tables = tables                        # reach.Tables
        self.loaders = loaders or {}                # {table start: {function addresses that load it}}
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
        story = key_story(scenes, self.stories)
        shown = ','.join(str(s) for s in scenes[:6]) + (',...' if len(scenes) > 6 else '')
        value = (f'key {key} {fn.name if fn else callback}; {how}; scenes {shown or "none"}'
                 + (f'; story {story}' if story is not None else '')
                 + (f'; cutscene {",".join(map(str, cutscenes))}' if cutscenes else ''))
        return {'kind': kind, 'value': value, 'key': key, 'scenes': scenes, 'story': story}

    def gate(self, target, klass, path, first_kind, data_root=None, data_words=()):
        names = [self.functions[a].name for a in path if a in self.functions]
        if any(NEW_GAME_PLUS.search(n) for n in names):
            return {'kind': 'new game+ or difficulty', 'value': next(n for n in names if NEW_GAME_PLUS.search(n))}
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
        if klass == 'code-reachable':
            unit = (fn.category, fn.unit) if fn else None
            callbacks = self.by_unit.get(unit, [])
            if fn and fn.category in KIND_BY_CATEGORY and callbacks:
                gates = [self.key_gate(c, 'same unit') for c in sorted(callbacks)]
                gates.sort(key=lambda g: (g['story'] is None, g['story'] or 0))
                return gates[0]
            return {'kind': 'branch in agreed caller', 'value': f'{first_kind} from {names[0] if names else "?"}'}
        if klass == 'data-selected' and self.tables is not None and data_words:
            word = min(data_words)
            label = self.tables.name(word)
            return {'kind': 'table row', 'value': label}
        return {'kind': 'unknown', 'value': ''}


def table_loaders(code_path, tables, graph):
    """{table start: {function start}} of every `ldr rX, =label` of a gen/data.s label in code."""
    import reach
    _, refs, _, _ = reach.parse_code(code_path)
    out = defaultdict(set)
    for caller, items in refs.items():
        for kind, label in items:
            if kind != 'load' or not isinstance(label, str):
                continue
            match = reach.ADDRESS.search(label)
            if not match:
                continue
            value = int(match[1], 16)
            if value < graph.code_end:
                continue
            i = bisect_right(tables.starts, value) - 1
            if i >= 0:
                out[tables.starts[i]].add(caller)
    return out


def analyze(result, graph, agreed, ctx, current=CURRENT_STORY):
    """[(address, row dict)] for every live function of reach.classify's result."""
    import reach
    redges = reverse_edges(graph.edges)
    rows = []
    for address, (klass, _) in sorted(result.items()):
        if klass not in LIVE:
            continue
        caller, path, first = nearest_agreed(redges, agreed, address)
        words = ()
        if klass == 'data-selected':
            # The data-held root of the shortest path from the roots, and its data words.
            root, chain = address, [address]
            parent = _root_parent(graph, redges, address)
            while parent.get(root) is not None:
                root = parent[root]
                chain.append(root)
            path = list(reversed(chain))
            words = graph.data_refs.get(root, ())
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
                gate['value'] += f'; loaded by {graph.names.get(min(ctx.loaders[start]), "")} (no agreement)'
        gate['bucket'] = bucket(gate, current)
        rows.append((address, {'function': ctx.functions[address].name, 'class': klass, 'gate': gate['kind'],
                               'value': gate['value'], 'caller': graph.names.get(caller, '') if caller else '',
                               'depth': '' if depth is None else depth, 'bucket': gate['bucket'],
                               'category': ctx.functions[address].category}))
    return rows


def _root_parent(graph, redges, target, limit=5000):
    """{node: caller} of a reverse search from target that stops at data-held functions."""
    parent = {target: None}
    queue = deque([target])
    while queue and len(parent) < limit:
        node = queue.popleft()
        if node in graph.data_refs:
            return parent
        for caller in sorted(redges.get(node, ())):
            if caller not in parent:
                parent[caller] = node
                queue.append(caller)
    return {target: None}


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
    return Context(functions, registry, keys, stories, story.cutscene_of(), tables, loaders)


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
    rows = analyze(result, graph, agreed, ctx, args.story)
    print(summarize(rows, args.story))
    if args.tsv:
        with open(args.tsv, 'w') as out:
            out.write('address\tfunction\tclass\tgate_kind\tgate_value\tnearest_agreed_caller\tdepth\tbucket\tcategory\n')
            for address, r in rows:
                out.write(f'{address:08X}\t{r["function"]}\t{r["class"]}\t{r["gate"]}\t{r["value"]}\t'
                          f'{r["caller"]}\t{r["depth"]}\t{r["bucket"]}\t{r["category"]}\n')


if __name__ == '__main__':
    main()
