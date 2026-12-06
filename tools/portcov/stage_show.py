"""Print a stage_recipe.py report line compactly: the run summary and every observer sample.

    build/venv/bin/python tools/portcov/stage_recipe.py NAME | python3 tools/portcov/stage_show.py
"""
import json
import sys

for line in sys.stdin:
    try:
        r = json.loads(line)
    except ValueError:
        print(line.rstrip()[:2000])
        continue
    if not isinstance(r, dict) or 'before' not in r:
        continue
    print({k: r.get(k) for k in ('name', 'load', 'stage', 'close', 'fault', 'error', 'applied', 'closeScene', 'position')})
    for s in [r['before'], *r.get('middle', []), r['after']]:
        print(' ', s)
