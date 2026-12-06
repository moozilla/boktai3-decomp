# Housekeeping, second pass (2026-12-06)

Tags: #process #tooling

Lane `claude/wk-house2`, branched from `main` at 6fbb08275f (PR 1125). Follow-ups from
[housekeeping](housekeeping_2026-12-06.md) and [naming](naming_2026-12-06.md).

## 1. Node tests in `tools/test_all.py`

`tools/test_all.py` now also runs every `.mjs` under `tests/`, `tools/` and `port/` that imports
`node:test`, one `node --test` per directory, and prints node's counts. Without `node` on PATH it
prints `SKIPPED node tests (N files in M directories): node is not on PATH` and goes on. The ten
files: `port/tests/rom_reference.mjs`, `port/tests/tick_samples.mjs`, `tools/autopilot/movie-index`
and `story-skills`, `tools/pilot/test.mjs`, `tools/portcov/measure`, `movie_outcome`, `replay`,
`romcache`, `tools/testbench/test.mjs`. All pass (node 19 counts one test per file).

## 2. A fresh emulator harness in worktrees

Cause: `tools/worktree.sh` linked every worktree's `tools/emu/harness` to the main checkout's
binary (built 2026-10-22, no `tick`/`holdt`), and the tests fell back to it.

* `tools/emu/harness_path.py`: one resolver. `$BOKTAI3_HARNESS`; else `build/emu/harness`, which
  it first brings up to date with `make -f tools/emu/Makefile build/emu/harness` when
  `harness.c` or `portcov_projection.h` is newer (under a second); else `tools/emu/harness`. Shell:
  `HARNESS=$(python3 tools/emu/harness_path.py)`. Used by `tools/emu/test_key_ticks.py`,
  `port/tests/run_boot.py`, `run_rtc.py`, `tools/whoruns.py`, `tools/studio/forge.py` and
  `tools/shift_test.sh`. The node side (`tools/autopilot/lib/rom.mjs`,
  `tools/testbench/replay.mjs`) already preferred `build/emu/harness`.
* `tools/emu/Makefile`: `build/emu/harness` is compiled to `build/emu/harness.tmp` and renamed, so
  a running harness is never overwritten. The two lane9 diagnostics that reuse that rule's compile
  line now pick the line naming `harness.c` instead of the last line.
* `tools/base.sh`: after the ROM build it builds the base's `build/emu/harness`; `tools/base.sh
  harness` builds only that (make's rule: only when `harness.c` is newer).
* `tools/worktree.sh`: links `tools/emu/harness` to the base's `build/emu/harness` when the base's
  `harness.c` and `portcov_projection.h` equal the worktree's and the binary is newer; else the
  main checkout's binary, with a note that scripts build `build/emu/harness` on first use. A rerun
  of `--here` re-points an old link.

Checked against a scratch base (`B3_BASE=...`): matching sources link the base build; a changed
`harness.c` falls back with the note. The main checkout's binary and `~/git/b3-base` were not
touched. The base is at 7fc9be974b, whose `harness.c` differs from main's, so today every worktree
still falls back (and then builds its own on first use).

**Orchestrator, once, after this branch is on main and no worker is using `../b3-base`:**
`tools/base.sh` (refreshes the base to origin/main, builds the ROM and now the harness). New
worktrees then link a current harness; old ones get it with `tools/worktree.sh --here`.
The stale `~/git/boktai3-decomp/tools/emu/harness` can stay; nothing prefers it any more when a
local or base build exists. (`make -C tools/emu harness` in the main checkout would refresh it.)

## 3. `Vanargand_Nudge*`

081A5394-081A55A3 is a contiguous run of four functions directly before
`Vanargand_ResetPaletteTransition` (081A55A4, already in `src/bosses/vanargand/`), after
`DamageNumberDisplay_ShowWithDefaultScale` (081A5360) at the end of the Hresvelgr files. Their
callers are Vanargand's, so they moved: `symbols/source_files.csv` rule and path to
`src/bosses/vanargand`, then `tools/reorg.py --rename --apply` (also updated
`symbols/function_renames.csv`), `make disasm`, `tools/subsystems.py --regroup` (no change: the
report range already starts Vanargand at 081A5360). `make`: `build/boktai3.gba: OK`.

## 4. Linter

`tools/concessions.py` on main after today's merges: 2 errors (the `gSceneLinkList` volatiles),
5,099 warnings, steering debt 4,940: no rise from the naming lane.

`StatusScreen_FadeAndExit`: the cleanup lane cleared a single-use-macro error by calling
`PALETTE_EXTRACT_CHANNEL` (`do { (out) = (color) & (mask); } while (0)`) for all three channels.
The loop is load-bearing. Variants scored with `scope.py try`:

| Form | Result |
|---|---|
| plain `(color & mask) * factor` for all three | 20 ROM / 20 draft differ |
| separate `red`/`green`/`blue` locals, no loop | same |
| `blueMask` dropped (literal 0x7C00) | 20 / 14 |
| `static inline int Palette_ExtractChannel(c, m)` | 43 / 47 |
| one `do { } while (0)` around all three, or around everything | 49 / 49, 20 / 14 |
| `do { blue = color & blueMask; } while (0)` alone | MATCH |

`AGBCC_LOOP_TRACE=1` shows why: without the inner one-pass loop, loop.c strength-reduces the
`buffer[bank * 16 + i]` address (giv insn 100, benefit 12) and then reverses the `i` loop; the
ROM steps neither. The nested loop note stops strength reduction of the inner loop altogether.
I found no ordinary C with that effect, so the function keeps the macro.

What changed is the linter. It counted statement macro uses by site, so any one-statement
wrapper got past `single-use-macro` by being called twice in one function. Now
`tools/statement_macros.py` counts a wrapper around one plain statement (no control flow, one
`;`) by the functions that use it, and a use inside another macro's `#define` counts on its own.
Multi-statement macros (`Axe_ApplyAttack`, `ARMOR_BRANCH_FACING_*`) are still counted by site.
Test: `tests/test_statement_macros.py`.

The result is **33 errors** (was 2): 31 `single-use-macro` sites of 11 wrappers in 11 units that
were counted as concession-free. `PALETTE_EXTRACT_CHANNEL` (status_screen_fade.c),
`FLICKER_CAPTURE_LOOKUP`, `SERIAL_QUEUE_TAIL`, `ARMOR_ROUND_GRID_COMPONENT`,
`LUN_READ_CONTACT_FLAG`, `SCALE_AXIS` (skeleton_main.c), `VORN_CENTER_COORDINATE`, `SCALE12`
(PileDriverRig_TickWandering.c), `DUST_SAMPLE_ADDRESS` (puzzle_blocks.c, 9 sites),
`NAV_MESH_GET_NODE`, `SET_CHILD_SCRIPT` (tutorial_otenko.c). Warnings are unchanged (5,099).
PROGRESS.md's concession-free count drops by those functions at the next regeneration. Each
needs a real fix (no wrapper) in a later lane, or a `concession-ok(single-use-macro)` that argues
the original had it.

## 5. Results

`build/venv/bin/python tools/test_all.py`: all directories pass.

```
tests                 696 tests OK
tests/tools           294 tests OK (skipped=5)
tools                   6 tests OK
tools/emu               2 tests OK
tools/live_translation  9 tests OK
tools/portcov          20 tests OK
node port/tests        2 files pass
node tools/autopilot   2 files pass
node tools/pilot       1 file pass
node tools/portcov     4 files pass
node tools/testbench   1 file pass
All test directories passed.
```

`build/venv/bin/python tools/done.py` (PROGRESS.json not regenerated on this branch):

```
1. Matching
  PASS   functions byte-identical, no concession (PROGRESS.json)  11,810 / 11,810
  PASS   #ifdef NONMATCHING drafts in src/                       0
  OPEN   linter errors                                           33 (single-use-macro 31, volatile 2)
2. Source quality
  OPEN   A: objectionable warning uses, unexcused                529 at 365 places
  PASS   B: literal-local 1,694; literal-param 2,876; steering debt 4,940 (all <= frozen)
3. Source port
  OPEN   agreed of the one-console reachable functions           8,776 / 10,708 (81.96%)
  PASS   ledger replays that differ from the ROM                 0 (1 differ, 1 a control)
4. Names and data
  PASS   sub_XXXXXXXX 0; RAM gUnk_ 0
  DECIDE ROM tables still named gUnk_08...                       805
  OPEN   ROM data without scripts that round-trips               79.77%
4 OPEN items.
```

`make`: `build/boktai3.gba: OK` (after the Vanargand move).
