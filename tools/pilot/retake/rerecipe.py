"""Rewrite a pilot recipe from a raw-battery take, keeping the old reviewed outcome's shape.

python3 tools/pilot/retake/rerecipe.py ID MIDFRAME [--kind ENEMYKIND] [--closing-boss keep|absent|hp]
    [--actor-frame FRAME|boss] [--movie build/pilot/ID/movie.padded.json]

For segments whose recipes carry hand-written outcomes (no p.review marks). Writes
tools/portcov/recipes/pilot-ID.json from the kept take (via tools/pilot/recipe.mjs for
keys, polls and battery) and the per-poll states in build/pilot/ID/states.json
(tools/pilot/retake/states.mjs). The middle review sits at the first poll at or after
MIDFRAME whose surrounding five rows agree; the closing review at the final poll. The
projection at poll T equals the states row for T-2 (measured,
notes/raw-battery_2026-12-06.md). Fields mirror the old recipe's. Verify with
`rebuild.py --only`.
"""
import json, subprocess, sys

ident, midframe = sys.argv[1], int(sys.argv[2])
opts = dict(zip(sys.argv[3::2], sys.argv[4::2]))
path = f'tools/portcov/recipes/pilot-{ident}.json'
old = json.load(open(path))
take = json.load(open(opts.get('--movie', f'build/pilot/{ident}/movie.json')))
states = {r['tick']: r for r in json.load(open(f'build/pilot/{ident}/states.json'))}
polls = take['readFrames']


FIELDS = ('scene', 'story', 'life', 'position', 'enemies')


def stable(t):
    rows = [states.get(x) for x in range(t - 4, t + 1)]
    return all(r and all(r.get(f) == rows[0].get(f) for f in FIELDS) for r in rows)


def pick(frame):
    t = next(i for i, f in enumerate(polls) if f >= frame)
    while not stable(t):
        t += 1
    return t


def state(tick, keys):
    s = states[tick - 2]
    out = {'tick': tick}
    for k in keys:
        if k == 'tick':
            continue
        if k == 'scene': out[k] = s['scene']
        elif k == 'story': out[k] = s['story']
        elif k in ('playerLife',): out[k] = s['life']
        elif k == 'position': out[k] = s['position']
        else: raise SystemExit(f'unknown key {k}')
    return out


def boss_hp(tick):
    hp = [life for k, life in states[tick - 2]['enemies'] if k == kind]
    if len(hp) != 1:
        raise SystemExit(f'{kind} at poll {tick}: {hp}')
    return hp[0]


closing = len(polls) - 1
if not all(states.get(x) and all(states[x].get(f) == states[closing - 1].get(f) for f in FIELDS)
           for x in range(closing - 4, closing)):
    print('WARNING: state changes in the last polls; the closing review may not hold:',
          [(x, states.get(x, {}).get('scene'), states.get(x, {}).get('position')) for x in range(closing - 4, closing)])
mid = pick(midframe)
kind = opts.get('--kind')

recipe = {}
# keys, polls, battery from the movie through the committed converter (no reviews needed)
tmp = f'build/pilot/{ident}/movie-reviewed.json'
reviews = []
if 'expectedOutcome' in old:
    e = old['expectedOutcome']
    assert len(e) == 2, 'expected two reviews'
    copied = ('actors',)  # projection actor lists: kept from the old recipe; rebuild.py checks them
    reviews.append({'kind': 'expected', **state(mid, [k for k in e[0] if k not in copied]),
                    **{k: e[0][k] for k in copied if k in e[0]}})
    reviews.append({'kind': 'expected', **state(closing, [k for k in e[1] if k not in copied]),
                    **{k: e[1][k] for k in copied if k in e[1]}})
o = old.get('outcome')
if o and o.get('observer') == 'portcov-v3':
    a, b = o['samples']
    if opts.get('--actor-frame') == 'boss':  # the first stable poll from MIDFRAME with the boss present
        amid = mid
        while not any(k == kind for k, _ in states[amid - 2]['enemies']) or not stable(amid):
            amid += 1
    else:
        amid = pick(int(opts['--actor-frame'])) if '--actor-frame' in opts else mid
    key = 'roomActor' if 'roomActor' in a else 'boss'  # a boss task or a room enemy
    same = {f: a[key][f] for f in ('type', 'id') if f in a[key]}
    first = {**state(amid, [k for k in a if k != key]), key: {**same, 'hp': boss_hp(amid)}}
    last = state(closing, [k for k in b if k != key])
    mode = opts.get('--closing-boss', 'keep')
    if mode == 'keep':
        last[key] = b[key]
    elif mode == 'absent':
        last[key] = {**same, 'absent': True}
    else:
        last[key] = {**same, 'hp': boss_hp(closing)}
    reviews += [{'kind': 'actor', **first}, {'kind': 'actor', **last}]
json.dump({**take, 'reviews': reviews}, open(tmp, 'w'))
args = ['node', 'tools/pilot/recipe.mjs', tmp]
if o and o.get('name'):
    args += ['--name', o['name']]
if not reviews:
    # checks-style outcome (named game fields): mirror the old checks
    checks = []
    for c, tick in zip(o['checks'], (mid, closing)):
        s = states[tick - 2]
        st = {}
        for k in c['state']:
            st[k] = {'scene': s['scene'], 'story': s['story'], 'playerLife': s['life'],
                     'playerX': s['position'][0], 'playerY': s['position'][1], 'playerZ': s['position'][2]}[k]
        checks.append({'tick': tick, 'state': st})
    json.dump({**take, 'reviews': [{'kind': 'expected', 'tick': closing, 'scene': states[closing - 2]['scene']}]}, open(tmp, 'w'))
    subprocess.run(args, check=True)
    r = json.load(open(path))
    del r['expectedOutcome']
    r['outcome'] = {'name': o['name'], 'checks': checks}
    lines = ['{'] + [f'  {json.dumps(k)}: {json.dumps(v)},' for k, v in r.items()]
    lines[-1] = lines[-1][:-1]
    open(path, 'w').write('\n'.join(lines + ['}', '']))
else:
    subprocess.run(args, check=True)
new = json.load(open(path))
print(json.dumps({k: new[k] for k in ('save', 'expectedOutcome', 'outcome') if k in new}))
