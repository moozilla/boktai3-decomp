# Measuring a complete agbcc investigation

Tags: #matching #compiler #scope #tooling 080BB61C 081BD854 081D07D8 081E9E44

Run from a prepared checkout with the project toolchain, ROM, symbols
and diagnostic compiler. The benchmark creates a private draft under
`build/scope`. No game source is edited.

```sh
build/venv/bin/python -m tools.scope.benchmark
```

For a different unit give a function name followed by one or more C drafts
that still find their includes under `build/scope`. To measure one real
command with counters, use

```sh
SCOPE_STATS=1 build/venv/bin/python -m tools.scope.scope build/draft.c FUNC probe
```

## Wall time and work

The default case is Tutorial Otenko at 081E9E44. It changes just the
orientation store in the matching unit, then restores it and changes
the first test instead. Finally it restores the matching C. All three
edits replace the same file. See the [source and diagnosis](scope-inverse_2026-12-12.md).

Each time below includes launching another CLI process, preprocessing,
diagnostic work and formatting the result. Off and repeated are medians
of three in seconds. First is one enabled request after the preceding
commands and can benefit from work they already did. The ordinary resident
service was available. Machine load and a cold service affect wall time.

| Draft | Command | Reuse off | First | Repeated |
|---|---|---:|---:|---:|
| Store | diff | 0.495 | 0.488 | 0.173 |
| Store | inverse | 0.995 | 0.768 | 0.500 |
| Store | probe | 7.299 | 2.506 | 0.662 |
| Test | diff | 0.506 | 0.346 | 0.202 |
| Test | inverse | 1.038 | 0.601 | 0.473 |
| Test | probe | 7.533 | 2.521 | 0.648 |
| Exact | diff | 0.457 | 0.294 | 0.162 |

Both probe cases executed the same decisions in all three modes. With
reuse off each required 2 complete diagnostic compiles, 1 trace compile,
97 byte-only compiler forks and 99 assemblies. On the first enabled
probe after the other commands those counts became 0, 1, 94 and 51.
Repeating the probe took one trace compile and no assembly. The trace
still supplies the actual candidate list.

On the first test edit, `inverse` made 2 complete diagnostic compiles,
4 byte-only forks and 3 assemblies. It identified and verified a C edit
matching all 892 bytes, including a counterfactual PRE experiment. The
broader probe explored different decisions and had no complete solution.
Even the repeated inverse needed a full compile and 3 byte-only forks to
test and analyze its private edited source.

## Where the time went

* The debug fork keeps line notes through optimization and omits the
  final DWARF serialization when its client only asks for bytes.
* Exact post-fixup assembly can share an object. A fresh CLI invocation
  still runs preprocessing. Its compiler artifacts are keyed by the
  source, toolchain, flags, controls and other inputs. The cache stores
  no match decision. Placement and ROM comparison run again.
* A resident owner can pass an idle compiler's two pipes to another CLI
  process with the same parser prefix and flags. A busy or damaged
  compiler cannot be passed to another client. Edited function bodies
  run in new compiler children.
* Independent controls with the same source and flags can overlap
  compilation with assembly and scoring. One request travels ahead of
  the current result. No additional compiler is started for overlap.
  Earlier runs with prefix reuse but serial controls took 3.414 and
  3.289 seconds for the first probes and 1.024 and 1.021 on repeats.
  The current figures include both overlap and faster comparison.
* The disassembly cache holds one instruction window at one ARM or
  Thumb address. Its literal and branch destinations still depend on
  this function and are resolved anew. When two listings have an
  identical suffix, weighted LCS traceback takes those final diagonals
  first on a tie. Removing that suffix from the dynamic program is safe.
  A repeated prefix has no such guarantee.

## Checks and limits

The benchmark compares command status, text apart from the elapsed
compile timer, and actual compiler artifacts, including object bytes,
assembly, source markers, allocator records and every ordinary pass dump.
Separately, the raw results of 204 requests across five cases agreed
with reuse off, first enabled and repeated. This checked SHA-256 of each
placed function, data ranges, flags, individual controls and ten full
`probe` and `pre` reports. Other controls changed header content while
preserving size and mtime, changed symbols and placement, reused a path
for another source, interrupted a reader and rebuilt a compiler.

Cache misses can cost more than recomputation. Use `SCOPE_REUSE=0` as
a control, `SCOPE_SHARE_PREFIX=0` for private parsers or
`SCOPE_PIPELINE=0` for serial decisions. Stock builds and independent
verification never depend on the diagnostic store. A suggested source
edit always needs review for equivalence and stock validation.
