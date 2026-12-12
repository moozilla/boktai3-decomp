# Causeway

Run a grid of controller inputs from one source-port checkpoint. Open the resulting HTML directly to compare timelines, regroup outcomes, inspect omissions and export replay certificates. The page works offline. New measurements run in Node.

## Installation

Place this directory at `tools/causeway` in the decomp repository. Use a recent Node.js with built-in ESM, WebAssembly and `util.parseArgs` (tested on 19.7). No npm packages are needed. Run the commands below from the repository root.

For live measurements supply your own `baserom.gba`, an 8 KiB battery (default `tests/saves/ShinBok2.sav`) and a matching source-port build. The defaults are `build/port/game/game.wasm`, its sibling `trace.json` and `build/port/agent/types.json`. The runner uses the repository's session host and menu helpers. Override with `--input DIR` for a bundle containing `game/game.wasm`, `game/trace.json` and `types.json`, or use `--wasm`, `--trace` and `--types`. Pass `--root REPO` when running from a separate copy.

## CLI

Keep reports, replay JSON, CSV, game files and custom notes local under an ignored directory. The viewer embeds the plan and measured data. Use distinct output paths with existing parent directories.

```sh
nice -n 19 node tools/causeway/run.mjs --example combo --out build/causeway.html --json build/results.json
nice -n 19 node tools/causeway/run.mjs --fields 'gPlayers[0].statModifierContext'
nice -n 19 node tools/causeway/run.mjs --print movement > build/plan.json
nice -n 19 node tools/causeway/run.mjs --plan build/plan.json --out build/movement.html
nice -n 19 node tools/causeway/run.mjs --render build/results.json --out build/review.html
nice -n 19 node tools/causeway/run.mjs --replay build/replay.json
```

Select B by clicking a cell and pin A with Shift-click. Use **Export B** to save the certificate for `--replay`. Swap to check A too. Repeat the original input and save options. **Design a sweep** exports an editable plan. `--render` checks the record structure and shared input prefixes without running the game. Rerun old multi-watch records lacking explicit column order.

- Default boot uses Continue. For a recorded start use `--movie FILE --save FILE.sav [--at N]`. The cut consumes slots 0 through N−1, then `settle` and fixed `prefix` holds run before sampling. Replay reuses the cut. Use ordinary Pilot movies with fixed UTC time, whole seconds from 2000 through 2099, and optional solar pairs. Running clocks, RTC faults, interrupt schedules, lag schedules and link peers are unsupported.
- Each axis has numbered offsets, button lists or `null` (Off). Steps accept `at`, optional `frames` (default 1) and `keys`. Use sums such as `x+y` for timings. Off omits a dependent step. Overlapping holds combine. The control keeps fixed steps. The default `--budget 60000` counts callbacks including setup, repeats and cold verification.
- Watches end in typed scalars. Null pointers yield missing samples. An unreadable intermediate stops the sweep. Group by `end`, `max`, `min`, `changes`, `path`, or use a numeric `value` with `first`, `entries` or `duration`. Entries count transitions after the fork. Duration counts completed frames. Path drops repeated values.

## What the study can establish

Slot +0 follows the initial sample. Its earliest possible effect is boundary +1. A VBlank input slot need not coincide with a game poll. The runner checks the Wasm digest against the trace manifest, compares common input prefixes, repeats the control and cold-replays one selected run. Other branches use a snapshot. The type digest covers the schema and symbols apart from the cache stamp. It cannot independently tie those layouts to a particular Wasm build. A saved report is editable and unsigned.

Results describe watched fields in this build, battery and window with video disabled. They do not establish hardware agreement, causal mechanisms or behavior outside the grid. Identical masks reuse a trace. Omissions remove steps at fixed timings from selected original groups only.

- Combo labels interpret peak counter and entries into mode 3. Inspect the starting state, phase path and buffer. Try `--plan tools/causeway/plans/combo-control.json` for independent absolute tap times and both Off margins.
- An endpoint can hide a return to the starting position. Use `--plan tools/causeway/plans/movement-control.json` to compare Right with and without B against each row's baseline. Check full X/Z histories. Raw keys are active-low and may reflect a previous poll.

## Tests

These serial tests use synthetic inputs and the repository's JS proxy. They require no build or game files. The viewer test uses a minimal document stub and does not check browser layout.

```sh
nice -n 19 node tools/causeway/tests/runner.mjs
nice -n 19 node tools/causeway/tests/analysis.mjs
nice -n 19 node tools/causeway/tests/viewer.mjs
```

For a separate source copy pass the repository root as the first argument to `tests/runner.mjs`. To check a generated page, append `build/results.json build/causeway.html` to the viewer command.
