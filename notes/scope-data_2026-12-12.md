# Distinguishing a source mismatch from a misplaced data reference

Tags: #compiler #matching #scope #tooling 080718D8 0824E0D8

`SceneActorRegistry_RestoreActorDefaults` was an independent test.
Stock `tools/check.py --match-only` matched 984 B of code and 10 B of
string data plus two padding bytes. Scope reported two mismatches.
The pool word at 08071C90 was an ABS32 relocation against anonymous
`.rodata`. The byte-only path could not locate it. The diagnostic
linker then put it just after the target text at 08071CB0, while the
unit owns 0824E0D8 in `symbols/c_rodata.csv`.

Use the real source path, especially for multi-function units. When
the first difference is the address of a string, array or function
table, compare the three paths before changing your C.

```sh
p=build/venv/bin/python
f=SceneActorRegistry_RestoreActorDefaults
s=src/scene/actor/registry/$f.c
$p tools/scope/scope.py "$s" "$f"
SCOPE_LINK=1 $p tools/scope/scope.py "$s" "$f"
$p tools/check.py --match-only "$s"
```

Scope now checks the contents and placement of the data sections
reachable from the requested code. It follows absolute references in
the data itself, such as Thumb handler tables. A changed destination
can leave every code byte unchanged. Changing the string to another
of equal length failed the fast compile, the linked diagnostic and
both the evaluator and stock verification in matchsearch. When the
diagnostic compilation might have removed earlier string definitions,
it retries with the whole unit. The byte-only path reports unresolved
if its partial compilation cannot account for the complete referenced
section. Stock `tools/check.py` still checks all sections of the unit.

## Coverage and cost

In the December 12 tree, select non-player C units with a tracked data
range, fewer than 3000 characters, the basename in the source and a
`static` or `const` declaration. Sorted by path, every fifth file was
used during development. The rest were tested once the relocation logic
worked on the first group. One prefix compilation and assembly per
function, then two placements of the same object, with and without
data ownership. Timings here include both placements.

| Group | No ranges supplied | With data verification | Elapsed |
|---|---:|---:|---:|
| Development | 3 exact, 28 unresolved | 31 exact | 1.82 s |
| Held out | 7 exact, 115 unresolved | 122 exact | 5.48 s |

These count successful fast placements on existing code. They do not
measure new source matches or claim that every linker fallback was
wrong. Separate full `tools/check.py`, Scope with GNU ld and normal
Scope checks agreed on every 21st held-out case and the original
registry function. Synthetic tests cover equal-length edits, sections
with invalid padding, a changed owner, shadowed names, relocation
addends, cycles and malformed records.

To repeat on a prepared tree, run from the repository root. The
selection follows the checkout, so counts can change.

```sh
PYTHONPATH=tools/scope build/venv/bin/python - <<'PY'
from collections import Counter
from pathlib import Path
import re
import time
import scope
import fast

owners = {row.split(",")[-1] for row in Path("symbols/c_rodata.csv").read_text().splitlines()
          if row.startswith("08") and "/player/" not in row}
files = []
for path in sorted(map(Path, owners)):
    text = path.read_text()
    if (len(text) < 3000 and re.search(r"\b" + re.escape(path.stem) + r"\b", text)
            and ("const " in text or "static " in text)):
        files.append(path)

for development in (True, False):
    totals = Counter()
    start = time.perf_counter()
    for i, path in enumerate(files):
        if (i % 5 == 0) != development:
            continue
        name = path.stem
        client, pre, own, knobs = scope._fast_session(str(path), name, {}, True)
        job = client._start(pre, own, knobs, False, False)
        assert job.asm, job.error
        obj, error = client._assemble(client.fixup(job.asm), False)
        assert obj, error
        a = scope.off(client.address)
        want = scope.rom_bytes()[a:a + scope.inventory()[2][name]]
        outcomes = []
        for spans in (None, client.sections):
            code, _, _, missing = fast.place(obj, own, client.rom_syms, client.address, spans)
            outcomes.append("unresolved" if missing else "match" if code == want else "diff")
        totals[tuple(outcomes)] += 1
        client.close()
        scope._FAST.clear()
    print(development, totals, round(time.perf_counter() - start, 3))
PY
```
