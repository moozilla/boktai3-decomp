#!/usr/bin/env python3
"""Replay committed coverage recipes, then write the ledger and frontier."""
import argparse
import base64
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor, as_completed
import csv
from dataclasses import dataclass
import fcntl
import functools
import gzip
import hashlib
import io
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import time
from recipe import stage_commands
import judged

ROOT = Path(__file__).resolve().parents[2]
TOOL = Path('tools/portcov')
WORK = Path('build/portcov')
GAME = Path('build/port/game')
ARCHIVE = TOOL / 'recipes'
BANK = WORK / 'bank'
HARNESS = Path('build/emu/harness')
FIXTURES = Path('port/tests/verify-movies.json')
STOP = Path('build/STOP')
PROJECTION = 'portcov-v3'
# The power-on continuous playthrough (tools/pilot/continuous.mjs).
CONTINUOUS = 'auto/pilot-continuous'
# Linked play (docs/DECISIONS.md row 21): a movie with a `cablePeer` runs one console against a
# scripted peer at the serial-register level. Its own class, reported beside the ordinary and
# staged totals and never inside them; a function counts there only from a recipe a reviewer
# passed under row 21's five conditions (a `pass` judgment for the current blob; unjudged or
# changed link recipes credit nothing, see link_credit).
LINK_PEER = 'linked-scripted-peer'
# Targeted outcome observers (tools/portcov/conformance/) by recipe field.
CONFORMANCE = {
    'armorApproachV1': 'armor-approach', 'armorLocomotionV1': 'armor-locomotion',
    'axeEncounterV1': 'axe-encounter', 'bestiaryMotionV1': 'bestiary-motion',
    'countCurtainsV1': 'count-curtains', 'darkLoanCollectionV1': 'dark-loan',
    'forgingTutorialV1': 'forging-tutorial', 'hresvelgrShotV1': 'hresvelgr-shot',
    'kuroLibraryV1': 'kuro-library', 'nidhoggrCannonV1': 'nidhoggr-cannon',
    'nidhoggrDuelGridV1': 'nidhoggr-duel', 'octopusCaptureV1': 'octopus-capture',
    'pileTrapActivationV1': 'pile-trap', 'ratatoskDamageV1': 'ratatosk-damage',
    'shopEquipmentTradeV1': 'shop-equipment', 'skeletonRevivalV1': 'skeleton-revival',
    'storageEquipmentV1': 'storage-equipment', 'storyActorDialogueV1': 'story-actor-dialogue',
    'tetherRingV1': 'tether-ring', 'trinityWallV1': 'trinity-wall',
    'tutorialOtenkoCurveV1': 'tutorial-otenko', 'vanargandHeadDepartureV1': 'vanargand-head',
    'vanargandSweepV1': 'vanargand-sweep',
}
BASELINE = (('Function symbols', 11384, 6756, 4705), ('C progress', 11810, 6847, 4753))
DERIVATION_CHECKPOINTS = {
    'dark-loans-overdue': '0032', 'hresvelgr-return': '0023', 'octopus-slime-branch': '0038',
    'count-purification': '0016', 'nidhoggr-rematch': '0045', 'ratatosk-rematch': '0065',
    'ancient-tree-south-entry': '0021', 'white-forest-dog-branch': '0031', 'trinity-release': '0030',
    'vanargand-dream-arena': '0001',
}


@dataclass(frozen=True)
class Function:
    name: str
    category: str
    unit: str
    progress: bool
    symbol: bool


def read_json(path):
    return json.loads(path.read_bytes())


def run(*args, **kwargs):
    return subprocess.run(args, check=True, **kwargs)


def atomic_write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as stream:
        temp = Path(stream.name)
        stream.write(data)
    temp.replace(path)


def commit_paths(*paths):
    dirty = run('git', 'diff', '--name-only', 'HEAD', '--', *paths, capture_output=True, text=True).stdout.splitlines()
    if dirty:
        raise ValueError('Commit recipe changes before measuring them: ' + ', '.join(dirty))
    committed = [Path(p) for p in run('git', 'ls-tree', '-r', '--name-only', 'HEAD', '--', *paths,
                                     capture_output=True, text=True).stdout.splitlines()]
    for path in paths:
        if path.is_file() and path not in committed:
            raise ValueError(f'{path} is not committed')
    return committed


def inventory():
    with Path('symbols/functions.csv').open(newline='') as source:
        symbols = {int(r['addr'], 16): r['name'] for r in csv.DictReader(source)}
    functions = {}
    for category in read_json(Path('PROGRESS.json'))['categories']:
        for unit in category['units']:
            for name, addr, *_ in unit['functions']:
                address = int(addr, 16)
                functions[address] = Function(symbols.get(address, name), category['name'], unit['name'],
                                              True, address in symbols)
    with Path('symbols/progress_asm.csv').open(newline='') as source:
        asm = [(int(r['start'], 16), int(r['end'], 16), r['name']) for r in csv.DictReader(source)]
    for address in symbols.keys() - functions.keys():
        unit = next((name for start, end, name in asm if start <= address < end), None)
        functions[address] = Function(symbols[address], 'Intentional assembly' if unit else 'Unclassified',
                                      unit or '', False, True)
    return dict(sorted(functions.items()))


# Static `import ... from 'x'`, `export ... from 'x'`, bare `import 'x'` and
# `import('x')` with a literal specifier.
IMPORT_SPECIFIER = re.compile(
    r'''(?:\bfrom\s*|\bimport\s*\(\s*|^\s*import\s*)(['"])([^'"\n]+)\1''', re.M)


def module_closure(entries):
    """Every local module the entry scripts load, following relative imports.

    The replay key used a hand-kept list of scripts, which missed what they
    import (solar_log.mjs, vblank_log.mjs, the testbench modules run.mjs loads;
    notes/audit_2026-12-07.md). Bare and `node:` specifiers are not files of
    this checkout. A dynamic import of a computed specifier is not seen; the
    callers that make one (run.mjs's scenario modules) key on those files
    themselves. A relative specifier that names no file is an error, so a
    renamed module cannot silently leave the key.
    """
    seen, stack = set(), [Path(p) for p in entries]
    while stack:
        path = stack.pop()
        if path in seen:
            continue
        seen.add(path)
        if path.suffix not in {'.mjs', '.js'}:
            continue
        for _, specifier in IMPORT_SPECIFIER.findall(path.read_text()):
            if not specifier.startswith('.'):
                continue
            target = Path(os.path.normpath(path.parent / specifier))
            if not target.is_file():
                raise ValueError(f'{path} imports {specifier}, which is not a file')
            stack.append(target)
    return sorted(seen)


# Data files a module names by a literal: `new URL('catalog.json', import.meta.url)` (beside the
# module) or `path.join(root, 'data/items.csv')` / `path.join(ROOT, ...)` (the checkout root).
MODULE_URL_READ = re.compile(r'''new\s+URL\(\s*(['"])([^'"\n]+)\1\s*,\s*import\.meta\.url\s*\)''')
MODULE_ROOT_READ = re.compile(r'''path\.join\(\s*(?:root|ROOT)\s*,\s*(['"])([^'"\n]+)\1\s*\)''')


def module_reads(scripts):
    """Committed files the scripts read by a literal name at run time (support.mjs reads
    tools/testbench/catalog.json and data/items.csv when it loads; notes/audit-solar_2026-12-07.md
    E). Only committed files count: folders, build output and untracked links to another
    checkout are skipped (build output enters the key through the prepared files themselves)."""
    found = set()
    for script in scripts:
        if script.suffix not in {'.mjs', '.js'}:
            continue
        text = script.read_text()
        named = [Path(os.path.normpath(script.parent / m[1])) for m in MODULE_URL_READ.findall(text)]
        named += [Path(os.path.normpath(m[1])) for m in MODULE_ROOT_READ.findall(text)]
        found.update(p for p in named if p.suffix not in {'.mjs', '.js'} and p.is_file())
    if not found:
        return []
    tracked = set(run('git', 'ls-files', '-z', '--', *map(str, found), capture_output=True, text=True).stdout.split('\0'))
    return sorted(p for p in found if str(p) in tracked)


def replay_dependencies(wasm, addresses, block_map=None):
    """Files every replay's result depends on (the replay key; the controls key
    includes the replay key). The scripts come from the import graph of the
    replay and audit entry points, less scene_observers.mjs, which enters each
    key through the layouts its recipe names (observer_key)."""
    entries = [TOOL / 'run.mjs', TOOL / 'measure.mjs', TOOL / 'movie_outcome.mjs', TOOL / 'romcache.mjs',
               AUDIT, TOOL / 'projection.mjs', Path('port/agent/session.mjs'), Path('port/agent/gameapi.mjs'),
               Path('port/web/run-game.mjs'), Path('tools/autopilot/lib/rom.mjs')]
    scripts = [p for p in module_closure(entries) if p != OBSERVERS]
    return [wasm, addresses, HARNESS, Path('baserom.gba'), *scripts, *module_reads(scripts),
            *Path('port/agent/lib').glob('*.js'), *([block_map] if block_map else [])]


def outside_digests(paths):
    """Files outside the checkout (node, the mGBA libraries) by name and content.
    content_hash keys a file by its path too, which for these is absolute and
    differs between machines and node installs; the content is what matters.
    Every other key file is named relative to the checkout, so a key computed
    in another directory is the same (test_portcov)."""
    return [[p.name, hashlib.sha256(p.read_bytes()).hexdigest()] for p in paths]


def mgba_libraries():
    """The mGBA shared library files the harness loads (resolved through its rpath)."""
    if sys.platform == 'darwin':
        commands = run('otool', '-l', str(HARNESS), capture_output=True, text=True).stdout
        folders = [Path(p) for p in re.findall(r'cmd LC_RPATH\n\s+cmdsize \d+\n\s+path (\S+)', commands)]
        names = re.findall(r'@rpath/(libmgba\S*)', run('otool', '-L', str(HARNESS), capture_output=True, text=True).stdout)
        found = [folder / name for folder in folders for name in names if (folder / name).is_file()]
    else:
        listing = run('ldd', str(HARNESS), capture_output=True, text=True).stdout
        found = [Path(p) for p in re.findall(r'=>\s+(\S*libmgba\S*)', listing)]
    if not found:
        raise ValueError('Cannot locate the mGBA library the harness loads')
    return sorted({p.resolve() for p in found})


# Fields of prepared JSON files that no replay reads and that differ between
# checkouts of the same sources. types.json's stamp hashes source mtimes
# (port/agent/gametypes.py); the trace manifest's unit digests hash each unit's
# IR including its ModuleID line, an absolute path (port/build_game.py), and
# only Reuse reads them. Keying on them made a copied cache miss every replay.
TYPES_UNSTABLE = ('stamp',)
TRACE_UNSTABLE = ('units', 'module')


def stable_digest(path, unstable):
    """SHA-256 of a JSON file without its checkout-dependent top-level fields."""
    data = read_json(path)
    for field in unstable:
        data.pop(field, None)
    return hashlib.sha256(json.dumps(data, sort_keys=True, separators=(',', ':')).encode()).hexdigest()


def content_hash(paths, *values):
    digest = hashlib.sha256(json.dumps(values, sort_keys=True, separators=(',', ':')).encode())
    for p in sorted(set(paths)):
        digest.update(os.fsencode(p) + b'\0' + hashlib.sha256(p.read_bytes()).digest())
    return digest.hexdigest()


def build_input_key(inputs, commands):
    tools = []
    for command in commands:
        executable = shutil.which(command)
        if executable is None:
            raise ValueError(f'Prepared port build tool is unavailable: {command}')
        path = Path(executable)
        # Clang and LLD can use the invocation name to select a driver.
        tools.append((path.name, path.resolve()))
    return content_hash([*inputs, *(path for _, path in tools)],
                        [(name, str(path)) for name, path in tools])


def ensure_build(blocks, jobs, cached_only=False):
    sys.path.insert(0, str(ROOT))
    from port.build_game import find_linker
    from port.agent.gametypes import CC, DWARFDUMP

    run('make', '-f', 'tools/emu/Makefile', str(HARNESS), stdout=sys.stderr)
    elf = Path('build/boktai3.elf')
    if not elf.is_file():
        raise ValueError('Supply build/boktai3.elf from the matching build or tools/worktree.sh --here')
    wasm = GAME / ('game-blocks.wasm' if blocks else 'game.wasm')
    trace = GAME / ('trace-blocks.json' if blocks else 'trace.json')
    required = [wasm, trace, Path('build/port/agent/types.json')]
    if blocks:
        required.append(GAME / 'blocks.json')
    inputs = [elf, Path('PROGRESS.json'), Path('tools/source_layout.py')]
    for folder in ('src', 'include', 'port', 'symbols'):
        inputs.extend(p for p in Path(folder).rglob('*') if p.suffix in {'.c', '.h', '.py', '.csv', '.ld'})
    key = build_input_key(inputs, [CC, DWARFDUMP, find_linker(), 'arm-none-eabi-nm',
                                   'arm-none-eabi-readelf', sys.executable])
    stamp = WORK / ('build-blocks.json' if blocks else 'build.json')
    if stamp.exists() and all(p.is_file() for p in required):
        try:
            if read_json(stamp) == [key, content_hash(required)]:
                return wasm, trace
        except ValueError:
            pass
    if cached_only:
        raise ValueError('Cached-only rebuild needs matching prepared binaries')
    # Agent types use the default prepared headers even for a block build.
    cmd = [sys.executable, 'port/build_game.py', '-j', str(jobs)]
    run(*cmd, *(['--blocks'] if blocks else []), stdout=sys.stderr)
    run(sys.executable, 'port/agent/gametypes.py', '-j', str(jobs), stdout=sys.stderr)
    atomic_write(stamp, json.dumps([key, content_hash(required)]).encode())
    return wasm, trace


# Headers port/agent/gametypes.py cannot compile alone, with the reason. Their
# types come from the headers that include them.
EXPECTED_TYPE_FAILURES = {
    'monsters/scene_actor_chase_step.h': 'inline helpers that need the including unit\'s declarations',
}


def staged(recipe):
    """A run that reads or writes game state by type and field name (build/port/agent/types.json)."""
    movie = recipe.get('movie') or {}
    return recipe['kind'] == 'scenario' or bool(movie.get('commands')) or bool(recipe.get('batteryStaged'))


def check_types(selected):
    """Refuse staged runs when the agent types are incomplete.

    A header that fails to compile drops its structs from types.json, and a
    staged run then reads a field as missing (the staged/F639 health of 0 came
    from a stale types.json with 19 failed headers). Ordinary movies do not
    use the types and still run.
    """
    path = Path('build/port/agent/types.json')
    failed = set(read_json(path).get('failed', []))
    unexpected = sorted(failed - EXPECTED_TYPE_FAILURES.keys())
    if not unexpected:
        return
    names = [recipe['id'] for recipe, _ in selected if staged(recipe)]
    if names:
        raise ValueError(f'{path}: {len(unexpected)} headers failed that are not expected '
                         f'({", ".join(unexpected[:5])}{", ..." if len(unexpected) > 5 else ""}); '
                         f'refusing {len(names)} staged runs ({names[0]}, ...). '
                         f'Run python3 port/agent/gametypes.py --force and fix the headers')


def load_bank():
    path = TOOL / 'bank.json'
    commit_paths(path)
    run(sys.executable, 'tools/assets/saves.py', 'bank', '--make', str(BANK), stdout=sys.stderr)
    return {r['checkpoint']: r for r in read_json(path)}


def save_for(spec, bank):
    if 'erased' in spec:
        if spec['erased'] is not True or set(spec) != {'erased', 'sha256'}:
            raise ValueError('An erased EEPROM battery needs erased: true and its SHA-256')
        label = 'erased EEPROM'
        data = b'\xff' * 8192
    else:
        label = checkpoint = spec['checkpoint']
        original = BANK / f'{checkpoint}.sav'
        data = original.read_bytes()
        if hashlib.sha256(data).hexdigest() != bank[checkpoint]['sha256']:
            raise ValueError(f'Generated bank save {checkpoint} differs from the committed digest')
        if 'derivation' in spec:
            derivation = spec['derivation']
            if not isinstance(derivation, str) or DERIVATION_CHECKPOINTS.get(derivation) != checkpoint or 'sha256' not in spec:
                raise ValueError('A battery derivation requires its documented checkpoint and a pinned digest')
            with tempfile.TemporaryDirectory(dir=WORK) as scratch:
                output = Path(scratch) / 'battery.sav'
                run(sys.executable, 'tools/assets/saves.py', 'derive', derivation, str(original), str(output))
                data = output.read_bytes()
        if 'solarBaseline' in spec:
            data = spec['solarBaseline'].to_bytes(4, 'big') + data[4:]
    digest = hashlib.sha256(data).hexdigest()
    if digest != spec.get('sha256', digest):
        raise ValueError(f'Generated movie battery for {label} differs from the committed digest')
    out = WORK / 'batteries' / f'{digest}.sav'
    if not out.exists() or out.read_bytes() != data:
        atomic_write(out, data)
    return out


def battery_class(spec):
    """How the initial EEPROM was chosen. Only `implicit` is uncontrolled.

    Without a battery, mGBA backs a missing save with an anonymous mapping
    whose first 512 bytes are FF and the rest zero, while the port erases all
    8 KiB (notes/t77-first-difference_2026-12-02.md). The two engines then
    start from different storage, so such a replay earns no agreement credit.
    """
    if not spec:
        return 'implicit'
    if 'erased' in spec:
        return 'erased'
    return 'edited' if 'solarBaseline' in spec or 'derivation' in spec else 'bank'


def conformance_observer(movie):
    """The targeted observer named by a recipe's `*V1` outcome field, if any."""
    names = [key for key in movie if key in CONFORMANCE]
    if len(names) > 1:
        raise ValueError('A recipe names more than one targeted outcome observer')
    return names[0] if names else None


def recipes(bank):
    testbench = Path('tools/testbench')
    dependencies = commit_paths(testbench, Path('tools/assets/saves.py'), Path('tests/saves/ShinBok2.sav'),
                                Path('data/items.csv'))
    movies = commit_paths(ARCHIVE)
    commit_paths(FIXTURES)
    cases = json.loads(run('node', TOOL / 'run.mjs', 'list', capture_output=True, text=True).stdout)
    tracked = set(dependencies)
    for module in dependencies:
        if module.parent == testbench / 'examples' and module.suffix == '.mjs':
            cases.append({'id': f'example/{module.stem}', 'module': str(module), 'label': module.stem})
    common = [p for p in dependencies if p.parent != testbench / 'examples'
              and p.suffix in {'.mjs', '.js', '.py', '.json', '.sav', '.csv'}]
    for case in cases:
        module = Path(case['module'])
        if module not in tracked:
            raise ValueError(f'{module} is not a committed scenario')
        yield {**case, 'kind': 'scenario'}, [*common, module]
    for path in movies:
        if path.suffix != '.json':
            continue
        source = read_json(path)
        spec = source.pop('save')
        commands = stage_commands(source)
        if spec and 'derivation' in spec and (len(commands) != 1 or 'stageWitness' not in source):
            raise ValueError('A derived battery requires a paired stage witness')
        save = save_for(spec, bank) if spec else None
        yield {'id': f'auto/{path.stem}', 'kind': 'movie', 'movie': source,
               **({'link': LINK_PEER} if source.get('cablePeer') else {}),
               'batteryStaged': bool(spec and ('solarBaseline' in spec or 'derivation' in spec)),
               'battery': battery_class(spec), 'recipe': str(path),
               'save': str(save) if save else None, 'checkpoint': spec.get('checkpoint') if spec else None}, [path, *([save] if save else [])]
    recordings = read_json(FIXTURES)
    for name, case in recordings['cases'].items():
        checkpoint = case['checkpoint']
        save = save_for(bank[checkpoint], bank)
        yield {'id': f'checkpoint/{name}', 'kind': 'movie', 'movie': recordings['movies'][case['movie']],
               'battery': 'bank', 'save': str(save), 'checkpoint': checkpoint}, [save]
    for checkpoint, spec in bank.items():
        save = save_for(spec, bank)
        yield {'id': f'bank/{checkpoint}', 'kind': 'movie', 'battery': 'bank',
               'movie': recordings['movies']['smoke'],
               'save': str(save), 'checkpoint': checkpoint, 'label': spec['label']}, [save]


def movie_prefix(recipe, tick):
    """Retain the frame inputs through the specified recorded input poll."""
    movie = recipe.get('movie', {})
    if 'skipPollFrames' not in movie or 'tickKeyRuns' in movie:
        raise ValueError(f'{recipe["id"]} needs a movie with recorded poll frames for --through-tick')
    frame_count = tick + 1
    skipped = movie['skipPollFrames']
    for frame in skipped:
        if frame >= frame_count:
            break
        frame_count += 1
    remaining = frame_count
    keys = []
    for key, length in movie['keyRuns']:
        take = min(length, remaining)
        keys.append([key, take])
        remaining -= take
        if not remaining:
            break
    if remaining:
        raise ValueError(f'{recipe["id"]} ends before tick {tick}')
    prefix = {
        **movie,
        'keyRuns': keys,
        'skipPollFrames': [frame for frame in skipped if frame < frame_count],
        'solar': [[frame, value] for frame, value in movie.get('solar', ()) if frame < frame_count],
    }
    if 'commands' in movie:
        prefix['commands'] = [cmd for cmd in movie['commands'] if cmd['afterTick'] < tick]
        if not prefix['commands']:
            prefix.pop('stageWitness', None)
    if frame_count != sum(n for _, n in movie['keyRuns']):
        prefix.pop('outcome', None)
        # An expected projection outcome must check the closing poll, which a cut moves:
        # the prefix compares the projection alone.
        prefix.pop('expectedOutcome', None)
        if 'solarIrqs' in movie:
            # The ROM runs only this part; the committed schedule continues past it.
            prefix['solarPrefix'] = True
    return {**recipe, 'id': f'{recipe["id"]}/through-{tick}', 'movie': prefix}


OBSERVERS = TOOL / 'scene_observers.mjs'
LAYOUT_TABLE = re.compile(r'^export const sceneObservers = \{\n.*?^\};\n', re.S | re.M)
LAYOUT_DUMP = ("import { pathToFileURL } from 'node:url';"
               "const m = await import(pathToFileURL(process.argv[1]));"
               "console.log(JSON.stringify(m.sceneObservers, (k, v) => {"
               " if (typeof v === 'function') throw new Error('function in a layout'); return v; }));")


def observer_layouts(path=OBSERVERS):
    """scene_observers.mjs split into the code every replay reads and the layouts by name.

    A replay reads only the layouts its recipe names (movie_outcome.mjs, the
    audit). Keying every replay on the whole file meant that adding one observer
    for a new recipe replayed all of them (28 minutes, notes/staged-frontier-11).
    Returns (digest of the file with the table emptied, {name: resolved layout});
    the layouts come from node, so constants they share are resolved. When the
    table cannot be split, (digest of the whole file, None): every key moves.
    """
    text = path.read_text()
    rest, count = LAYOUT_TABLE.subn('export const sceneObservers = {};\n', text)
    whole = hashlib.sha256(text.encode()).hexdigest()
    if count != 1:
        return whole, None
    try:
        out = run('node', '--input-type=module', '-e', LAYOUT_DUMP, str(path.resolve()),
                  capture_output=True, text=True).stdout
        layouts = json.loads(out)
    except (subprocess.CalledProcessError, ValueError):
        return whole, None
    return hashlib.sha256(rest.encode()).hexdigest(), {
        name: json.dumps(layout, sort_keys=True, separators=(',', ':')) for name, layout in layouts.items()}


def observer_names(value):
    """Every string given as an `observer` anywhere in a recipe."""
    if isinstance(value, dict):
        own = [value['observer']] if isinstance(value.get('observer'), str) else []
        return set(own).union(*(observer_names(v) for v in value.values()))
    if isinstance(value, list):
        return set().union(*(observer_names(v) for v in value))
    return set()


def observer_key(recipe, layouts):
    """The part of scene_observers.mjs a recipe's replay depends on."""
    rest, table = layouts
    if table is None:
        return [rest]
    return [rest, {name: table.get(name) for name in sorted(observer_names(recipe))}]


def explain_key(recipe, paths, dependencies, environment, layouts):
    """Each input of a replay's key with its digest: the dependency files by path (the path is
    part of the key, so an absolute one differs between checkouts), the environment values, the
    recipe as keyed, and the resulting cache file name."""
    def digest(p):
        return hashlib.sha256(p.read_bytes()).hexdigest()
    runtime = content_hash(dependencies, *environment)
    keyed = recipe
    files = paths
    if recipe['kind'] == 'movie':
        files = [Path(recipe['save'])] if recipe['save'] else []
        keyed = {key: recipe[key] for key in ('kind', 'movie', 'save')} | {'batteryStaged': recipe.get('batteryStaged', False)}
    return {
        'dependencies': {str(p): digest(p) for p in sorted(set(dependencies))},
        'environment': list(environment),
        'runtime': runtime,
        'files': {str(p): digest(p) for p in sorted(set(files))},
        'recipe': hashlib.sha256(json.dumps(keyed, sort_keys=True, separators=(',', ':')).encode()).hexdigest(),
        'observers': observer_key(keyed, layouts),
        'cache': cache_path(recipe, paths, runtime, layouts).name,
    }


def cache_path(recipe, paths, runtime, layouts=None):
    """The replay's cache file. `layouts` (observer_layouts()) adds the
    scene_observers.mjs code and the layouts the recipe names; `runtime` must
    then leave that file out."""
    if recipe['kind'] == 'movie':
        # The manifest already decoded and validated the committed movie.
        # Recipe IDs and labels have no effect on a replay.
        paths = [Path(recipe['save'])] if recipe['save'] else []
        recipe = {key: recipe[key] for key in ('kind', 'movie', 'save')} | {
            'batteryStaged': recipe.get('batteryStaged', False)}
    values = (runtime, recipe) if layouts is None else (runtime, recipe, observer_key(recipe, layouts))
    key = content_hash(paths, *values)
    return WORK / 'cache' / f'{key}.json.gz'


def measure(recipe, cache, options, fresh, cached_only=False):
    if cache.exists() and not fresh:
        try:
            return json.loads(gzip.decompress(cache.read_bytes())), True
        except (OSError, ValueError):
            pass
    if cached_only:
        raise ValueError(f'Missing or invalid cache record for {recipe["id"]}')
    out = WORK / 'runs' / recipe['id']
    result_path = out / 'measurement.json'
    result_path.unlink(missing_ok=True)
    out.mkdir(parents=True, exist_ok=True)
    start = time.monotonic()
    timeout = 2400 if recipe['kind'] == 'movie' else 90
    with (out / 'run.log').open('w') as log:
        try:
            run('node', TOOL / 'run.mjs', 'run', out, input=json.dumps({**recipe, 'portcov': options}),
                text=True, stdout=log, stderr=subprocess.STDOUT, timeout=timeout)
            data = read_json(result_path)
        except (subprocess.SubprocessError, OSError, ValueError) as error:
            return {'status': 'runner error', 'rom': {'status': 'error'}, 'error': str(error)}, False
    data = {k: data[k] for k in ('status', 'kind', 'rom', 'firstTicks', 'blockHits', 'scenes', 'failure',
                               'start', 'end', 'fault', 'frames', 'polls') if k in data}
    data['elapsed'] = time.monotonic() - start
    # A stall verdict names the frame the port stopped completing; the same
    # inputs reach it again (tools/testbench/runner.mjs STALL_MS).
    stalled = (data.get('failure') or {}).get('stallFrame') is not None
    if stalled or 'firstTicks' in data and data.get('rom', {}).get('status') != 'error':
        atomic_write(cache, gzip.compress(json.dumps(data, separators=(',', ':')).encode(), mtime=0))
    # The ROM cache keeps compressed execution maps; the raw 8 MiB copies are scratch.
    for scratch in out.rglob('total.*exec'):
        scratch.unlink()
    return data, False


class Reuse:
    """Replays kept across port rebuilds that leave the code they ran unchanged.

    A replay depends on the port only through the code it executes and the
    module-wide rest: every unit's globals and declarations, all code outside
    src/ (host, hardware model, adapters, hooks), the code table, link flags and
    build tools (`units` and `module` in the trace manifest, port/build_game.py).
    Units compile separately, so a src/ unit's code matters only if the replay
    entered one of its functions; its static helpers run only from those. The
    record stores the entered units' code digests; when the module digest and
    all of them are unchanged, the earlier port and ROM results stand. Block
    hits are stored per function and placed at the new build's block numbers.
    `--fresh` replays everything.
    """

    def __init__(self, manifest, block_map):
        units = manifest.get('units')
        self.enabled = bool(units and manifest.get('module'))
        if not self.enabled:
            return
        self.code = {name: digests[0] for name, digests in units.items()}
        self.module = content_hash([], manifest['module'], sorted(
            (name, digests[1], None if name.startswith('src/') else digests[0])
            for name, digests in units.items()))
        self.source = {entry['trace']: entry['source'] for entry in manifest['entries']}
        self.ranges = {address: (start, count) for address, start, count in (block_map or {}).get('ranges', ())}

    def path(self, key):
        return WORK / 'reuse' / f'{key}.json.gz'

    def store(self, key, data):
        if not self.enabled or 'firstTicks' not in data or data.get('rom', {}).get('status') == 'error':
            return
        units = {self.source.get(trace) for trace, _ in data['firstTicks']}
        if not units <= self.code.keys():
            return
        record = {k: v for k, v in data.items() if k not in {'battery', 'blockHits'}}
        if hits := data.get('blockHits'):
            bits = int.from_bytes(base64.b64decode(hits), 'little')
            record['blocks'] = {str(address): hex((bits >> start) & ((1 << count) - 1))
                                for address, (start, count) in self.ranges.items()
                                if (bits >> start) & ((1 << count) - 1)}
            # A block hit outside the entered units would mean a missed entry.
            if not self.ranges or any(self.source.get(int(a)) not in units for a in record['blocks']):
                return
        record = {'module': self.module, 'data': record,
                  'units': {u: self.code[u] for u in sorted(units) if u.startswith('src/')}}
        atomic_write(self.path(key), gzip.compress(json.dumps(record, separators=(',', ':')).encode(), mtime=0))

    def find(self, key, cache):
        """The earlier measurement when no code it ran has changed, else None."""
        if not self.enabled or not self.path(key).exists():
            return None
        try:
            record = json.loads(gzip.decompress(self.path(key).read_bytes()))
        except (OSError, ValueError):
            return None
        if record['module'] != self.module or any(self.code.get(u) != d for u, d in record['units'].items()):
            return None
        data = dict(record['data'])
        if 'blocks' in data:
            bits = 0
            for address, value in data.pop('blocks').items():
                if int(address) not in self.ranges:
                    return None
                start, count = self.ranges[int(address)]
                bits |= int(value, 16) << start
            data['blockHits'] = base64.b64encode(bits.to_bytes((bits.bit_length() + 7) // 8, 'little')).decode()
        conformance = data.pop('conformance', None)
        atomic_write(cache, gzip.compress(json.dumps(data, separators=(',', ':')).encode(), mtime=0))
        if conformance:
            data['conformance'] = conformance
        return data, True


def conform(recipe, data, cache, options, fresh, cached_only=False):
    """Run a recipe's targeted `*V1` observer on both engines after a matching replay.

    The observer replays the movie with its own probes and exits nonzero when
    either engine misses the reviewed outcome. The result is cached beside the
    replay, keyed by the observer sources as well.
    """
    field = conformance_observer(recipe['movie'])
    if not field or data.get('rom', {}).get('status') != 'match':
        return None
    observer = TOOL / 'conformance' / f'{CONFORMANCE[field]}.mjs'
    key = content_hash(module_closure([observer, TOOL / 'conformance' / 'movie.mjs']), cache.name, CONFORMANCE[field])
    path = WORK / 'cache' / f'conformance-{key}.json'
    if path.exists() and not fresh:
        return read_json(path)
    if cached_only:
        raise ValueError(f'Missing conformance cache record for {recipe["id"]}')
    out = WORK / 'runs' / recipe['id'] / 'conformance'
    out.mkdir(parents=True, exist_ok=True)
    with (out / 'run.log').open('w') as log:
        try:
            run('node', observer, recipe['recipe'], out, options['wasm'], stdout=log,
                stderr=subprocess.STDOUT, timeout=2400)
            result = {'observer': CONFORMANCE[field], 'status': 'pass'}
        except subprocess.CalledProcessError:
            lines = (out / 'run.log').read_text(errors='replace').splitlines()
            reason = next((line.strip() for line in lines if 'AssertionError' in line or 'Error:' in line), 'failed')
            result = {'observer': CONFORMANCE[field], 'status': 'failed', 'reason': reason[:300]}
        except subprocess.TimeoutExpired:
            return {'observer': CONFORMANCE[field], 'status': 'error', 'reason': 'timeout'}
    atomic_write(path, json.dumps(result).encode())
    return result


def reviewed_sources(data):
    """Reviewed closing observations that both engines satisfied."""
    sources = list(data.get('rom', {}).get('reviewed', ()))
    targeted = data.get('conformance')
    if targeted and targeted['status'] == 'pass':
        sources.append(f'conformance:{targeted["observer"]}')
    return sources


def strict_interval(data):
    """The portcov-v3 replay completed and every poll agreed."""
    rom = data.get('rom', {})
    through = rom.get('through', -1)
    return (data['status'] == 'pass' and data.get('kind') in {'play', 'staged-on-both', LINK_PEER}
            and rom.get('status') == 'match' and rom.get('projection') == PROJECTION
            and through >= 1 and through + 1 == data.get('polls'))


def uncredited(data):
    """Why a strict interval earns no agreement credit, or None when it does."""
    if not strict_interval(data):
        return 'no strict interval'
    if data.get('battery') == 'implicit':
        return 'implicit battery'
    targeted = data.get('conformance')
    if targeted and targeted['status'] != 'pass':
        return f'targeted outcome {targeted["status"]}'
    if not reviewed_sources(data):
        rejected = data.get('rom', {}).get('outcomeRejected')
        return f'control: {rejected}' if rejected else 'no reviewed outcome'
    controls = data.get('controls')
    if controls and controls['status'] != 'pass':
        return f'control: {controls["reason"]}'
    if reading := data.get('reading'):
        return f'outcome read as not about the credited play: {reading}'
    if data.get('weak'):
        return 'weak outcome naming no function (withholds the credit only it gives)'
    if data.get('review'):
        if data.get('kind') == LINK_PEER and data['review'].startswith('linked play'):
            return 'linked play awaiting its row-21 review'
        return 'needs re-review (judged recipe changed since)'
    return None


AUDIT = TOOL / 'tests' / 'outcome_audit.mjs'
READING = TOOL / 'tests' / 'outcome_audit_c.json'
# Pairs the stub test (stubtest.py) showed only by a stall or a desync: credited, flagged.
STALL_FLAGS = Path('notes/stubtest/shown_by_stall.tsv')


# Fields a re-recording rewrites without changing what the recipe plays or claims:
# the ROM's measured interrupt timing (tools/portcov/solar_irqs.mjs, vblanks.mjs).
TIMING_FIELDS = ('solarIrqs', 'vblanks')


def timing_only_change(judged_text, current_text):
    """Whether two recipe texts differ only in recorded timing fields (or not at all)."""
    try:
        judged, current = json.loads(judged_text), json.loads(current_text)
    except (TypeError, ValueError):
        return False
    if not (isinstance(judged, dict) and isinstance(current, dict)):
        return False
    # Adding or deleting a timing field turns the ROM-schedule comparison
    # (measure.mjs) on or off: each must be present on both sides or absent on both.
    if any((field in judged) != (field in current) for field in TIMING_FIELDS):
        return False
    strip = lambda recipe: {k: v for k, v in recipe.items() if k not in TIMING_FIELDS}
    return strip(judged) == strip(current)


def judgment_state(verdict, audited, blob, judged_text, current_text):
    """('fail', reason), ('needs re-review', reason) or None for one recipe.

    Every judgment names the recipe as the reviewer read it (`_blobs`) and holds only
    for that blob, or for a change in recorded timing alone (TIMING_FIELDS). A `fail`
    then removes credit and a `pass` or `weak` leaves it (None; what they withhold is
    `withheld_by`'s business). Any other change makes
    the recipe need re-review: it earns no credit until a reviewer records a judgment
    for the new blob. A `fail` without a blob fails whatever the recipe holds; a `pass`
    or `weak` without one cannot be tied to what was read and needs re-review.
    A `pending` recipe waits for its first reading and earns nothing until then.
    A recipe nobody judged (verdict None) keeps the ordinary rule: None.
    """
    if not verdict:
        return None
    if verdict[0] == 'pending':
        return 'needs re-review', f'awaiting its first judgment: {verdict[1]}'
    failed = verdict[0] == 'fail'
    held = ('fail', verdict[1]) if failed else None
    if audited is None:
        if failed:
            return held
        return 'needs re-review', f'judged `{verdict[0]}` with no blob recorded: {verdict[1]}'
    if audited == blob:
        return held
    if judged_text is not None and timing_only_change(judged_text, current_text):
        return held
    return 'needs re-review', f'judged `{verdict[0]}` on blob {audited[:10]}, recipe now {blob[:10]}: {verdict[1]}'


def judgment(recipe, verdicts=None, register=None):
    """judgment_state for a recipe dict with a `recipe` path.

    A recipe whose blob, or whose content with the timing fields stripped, equals any
    blob ever judged `fail` (current, earlier or retired; judged.content_failure) fails
    with it under any name, its own included, whatever its current verdict.
    """
    verdicts = read_json(READING) if verdicts is None else verdicts
    register = read_json(judged.REGISTER) if register is None else register
    stem = Path(recipe.get('recipe', '')).stem
    path = Path(recipe['recipe'])
    data = path.read_bytes()
    verdict = verdicts.get(stem)
    state = None
    if verdict:
        blob = judged.blob_id(data)
        audited = verdicts.get('_blobs', {}).get(stem)
        judged_text = None
        if audited not in (None, blob):
            shown = subprocess.run(['git', 'cat-file', '-p', audited], capture_output=True, text=True)
            judged_text = shown.stdout if shown.returncode == 0 else None
        state = judgment_state(verdict, audited, blob, judged_text, path.read_text())
        if state and state[0] == 'fail':
            return state
    copied = judged.content_failure(stem, data, register)
    if copied:
        return 'fail', f'same content as judged-fail `{copied[0]}`: {copied[1]}'
    return state


def not_shown(recipe, verdicts=None):
    """The functions a standing `pass` or `weak` judgment withholds from this recipe's credit.

    Empty unless the reviewer's judgment still applies to the recipe as it is (judgment
    returns None); a changed recipe needs re-review and earns nothing anyway.
    """
    verdicts = read_json(READING) if verdicts is None else verdicts
    verdict = verdicts.get(Path(recipe.get('recipe', '')).stem)
    if not verdict or verdict[0] not in judged.LISTED or judgment(recipe, verdicts) is not None:
        return []
    return judged.not_shown(verdict)


def scenario_judgment(recipe, verdicts=None):
    """A testbench scenario's verdict, keyed by its ledger ID (`staged/KEY`): no recipe file,
    so no blob; it holds for the scenario as the testbench defines it."""
    verdicts = read_json(READING) if verdicts is None else verdicts
    return verdicts.get(recipe['id'])


def apply_judgment(recipe, data, verdicts=None, register=None):
    """The measurement with the recipe's standing judgment applied.

    `fail` -> `reading` (no credit); needing re-review or `pending` -> `review` (no
    credit); `pass` or `weak` with a `notShown` list -> `notShown` (those functions earn
    nothing from this recipe); `weak` naming none -> `weak` (the recipe earns nothing, so
    no function keeps credit that only it gave). Movie recipes are looked up by file stem
    (with the blob checks of `judgment`), testbench scenarios by ledger ID.
    """
    verdicts = read_json(READING) if verdicts is None else verdicts
    if 'recipe' in recipe:
        state = judgment(recipe, verdicts, register)
        verdict = verdicts.get(Path(recipe['recipe']).stem) if state is None else None
    else:
        verdict = scenario_judgment(recipe, verdicts)
        state = judgment_state(verdict, None, None, None, None) if verdict and verdict[0] in ('fail', 'pending') else None
    if state:
        return {**data, ('reading' if state[0] == 'fail' else 'review'): state[1]}
    if not verdict or verdict[0] not in judged.LISTED:
        return data
    if names := judged.not_shown(verdict):
        return {**data, 'notShown': names}
    if verdict[0] == 'weak':
        return {**data, 'weak': verdict[1]}
    return data


def link_credit(recipe, data, verdicts=None):
    """A link recipe's measurement in its own class (LINK_PEER, docs/DECISIONS.md row 21).

    The replay itself is unchanged (run.mjs reports `staged-on-both`); only the ledger's kind
    changes. Credit needs a standing `pass` whose `linkCredited` list names the functions that
    met row 21's five conditions; only they earn linked credit (never ordinary or staged).
    Unjudged, `pending` or changed recipes earn nothing (`review`).
    """
    if not recipe.get('link'):
        return data
    data = {**data, 'kind': recipe['link']}
    if data.get('reading') or data.get('review'):
        return data
    verdicts = read_json(READING) if verdicts is None else verdicts
    verdict = verdicts.get(Path(recipe.get('recipe', '')).stem)
    names = judged.link_credited(verdict) if verdict and verdict[0] == 'pass' else []
    if not names:
        return {**data, 'review': 'linked play: no row-21 review names a function (docs/DECISIONS.md row 21)'}
    return {**data, 'linkCredited': names}


def orphaned_judgments(stems, verdicts=None):
    """Judgments (verdict, recipe stem) whose recipe file no longer exists."""
    verdicts = read_json(READING) if verdicts is None else verdicts
    return sorted((value[0], stem) for stem, value in verdicts.items()
                  if not stem.startswith('_') and stem not in stems)


def reading_failure(recipe):
    """The `fail` reason when the judgment applies (see judgment_state), else None."""
    state = judgment(recipe)
    return state[1] if state and state[0] == 'fail' else None


@functools.cache
def control_scripts():
    """The audit and every module it loads (scene_observers.mjs by layout)."""
    return [p for p in module_closure([AUDIT, TOOL / 'projection.mjs', TOOL / 'measure.mjs', TOOL / 'movie_outcome.mjs'])
            if p != OBSERVERS]


# Bump when outcome_controls judges an audit differently (its key holds this).
CONTROL_RULE = 'observer-load-v1'


def observer_outcome(movie):
    """The recipe's outcome is read by an observer (a scene_observers.mjs layout or
    named memory checks) rather than the portcov-v3 projection."""
    outcome = movie.get('outcome') or {}
    return bool(outcome.get('checks')) or bool(outcome.get('observer')) and outcome['observer'] != PROJECTION


def outcome_controls(recipe, data, cache, options, fresh, cached_only=False, layouts=None):
    """Controls on the port for a credited movie (notes/outcome-audit_2026-12-06.md).

    (a) the closing predicate is false at poll 0 and true at the close; (b') the
    load-only control (the recipe's input up to the load poll, then none) must
    not reach it for an `expectedOutcome`, actor or observer outcome, and the
    stage-omitted control must not reach it for any recipe with commands.
    For an observer outcome poll 0 (the title screen) proves nothing, so (a')
    the predicate must also be false at the load poll, the first poll with the
    battery loaded and the field or menu live; a recipe without a load poll
    (play that never leaves the title menus) instead must not reach it with no
    input at all (B0). Results are cached by the replay's cache key and the
    audit script.
    """
    movie = recipe.get('movie', {})
    sources = set(reviewed_sources(data))
    if not strict_interval(data) or not sources or 'recipe' not in recipe:
        return None
    if not ({'expectedOutcome', 'outcome:portcov-v3', 'stageWitness'} & sources or movie.get('outcome')):
        return None  # a targeted observer alone: no closing predicate to evaluate
    observer = observer_outcome(movie)
    wanted = ['B1'] if {'expectedOutcome', 'outcome:portcov-v3'} & sources or observer else []
    if observer:
        wanted.insert(0, 'B0')
    if movie.get('commands'):
        wanted.append('B2')
    # The audit and every module it imports (scene_observers.mjs by the layouts the
    # recipe names); the controls run and the rule applied to them (CONTROL_RULE) too.
    key = content_hash(control_scripts(), cache.name, observer_key(recipe, layouts or observer_layouts()),
                       wanted, CONTROL_RULE)
    path = WORK / 'cache' / f'controls-{key}.json'
    if path.exists() and not fresh:
        return read_json(path)
    if cached_only:
        raise ValueError(f'Missing control cache record for {recipe["id"]}')
    out = WORK / 'runs' / recipe['id'] / 'controls'
    out.mkdir(parents=True, exist_ok=True)
    with (out / 'run.log').open('w') as log:
        try:
            run('node', AUDIT, out, f'--only={",".join(wanted) or "none"}',
                input=json.dumps({**recipe, 'portcov': options}), text=True, stdout=log,
                stderr=subprocess.STDOUT, timeout=4800)
            audit = read_json(out / 'audit.json')
        except (subprocess.SubprocessError, OSError, ValueError) as error:
            lines = [line for line in (out / 'run.log').read_text(errors='replace').splitlines()
                     if line.startswith('Error')] if (out / 'run.log').exists() else []
            cause = lines[-1] if lines else type(error).__name__
            return {'status': 'error', 'reason': f'control run failed: {cause[:120]}'}
    port = audit['port']
    labels = {'B0': 'no-input control (no input at all)', 'B1': 'load-only control (no input after the load)',
              'B2': 'stage-omitted control'}
    # B0 decides for an observer outcome only when there is no load poll to test.
    checks = [n for n in wanted if n != 'B0' or not port.get('load')]
    if port['first']['value']:
        result = {'status': 'failed', 'reason': 'outcome already holds at poll 0'}
    elif observer and port.get('load', {}).get('value'):
        result = {'status': 'failed', 'reason': f'outcome already holds at the load poll {port["load"]["poll"]}'}
    elif not port['close']['value']:
        result = {'status': 'failed', 'reason': f'outcome not met at the close ({port["close"].get("why")})'}
    else:
        result = {'status': 'pass', 'reason': None}
        for name in checks:
            control = audit['controls'].get(name)
            if control and control['close']['value']:
                result = {'status': 'failed', 'reason': f'outcome also holds in the {labels[name]}'}
                break
    result['checked'] = ['a', *(['load'] if observer and port.get('load') else []),
                         *[n for n in checks if n in audit['controls']]]
    atomic_write(path, json.dumps(result).encode())
    return result


def calculate(functions, measurements, block_map, trace_entries):
    by_trace = {entry['trace']: entry for entry in trace_entries}
    entered, replacements = defaultdict(list), defaultdict(list)
    shortest = {'ordinary': {}, 'staged': {}, 'linked': {}, 'projection': {}}
    # Ordinary credit by where the play started: the battery class of every crediting
    # recipe (README "What a bank battery is"), and the power-on continuous playthrough.
    batteries = defaultdict(set)
    continuous = set()
    union = 0
    for name, data in sorted(measurements.items()):
        rom = data.get('rom', {})
        through = rom.get('through', -1)
        # A staged scenario's reviewed outcome can close before its last poll
        # (tools/testbench/staged_outcome.mjs); credit stops at the close.
        if isinstance(rom.get('close'), int):
            through = min(through, rom['close'])
        projected = strict_interval(data)
        credit = projected and uncredited(data) is None
        kind = {'play': 'ordinary', LINK_PEER: 'linked'}.get(data.get('kind'), 'staged')
        shared = set(rom.get('entries', ())) if projected else set()
        # A reviewer's `pass` may list functions whose effect the outcome does not show.
        withheld = set(data.get('notShown', ()))
        # A link recipe credits only the functions its row-21 review names (link_credit).
        linked = set(data.get('linkCredited', ())) if kind == 'linked' else None
        for trace, first in data.get('firstTicks', []):
            entry = by_trace[trace]
            address = entry['rom']
            if not entry['original']:
                replacements[trace].append(name)
            elif address in functions:
                entered[address].append(name)
                if address in shared and first <= through:
                    fn_name = getattr(functions[address], 'name', None) if isinstance(functions, dict) else None
                    earns = credit and not (withheld and fn_name in withheld)
                    if linked is not None:
                        earns = earns and fn_name in linked
                    if earns and kind == 'ordinary':
                        batteries[address].add(data.get('battery'))
                        if name == CONTINUOUS:
                            continuous.add(address)
                    candidate = (through, name)
                    # The ordinary, staged and linked unions are computed independently; linked
                    # play enters neither the agreed set nor the equality-only count.
                    target = shortest[kind] if earns else (None if kind == 'linked' else shortest['projection'])
                    if target is None:
                        continue
                    if address not in target or candidate < target[address]:
                        target[address] = candidate
        if block_map and (hits := data.get('blockHits')):
            union |= int.from_bytes(base64.b64decode(hits), 'little')
    blocks = defaultdict(lambda: [0, 0])
    if block_map:
        for address, start, count in block_map['ranges']:
            if address in entered:
                blocks[address][0] += ((union >> start) & ((1 << count) - 1)).bit_count()
                blocks[address][1] += count
    # Prefer an ordinary witness: a shorter staged one must not hide it.
    witnesses = {**shortest['staged'], **shortest['ordinary']}
    agreed = {address: f'{name}@{through}' for address, (through, name) in witnesses.items()}
    evidence = {'ordinary': set(shortest['ordinary']), 'staged': set(shortest['staged']),
                # Beside the totals (docs/DECISIONS.md row 21): function -> its linked witness.
                'linked': {address: f'{name}@{through}' for address, (through, name) in shortest['linked'].items()},
                # The equality-only rule before 2026-12-06: any strict interval, reviewed or not.
                'projection': set(witnesses) | set(shortest['projection']),
                'batteries': dict(batteries), 'continuous': continuous}
    return entered, agreed, blocks, replacements, evidence


def pct(count, total):
    return f'{100 * count / total:.2f}% ({count:,} / {total:,})' if total else '0.00% (0 / 0)'


def previous_split(revision='HEAD'):
    """C progress counts from a committed ledger: entered, ordinary, staged, linked only."""
    try:
        text = run('git', 'show', f'{revision}:coverage/ledger.tsv', capture_output=True, text=True).stdout
    except subprocess.CalledProcessError:
        return None
    rows = [r for r in csv.DictReader(io.StringIO(text), delimiter='\t') if r['in_progress'] == 'yes']
    kind = Counter(r['rom_agreement_kind'] for r in rows)
    return sum(bool(r['port_recipes']) for r in rows), kind['play'], kind['staged-on-both'], kind[LINK_PEER]


def linked_only(evidence, progress):
    """C progress functions agreed only in linked play (beside the totals, row 21)."""
    return (set(evidence.get('linked', ())) & progress) - evidence['ordinary'] - evidence['staged']


def evidence_table(progress, entered, evidence, previous):
    """The coverage plan's morning table, by evidence kind on the C progress inventory."""
    ordinary = evidence['ordinary'] & progress
    staged = (evidence['staged'] & progress) - ordinary
    linked = linked_only(evidence, progress)
    port = progress & entered.keys()
    rows = [('Strict agreement in ordinary play', len(ordinary)),
            ('Additional strict agreement, staged on both engines', len(staged)),
            ('Agreement in linked play only, scripted peer (beside the totals; DECISIONS row 21)', len(linked)),
            ('Entered on the port only, no strict agreement', len(port - ordinary - staged - linked)),
            ('**Entered on the port, all kinds**', len(port))]
    if previous:
        before_port, before_ordinary, before_staged, before_linked = (*previous, 0)[:4]
        before = [before_ordinary, before_staged, before_linked,
                  before_port - before_ordinary - before_staged - before_linked, before_port]
    lines = ['## Evidence by kind', '',
             'C progress inventory. The first four rows partition the entered functions. A staged witness '
             'later reached by ordinary play moves to the first row. Linked play is its own class: it is '
             'never added to the agreed totals.', '',
             '| Evidence | Unique addresses | Change vs the previous committed ledger |', '|---|---:|---:|']
    for i, (label, count) in enumerate(rows):
        change = f'{100 * (count - before[i]) / len(progress):+.2f} pp' if previous else 'pending'
        lines.append(f'| {label} | {pct(count, len(progress))} | {change} |')
    projection = evidence['projection'] & progress
    lines += ['', f'Equality alone, the rule before reviewed outcomes were required, would credit '
              f'{pct(len(projection), len(progress))}. The difference comes from strict intervals without a '
              'reviewed closing observation or with an implicit battery; see "Uncredited strict intervals".', '']
    batteries = evidence.get('batteries', {})
    bank_only = {a for a in ordinary if batteries.get(a, set()) <= {'bank'}}
    erased = {a for a in ordinary if 'erased' in batteries.get(a, set())}
    continuous = evidence.get('continuous', set()) & ordinary
    lines += ['Ordinary play by where it starts. A bank battery is built, not saved by the game: '
              '`tools/assets/saves.py write_sav` copies the game-state regions of an emulator savestate '
              'taken mid-room into a template save, stamps the script timestamp and sets the "has saved" bit '
              '(tools/portcov/README.md, "What a bank battery is"). Whether play from a built battery is '
              'ordinary play is an open ruling (docs/DONE.md).', '',
              '| Ordinary evidence | Unique addresses |', '|---|---:|',
              f'| Only from bank batteries (built saves) | {pct(len(bank_only), len(progress))} |',
              f'| From an erased battery (power-on) | {pct(len(erased), len(progress))} |',
              f'| From the continuous playthrough (`{CONTINUOUS}`) | {pct(len(continuous), len(progress))} |', '']
    return lines


def distance_block(functions, entered, evidence, frontier_tsv):
    """Distance to done: the C progress inventory partitioned by evidence and frontier class."""
    progress = {addr for addr, f in functions.items() if f.progress}
    with frontier_tsv.open(newline='') as f:
        classes = {int(row['address'], 16): row['class'] for row in csv.DictReader(f, delimiter='\t')}
    ordinary = evidence['ordinary'] & progress
    staged = (evidence['staged'] & progress) - ordinary
    linked = linked_only(evidence, progress)
    # A port-only entry of a function proven dead in the ROM (dead_code.py) has a frontier row
    # with class "never called"; it counts there, not as awaiting agreement.
    dead = {addr for addr in (progress & entered.keys()) - ordinary - staged - linked
            if classes.get(addr) == 'never called'}
    port = (progress & entered.keys()) - ordinary - staged - linked - dead
    missing = Counter(classes.get(addr, 'no frontier row') for addr in (progress - entered.keys()) | dead)
    rows = [('Agreed in ordinary play', len(ordinary)),
            ('Agreed, staged on both engines only', len(staged)),
            ('Agreed in linked play only, scripted peer (not agreed for done; DECISIONS row 21)', len(linked)),
            ('Entered on the port, no agreement yet', len(port)),
            *((f'Not entered: {name}' if name != 'never called' else
               'Never called in the ROM' + (f' ({len(dead)} entered on the port only)' if dead else ''), count)
              for name, count in missing.most_common())]
    total = len(progress)
    lines = ['## Distance to done', '',
             f'The C progress inventory is a fixed total of {total:,} functions. Each is in exactly one row. '
             f'Done means every function agreed; {total - len(ordinary) - len(staged):,} '
             f'({100 * (total - len(ordinary) - len(staged)) / total:.2f}%) are not agreed yet, '
             f'{total - len(progress & entered.keys()):,} of them never entered on the port. '
             'Frontier classes are from [FRONTIER.md](FRONTIER.md).', '',
             '| Status | Functions | Share |', '|---|---:|---:|']
    lines += [f'| {label} | {count:,} | {100 * count / total:.2f}% |' for label, count in rows]
    lines += [f'| **Total** | {sum(count for _, count in rows):,} | 100.00% |', '']
    # One-console reachable agreed, two readings side by side (tools/done.py reports the first).
    from frontier import needs_peer
    agreed = len(ordinary) + len(staged)
    reachable = total - missing['never called']
    peer_class = {addr for addr in progress - ordinary - staged
                  if classes.get(addr) != 'never called' and needs_peer(functions[addr])}
    lines += ['| One-console reachable, agreed | Agreed / (inventory - never called - set aside) |', '|---|---:|',
              f'| Set aside: needs a peer, not entered (tools/done.py) | '
              f'{pct(agreed, reachable - missing["needs a peer or hardware"])} |',
              f'| Set aside: every unagreed function of the peer class, entered or not | '
              f'{pct(agreed, reachable - len(peer_class))} |', '',
              'The first reading sets a peer-class function aside only until a link recipe enters it, so it falls '
              'when link recipes run although no function loses credit; the second keeps the class fixed '
              '(`frontier.needs_peer`).', '']
    return lines


# Solar_InitTimer, Solar_ShutdownTimer, Solar_Enable, Solar_Disable: they set up timer 3 and its
# interrupt. Under a schedule the port's own timer-3 interrupt is not taken, so a port error
# there is invisible to every scheduled replay (notes/audit-solar_2026-12-07.md, B5).
TIMER_SETUP = (0x08243C10, 0x08243CDC, 0x08243E10, 0x08243E30)
MOVIE_SETS = {'auto', 'checkpoint', 'bank'}


def schedule_block(functions, measurements, agreed, trace_entries, scheduled):
    """What agreement means under a solar schedule, and what no schedule covers."""
    name_of = lambda a: getattr(functions.get(a), 'name', None) or f'{a:08X}'
    credited = [name for name, data in measurements.items() if strict_interval(data) and uncredited(data) is None]
    # Movies can carry a schedule; testbench scenarios (actor/, staged/, menu/, example/) cannot.
    unscheduled = sorted(name for name in credited if name not in scheduled and name.split('/', 1)[0] in MOVIE_SETS)
    scenarios = [name for name in credited if name.split('/', 1)[0] not in MOVIE_SETS]
    lines = ['## What agreement means under a solar schedule', '',
             'A replay with a schedule (movie `solarIrqs`) runs the solar interrupt handler where the ROM '
             'ran it, and no port timer-3 interrupt. Its agreement means: given the ROM\'s interrupt timing, '
             'the port agrees with the ROM on what the `portcov-v3` projection shows. The projection holds no '
             'solar sensor state (GPIO shadow, phase, counter, measuring flag, result); that is compared only '
             'when `tools/portcov/solar_irqs.mjs record` writes a schedule.', '',
             'Not exercised by scheduled replays (the port\'s own timer-3 interrupt and its setup): ' +
             ', '.join(f'`{name_of(a)}` (witness: {agreed.get(a, "none")}'
                       f'{"" if not agreed.get(a) or agreed[a].rsplit("@", 1)[0] in scheduled else ", unscheduled"})'
                       for a in TIMER_SETUP) + '. A port error in their interrupt or timer setup shows only in a '
             'replay without a schedule.', '',
             f'{len(unscheduled)} credited movie replays carry no schedule and run on the port\'s own timer '
             'interrupts' + (': ' + ', '.join(f'`{name}`' for name in unscheduled) if unscheduled else '') + '. '
             f'The {len(scenarios)} credited testbench scenarios never carry one.']
    if unscheduled:
        kept = {name: data for name, data in measurements.items() if name not in unscheduled}
        _, without, *_ = calculate(functions, kept, None, trace_entries)
        only = sorted(set(agreed) - set(without), key=name_of)
        lines.append(f'{len(only)} functions are agreed only through them: ' +
                     (', '.join(f'`{name_of(a)}`' for a in only) or 'none') + '.')
    return lines + ['']


def review_block(functions, measurements, agreed, trace_entries, orphans=None):
    """Reviewed judgments: `fail` applied, needing re-review (with the credit they hold back), orphaned."""
    applied = sorted(name for name, data in measurements.items() if data.get('reading'))
    pending = sorted(name for name, data in measurements.items() if data.get('review'))
    lines = ['', '## Reviewed judgments', '',
             f'{len(applied)} recipes carry a reviewer\'s `fail` reading (tools/portcov/tests/outcome_audit_c.json) '
             'and earn no credit. A judgment (`pass`, `weak` or `fail`) names the recipe blob it read; it carries over a change only in '
             'recorded timing (`' + '`, `'.join(TIMING_FIELDS) + '`), checked by the tool. Any other change '
             'makes the recipe "needs re-review": it earns no credit until a reviewer records a judgment for '
             f'the new blob. {len(pending)} recipes need re-review' + (':' if pending else '.')]
    if pending:
        released = {name: {k: v for k, v in data.items() if k != 'review'} for name, data in measurements.items()}
        _, would, *_ = calculate(functions, released, None, trace_entries)
        lost = set(would) - set(agreed)
        held = defaultdict(list)
        for address in lost:
            held[would[address].rsplit('@', 1)[0]].append(address)
        name_of = lambda a: getattr(functions[a], 'name', None) or f'{a:08X}'
        for name in pending:
            mine = sorted(held.get(name, ()), key=name_of)
            lines.append(f'- `{name}`: {measurements[name]["review"]} Credit held back from {len(mine)} functions'
                         + (': ' + ', '.join(f'`{name_of(a)}`' for a in mine) if mine else '') + '.')
        lines.append(f'In all {len(lost)} functions lose credit until these are read again (each listed under '
                     'its shortest would-be witness).')
    if orphans:
        lines += ['', f'{len(orphans)} judgments name recipes that no longer exist (orphaned): ' +
                  ', '.join(f'`{stem}` ({verdict})' for verdict, stem in orphans) + '.']
    return lines + ['']


def stall_flags(path=None):
    """{recipe ID: {function names}} the stub test showed only by a stall or a desync
    (moved timing or another scene): credited but flagged (docs/DECISIONS.md row 11)."""
    path = STALL_FLAGS if path is None else path
    flags = defaultdict(set)
    if path.exists():
        with path.open(newline='') as stream:
            for row in csv.DictReader(stream, delimiter='\t'):
                flags[row['recipe']].add(row['function'])
    return dict(flags)


def stall_credited(functions, measurements, agreed, trace_entries, flags):
    """The credited addresses that lose credit if every flagged pair is withheld:
    those shown only by a stall or a desync."""
    if not flags:
        return set()
    strict = {name: ({**data, 'notShown': sorted(set(data.get('notShown', ())) | flags[name])}
                     if name in flags else data) for name, data in measurements.items()}
    _, would, *_ = calculate(functions, strict, None, trace_entries)
    return set(agreed) - set(would)


def write_reports(out, functions, measurements, entered, agreed, blocks, blocks_enabled,
                  trace_entries, replacements, evidence=None, previous=None, orphans=None):
    stream = io.StringIO(newline='')
    rows = csv.writer(stream, delimiter='\t', lineterminator='\n')
    rows.writerow(['address', 'function', 'category', 'unit', 'port_recipes',
                   'rom_agreement_through_tick', 'blocks_run', 'blocks_total', 'under_half_blocks',
                   'in_function_symbols', 'in_progress', 'evidence_kinds', 'rom_agreement_kind'])
    linked = (evidence or {}).get('linked', {})
    for address, fn in functions.items():
        observed, total = blocks.get(address, ('', ''))
        witness = agreed.get(address, '')
        kinds = {measurements[r].get('kind', 'port-only') for r in entered.get(address, ())}
        # A function agreed only in linked play keeps an empty agreement witness (it is not
        # agreed; docs/DECISIONS.md row 21) and its class in the last column.
        kind = measurements[witness.rsplit('@', 1)[0]]['kind'] if witness else (LINK_PEER if address in linked else 'none')
        rows.writerow([f'{address:08X}', fn.name, fn.category, fn.unit, ','.join(entered.get(address, ())),
                       witness, observed, total,
                       ('yes' if observed * 2 < total else 'no') if total else '',
                       'yes' if fn.symbol else 'no', 'yes' if fn.progress else 'no',
                       ','.join(sorted(kinds)), kind])
    atomic_write(out / 'ledger.tsv', stream.getvalue().encode())
    stream = io.StringIO(newline='')
    rows = csv.writer(stream, delimiter='\t', lineterminator='\n')
    rows.writerow(['trace_id', 'rom_address', 'body_kind', 'source', 'symbol', 'replacement_recipes'])
    rows.writerows([f'{e["trace"]:08X}', f'{e["rom"]:08X}', 'original' if e['original'] else 'replacement',
                    e['source'], e['symbol'], ','.join(replacements.get(e['trace'], ())) or 'none']
                   for e in trace_entries)
    atomic_write(out / 'trace.tsv', stream.getvalue().encode())
    symbols = {addr for addr, f in functions.items() if f.symbol}
    progress = {addr for addr, f in functions.items() if f.progress}
    low = sum(hit * 2 < count for hit, count in blocks.values())
    lines = ['# Source port coverage', '', 'Tags: #port #coverage #tooling', '',
             f'- **Entered on the port:** {pct(len(symbols & entered.keys()), len(symbols))} of the function symbol inventory.',
             f'- **Entered with ROM agreement:** {pct(len(symbols & agreed.keys()), len(symbols))} of the function symbol inventory.',
             '', f'The C progress inventory is {pct(len(progress & entered.keys()), len(progress))} entered and '
             f'{pct(len(progress & agreed.keys()), len(progress))} entered with agreement. '
             f'The ledger includes all {len(functions):,} unique addresses from the two inventories.',
             '', f'{len(replacements):,} shim or replacement trace IDs ran. Their evidence is listed in '
             '[trace.tsv](trace.tsv).',
             '', 'Strict agreement requires a completed `portcov-v3` interval, equality at every input poll, '
             'a reviewed closing observation that both engines satisfy at the final poll (a movie `outcome`, '
             'a bank `expectedOutcome`, a `stageWitness` with its command-omitted control, or a targeted '
             '`*V1` observer), a battery both engines load from the same bytes, '
             'and entry of the original body on each executor before the closing observation. '
             'The ledger retains the shortest passing witness per function, measured in input polls, '
             'preferring ordinary play.', '']
    if evidence is not None:
        lines += evidence_table(progress, entered, evidence, previous)
    flagged = stall_credited(functions, measurements, agreed, trace_entries, stall_flags())
    lines += [f'**Shown only by stall or desync:** {len(flagged & progress):,} credited functions of the C progress '
              f'inventory are credited only through a pair the stub test showed by a stall or a desync '
              f'({STALL_FLAGS}; docs/DECISIONS.md row 11: counted, flagged).', '']
    lines += ['| Inventory | Baseline entered | Strict entered | Baseline with agreement | Strict with agreement |',
              '|---|---:|---:|---:|---:|']
    for (label, old_total, old_port, old_agreed), addresses in zip(BASELINE, (symbols, progress)):
        lines.append(f'| {label} | {pct(old_port, old_total)} | {pct(len(addresses & entered.keys()), len(addresses))} | '
                     f'{pct(old_agreed, old_total)} | {pct(len(addresses & agreed.keys()), len(addresses))} |')
    lines.append('')
    if blocks_enabled:
        lines += [f'**Under half their blocks run:** {low:,} entered functions. '
                  'This counts pre-optimization LLVM IR blocks across the whole port run union.', '']
    lines += ['| Category | Functions | Entered | With ROM agreement |',
              '|---|---:|---:|---:|']
    for category in dict.fromkeys(f.category for f in functions.values()):
        addresses = {a for a, fn in functions.items() if fn.category == category}
        lines.append(f'| {category} | {len(addresses):,} | {pct(len(addresses & entered.keys()), len(addresses))} | '
                     f'{pct(len(addresses & agreed.keys()), len(addresses))} |')
    corpus = [
        ('Testbench', {'actor', 'menu', 'example'}),
        ('Also checkpoint and bank movies', {'checkpoint', 'bank'}),
        ('Also archived Autopilot', {'auto'}),
    ]
    port_union, rom_union = set(), set()
    lines += ['', '## Coverage by recipe set', '',
              'Counts are cumulative on the C progress inventory.', '',
              '| Recipe set | Entered | Gain | With ROM agreement | Gain |',
              '|---|---:|---:|---:|---:|']
    for label, kinds in corpus:
        selected = {key: value for key, value in measurements.items() if key.split('/', 1)[0] in kinds}
        if not selected:
            continue
        port, rom, *_ = calculate(functions, selected, None, trace_entries)
        port_gain, rom_gain = len((port.keys() & progress) - port_union), len((rom.keys() & progress) - rom_union)
        port_union.update(port.keys() & progress)
        rom_union.update(rom.keys() & progress)
        lines.append(f'| {label} | {pct(len(port_union), len(progress))} | +{100 * port_gain / len(progress):.2f} pp | '
                     f'{pct(len(rom_union), len(progress))} | +{100 * rom_gain / len(progress):.2f} pp |')
    statuses = Counter(data.get('rom', {}).get('status', 'unavailable') for data in measurements.values())
    lines += ['', f'{len(measurements)} replays. ROM evidence: ' +
              ', '.join(f'{n} {status}' for status, n in sorted(statuses.items())) + '.', '']
    # Recorded hardware timing (tools/portcov/vblanks.mjs): named so a reader can weigh it.
    lagged = sorted((name, data['rom']['vblanks']) for name, data in measurements.items()
                    if data.get('rom', {}).get('vblanks'))
    lines += [f'{len(lagged)} replays use the ROM\'s recorded lag VBlanks (movie `vblanks`): ' +
              (', '.join(f'`{name}` ({v["pairs"]} pairs, {v["extra"]} extra frames)' for name, v in lagged) or 'none') + '.', '']
    solar = sorted((name, data['rom']['solarIrqs']) for name, data in measurements.items()
                   if data.get('rom', {}).get('solarIrqs'))
    # Every movie recipe should carry one (notes/port-differences-8_2026-12-07.md section 1): the
    # ROM-matched replays that do not run on the port's own timer interrupts instead.
    scheduled = {name for name, _ in solar}
    bare = sorted(name for name, data in measurements.items()
                  if name not in scheduled and data.get('rom', {}).get('status') == 'match')
    bare_auto = [name for name in bare if name.startswith('auto/')]
    bare_kinds = Counter(name.split('/', 1)[0] for name in bare if not name.startswith('auto/'))
    lines += [f'{len(solar)} replays use the ROM\'s recorded solar timer interrupts (movie `solarIrqs`, '
              'tools/portcov/solar_irqs.mjs): ' +
              f'{sum(v["syncs"] for _, v in solar)} syncs, {sum(v["driven"] for _, v in solar)} handler calls in all. '
              f'{len(bare)} replays with a ROM match run on the port\'s own timer interrupts instead: ' +
              (', '.join([*(f'`{name}`' for name in bare_auto),
                          *(f'{n} {kind}' for kind, n in sorted(bare_kinds.items()))]) or 'none') + '.', '']
    lines += schedule_block(functions, measurements, agreed, trace_entries, scheduled)
    for name, data in sorted(measurements.items()):
        rom = data.get('rom', {})
        if changes := rom.get('changes'):
            details = ', '.join(f'{field} (port `{values["port"]}`, expected `{values.get("rom", values.get("expected"))}`)'
                                for field, values in changes.items())
            lines.append(f'- `{name}` first differs at tick {rom["tick"]}, port frame {rom["frame"]}, in {details}.')
        elif rom.get('status') == 'outcome-failed':
            lines.append(f'- `{name}` outcome failed on {rom["engine"]} at poll {rom["tick"]}. '
                         f'`{rom["field"]}` was `{rom["observed"]}`, expected `{rom["expected"]}`.')
    reasons = Counter(uncredited(data) for data in measurements.values() if strict_interval(data))
    lines += ['', '## Uncredited strict intervals', '',
              f'{reasons.pop(None, 0)} strict intervals earn credit. Others that agree at every poll earn none: ' +
              (', '.join(f'{n} {reason}' for reason, n in sorted(reasons.items())) or 'none') + '.']
    lines += review_block(functions, measurements, agreed, trace_entries, orphans)
    for name, data in sorted(measurements.items()):
        if (targeted := data.get('conformance')) and targeted['status'] != 'pass':
            lines.append(f'- `{name}` targeted outcome `{targeted["observer"]}` {targeted["status"]}: '
                         f'{targeted.get("reason", "")}')
    lines += ['', '| Recipe | Evidence | Port result | Trace IDs | ROM result | Agrees through tick | Credit |',
              '|---|---|---|---:|---|---:|---|']
    for name, data in sorted(measurements.items()):
        rom = data.get('rom', {})
        through = rom.get('through', -1)
        credit = ('yes: ' + ', '.join(reviewed_sources(data))) if strict_interval(data) and not uncredited(data) \
            else (uncredited(data) if strict_interval(data) else '—')
        lines.append(f"| `{name}` | {data.get('kind', 'port-only')} | {data['status']} | {len(data.get('firstTicks', []))} | "
                     f"{rom.get('status', 'unavailable')} | {through if through >= 0 else '—'} | {credit} |")
    atomic_write(out / 'SUMMARY.md', ('\n'.join([*lines, ''])).encode())
    return len(symbols & entered.keys()), len(symbols & agreed.keys())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('-j', '--jobs', type=int, default=4)
    parser.add_argument('--entry-only', action='store_true', help='skip the optional block-instrumented build')
    parser.add_argument('--fresh', action='store_true', help='rerun regardless of the recipe cache')
    parser.add_argument('--cached-only', action='store_true', help='read the existing cache without starting replays')
    parser.add_argument('--plan', action='store_true', help='count cached and pending replays, run nothing')
    parser.add_argument('--explain', metavar='ID',
                        help='print every input of this recipe\'s replay key with its digest (as JSON), run nothing; '
                             'compare two checkouts\' output to find why a copied cache misses')
    parser.add_argument('--only', metavar='REGEX', help='diagnostic subset, written under build/portcov/partial')
    parser.add_argument('--through-tick', type=int, metavar='TICK',
                        help='with --only, stop archived movies after this zero-based recorded poll')
    parser.add_argument('--out', type=Path, default=Path('coverage'))
    parser.add_argument('--digest', type=Path, metavar='JSON',
                        help='also write every recipe result (no timings) here, to compare rebuilds')
    parser.add_argument('--compare', default='HEAD', metavar='REV',
                        help='committed ledger for the signed change in the evidence table')
    args = parser.parse_args()
    if not args.jobs > 0:
        parser.error('--jobs must be positive')
    if args.fresh and args.cached_only:
        parser.error('--fresh and --cached-only are mutually exclusive')
    if args.through_tick is not None and (args.through_tick < 0 or not args.only):
        parser.error('--through-tick requires a nonnegative tick and --only')
    if STOP.exists():
        return 0
    node = shutil.which('node')
    if not node:
        parser.error('node is required to run the source port')
    if not args.only and not all(Path(name).is_file() for name in ('gen/code.s', 'gen/pointers.txt')):
        parser.error('the frontier needs the matching disassembly from make disasm')
    start = time.monotonic()
    funcs = inventory()
    bank = load_bank()
    all_recipes = list(recipes(bank))
    # A judgment that disappears, changes or names a missing recipe without being
    # recorded in the register stops the rebuild (tools/portcov/judged.py).
    verdicts, register = read_json(READING), read_json(judged.REGISTER)
    if errors := judged.register_errors(verdicts, register,
                                        {Path(r['recipe']).stem if 'recipe' in r else r['id'] for r, _ in all_recipes},
                                        {f.name for f in funcs.values()}):
        parser.error('judgment register mismatch:\n  ' + '\n  '.join(errors))
    if args.only:
        all_recipes = [(r, d) for r, d in all_recipes if re.search(args.only, r['id'])]
        if not all_recipes:
            parser.error('--only matched no recipes')
    if args.through_tick is not None:
        try:
            all_recipes = [(movie_prefix(r, args.through_tick), d) for r, d in all_recipes]
        except ValueError as error:
            parser.error(str(error))
    try:
        wasm, trace = ensure_build(not args.entry_only, args.jobs, args.cached_only or args.plan)
        check_types(all_recipes)
    except ValueError as error:
        parser.error(str(error))
    manifest = read_json(trace)
    if manifest['wasm_sha256'] != hashlib.sha256(wasm.read_bytes()).hexdigest():
        raise ValueError('Trace provenance does not describe the selected wasm')
    trace_entries = manifest['entries']
    block_map = None if args.entry_only else GAME / 'blocks.json'
    addresses = WORK / 'functions.json'
    atomic_write(addresses, json.dumps([entry['trace'] for entry in trace_entries]).encode())
    options = {'wasm': str(wasm), 'functions': str(addresses), 'trace': str(trace),
               'blocks': str(block_map) if block_map else None}
    os.environ['BOKTAI3_HARNESS'] = str(HARNESS.resolve())
    # ROM runs are reused across port rebuilds when their inputs are identical
    # (romcache.mjs). The fingerprint covers the ROM, harness and mGBA library.
    os.environ['PORTCOV_ROM_CACHE'] = str((WORK / 'romcache').resolve())
    libraries = mgba_libraries()
    os.environ['PORTCOV_ROM_FINGERPRINT'] = content_hash([Path('baserom.gba'), HARNESS, *libraries])
    os.environ['PORTCOV_ROM_CACHE_READ'] = '0' if args.fresh else '1'
    os.environ['PORTCOV_ROM_TIMES'] = str((WORK / 'romtimes.log').resolve())
    # Traced ROM runs record branch targets at full speed instead of stepping
    # every instruction (harness h_setActiveRegion). Function entries are what
    # the ledger reads from the execution map; romcache.mjs keys on the mode.
    # BOKTAI3_EXEC_BRANCHES=0 steps every traced instruction as before.
    branches = os.environ.get('BOKTAI3_EXEC_BRANCHES', '1') != '0'
    os.environ.pop('BOKTAI3_EXEC_BRANCHES', None)
    if branches:
        os.environ['BOKTAI3_EXEC_BRANCHES'] = '1'
    dependencies = replay_dependencies(wasm, addresses, block_map)
    # Two prepared files carry bytes that differ between checkouts of the same
    # sources; they enter the key without them (stable_digest).
    environment = (os.environ.get('NODE_OPTIONS'), os.environ.get('NODE_PATH'),
                   *(['exec-branches'] if branches else []),
                   outside_digests([Path(node).resolve(), *libraries]),
                   stable_digest(Path('build/port/agent/types.json'), TYPES_UNSTABLE),
                   stable_digest(trace, TRACE_UNSTABLE))
    # scene_observers.mjs enters each key through the layouts its recipe names.
    layouts = observer_layouts()
    runtime = content_hash(dependencies, *environment)
    port_files = {wasm, addresses, block_map}
    reuse = Reuse(manifest, read_json(block_map) if block_map else None)
    portless = content_hash([p for p in dependencies if p not in port_files], *environment[:-1], bool(block_map))
    measurements = {}
    cached = 0
    reused = 0
    replay_start = time.monotonic()

    def replay(cache, group):
        nonlocal reused
        if STOP.exists():
            return group, None, False
        recipe = group[0]
        key = reuse_keys[cache]
        record = None if args.fresh or args.cached_only else reuse.find(key, cache)
        if record:
            data, cache_hit = record
            reused += len(group)
        else:
            data, cache_hit = measure(recipe, cache, options, args.fresh, args.cached_only)
        data['battery'] = recipe.get('battery')
        if recipe['kind'] == 'movie' and 'recipe' in recipe:
            if record and 'conformance' in data:
                pass
            elif targeted := conform(recipe, data, cache, options, args.fresh, args.cached_only):
                data['conformance'] = targeted
            if not (record and 'controls' in data):
                if checked := outcome_controls(recipe, data, cache, options, args.fresh, args.cached_only, layouts):
                    data['controls'] = checked
        if not record:
            reuse.store(key, data)
        return group, data, cache_hit or bool(record)

    # Start independent movies with the longest first to overlap ROM and port work.
    all_recipes.sort(key=lambda item: -sum(n for _, n in item[0].get('movie', {}).get('keyRuns', [])))
    groups = {}
    reuse_keys = {}
    for recipe, paths in all_recipes:
        cache = cache_path(recipe, paths, runtime, layouts)
        groups.setdefault(cache, []).append(recipe)
        reuse_keys[cache] = cache_path(recipe, paths, portless, layouts).name.split('.')[0]
    if args.explain:
        matches = [(r, d) for r, d in all_recipes if r['id'] == args.explain]
        if not matches:
            parser.error(f'--explain: no recipe {args.explain}')
        print(json.dumps(explain_key(matches[0][0], matches[0][1], dependencies, environment, layouts),
                         indent=1, sort_keys=True))
        return 0
    if args.plan:
        stored = sum(cache.exists() for cache in groups)
        kept = sum(not cache.exists() and reuse.path(reuse_keys[cache]).exists() for cache in groups)
        print(f'{len(all_recipes)} recipes in {len(groups)} replays: {stored} in the cache, '
              f'{kept} with a reuse record (used if the code they ran is unchanged), '
              f'{len(groups) - stored - kept} to replay')
        return 0
    try:
        with ThreadPoolExecutor(args.jobs) as workers:
            for future in as_completed([workers.submit(replay, key, group) for key, group in groups.items()]):
                group, data, seen = future.result()
                if data is None:
                    continue
                for recipe in group:
                    measurements[recipe['id']] = link_credit(recipe, apply_judgment(recipe, data, verdicts, register),
                                                             verdicts)
                cached += len(group) if seen else len(group) - 1
                if not seen:
                    ids = ', '.join(recipe['id'] for recipe in group)
                    print(f"{ids} {data['status']}, ROM {data.get('rom', {}).get('status', 'unavailable')}, "
                          f"{len(data.get('firstTicks', []))} entries", flush=True)
    except ValueError as error:
        if args.cached_only:
            parser.error(str(error))
        raise
    if len(measurements) != len(all_recipes) or STOP.exists():
        print(f'Stopped after {len(measurements)} / {len(all_recipes)} recipes. Completed cache entries remain.')
        return 0
    if args.digest:
        # Per-recipe results, to compare two rebuilds (ignore `elapsed`).
        atomic_write(args.digest, json.dumps({name: {
            'elapsed': data.get('elapsed'), 'status': data['status'], 'kind': data.get('kind'), 'polls': data.get('polls'),
            'firstTicks': data.get('firstTicks'), 'blockHits': data.get('blockHits'),
            'rom': data.get('rom'), 'conformance': data.get('conformance'), 'controls': data.get('controls'), 'reading': data.get('reading'),
            'review': data.get('review')}
            for name, data in sorted(measurements.items())}, sort_keys=True).encode())
    entered, agreed, blocks, replacements, evidence = calculate(
        funcs, measurements, read_json(block_map) if block_map else None, trace_entries)
    out = WORK / 'partial' if args.only else args.out
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out.parent) as folder:
        staging = Path(folder)
        counts = write_reports(staging, funcs, measurements, entered, agreed, blocks, bool(block_map),
                               trace_entries, replacements, evidence,
                               None if args.only else previous_split(args.compare),
                               None if args.only else orphaned_judgments(
                                   {Path(r['recipe']).stem for r, _ in all_recipes if 'recipe' in r}))
        if not args.only:
            from frontier import write_frontier
            original_bodies = {entry['rom'] for entry in trace_entries if entry['original']}
            write_frontier(staging, funcs, measurements, entered, agreed, bank,
                           [recipe for recipe, _ in all_recipes], original_bodies)
            summary = (staging / 'SUMMARY.md').read_text().split('\n')
            at = summary.index('| Inventory | Baseline entered | Strict entered | Baseline with agreement | Strict with agreement |')
            summary[at:at] = distance_block(funcs, entered, evidence, staging / 'frontier.tsv')
            atomic_write(staging / 'SUMMARY.md', '\n'.join(summary).encode())
        out.mkdir(parents=True, exist_ok=True)
        for report in staging.iterdir():
            report.replace(out / report.name)
    print(f'{len(measurements)} recipes, {cached} cached ({reused} reused across a port change). {counts[0]:,} symbol functions entered, '
          f'{counts[1]:,} with ROM agreement. Replay {time.monotonic() - replay_start:.1f}s, '
          f'total {time.monotonic() - start:.1f}s.')
    return int(any(data.get('rom', {}).get('status') == 'error' for data in measurements.values()))


if __name__ == '__main__':
    os.chdir(ROOT)
    WORK.mkdir(parents=True, exist_ok=True)
    with (WORK / 'rebuild.lock').open('a') as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            sys.exit('A coverage rebuild is already running in this worktree')
        sys.exit(main())
