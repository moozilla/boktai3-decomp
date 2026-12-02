# Source port coverage

Tags: #port #coverage #tooling

From the repository root, with `baserom.gba`, the built matching ELF,
`gen/code.s` and the translation save bank available:

```sh
build/venv/bin/python tools/portcov/rebuild.py -j4
```

The command builds the wasm module, agent types and private mGBA harness as
needed. It generates the batteries with `tools/assets/saves.py bank --make`
and checks them against [bank.json](bank.json). The bank's input savestates
come from the translation checkout as described in [the port
README](../../port/README.md). The archive's original worktree is needed only
to import more input recordings.

The reports go in `coverage/`. Scratch files, raw runs and the content-addressed
cache go in `build/portcov/`.

| Report | Contents |
|---|---|
| `ledger.tsv` | One row per symbol address, plus progress addresses without symbol rows. Lists port recipes, ROM agreement cutoffs and block counts. |
| `SUMMARY.md` | Baseline and strict counts against both inventories, progress categories and per-recipe outcomes. |
| `trace.tsv` | Compiled trace ID to source body and ROM address. Replacement rows show the recipes that ran them. |
| `frontier.tsv` | Every unentered function, its nearest reached caller and evidence path, a creator or script when known, and a recipe or verified save candidate. |
| `FRONTIER.md` | Ranked candidates with entry points, scene routes and suggestions for the next recipe. |

## What the counts mean

Function entries come from hooks emitted on the compiled source bodies. The
build writes a trace manifest bound to the wasm's SHA-256. A replacement has a
separate trace ID even if its debugger address is shared with an original body.
Original-body entry coverage includes boot and staging, and can include
observed entries before a scenario assertion, trap or movie fault.

Each recipe supplies one strict interval from boot through its closing input
poll. Both executors must complete the interval and agree at every poll under
`portcov-v1`. The projection includes scene, story, saved life, player-slot-0
life and position, controller bits, and the live room actor registry. It records
each linked actor's category, ID, position and HP, oldest surviving spawn first.
Presence bits distinguish an absent game state, variable bank or player.

The ROM harness captures execution through the closing observation. The ledger
intersects those executions at original function entry addresses with port
entries in the same interval. A trap, unrun command, input mismatch or missing
sample rejects the interval. The ledger keeps the shortest passing witness
for each function in input polls, with recipe ID breaking ties. Port-only
staging can contribute original-body entries. Testbench authors should declare
`replay: false` when using raw agent operations. Use declarative movie commands
for staged-on-both evidence.

The block build records byte flags for LLVM IR basic blocks before optimization.
It preserves source function attribution through inlining. The percentage uses
the union of block flags from all measured port recipes and applies to entered
functions with instrumented IR. Optimizations and intrinsics can make some
pre-optimization paths disappear or execute without observable game behavior.
Use `--entry-only` for a regular wasm build and function-only measurements.
In three paired headless runs of the 38,426-frame `auto/b26` movie, the regular
wasm took 11.2–11.8 seconds and the block build took 11.1–12.8 seconds. Both
entered the same 2,444 functions and recorded 38,407 polls. The block build
added about 1.4 MiB to the module and took 50 seconds to compile its additional
wasm objects on the measurement machine.

The frontier uses directed ROM branches, literal address loads, recorded data
pointers, and the keyed GCL factory registry. A pointer edge shows the potential
to call a function. Catalog scene/procedure associations and directed stage
doors suggest starting points. Story and resource conditions can make a static
door route infeasible. “Never called” indicates no recognized incoming
reference or known creator. Treat it as a static lead when deciding whether a
function can run.

## Add or rerun a recipe

### Movie recipe format

Save new movies as JSON under `tools/portcov/recipes/`. Existing archive
files keep this format. Every `keyRuns` entry is `[keyMask, videoFrameCount]`.
Key masks use the low ten GBA key bits, with A at bit 0. Set `save` to
`null` for power-on without a battery or use a bank battery reference
`{"checkpoint":"0002","sha256":"…"}`. The optional `solarBaseline` in a
battery reference is the header adjustment made by Autopilot.
Named battery derivations require their documented checkpoint, a pinned
derived digest, and a paired stage witness. The paired procedure notes
describe `dark-loans-overdue` (0032), `hresvelgr-return` (0023),
`octopus-slime-branch` (0038), `count-purification` (0016),
`nidhoggr-rematch` (0045), `ratatosk-rematch` (0065),
`ancient-tree-south-entry` (0021), `white-forest-dog-branch` (0031), and
`trinity-release` (0030), and `vanargand-dream-arena` (0001).
`skipPollFrames` lists the zero-based video frames with no input poll.
`solar` lists `[videoFrame, rawSensorValue]` changes. These fields
use the same definitions as the archived movies.

An optional `commands` list adds staged-on-both operations. In the first
version a command is `{"afterTick":1790,"op":"callproc","procedure":1}`.
The runner invokes that GCL procedure with no arguments at the next entry
to `TaskSystem_RunFrame` after the indicated zero-based input poll. Commands
at the same boundary run in list order. Use a procedure that returns within
the scheduler boundary, and leave at least one later input poll in the movie.

A scalar call adds `"args": [4]`, with up to 16 signed 32-bit values. It
requires a `stageWitness` with a single command, a zero-based `closeTick`
and three expected projections. For example, the Sealed Prison witness uses
`"before": {"scene": 2698, "story": 2}` at the command's input poll,
`"after": {"scene": 2698, "story": 4}` at the close, and
`"without": {"scene": 2698, "story": 2}` at the same close in the
command-omitted control. Each projection needs `scene` and can also assert
`story`, `life` (saved life), `playerLife`, `position` as player
`[x, y, z]`, or the `storedEnergy` HUD gauge
as `[current, maximum]`. When requested, the two engines compare that gauge
from the staging poll through the closing poll. `sceneBody` selects a
registered body as `[id, mode, [x, y, z]]`. Use `null` as the third
element to require absence. All three projections must select the same
body. Each engine walks its own registry, requires a valid list and rejects
duplicate matches. The optional body observation covers the same poll range
as the gauge. `warpCircleLift` checks the active circle's sprite lift in
world units (0–24), or `null` when the circle is absent. `resultMenu`
checks the forge Result Menu's `[equipmentSlot, consumableSlot, phaseFrame]`
through the same range. It uses `null` when the task is absent and rejects
duplicate live tasks. `headForeground` checks the Vanargand Head's native
foreground sprite as `[enabled, x, y]` in screen coordinates, or `null`
when its singleton slot is empty. `pileDriverSprite` checks the active,
enabled outdoor Pile Driver sprite as `[frame, x, y, z]` in world
coordinates, or `null` when that sprite is unavailable. `fadeLevels` checks
the live background and object color fade levels as `[background, object]`
on each poll in the same range. `stageIcon` checks the displayed stage
icon as `[revealFrame, revealedIndicators]`, or `null` when the icon
is unavailable. Give the original
caller and argument provenance in a linked worker note. The replay requires matching
loaded procedure context, argument words, single entry and synchronous
return on both engines. It boots both again with the same battery and inputs
for the command-omitted control.

A movie with no commands is play evidence. Testbench operations that execute
only on the port are port-only evidence.

- Add a runnable testbench module under `tools/testbench/examples/` or extend
  the committed testbench catalog. Existing menu and actor fixtures are picked
  up from the same inputs as the testbench sweep.
- Add a controller recording via `tools/portcov/import_movies.py ARCHIVED_BUILD`.
  Its recipe holds the runs of controller masks, the frames without an input
  poll, solar changes and a reproducible battery reference. Review and commit
  the recipe before running the ledger.
- The existing checkpoint movies come from `port/tests/verify-movies.json`.
  Each pinned bank save also gets the committed smoke input sequence, with
  both video-frame inputs and the independent recorded input-poll schedule.

The recipe key covers its inputs and the exact runtime binaries and replay code.
Rerunning an unchanged tree reuses completed measurements. A changed movie or
example reruns that recipe. Shared scenario code invalidates all scenarios.
Changing the wasm, ROM, runner or harness invalidates dependent replays.
Movies with identical normalized inputs and batteries share one replay.
`--only REGEX` runs a diagnostic subset under `build/portcov/partial`.
`--fresh` reruns the selection. A `build/STOP` marker skips queued runs and keeps
already completed cache entries. `--cached-only` fails on a missing build or
recipe cache record before it starts any replay.

Use `--through-tick` with `--only` to diagnose an archived movie through one
recorded, zero-based input poll. The diagnostic keeps the earlier frame
inputs and solar changes and writes a separate partial report.

```sh
build/venv/bin/python tools/portcov/rebuild.py -j2 --only '^auto/t77$' --through-tick 1632
```

On the measurement machine with four workers, the 320-recipe baseline sweep
took 12 minutes 51 seconds, including report generation and a cached wasm
build. Updating the Floor Switch fixture reran the 212 testbench recipes
in 69 seconds while reusing all 108 movie measurements. A fully cached
rebuild took 6.5 seconds and reproduced the four reports byte for byte.

```sh
build/venv/bin/python -m unittest discover -s tools/portcov
node --test tools/portcov/measure.test.mjs tools/portcov/replay.test.mjs
```
