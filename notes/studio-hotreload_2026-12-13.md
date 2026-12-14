# Studio hot reload: C edits in the running game

Tags: #studio #port #mcp #play #hotreload #wasm

## Hand-off

Branch `claude/wk-studio-hotreload` (from main 84bcfec5b4). An agent (or a person in the
new **C** tab of Play and edit) can change a game C function and run it in the game that is
already playing, from the same frame, with no reload. Over real MCP stdio the time from the
`studio_apply_c` call to the game running the new code was 1.6 to 2.7 s in three runs (a
real build each time; cached builds 0.9 s). Undo is 0.05 to 0.14 s. Restore and rewind work
across a swap. The proof is `tests/tools/test_studio_hotreload.py` (opt-in with `--emu`):
the player walks 240 units in 30 frames, 330 after the edit, and 240 again after the undo,
all in one session. Successor: carry the code version into new boots (opening a checkpoint,
a project or a trial boots the unedited game today) and into `studio_session show`.

## Where the 24 seconds went

A no-op `port/build_game.py` run on this machine (load 7 to 10) took 18 s:

| Stage | Seconds |
|---|---|
| Setup: header mirror, readelf of the ELF, address map | about 3 |
| Stage 1: hash 5,991 units, all cached | 2 |
| Stage 2: whole-program ABI pass (scan every unit, rewrite every unit) | 11 |
| Stage 3: all objects cached | 1 |
| Link (wasm-ld, 6,055 objects) | 0.3 |

The 24 s in the check note was this plus one unit's compile. Only stage 2 needs every
unit, and only for facts a function-body edit does not change: who defines what, call
signatures, code addresses and the numbering of static code. Linking is already fast, so
no prelinked base, side module or table patching was needed.

## What was built

* **`port/hot_build.py`.** The full build now pickles its whole-program view
  (`build/port/game/hot-context.pickle`, 7.5 MB, 0.05 s to load). The hot builder runs
  stages 1 to 3 for just the edited units against it and relinks every cached object with
  `--import-memory`. It refuses (as "full reload needed") a changed signature, a new or
  removed external function, or a changed set of code addresses. The edits are kept under
  `build/port/hot/VERSION/edits/`, and `src/` is never written. In Studio it runs as a
  persistent child process (`--serve`): inside Studio's own interpreter, a build during
  the startup indexing took 9 s instead of 0.6 s.
  `build_game.py`'s per-unit stage 1 and stage 2 steps are factored into `emit_ir` and
  `rewrite_unit`. That refactor left `game.wasm` byte-identical (SHA-256 `ad0a1c95…`
  before and after). The new `port_game_continue` export then changed it.
* **`port/core/wasm_layout.py`.** A new module may take over only if the data section,
  the globals, the table and the function-pointer table (by function name) are unchanged.
  It also compares every data and BSS symbol's address and size from a `-Map` of the link
  against the unedited relink. The first version missed a `static` local: BSS isn't in the
  data section, so the sections stayed byte-identical while every later BSS variable
  shifted 4 bytes. The test edit is now refused with the variable's name.
* **`port/web/hot-swap.mjs`, `port_game_continue`.** The game's state is all in linear
  memory, but the wasm call stack belongs to the instance. The worker fetches and compiles
  the new module synchronously, because it never returns to its event loop. It instantiates
  the module on the same `Memory`, saving and writing back the data and BSS range that
  wasm-ld's `__wasm_init_memory` start function rewrites. It then arms an exit hook on
  `TaskSystem_RunFrame`. The old code finishes the frame, and when that function returns to
  `AgbMain`'s endless loop (no game function on the wasm stack), the hook import throws.
  `runGame` catches it, swaps the exports into the shared `ex` object, restores the shadow
  stack pointer (4194288) and calls `port_game_continue`, which is the same loop.
  Everything that can fail happens before the old code is released.
* **The director.** It bookmarks the frame before the swap and restores it on the new
  code's first frame, so the new code starts from the frame the player saw. The restore's
  stack-depth check passes. Every frame records its code version. Restoring or rewinding
  to a frame with another version swaps that code back first, so restoring the `undo`
  frame is a full undo in time.
* **Studio and MCP.** `tools/studio/play/hotc.py` (`/api/play/c/{source,build,export}`,
  `/play/hot/VERSION.wasm`) and `hotc.mjs` (the C tab, and the actions `c_source`,
  `apply_c`, `revert_c`, `export_c`). There are four tools: `studio_c`, `studio_apply_c`
  (`find`/`replace` or whole `source`, `preview`), `studio_revert_c` and
  `studio_export_c` (`keep: true` is the only path that writes to `src/`). Each build runs
  `tools/check.py --draft` on the edited files in parallel and reports `matchesRom`.
* **Docs.** "The C loop" in `tools/studio/README.md`, a recipe in the Play guide, and a
  paragraph in `port/README.md`.

## Timings (three runs, real MCP, 2026-12-13, load 7 to 9)

Each run started its own Studio and headless Chrome on 0070.sav and changed
`movementLoadPercent) * 12, 100)` to a new factor (71, 72, 73), so every build was real.
"MCP" is the client-measured time of the tool call. The server stages are inside it.

| Run | MCP apply | c→IR | ABI | IR→wasm | link | layout | check.py (parallel) | swap in worker | settled apply |
|---|---|---|---|---|---|---|---|---|---|
| 71 | 2.72 s | 0.42 | 0.01 | 0.09 | 1.74 | 0.08 | 0.77 | 308 ms (fetch 292) | 2.43 s |
| 72 | 1.55 s | 0.15 | 0.01 | 0.03 | 1.19 | 0.08 | 0.83 | 24 ms (fetch 8) | 2.20 s |
| 73 | 1.87 s | 0.15 | 0.01 | 0.03 | 1.38 | 0.09 | 0.74 | 77 ms (fetch 60) | 1.93 s |

In the worker the swap costs: fetch 7–300 ms (Studio's Python server, slow while it
indexes), compile 7–9 ms (lazy tier-up), instantiate 3–5 ms, the rest of the frame under
the old code under 1 ms, and the hand-over plus the frame restore 3 ms. Undo
(`studio_revert_c`) took 0.14, 0.05 and 0.12 s. Applying the same edit again (cached build)
took 0.9 s, which is the check.py time. "Settled" is a second uncached edit 25 s later in
the same session.

Through the CLI with an idle Studio the server build is 0.5–0.6 s, with link 0.35 s.
In the test runs, the link inside the session took 1.2–1.8 s. I didn't find why. It isn't
the interpreter lock, since it is a subprocess, and I suspect contention with Chrome and
check.py. The full build stays the only way to change layout. Its no-op time is unchanged
(18 s).

## What survives a swap, and what doesn't

Survives, because it is all in the shared memory or in JavaScript: GBA RAM, VRAM, OAM,
palette and I/O registers; the port's hardware model (timers, interrupts, sound mixer,
EEPROM, RTC, hook state); the shadow stack; the frame number; kept frames and the rewind
history; script, text and reward edits; mods; the pairing and the page.

Doesn't survive: the wasm call stack. It isn't needed, because the swap point is the main
loop. The old code also finishes the frame it was in, and that frame is then replaced by
the bookmark. The code version doesn't carry into a new boot: opening a checkpoint,
project, trial, take retry or `show` runs the unedited game.

## Limits

* Code-only changes. A struct size, a global, a static, a string literal, a signature, or
  adding or removing a non-static function is refused with a reason. The fix is a full
  `port/build_game.py` and a reload.
* Only `src/` game units can be edited, not the `port/` runtime.
* If the game is inside a nested VBlank wait (not back in the main loop by the end of the
  frame), the swap is refused and the frame restored; step and retry. I didn't meet one.
* Up to eight compiled versions stay in the worker. Older ones are fetched again (Studio
  keeps 24 builds on disk).
* The headless node session (`port/agent/session.mjs`), the recorder, trace and watch
  builds have no hot reload.

## For the Fable list

* `studio_export_c {keep: true}` lets an MCP client write into `src/`. The brief allows it
  on request. Should the MCP server expose it at all, given its "no files" stance?
* The swap restores the pre-swap frame, so the remainder of that frame re-runs under the
  new code. The wasm locals of `TaskSystem_RunFrame`'s list walk come from the new
  instance's first frame, not the bookmarked one. The rewind has always made this
  assumption; a task added to list 0 during that one frame would be walked differently.
* Commit attribution: the brief says to write "Claude Fable 5.2". I wrote the model that
  did the work (Opus 5.5).

## Not checked

* A visible window, and the C tab in a person's tab beyond one apply and undo in the
  in-app browser.
* Whether a C edit to a `const` table in a game unit reaches the port. Game data is bound
  to ROM addresses, so it may read the cartridge bytes instead.
* Two tabs editing C at once. They share the build directory; each tab tracks its own
  version.
* `tools/test_all.py --emu` as a whole. I ran only the new emulator test, three times plus
  two debugging runs.
