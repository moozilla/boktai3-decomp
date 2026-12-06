"""Audit the reviewed closing outcomes added on 2026-12-06 (notes/outcome-audit_2026-12-06.md).

Runs tools/portcov/tests/outcome_audit.mjs for every audited recipe on the port, and with
--rom-sample N also on mGBA for a fixed-seed random sample. Results go under
build/portcov/audit/; `--report` prints the per-recipe table and the totals.

    nice -n 10 build/venv/bin/python tools/portcov/tests/outcome_audit.py -j3 --rom-sample 40
    build/venv/bin/python tools/portcov/tests/outcome_audit.py --report

The audited set is read from the two notes that added the outcomes, so the script reruns
on a later tree. It uses the prepared port build of tools/portcov/rebuild.py (run the
ledger once, or `rebuild.ensure_build`) and never changes the ledger or coverage/.
"""
import argparse
import concurrent.futures
import json
import os
import random
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / 'tools/portcov'))
os.chdir(ROOT)

NOTES = {
    'bank': (Path('notes/reviewed-outcomes-bank_2026-12-06.md'), '## Per recipe', None),
    'auto': (Path('notes/reviewed-outcomes-auto_2026-12-06.md'), '## Credited recipes', '## Left uncredited'),
}
WEAK = re.compile(r'^- (.*)$', re.M)
SEED = 20261206
OUT = Path('build/portcov/audit')
SCRIPT = Path('tools/portcov/tests/outcome_audit.mjs')


def audited():
    names = {}
    for group, (path, start, stop) in NOTES.items():
        text = path.read_text().split(start, 1)[1]
        if stop:
            text = text.split(stop, 1)[0]
        for name in re.findall(r'^\| `auto/([^`]+)`', text, re.M):
            # Recipes deleted since (notes/outcome-fixes_2026-12-06.md) leave the audited set.
            if Path(f'tools/portcov/recipes/{name}.json').exists():
                names[name] = group
    return names


def weak_listed():
    """Recipes the auto note names under "Known weak spots"."""
    path = NOTES['auto'][0]
    section = path.read_text().split('### Known weak spots', 1)[1].split('##', 1)[0]
    names = audited()
    found = set(re.findall(r'`([a-z0-9-]+)`', section)) & set(names)
    text = section.lower()
    # Families the note names without listing every recipe.
    for name in names:
        if ('clock-doll' in name and 'clock-doll' in text) or ('coffin-bike' in name and 'coffin-bike' in text) \
                or ('lane9-link-unlock' in name and 'lane9-link-unlock' in text) \
                or (name.endswith('shop-transactions') and 'shop recipes' in text and name != 'reachability-pause-accessory-transactions'):
            found.add(name)
    return sorted(found)


def rom_sample(names, count):
    return sorted(random.Random(SEED).sample(sorted(names), count))


def jobs():
    import rebuild
    bank = rebuild.load_bank()
    names = audited()
    OUT.mkdir(parents=True, exist_ok=True)
    functions = OUT / 'functions.json'
    manifest = json.loads((rebuild.GAME / 'trace.json').read_text())
    functions.write_text(json.dumps([e['trace'] for e in manifest['entries']]))
    options = {'wasm': str(rebuild.GAME / 'game.wasm'), 'functions': str(functions)}
    out = {}
    for recipe, _ in rebuild.recipes(bank):
        name = recipe['id'].removeprefix('auto/')
        if recipe['kind'] == 'movie' and recipe['id'].startswith('auto/') and name in names:
            out[name] = {**recipe, 'portcov': options}
    missing = set(names) - set(out)
    if missing:
        raise SystemExit(f'Audited recipes not found: {sorted(missing)}')
    return out


def ledger_entries(selected):
    """Strict ROM entries per audited recipe, from the ledger's own cache records.

    Run the ledger first on the audited set (entry-only build):
        rebuild.py -j3 --entry-only --only '^auto/(NAME|...)$'
    The cache key is recomputed the way rebuild.main does for an entry-only build.
    """
    import shutil
    import rebuild
    wasm, trace = rebuild.GAME / 'game.wasm', rebuild.GAME / 'trace.json'
    tool = rebuild.TOOL
    dependencies = [wasm, rebuild.WORK / 'functions.json', rebuild.HARNESS, Path('baserom.gba'),
                    Path('build/port/agent/types.json'), Path(shutil.which('node')), tool / 'run.mjs',
                    tool / 'measure.mjs', tool / 'movie_outcome.mjs', tool / 'scene_observers.mjs',
                    tool / 'romcache.mjs', Path('port/agent/session.mjs'), Path('port/agent/gameapi.mjs'),
                    Path('port/web/run-game.mjs'), Path('tools/autopilot/lib/rom.mjs'),
                    trace, tool / 'projection.mjs', *Path('port/agent/lib').glob('*.js')]
    runtime = rebuild.content_hash(dependencies, os.environ.get('NODE_OPTIONS'), os.environ.get('NODE_PATH'))
    import gzip
    out = {}
    for name, job in selected.items():
        recipe = {k: v for k, v in job.items() if k != 'portcov'}
        path = rebuild.cache_path(recipe, [], runtime)
        if not path.exists():
            out[name] = None
            continue
        data = json.loads(gzip.decompress(path.read_bytes()))
        rom = data.get('rom', {})
        out[name] = {'status': data.get('status'), 'rom': rom.get('status'), 'reviewed': rom.get('reviewed', []),
                     'kind': data.get('kind'), 'entries': sorted(rom.get('entries', []))}
    return out


def committed_credit():
    credited, names = set(), {}
    with open('coverage/ledger.tsv') as f:
        header = f.readline().rstrip('\n').split('\t')
        for line in f:
            row = dict(zip(header, line.rstrip('\n').split('\t')))
            address = int(row['address'], 16)
            names[address] = (row['function'], row['category'], row['in_progress'])
            if row['rom_agreement_kind'] in ('play', 'staged-on-both'):
                credited.add(address)
    return credited, names


def collect(names):
    rows = {}
    for name in sorted(names):
        port = OUT / name / 'audit-port.json'
        rom = OUT / name / 'audit-rom.json'
        result = json.loads((rom if rom.exists() else port).read_text()) if port.exists() or rom.exists() else None
        # A later rerun of one control replaces that control (see --rerun).
        for rerun in sorted((OUT / name).glob('audit-B*.json')):
            if not result or 'error' in result:
                break
            control = rerun.stem.removeprefix('audit-')
            extra = json.loads(rerun.read_text())
            result['loadPoll'] = extra['loadPoll']
            result['controls'].pop(control, None)
            result.get('rom', {}).pop(control, None)
            if control in extra['controls']:
                result['controls'][control] = extra['controls'][control]
            if 'rom' in result and control in extra.get('rom', {}):
                result['rom'][control] = extra['rom'][control]
        rows[name] = {'group': names[name], 'result': result,
                      'verdict': verdicts(result) if result and 'error' not in result else None}
    return rows


def markdown(names):
    """The per-recipe table and the totals of the note."""
    rows = collect(names)
    judged = {k: v for k, v in json.loads(Path('tools/portcov/tests/outcome_audit_c.json').read_text()).items()
              if not k.startswith('_')}
    entries = json.loads((OUT / 'entries.json').read_text())
    credited, info = committed_credit()
    progress = {a for a, v in info.items() if v[2] == 'yes'}
    sample = set(rom_sample(names, 40))
    weak = set(weak_listed())
    mark = {True: 'pass', False: 'FAIL', None: '-'}
    table = ['| Recipe | Group | Source | Polls | Ledger on main | (a) | (b) B0 | (b\') B1 | (b\') B2 | ROM | (c) | New functions |',
             '|---|---|---|---:|---|---|---|---|---|---|---|---:|']
    fails = {'stated': set(), 'strict': set()}
    regain = {}
    for name, row in rows.items():
        v, r = row['verdict'], row['result']
        e = entries.get(name)
        on_main = bool(e and e['rom'] == 'match' and e['reviewed'])
        regain[name] = (set(e['entries']) - credited) & progress if on_main else set()
        c = judged.get(name, [None])[0]
        stated = not on_main or not v['a'] or not v['b'] or c == 'fail'
        strict = stated or v['b1'] is False or v['b2'] is False
        if stated:
            fails['stated'].add(name)
        if strict:
            fails['strict'].add(name)
        rom = '-'
        if 'rom_agree' in v:
            agree = all(x is True for x in v['rom_agree'].values())
            same = (v['rom_a'], v['rom_b'], v['rom_b1'], v['rom_b2']) == (v['a'], v['b'], v['b1'], v['b2'])
            rom = ('equal, same verdicts' if agree and same else
                   f"agree={v['rom_agree']} same={same}")
        source = ', '.join(s.split(':')[0] if s.startswith('outcome:') and 'portcov' not in s and '-v1' not in s
                           else s for s in r['sources'])
        tags = ''.join([' (sample)' if name in sample else '', ' (weak-listed)' if name in weak else ''])
        table.append(f"| `{name}`{tags} | {row['group']} | {source} | {r['polls']} | "
                     f"{'credited' if on_main else 'not credited: ' + (e['status'] + '/' + e['rom'] if e else 'no run')} | "
                     f"{mark[v['a']]} | {mark[v['b']]} | {mark[v['b1']]} | {mark[v['b2']]} | {rom} | "
                     f"{c or '-'} | {len(regain[name])} |")
    all_new = set().union(*regain.values())
    lines = ['\n'.join(table), '']
    counts = {k: sum(1 for row in rows.values() if row['verdict'][k] is False) for k in ('a', 'b', 'b1', 'b2')}
    applicable = {k: sum(1 for row in rows.values() if row['verdict'][k] is not None) for k in ('b1', 'b2')}
    lines.append(f"Recipes: {len(rows)}; credited by the ledger on this branch: "
                 f"{sum(1 for n in rows if entries.get(n, {}).get('rom') == 'match')}.")
    lines.append(f"Fail (a): {counts['a']}; fail (b): {counts['b']}; fail B1: {counts['b1']} of {applicable['b1']}; "
                 f"fail B2: {counts['b2']} of {applicable['b2']}.")
    lines.append('(c) judged: ' + ', '.join(f"{k} {sum(1 for x in judged.values() if x[0] == k)}"
                                           for k in ('pass', 'weak', 'fail')) + f' of {len(judged)}.')
    lines.append(f"Failing recipes, stated criteria (not credited on main, (a), (b) or (c) fail): {len(fails['stated'])}; "
                 f"adding (b'): {len(fails['strict'])}.")
    lines.append(f"New C-progress functions credited by the audited recipes: {len(all_new)}.")
    for key, label in (('stated', 'stated criteria'), ('strict', "stated criteria plus (b')")):
        only = {f for f in all_new if all(n in fails[key] for n, s in regain.items() if f in s)}
        lines.append(f"Functions whose credit rests only on failing outcomes ({label}): {len(only)}.")
        if key == 'strict':
            by_cat = {}
            for f in only:
                by_cat[info[f][1]] = by_cat.get(info[f][1], 0) + 1
            lines.append('  By category: ' + ', '.join(f'{k} {n}' for k, n in sorted(by_cat.items(), key=lambda x: -x[1])))
    bank = {n for n in rows if names[n] == 'bank'}
    bank_only = {f for f in all_new if all(n in bank for n, s in regain.items() if f in s)}
    load_only = {n for n in bank if rows[n]['verdict']['b1'] is False}
    lines.append(f"Bank recipes whose closing predicate holds after load and idling (fail B1): {len(load_only)} of {len(bank)}.")
    lo = {f for f in all_new if all(n in load_only for n, s in regain.items() if f in s)}
    lines.append(f"Functions witnessed only by bank recipes: {len(bank_only)} "
                 f"({', '.join(sorted(info[f][0] for f in bank_only))}); "
                 f"only by bank recipes that fail B1: {len(lo)} ({', '.join(sorted(info[f][0] for f in lo))}).")
    print('\n'.join(lines))
    return rows, fails, regain


def run_one(name, job, rom, only=None):
    folder = OUT / name
    folder.mkdir(parents=True, exist_ok=True)
    done = folder / (f'audit-{only}.json' if only else 'audit-rom.json' if rom else 'audit-port.json')
    if done.exists():
        return name, json.loads(done.read_text())
    flags = [*(['--rom'] if rom else []), *([f'--only={only}'] if only else [])]
    proc = subprocess.run(['node', str(SCRIPT), str(folder), *flags],
                          input=json.dumps(job), capture_output=True, text=True)
    if proc.returncode:
        result = {'id': job['id'], 'error': proc.stderr.strip().splitlines()[-1:] or ['exit']}
    else:
        result = json.loads(proc.stdout.strip().splitlines()[-1])
    done.write_text(json.dumps(result, indent=1) + '\n')
    return name, result


def verdicts(result):
    """Pass/fail per mechanical criterion on one engine's results."""
    port = result['port']
    a = (not port['first']['value']) and port['close']['value']
    b0 = result['controls']['B0']
    b = not b0['close']['value']
    b1 = result['controls'].get('B1')
    b2 = result['controls'].get('B2')
    b_strict = b and (b1 is None or not b1['close']['value']) and (b2 is None or not b2['close']['value'])
    row = {'a': a, 'b': b, 'b1': None if b1 is None else not b1['close']['value'],
           'b2': None if b2 is None else not b2['close']['value'], 'bstrict': b_strict}
    rom = result.get('rom')
    if rom:
        def ok(key, first=False):
            entry = rom.get(key)
            if not entry or 'error' in entry:
                return None
            return entry
        r = ok('recipe')
        row['rom_agree'] = {k: (v.get('agree') if 'error' not in v else 'error') for k, v in rom.items()}
        row['rom_a'] = r is not None and (not r['first']['value']) and r['close']['value']
        row['rom_b'] = ok('B0') is not None and not rom['B0']['close']['value']
        row['rom_b1'] = None if 'B1' not in rom else (ok('B1') is not None and not rom['B1']['close']['value'])
        row['rom_b2'] = None if 'B2' not in rom else (ok('B2') is not None and not rom['B2']['close']['value'])
    return row


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('-j', '--jobs', type=int, default=2)
    parser.add_argument('--rom-sample', type=int, default=0, help='also run this many sampled recipes on mGBA')
    parser.add_argument('--only', help='regex over recipe names')
    parser.add_argument('--rerun', metavar='CONTROL', help='rerun one control (e.g. B1) and keep the rest')
    parser.add_argument('--report', action='store_true', help='print the collected results as JSON')
    parser.add_argument('--markdown', action='store_true', help='print the note table and totals')
    parser.add_argument('--entries', action='store_true',
                        help='write build/portcov/audit/entries.json from the ledger cache')
    args = parser.parse_args()
    names = audited()
    if args.entries:
        entries = ledger_entries(jobs())
        (OUT / 'entries.json').write_text(json.dumps(entries) + '\n')
        print(sum(v is None for v in entries.values()), 'recipes without a ledger record')
        return
    if args.report:
        print(json.dumps({'seed': SEED, 'romSample': rom_sample(names, 40), 'weak': weak_listed(),
                          'rows': collect(names)}, indent=1))
        return
    if args.markdown:
        markdown(names)
        return
    os.environ.setdefault('BOKTAI3_HARNESS', str((ROOT / 'build/emu/harness').resolve()))
    selected = jobs()
    if args.only:
        selected = {k: v for k, v in selected.items() if re.search(args.only, k)}
    sample = set(rom_sample(names, args.rom_sample)) if args.rom_sample else set()
    tasks = [(name, job, name in sample, args.rerun) for name, job in sorted(selected.items())]
    # Long recipes first, so the pool drains evenly.
    tasks.sort(key=lambda t: -sum(n for _, n in t[1]['movie']['keyRuns']))
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        futures = [pool.submit(run_one, *task) for task in tasks]
        for future in concurrent.futures.as_completed(futures):
            name, result = future.result()
            print(name, 'error' if 'error' in result else json.dumps(result['controls'] if args.rerun else verdicts(result)), flush=True)


if __name__ == '__main__':
    main()
