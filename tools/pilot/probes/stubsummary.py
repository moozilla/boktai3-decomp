"""One line from a stubtest.py pair result: verdict, kind, first changed sample, hits."""
import json
import sys

try:
    d = json.load(open(sys.argv[1]))
except (OSError, ValueError) as e:
    print('error', e)
    sys.exit(0)
rows = d if isinstance(d, list) else [d]
for r in rows:
    print(' '.join(str(r.get(k)) for k in ('verdict', 'kind', 'changed', 'hits')))
