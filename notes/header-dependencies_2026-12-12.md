# Rebuilding after an include change

Tags: build, port, headers, cache, Vanargand, dependencies

A private experiment renamed the unused member `unknown28` in
`include/bosses/vanargand/vanargand_pair_attack.h`. It changed no
code. The 102 game units that read this particular header are a small
part of the project. Both builders used to key every object on every
header, so this single edit invalidated all of them.

The stock and Wasm builders now re-resolve literal quoted includes on
each invocation. Search begins next to the source as compiled (next to
the **prepared** file in the port). For each nested header it begins
next to that header. Adding an earlier file with the same name changes
the key, even if its contents are the same. Hash the paths and contents
of the entire closure, including inactive branches. Cycles terminate at
the first repeated path. Header contents are shared within one invocation.
As with the existing build, use an isolated checkout and keep inputs
stable while it runs.

The compiler gets the last word. A unit earns a reusable stamp only if
the compiler's own `-MD` file lists no inputs outside this set.
A missing file, a macro include, time-dependent built-ins, angle brackets,
or an unreadable dependency file leave that unit uncached. The same goes
for port source overlays and nonstandard preprocessor options. The port
still hashes the entire address map, performs the whole-program ABI pass,
and links. Full ROM builds still run the linker, compare the image, and
check for uncovered tails and literal addresses.

## Local measurement

On the same checkout with generated assembly already current, run
`BUILD_JOBS=3 make PY=build/venv/bin/python` and
`build/venv/bin/python port/build_game.py -j 3`. Warm each build, rename
the member, run it again, then run with no further change. Restore the
name afterwards. The measurements below are single wall-clock samples
on a shared host. Times include the full command. Count actual output
writes using the nanosecond modification times of C objects and stage
one LLVM files, independently of the content keys.

| Action | Before | After | Files rewritten before → after |
|---|---:|---:|---:|
| ROM, field renamed | 102.71 s | 16.51 s | 5,972 → 102 |
| ROM, unchanged | 14.03 s | 13.56 s | 0 → 0 |
| Wasm, field renamed | 73.07 s | 16.90 s | 5,991 → 118 |
| Wasm, unchanged | 14.47 s | 14.43 s | 0 → 16 |

The 102 rebuilt game units in each case exactly equal the set reported by
`tools/header_dependents.py`. Sixteen additional Wasm runtime units use
system headers and take the conservative path on every invocation. The
first run after changing the key format took 119.01 s for the ROM and
76.55 s for the port. That run rebuilt all C objects and all stage one IR.
A global include or a new toolchain can still cost that much. The ROM
passed comparison each time. All Wasm builds produced the same SHA-256,
`bf1d5ebf2c1799a88cc944059abf94226bb8b04aaaf3b54df5ed81a75a696a45`.

`tests/tools/test_header_cache.py` exercises preserved timestamps, deletion,
cycles, new shadows, forced includes and compiler vetoes.
`tests/tools/test_build.py` also uses the real preprocessor, compiler
and assembler when installed, verifies that changing a nested header
changes the object, then removes the header and checks that failure
leaves no reusable stamp.
