#!/usr/bin/env python3
"""Mutation test for port coverage credit: does a recipe show a function?

The ledger credits a function when a recipe enters it and the recipe's sampled
outcome agrees on both engines. Reviewers ask whether replacing the function with a
stub would change a sampled value. This tool measures that: it replays the recipe on
the port with the one function stubbed and compares everything the ledger compares
with the ROM (the portcov-v3 projection at every input poll, the reviewed outcome,
stage-witness series and the staged task's samples) against the unstubbed run.

Stub: the stub build (port/build_game.py --stub, build/port/game-stub/) wraps every
hooked game function in a run-time switch (port/game/stub.c). One build serves every
function; a stub costs one replay, no rebuild. Variants: mode 1 returns at once with
zero (or nothing for void); mode 2, for non-void functions, returns the first argument
when its type is the return type, else 1.

Verdicts per (recipe, function):
  shown        some variant changed a compared sample (a projection poll, the outcome,
               a witness series), including changes before a stall;
  stall        the run stopped completing (fault, fewer polls, timeout) with no earlier
               change: the function matters for progress, its effect is not sampled
               (counted as shown-by-stall);
  not-shown    no variant changed anything;
  not-entered  the stub never ran (the stub build did not reach the function);
  error        the unstubbed baseline itself did not complete.

Usage:
  build/venv/bin/python port/build_game.py --stub -j4     # once (about the cost of a port build)
  python3 tools/portcov/stubtest.py pair RECIPE FUNCTION   # one pair, JSON on stdout
  python3 tools/portcov/stubtest.py run [-j4] [--limit N]  # every sole pair, reviewers' first,
                                                           # into notes/stubtest/results.tsv
  python3 tools/portcov/stubtest.py pairs                  # list the pairs only
"""
import argparse
from concurrent.futures import ThreadPoolExecutor, as_completed
import csv
import functools
import io
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import threading
import time

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / 'tools/portcov'
STUB_GAME = ROOT / 'build/port/game-stub'
STUB_WASM = STUB_GAME / 'game.wasm'
STUB_TRACE = STUB_GAME / 'trace.json'
WORK = ROOT / 'build/portcov/stubtest'
RESULTS = ROOT / 'notes/stubtest/results.tsv'
FIELDS = ['recipe', 'function', 'verdict', 'changed', 'zero', 'first_arg', 'hits', 'reviewer', 'source']
REVIEW_BRANCHES = {
    'origin/claude/wk-audit7-0': 'notes/audit7/audit7-0.json',
    'origin/claude/wk-audit7-1': 'notes/audit7/audit7-1.json',
    'origin/claude/wk-audit7-2': 'notes/audit7/audit7-2.json',
    'origin/claude/wk-rereview7': 'tools/portcov/tests/outcome_audit_c.json',
}
RANK = {'shown': 4, 'stall': 3, 'not-shown': 2, 'not-entered': 1, 'error': 0}


# ---------------------------------------------------------------- comparison

def compare(base, run):
    """Verdict of one stubbed run against the unstubbed baseline (stubtest.mjs output)."""
    changed = []
    projection_a, projection_b = base.get('projection') or [], run.get('projection') or []
    for poll, (a, b) in enumerate(zip(projection_a, projection_b)):
        if a != b:
            changed.append(f'projection@{poll}')
            break
    outcome_a, outcome_b = base.get('outcome') or {}, run.get('outcome') or {}
    if outcome_a.get('status') != outcome_b.get('status'):
        field = outcome_b.get('field') or outcome_a.get('field') or outcome_b.get('status')
        tick = outcome_b.get('tick', outcome_a.get('tick'))
        changed.append(f'outcome:{field}@{tick}')
    polls = set(base.get('outcomePolls') or [])
    for poll in sorted(polls):
        if poll < min(len(projection_a), len(projection_b)) and projection_a[poll] != projection_b[poll]:
            changed.append(f'outcome-poll@{poll}')
            break
    for key, value in (base.get('review') or {}).items():
        if (run.get('review') or {}).get(key) != value:
            changed.append(f'review:{key}')
    stop_changed = (bool(run.get('complete')) != bool(base.get('complete')) or run.get('polls') != base.get('polls')
                    or run.get('frames') != base.get('frames'))
    if not run.get('complete') and len(projection_b) < len(projection_a):
        # A shorter run misses its later samples; only differences before the stop count.
        changed = [c for c in changed if c.startswith(('projection@', 'outcome-poll@'))]
    if not run.get('hits'):
        verdict = 'not-entered'  # the replay is deterministic: an unrun stub changes nothing
    elif changed:
        verdict = 'shown'
    elif stop_changed:
        verdict = 'stall'
    else:
        verdict = 'not-shown'
    return {'verdict': verdict, 'changed': changed, 'stopChanged': stop_changed,
            'hits': run.get('hits', 0), 'polls': run.get('polls'), 'fault': run.get('fault')}


def combine(verdicts):
    return max(verdicts, key=lambda v: RANK[v])


# ---------------------------------------------------------------- pairs

def sole_pairs(ledger_text, credited):
    """(recipe, function) for ledger rows with a ROM-agreement witness whose port
    recipes contain exactly one credited recipe (the audit 7 approximation)."""
    pairs = []
    for row in csv.DictReader(io.StringIO(ledger_text), delimiter='\t'):
        if row.get('rom_agreement_kind', 'none') == 'none':
            continue
        mine = [r for r in row['port_recipes'].split(',') if r in credited]
        if len(mine) == 1:
            pairs.append((mine[0], row['function']))
    return sorted(pairs)


def credited_recipes(summary_text):
    """Recipes of the per-recipe table whose credit column reads `yes: ...`."""
    return set(re.findall(r'^\| `([^`]+)` \|[^\n]*\| yes:', summary_text, re.M))


def resolve(key, known):
    for candidate in (key, f'auto/{key}', f'staged/{key}', f'actor/{key}', f'menu/{key}'):
        if candidate in known:
            return candidate
    return None


def git_show(rev, path):
    result = subprocess.run(['git', 'show', f'{rev}:{path}'], cwd=ROOT, capture_output=True, text=True)
    return result.stdout if result.returncode == 0 else None


def reviewer_calls():
    """{(recipe key, function): (call, source)} from the reviewers' JSON: 'withheld' for
    a notShown function. Keys are as the reviewers wrote them (resolved later)."""
    calls = {}
    for rev, path in REVIEW_BRANCHES.items():
        text = git_show(rev, path)
        if text is None:
            continue
        for key, value in json.loads(text).items():
            if key.startswith('_'):
                continue
            not_shown = []
            if isinstance(value, dict):
                not_shown = value.get('notShown') or []
            elif isinstance(value, list):
                for part in value:
                    if isinstance(part, dict):
                        not_shown = part.get('notShown') or []
            for function in not_shown:
                calls[(key, function)] = ('withheld', rev.rsplit('/', 1)[-1])
    return calls


def all_pairs():
    """Sole pairs (credited reading), then the reviewers' withheld pairs first in order."""
    ledger = (ROOT / 'coverage/ledger.tsv').read_text()
    summary = (ROOT / 'coverage/SUMMARY.md').read_text()
    credited = credited_recipes(summary)
    known = set()
    for row in csv.DictReader(io.StringIO(ledger), delimiter='\t'):
        known.update(r for r in row['port_recipes'].split(',') if r)
    sole = sole_pairs(ledger, credited)
    calls = reviewer_calls()
    pairs, seen = [], set()
    for (key, function), (call, source) in sorted(calls.items()):
        recipe = resolve(key, known)
        if recipe and (recipe, function) not in seen:
            seen.add((recipe, function))
            pairs.append((recipe, function, call, source))
    # Functions a reviewer read in a recipe it judged and did not withhold count as credited.
    judged = {resolve(key, known) for key, _ in calls}
    for recipe, function in sole:
        if (recipe, function) not in seen:
            seen.add((recipe, function))
            pairs.append((recipe, function, 'credited' if recipe in judged else '', 'ledger'))
    return pairs


# ---------------------------------------------------------------- running

_recipes = None
_recipes_lock = threading.Lock()


def recipe_table():
    """rebuild.py's recipe dicts by ID (generates the bank batteries as the ledger does)."""
    global _recipes
    with _recipes_lock:
        if _recipes is None:
            sys.path.insert(0, str(TOOL))
            os.chdir(ROOT)
            import rebuild
            bank = rebuild.load_bank()
            _recipes = {recipe['id']: recipe for recipe, _ in rebuild.recipes(bank)}
        return _recipes


def stub_options():
    if not STUB_WASM.exists() or not STUB_TRACE.exists():
        raise SystemExit('No stub build: run port/build_game.py --stub first')
    WORK.mkdir(parents=True, exist_ok=True)
    functions = WORK / 'functions.json'
    entries = json.loads(STUB_TRACE.read_text())['entries']
    data = json.dumps([entry['trace'] for entry in entries])
    if not functions.exists() or functions.read_text() != data:
        functions.write_text(data)
    return {'wasm': str(STUB_WASM), 'functions': str(functions), 'trace': str(STUB_TRACE), 'blocks': None}


@functools.lru_cache(maxsize=1)
def original_addresses():
    entries = json.loads(STUB_TRACE.read_text())['entries']
    return {entry['symbol']: entry['rom'] for entry in entries if entry['original']}


def address_of(function):
    if function not in original_addresses():
        raise KeyError(f'{function} has no hooked original body in the stub build')
    return original_addresses()[function]


def replay(recipe_id, stub=None, timeout=None):
    """One port replay; stub is (address, mode) or None. Returns stubtest.mjs's JSON."""
    recipe = recipe_table()[recipe_id]
    tag = 'base' if stub is None else f'{stub[0]:08X}-{stub[1]}'
    out = WORK / 'runs' / recipe_id / tag
    out.mkdir(parents=True, exist_ok=True)
    result = out / 'stubtest.json'
    if stub is None and result.exists():
        cached = json.loads(result.read_text())
        if cached.get('wasm') == stub_digest():
            return cached
    result.unlink(missing_ok=True)
    env = dict(os.environ)
    env.pop('PORT_STUB', None)
    if stub is not None:
        env['PORT_STUB'] = f'{stub[0]:08X}:{stub[1]}'
    started = time.monotonic()
    try:
        subprocess.run(['nice', '-n', '19', 'node', str(TOOL / 'stubtest.mjs'), str(out)], cwd=ROOT, env=env,
                       input=json.dumps({**recipe, 'portcov': stub_options()}), text=True, timeout=timeout,
                       stdout=subprocess.DEVNULL, stderr=(out / 'run.log').open('w'))
    except subprocess.TimeoutExpired:
        return {'complete': False, 'fault': f'timeout after {timeout} s', 'projection': [], 'polls': None,
                'hits': 1, 'timeout': True}
    if not result.exists():
        log = (out / 'run.log').read_text(errors='replace')[-400:]
        return {'complete': False, 'fault': f'runner error: {log}', 'projection': [], 'polls': None, 'hits': 1}
    data = json.loads(result.read_text())
    data['wall'] = time.monotonic() - started
    if stub is None:
        data['wasm'] = stub_digest()
        result.write_text(json.dumps(data) + '\n')
    else:
        result.unlink()  # keep only verdicts; the baseline is the one reused
    return data


_digest = None


def stub_digest():
    global _digest
    if _digest is None:
        _digest = json.loads(STUB_TRACE.read_text())['wasm_sha256']
    return _digest


def returns_value(function):
    """Whether the stub build's wrapper for this function returns a value (mode 2 applies)."""
    global _returns
    with _recipes_lock:
        if _returns is None:
            pattern = re.compile(r'^define hidden (?:zeroext |signext )?(\S+) @([-\w.$]+)\(', re.M)
            _returns = {}
            for ll in (STUB_GAME / 'abi').rglob('*.ll'):
                for kind, name in pattern.findall(ll.read_text(errors='replace')):
                    _returns.setdefault(name, kind)
    return _returns.get(function, 'i32') != 'void'


_returns = None


def test_pair(recipe_id, function):
    base = replay(recipe_id)
    if not base.get('complete'):
        return {'recipe': recipe_id, 'function': function, 'verdict': 'error', 'changed': [],
                'reason': f'baseline incomplete: {base.get("fault")}'}
    address = address_of(function)
    timeout = max(60, int(3 * base.get('wall', base.get('elapsed', 60)) + 30))
    variants = {}
    zero = compare(base, replay(recipe_id, (address, 1), timeout))
    variants['zero'] = zero
    if zero['verdict'] not in ('shown',) and returns_value(function):
        variants['first_arg'] = compare(base, replay(recipe_id, (address, 2), timeout))
    verdict = combine([v['verdict'] for v in variants.values()])
    changed = next((v['changed'] for v in variants.values() if v['verdict'] == 'shown' and v['changed']), [])
    if verdict == 'stall':
        changed = [f'stop: {next(v for v in variants.values() if v["verdict"] == "stall").get("fault") or "polls differ"}']
    return {'recipe': recipe_id, 'function': function, 'verdict': verdict, 'changed': changed,
            'variants': variants, 'hits': max(v['hits'] or 0 for v in variants.values())}


def load_results():
    if not RESULTS.exists():
        return {}
    with RESULTS.open() as stream:
        return {(r['recipe'], r['function']): r for r in csv.DictReader(stream, delimiter='\t')}


def write_results(rows):
    RESULTS.parent.mkdir(parents=True, exist_ok=True)
    tmp = RESULTS.with_suffix('.tmp')
    with tmp.open('w', newline='') as stream:
        writer = csv.DictWriter(stream, FIELDS, delimiter='\t', lineterminator='\n')
        writer.writeheader()
        for key in sorted(rows):
            writer.writerow(rows[key])
    tmp.replace(RESULTS)


def row_of(result, call, source):
    variants = result.get('variants', {})
    return {'recipe': result['recipe'], 'function': result['function'], 'verdict': result['verdict'],
            'changed': ';'.join(result.get('changed') or [])[:200] or result.get('reason', '')[:200],
            'zero': variants.get('zero', {}).get('verdict', ''),
            'first_arg': variants.get('first_arg', {}).get('verdict', ''),
            'hits': result.get('hits', ''), 'reviewer': call, 'source': source}


def summary(rows):
    """Markdown: counts by reviewer call and verdict, and every disagreement both ways."""
    from collections import Counter
    rows = list(rows.values())
    lines = ['## Counts', '',
             'Reviewer call: `withheld` (in a reviewer\'s `notShown`), `credited` (a sole function of a recipe a '
             'reviewer judged and did not withhold), blank (a sole function of a recipe no reviewer judged).', '',
             '| Reviewer call | Pairs | shown | stall | not-shown | not-entered | error |', '|---|---:|---:|---:|---:|---:|---:|']
    for call in ('withheld', 'credited', ''):
        mine = [r for r in rows if r['reviewer'] == call]
        count = Counter(r['verdict'] for r in mine)
        lines.append(f'| {call or "(not judged)"} | {len(mine)} | ' +
                     ' | '.join(str(count[v]) for v in ('shown', 'stall', 'not-shown', 'not-entered', 'error')) + ' |')

    def table(title, selected, note):
        out = ['', f'## {title} ({len(selected)})', '', note, '']
        if selected:
            out += ['| Recipe | Function | Verdict | What changed |', '|---|---|---|---|']
            out += [f'| `{r["recipe"]}` | `{r["function"]}` | {r["verdict"]} | {r["changed"].replace("|", "/")} |'
                    for r in sorted(selected, key=lambda r: (r['recipe'], r['function']))]
        return out
    lines += table('Withheld by a reviewer, shown by a stub',
                   [r for r in rows if r['reviewer'] == 'withheld' and r['verdict'] == 'shown'],
                   'A stub of the function changed a compared sample: the reading missed an effect.')
    lines += table('Withheld by a reviewer, shown by stall',
                   [r for r in rows if r['reviewer'] == 'withheld' and r['verdict'] == 'stall'],
                   'The stubbed run stopped completing with no earlier sample change: the function matters for '
                   'progress, its own effect is not sampled.')
    lines += table('Credited by a reviewer, not shown by any stub',
                   [r for r in rows if r['reviewer'] == 'credited' and r['verdict'] in ('not-shown', 'not-entered')],
                   'No stub variant changed any compared sample: the reading credited an effect the samples do not show.')
    lines += table('Errors', [r for r in rows if r['verdict'] == 'error'], 'The pair could not be measured.')
    return '\n'.join(lines) + '\n'


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest='command', required=True)
    one = sub.add_parser('pair')
    one.add_argument('recipe')
    one.add_argument('function')
    many = sub.add_parser('run')
    many.add_argument('-j', '--jobs', type=int, default=4)
    many.add_argument('--limit', type=int)
    many.add_argument('--only', metavar='REGEX', help='recipes matching this')
    many.add_argument('--withheld-only', action='store_true')
    sub.add_parser('pairs')
    report = sub.add_parser('summary', help='write the disagreement report from results.tsv')
    report.add_argument('--out', type=Path, default=ROOT / 'notes/stubtest_2026-12-09.md')
    args = parser.parse_args()
    os.chdir(ROOT)
    if args.command == 'summary':
        args.out.write_text(summary(load_results()))
        return 0
    if args.command == 'pair':
        print(json.dumps(test_pair(args.recipe, args.function), indent=1))
        return 0
    pairs = all_pairs()
    if args.command == 'pairs':
        for recipe, function, call, source in pairs:
            print(f'{recipe}\t{function}\t{call}\t{source}')
        return 0
    if args.jobs > 4:
        parser.error('at most 4 jobs (machine load rules)')
    rows = load_results()
    todo = [p for p in pairs if (p[0], p[1]) not in rows]
    if args.only:
        todo = [p for p in todo if re.search(args.only, p[0])]
    if args.withheld_only:
        todo = [p for p in todo if p[2] == 'withheld']
    if args.limit:
        todo = todo[:args.limit]
    known = recipe_table()
    lock = threading.Lock()
    done = 0

    def work(pair):
        recipe, function, call, source = pair
        if recipe not in known:
            return row_of({'recipe': recipe, 'function': function, 'verdict': 'error',
                           'reason': 'recipe not in the recipe table'}, call, source)
        try:
            return row_of(test_pair(recipe, function), call, source)
        except Exception as error:  # noqa: BLE001 - recorded per pair
            return row_of({'recipe': recipe, 'function': function, 'verdict': 'error',
                           'reason': str(error)[:200]}, call, source)

    # Group by recipe so one baseline serves its pairs; recipes run in parallel.
    by_recipe = {}
    for pair in todo:
        by_recipe.setdefault(pair[0], []).append(pair)

    def recipe_work(group):
        return [work(pair) for pair in group]

    with ThreadPoolExecutor(args.jobs) as pool:
        futures = [pool.submit(recipe_work, group) for group in by_recipe.values()]
        for future in as_completed(futures):
            for row in future.result():
                with lock:
                    rows[(row['recipe'], row['function'])] = row
                    done += 1
                    print(f'{done}/{len(todo)} {row["recipe"]} {row["function"]}: {row["verdict"]} {row["changed"]}',
                          flush=True)
                    write_results(rows)
    return 0


if __name__ == '__main__':
    sys.exit(main())
