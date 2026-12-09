"""stub_patch.py SRC FUNC OUTDIR [BODY]: write OUTDIR/stub.patch replacing FUNC's body (default: empty,
or 'return 0;' for a non-void function) in SRC, for port/build_game.py --source-patches
OUTDIR (a stub experiment: notes/diff9_2026-12-09.md, tools/portcov/stub_check.mjs)."""
import difflib, re, sys
from pathlib import Path

src, func, outdir = sys.argv[1:4]
text = Path(src).read_text()
m = re.search(r'^([A-Za-z_][^\n;]*?\b' + func + r'\s*\([^)]*\))\s*\{', text, re.M | re.S)
start = m.end() - 1
depth = 0
for i in range(start, len(text)):
    depth += {'{': 1, '}': -1}.get(text[i], 0)
    if depth == 0:
        end = i + 1
        break
body = sys.argv[4] if len(sys.argv) > 4 else ('' if m.group(1).lstrip().startswith('void') else 'return 0;')
new = text[:start] + '{ ' + body + ' }' + text[end:]
Path(outdir).mkdir(parents=True, exist_ok=True)
diff = difflib.unified_diff(text.splitlines(True), new.splitlines(True), 'a/' + src, 'b/' + src)
Path(outdir, 'stub.patch').write_text(''.join(diff))
print(Path(outdir, 'stub.patch'))
