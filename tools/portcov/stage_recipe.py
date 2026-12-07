"""Write staged-on-both movie recipes from short specs (tools/portcov/stage_specs.py).

A spec names a bank checkpoint, the synthesized GCL blocks to run once the player
is in the saved room, and optional controller input after them. Each block runs
through the original Script_RunBlock on both engines (`runblock`, the harness's
`covblock`) and stores what its command returned, or a query of the state it
changed, in a word of the `staged-results-v1` scene observer. The closing outcome
is that observer at the stage poll (all zero) and at the closing poll.

    build/venv/bin/python tools/portcov/stage_recipe.py NAME... [--write]

Without --write the port-only probe result is printed. With --write the recipe
goes to tools/portcov/recipes/staged-NAME.json, with the ROM's solar interrupt schedule
(tools/portcov/solar_irqs.mjs record --write). The probe is not evidence; verify
with `rebuild.py --entry-only --only '^auto/staged-NAME$'` (both engines, the
stage-omitted control and the outcome controls).
"""
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools' / 'showcase'))
sys.path.insert(0, str(ROOT / 'tools' / 'portcov'))
import gclasm as g  # noqa: E402
import stage_specs  # noqa: E402

WORK = ROOT / 'build' / 'portcov'
PORTCOV = {'wasm': str(ROOT / 'build/port/game/game.wasm'), 'functions': str(WORK / 'functions.json'),
           'trace': str(ROOT / 'build/port/game/trace.json')}
# The bank recipes' Continue sequence: title, Continue, slot, confirm.
CONTINUE = [[0, 949], [1, 6], [0, 144], [8, 6], [0, 144], [1, 6], [0, 144], [1, 6]]
STAGE_BLOCKS, STAGE_BLOCKS_END = 0x0203BC00, 0x0203C400
OBSERVER = 'staged-results-v1'


def block_bytes(stmts):
    return (b''.join(s.enc() for s in stmts) + b'\0').hex()


def probe(save, movie, observer=OBSERVER, describe=()):
    job = {'save': str(save), 'movie': movie, 'portcov': PORTCOV, 'observer': observer, 'describe': list(describe)}
    out = subprocess.run(['node', str(ROOT / 'tools/portcov/stage_probe.mjs')], input=json.dumps(job),
                         capture_output=True, text=True, cwd=ROOT)
    if out.returncode:
        raise RuntimeError(out.stderr[-2000:])
    return json.loads(out.stdout.strip().splitlines()[-1])


def truncate_runs(runs, frames):
    """The first `frames` frames of a [key, count] run list."""
    out, left = [], frames
    for key, count in runs:
        if left <= 0:
            break
        out.append([key, min(count, left)])
        left -= count
    return out


def build(name, spec):
    bank = {r['checkpoint']: r for r in json.loads((ROOT / 'tools/portcov/bank.json').read_text())}
    entry = bank[spec['checkpoint']]
    save = WORK / 'bank' / f'{spec["checkpoint"]}.sav'
    base = {'time': spec.get('time', '2025-11-13T12:00:00Z'), 'initialSolar': spec.get('solar', 232)}
    if spec.get('clock'):
        base['clock'] = spec['clock']  # 'running': the RTC advances with emulated time on both engines
    prefix = spec.get('prefix')
    if prefix:
        # Ordinary play first: an existing recipe's controller movie from the same bank save,
        # cut at poll `poll` (e.g. after it walks into a room with monsters); the blocks run
        # from there, with `input` (if any) starting at the cut.
        source = json.loads((ROOT / 'tools/portcov/recipes' / f'{prefix["recipe"]}.json').read_text())
        if source['save']['checkpoint'] != spec['checkpoint']:
            raise ValueError(f'{name}: prefix recipe starts from another save')
        base = {k: source[k] for k in ('time', 'initialSolar') if k in source}
        first = probe(save, {**base, 'keyRuns': source['keyRuns']})
        load = prefix['poll']
    else:
        # 1. Find the load poll: the saved scene with the player present.
        idle = spec.get('settle', 120) + sum(step.get('after', 0) for step in spec['steps']) + 400
        first = probe(save, {**base, 'keyRuns': CONTINUE + [[0, 700 + idle]]})
        load = next(t for t, (_, scene, _s, presence, *_r) in enumerate(first['timeline'])
                    if scene == entry['scene'] and presence & 4)
    tick = load + spec.get('settle', 0 if prefix else 120)
    observer = spec.get('observer', OBSERVER)
    commands, address, checks = [], STAGE_BLOCKS, []
    for step in spec['steps']:
        tick += step.get('after', 0)
        data = block_bytes(step['block'])
        address = (address + 3) & ~3
        if address + len(data) // 2 > STAGE_BLOCKS_END:
            raise ValueError('blocks exceed the stage region')
        commands.append({'afterTick': tick, 'op': 'runblock', 'address': address, 'bytes': data})
        # Optional intermediate checks: the observer this many polls after the block.
        checks += [tick + k for k in step.get('observe', ())]
        address += len(data) // 2
    stage = commands[0]['afterTick']
    # Controller input starts after the last block, or after block `inputAfter` when later
    # blocks act on what the input did (their polls then count through the input).
    tail = spec.get('input', [])
    # Idle long enough for blocks scheduled after the input to run, then the tail.
    later = commands[-1]['afterTick'] - commands[spec.get('inputAfter', -1)]['afterTick']
    idle = max(0, later - sum(n for _, n in tail)) + spec.get('tail', 120)
    if prefix:
        cut = first['timeline'][stage][0] + 2
        later = commands[-1]['afterTick'] - stage
        keys = truncate_runs(source['keyRuns'], cut) + tail + [
            [0, max(0, later - sum(n for _, n in tail)) + spec.get('tail', 120)]]
    else:
        # In prefix mode the source movie may end before the last block; only this path
        # needs the frame of the input block.
        last_frame = first['timeline'][commands[spec.get('inputAfter', -1)]['afterTick']][0]
        keys = CONTINUE + [[0, last_frame + 2 - sum(n for _, n in CONTINUE)]] + tail + [[0, idle]]
    movie = {**base, 'keyRuns': keys, 'commands': commands}
    if spec.get('vblanks'):
        # The ROM's lag VBlanks (tools/portcov/vblanks.mjs), recorded before the outcome probe so
        # the port's samples are those of the replayed schedule.
        temp = WORK / 'vblanks' / f'{name}.json'
        temp.parent.mkdir(parents=True, exist_ok=True)
        temp.write_text(json.dumps({'save': {'checkpoint': spec['checkpoint'], 'sha256': entry['sha256']}, **movie}))
        subprocess.run(['node', str(ROOT / 'tools/portcov/vblanks.mjs'), 'record', str(temp), '--write'],
                       check=True, cwd=ROOT, stdout=sys.stderr)
        movie['vblanks'] = json.loads(temp.read_text())['vblanks']
    actors = spec.get('expect') == 'actors'
    describe = sorted(set([stage, *checks])) + [-1] if actors else ()
    result = probe(save, movie, observer, describe)
    close = result['polls'] - 1
    fields = result['fields']
    sample = lambda t: {'tick': t, **dict(zip(fields, result['values'][t]))}
    before, after = sample(stage), sample(close)
    middle = [sample(t) for t in sorted(set(checks)) if stage < t < close]
    # An object the first block creates has no fields before it: open with the first
    # check where every field reads.
    samples = [x for x in [before, *middle, after] if None not in x.values()]
    if samples[-1] is not after:
        raise ValueError(f'{name}: an observer field does not read at the close')
    if actors:
        # The projection's actor list (expectedOutcome) at the stage poll, each check and the close.
        ticks = [*describe[:-1], close]
        movie['expectedOutcome'] = [{'tick': t, 'scene': d['scene'], 'actors': d['actors']}
                                    for t, d in zip(ticks, result['samples']) if t <= close]
        after = movie['expectedOutcome'][-1]
    else:
        movie['outcome'] = {'observer': observer, 'samples': samples}
    # A movie outcome needs the poll schedule: the frames on which the game did not poll.
    polled = {frame for frame, *_ in result['timeline']}
    movie['skipPollFrames'] = [f for f in range(sum(n for _, n in keys)) if f not in polled]
    recipe = {'save': {'checkpoint': spec['checkpoint'], 'sha256': entry['sha256']}, **movie}
    if 'note' in spec:
        recipe = {'note': spec['note'], **recipe}
    report = {'name': name, 'load': load, 'stage': stage, 'close': close, 'fault': result.get('fault'),
              'error': result.get('error'), 'applied': result['applied'], 'staged': result.get('staged'),
              'before': before, 'middle': middle, 'after': after, 'closeScene': result['timeline'][close][1:5],
              'position': result['timeline'][close][5], 'actors': result['timeline'][close][6]}
    return recipe, report, result


def main():
    names = [a for a in sys.argv[1:] if not a.startswith('--')]
    for name in names or sorted(stage_specs.SPECS):
        recipe, report, result = build(name, stage_specs.SPECS[name])
        print(json.dumps(report))
        if '--entered' in sys.argv:
            print(json.dumps(result['entered']))
        if '--write' in sys.argv:
            path = ROOT / 'tools/portcov/recipes' / f'staged-{name}.json'
            path.write_text(json.dumps(recipe, indent=1) + '\n')
            print(f'wrote {path.relative_to(ROOT)}')
            # The ROM's solar timer interrupts, part of every movie recipe (tools/portcov/solar_irqs.mjs).
            subprocess.run(['node', str(ROOT / 'tools/portcov/solar_irqs.mjs'), 'record', str(path), '--write'],
                           check=True, cwd=ROOT, stdout=sys.stderr)


if __name__ == '__main__':
    main()
