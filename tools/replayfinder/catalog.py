"""Compile the repository's public reports and inputs. Never import game runners."""
import csv
import hashlib
import json
import re
from collections import defaultdict
from pathlib import Path


def rows(path, sep='\t'):
    with path.open(encoding='utf8', newline='') as stream:
        yield from csv.DictReader(stream, delimiter=sep)


def read(path):
    return json.loads(path.read_bytes())


def summary(path):
    recipes = {}
    table = False
    for line in path.read_text(encoding='utf8').splitlines():
        if line.startswith('| Recipe | Evidence |'):
            table = True
        if not table or not line.startswith('| `'):
            continue
        rid, kind, status, count, rom, end, credit = (
            s.strip() for s in line.strip('|').split('|', 6))
        rid = rid.strip('`')
        if rid in recipes or not re.fullmatch(r'[A-Za-z0-9_ :/.-]+', rid) or '..' in rid:
            raise ValueError(f'Duplicate or unsafe recipe ID {rid}')
        recipes[rid] = dict(id=rid, kind=kind, status=status, traces=int(count),
                            rom=rom, end=int(end) if end.isdecimal() else None, credit=credit)
    if not recipes:
        raise ValueError('Missing recipe table in coverage/SUMMARY.md')
    return recipes


def describe(root, recipes):
    pc = root / 'tools/portcov'
    tb = root / 'tools/testbench'
    actors = {a['key']: a for a in read(tb / 'catalog.json')['entries'] + read(tb / 'native.json')}
    staged = read(tb / 'staged_outcomes.json')['outcomes']
    bank = {b['checkpoint']: b for b in read(pc / 'bank.json')}
    movies = read(root / 'port/tests/verify-movies.json')
    audit = read(pc / 'tests/outcome_audit_c.json')
    for rid, r in recipes.items():
        family, key = rid.split('/', 1)
        review = audit.get(key if family == 'auto' else rid)
        if review:
            r['judgment'] = review[0]
            if len(review) > 2:
                for name in ['notShown', 'linkCredited']:
                    if review[2].get(name):
                        r[name] = review[2][name]
        if family == 'auto':
            path = pc / 'recipes' / (key + '.json')
            r['path'] = path.relative_to(root).as_posix()
            # Preserve the exact archived text, including the blob-bound formatting.
            raw = path.read_bytes()
            r['archive'] = raw.decode('utf8')
            r['sha'] = hashlib.sha256(raw).hexdigest()
            movie = json.loads(raw)
            pilot = Path('tools/pilot/segments') / (key.removeprefix('pilot-') + '.mjs')
            if key.startswith('pilot-') and (root / pilot).is_file():
                r['pilot'] = str(pilot)
        elif family in ('bank', 'checkpoint'):
            case = movies['cases'][key] if family == 'checkpoint' else dict(checkpoint=key, movie='smoke')
            cp = case['checkpoint']
            r['path'] = 'port/tests/verify-movies.json'
            r['fixture'] = case['movie']
            movie = r['movie'] = {**movies['movies'][case['movie']],
                                  'save': dict(checkpoint=cp, sha256=bank[cp]['sha256'])}
        else:
            r['path'] = (f'tools/testbench/examples/{key}.mjs' if family == 'example'
                         else 'tools/testbench/smoke.mjs')
            if family in ('actor', 'staged'):
                actor = actors.get(key, {})
                r['label'] = actor.get('name', key)
                r['setup'] = dict(actor=key, staged=family == 'staged',
                                  callback=actor.get('callback'),
                                  stage=actor.get('stageFixture') or actor.get('smokeStage'))
                if family == 'staged':
                    r['observer'] = staged.get(key)
            elif family == 'menu':
                r['setup'] = dict(menu=key)
            continue
        spec = movie.get('save') or {}
        cp = spec.get('checkpoint')
        if cp:
            r['bank'] = bank[cp]
        if spec.get('sha256') and not re.fullmatch('[0-9a-f]{64}', spec['sha256']):
            raise ValueError(f'Invalid save digest in {rid}')
        if not all(type(k) is type(n) is int and 0 <= k < 1024 and n > 0
                   for k, n in movie['keyRuns']):
            raise ValueError(f'Invalid key runs in {rid}')
    flags = root / 'notes/stubtest/shown_by_stall.tsv'
    if flags.exists():
        for row in rows(flags):
            if row['recipe'] in recipes:
                recipes[row['recipe']].setdefault('flagged', []).append(row['function'])


# Conservative C navigation hints. Ignore prototypes and comments. Do not treat
# textual references as execution, reads, or calls through function pointers.
COMMENT = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"', re.S)
IDENTIFIER = re.compile(r'\b(\w+)\s*\(')
BODY = re.compile(r'[^;{}]*\)\s*\{(.*?)^\}', re.M | re.S)


INCLUDE = re.compile(r'^\s*#\s*include\s*[<"]([^">]+)[">]', re.M)


def source_hints(root, files, names):
    # Keep only literal project headers. Consumers compute reverse closure,
    # so a header shared by the entire tree is stored just once.
    headers = {p.relative_to(root).as_posix() for p in (root / 'include').rglob('*.h')}
    headers.update(p.relative_to(root).as_posix() for p in (root / 'src').rglob('*.h'))
    users = defaultdict(list)

    def include_edges(path, src):
        for ref in sorted(set(INCLUDE.findall(src))):
            for candidate in (str(Path(path).parent / ref), 'include/' + ref, ref):
                if candidate in headers:
                    users[candidate].append(path)
                    break

    for path in sorted(headers):
        include_edges(path, (root / path).read_text(encoding='utf8'))

    ram = {r['name']: r['addr'] for r in rows(root / 'symbols/ram.csv', ',')}
    used = set()
    for path, funcs in files.items():
        src = (root / path).read_text(encoding='utf8')
        include_edges(path, src)
        src = COMMENT.sub(lambda m: ' ' + '\n' * m[0].count('\n'), src)
        for match in IDENTIFIER.finditer(src):
            fn = funcs.get(match[1])
            if fn is None or not (body := BODY.match(src, match.end())):
                continue
            fn['line'] = src.count('\n', 0, match.start(1)) + 1
            fn['endLine'] = src.count('\n', 0, body.end()) + 1
            words = set(re.findall(r'\b\w+\b', body[1]))
            refs = sorted(w for w in words if w in ram)
            used.update(refs)
            if refs:
                fn['refs'] = refs
            links = sorted(names[w] for w in words if w in names and w != match[1])
            if links:
                fn['links'] = links
        # Some short state handlers are defined by an invocation.
        for m in re.finditer(r'^[A-Z][A-Z0-9_]+\(\s*(\w+)\s*[,)]', src, re.M):
            f = funcs.get(m[1])
            if f and 'line' not in f:
                f.update(line=src.count('\n', 0, m.start()) + 1, macro=True)
    return {k: ram[k] for k in sorted(used)}, users


def build(root, digest=None):
    cov = root / 'coverage'
    recipes = summary(cov / 'SUMMARY.md')
    describe(root, recipes)
    ids = {rid: i for i, rid in enumerate(recipes)}
    progress = read(root / 'PROGRESS.json')
    layout = {addr: (size, progress['files'][file_id] if file_id >= 0 else '', [name, *aliases])
              for cat in progress['categories'] for unit in cat['units']
              for name, addr, size, score, debt, file_id, *aliases in unit['functions']}
    frontier = {row['address']: {k: v for k, v in row.items() if v and k not in
                ('function', 'category', 'address', 'unit', 'group', 'group_rank')}
                for row in rows(cov / 'frontier.tsv')}
    files = defaultdict(dict)
    functions = []
    by_addr = {}
    for row in rows(cov / 'ledger.tsv'):
        addr, name = row['address'], row['function']
        if addr in by_addr:
            raise ValueError(f'Duplicate ledger address {addr}')
        size, path, aliases = layout.get(addr, (0, '', []))
        found = [ids[k] for k in row['port_recipes'].split(',') if k]
        fn = dict(addr=addr, name=name, file=path, size=size, unit=row['unit'],
                  category=row['category'], kind=row['rom_agreement_kind'], hits=found)
        if path:
            fn['aliases'] = [n for n in aliases if n != name]
        if witness := row['rom_agreement_through_tick']:
            rid, end = witness.rsplit('@', 1)
            recipe = recipes[rid]
            if (ids[rid] not in found or recipe['kind'] != fn['kind']
                    or not recipe['credit'].startswith('yes:') or int(end) > recipe['end']
                    or name in recipe.get('notShown', ())):
                raise ValueError(f'Inconsistent ledger witness for {name}')
            fn.update(witness=ids[rid], close=int(end))
        if addr in frontier:
            fn['lead'] = frontier[addr]
        if row['blocks_total']:
            fn['blocks'] = [int(row['blocks_run']), int(row['blocks_total'])]
        functions.append(fn)
        by_addr[addr] = fn

    # Replacement trace IDs are retained for diagnostics only. They cannot
    # populate hits, even if the symbol or ROM address coincides.
    shims = []
    for row in rows(cov / 'trace.tsv'):
        addr = row['rom_address']
        fn = by_addr.get(addr)
        if row['body_kind'] == 'original':
            if fn is None or 'trace' in fn:
                raise ValueError(f'Unknown or duplicate original trace at {addr}')
            fn['trace'] = int(row['trace_id'], 16)
            if row['symbol'] != fn['name'] and row['symbol'] not in fn.get('aliases', []):
                fn.setdefault('aliases', []).append(row['symbol'])
        else:
            shim = dict(trace=int(row['trace_id'], 16), addr=addr, name=row['symbol'],
                        file=row['source'], hits=[ids[k] for k in row['replacement_recipes'].split(',')
                                                  if k and k != 'none'])
            if fn is not None:
                fn['shim'] = len(shims)
            shims.append(shim)
    if any(f['hits'] and 'trace' not in f for f in functions):
        raise ValueError('Missing original trace mapping')
    names = {f['name']: i for i, f in enumerate(functions)}
    # Older progress display names can now name a different C function.
    # Never let one shadow a canonical symbol, including in source hints.
    reserved = {n.casefold() for n in names}
    for f in functions:
        if f['file']:
            f['aliases'] = [n for n in f['aliases'] if n.casefold() not in reserved]
            for n in [f['name'], *f['aliases']]:
                files[f['file']][n] = f
    ram, users = source_hints(root, files, names)
    data = dict(functions=functions, recipes=list(recipes.values()), shims=shims, ram=ram, users=users)
    if digest:
        raw = digest.read_bytes()
        data['digestHash'] = hashlib.sha256(raw).hexdigest()
        data['digest'] = compact_digest(json.loads(raw))
    return data


def compact_digest(records):
    """Keep validation fields without block dumps, logs or local paths."""
    if not isinstance(records, dict):
        raise ValueError('Expected a digest object keyed by recipe ID')
    result = {}
    for rid, record in records.items():
        if not isinstance(record, dict):
            raise ValueError(f'Invalid digest row for {rid}')
        for field in ('rom', 'conformance', 'controls'):
            if record.get(field) is not None and not isinstance(record[field], dict):
                raise ValueError(f'Invalid {field} record for {rid}')
        row = {k: record.get(k) for k in ('status', 'kind', 'polls', 'firstTicks')}
        rom = record.get('rom') or {}
        row['rom'] = {k: rom.get(k) for k in
                      ('entries', 'through', 'close', 'projection', 'status', 'reviewed')}
        row['rom']['outcomeRejected'] = bool(rom.get('outcomeRejected'))
        control = rom.get('control')
        if control is not None:
            if not isinstance(control, dict):
                raise ValueError(f'Invalid control for {rid}')
            row['rom']['control'] = {k: control.get(k) for k in ('status', 'outcome')}
        # Movie stageWitness controls carry before/after observations. The
        # testbench instead reports status and whether the outcome held.
        for key in ('witness', 'control'):
            observation = rom.get(key)
            if isinstance(observation, dict) and 'after' in observation:
                row['rom'].setdefault(key, {}).update(
                    {phase: observation.get(phase) for phase in ('before', 'after')})
        if record.get('conformance') is not None:
            row['conformance'] = {k: record['conformance'].get(k) for k in ('status', 'observer')}
        if record.get('controls') is not None:
            row['controls'] = {'status': record['controls'].get('status')}
        row['held'] = bool(record.get('held') or record.get('reading') or record.get('review')
                           or record.get('weak') or record.get('battery') == 'implicit')
        result[rid] = row
    return result
