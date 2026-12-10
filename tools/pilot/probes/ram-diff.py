"""Diff two ram-dump.mjs dumps word by word: ram-diff.py A.bin B.bin [MAX]. Prints runs of
differing words (address, count, first values) so a stub's lasting effect can be located, each
with the task below it in A's task list (tasks_POLL.json beside A.bin) and the offset into it."""
import json, os, struct, sys
a, b = (open(f, 'rb').read() for f in sys.argv[1:3])
cap = int(sys.argv[3]) if len(sys.argv) > 3 else 40
def addr(i):
    o = i * 4
    return 0x02000000 + o if o < 0x40000 else 0x03000000 + o - 0x40000
wa, wb = struct.unpack(f'<{len(a)//4}I', a), struct.unpack(f'<{len(b)//4}I', b)
runs, i, n = [], 0, len(wa)
while i < n:
    if wa[i] != wb[i]:
        j = i
        while j < n and (wa[j] != wb[j] or (j + 1 < n and wa[j + 1] != wb[j + 1])):
            j += 1
        runs.append((i, j))
        i = j
    i += 1
print(len(runs), 'runs,', sum(wa[k] != wb[k] for k in range(n)), 'words')
tfile = os.path.join(os.path.dirname(sys.argv[1]), 'tasks_' + os.path.basename(sys.argv[1]).replace('.bin', '.json'))
tasks = sorted((int(t['task'], 16), t['update'], t['list']) for t in json.load(open(tfile))) if os.path.exists(tfile) else []
def owner(a):
    below = [t for t in tasks if t[0] <= a]
    return f'{below[-1][1]}+{a - below[-1][0]:#x}' if below and a - below[-1][0] < 0x10000 else '-'
for s, e in runs[:cap]:
    print(f'{addr(s):08X} +{(e - s) * 4:#x} {owner(addr(s))}', ' '.join(f'{wa[k]:08x}/{wb[k]:08x}' for k in range(s, min(e, s + 3))))
