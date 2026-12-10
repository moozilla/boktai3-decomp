"""Every ROM word (aligned or not, with and without the Thumb bit) equal to each address,
and every occurrence in the files under the given extra directories (decompressed data)."""
import os, struct, sys
rom = open('baserom.gba', 'rb').read()
addrs = {}
for arg in sys.argv[1:]:
    if '=' in arg:
        n, a = arg.split('=')
        addrs[n] = int(a, 16)
extra = [a for a in sys.argv[1:] if '=' not in a]
blobs = [('ROM', rom)]
for d in extra:
    for root, _, files in os.walk(d):
        for f in files:
            p = os.path.join(root, f)
            if os.path.getsize(p) < 64 << 20:
                blobs.append((p, open(p, 'rb').read()))
for n, a in addrs.items():
    hits = []
    for name, data in blobs:
        for v in (a, a | 1):
            b = struct.pack('<I', v)
            i = data.find(b)
            while i >= 0:
                where = hex(0x08000000 + i) if name == 'ROM' else f'{name}+{i:#x}'
                hits.append(f"{where} {'aligned' if i % 4 == 0 else 'unaligned'} {v:08X}")
                i = data.find(b, i + 1)
    print(n, f'{a:08X}', len(hits), hits)
