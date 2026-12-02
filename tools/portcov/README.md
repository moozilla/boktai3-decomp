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
| `SUMMARY.md` | Function counts and percentages against both inventories, progress categories and per-recipe outcomes. |
| `frontier.tsv` | Every unentered function, its nearest reached caller and evidence path, a creator or script when known, and a recipe or verified save candidate. |
| `FRONTIER.md` | Ranked candidates with entry points, scene routes and suggestions for the next recipe. |

## What the counts mean

The ledger measures actual function entry in the source port. It includes boot
and staging for scenarios, and includes entries that were observed before a
scenario assertion, trap or movie fault. A wall timeout or crash can lose the
subprocess's in-memory observations. Per-recipe outcomes distinguish failures,
port-only setups and ROM divergences.

The cutoff is the last agreeing zero-based input poll in an uninterrupted prefix
from boot. Both builds sample the scene, story, saved life, player position and
the ten controller bits at each poll. An entry belongs to the first poll after
it executes, so a function entered after the cutoff receives entry credit only.
The sampled state is the scope of the comparison. Recipes with port-only
mutations such as actor injection, RAM writes or forced damage receive no ROM
credit. Testbench authors should use the scenario API's tracked mutations or
declare `replay: false` when using raw agent operations.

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
`skipPollFrames` lists the zero-based video frames with no input poll.
`solar` lists `[videoFrame, rawSensorValue]` changes. These fields
use the same definitions as the archived movies.

An optional `commands` list adds staged-on-both operations. In the first
version a command is `{"afterTick":1790,"op":"callproc","procedure":945}`.
The runner invokes that GCL procedure with no arguments at the next entry
to `TaskSystem_RunFrame` after the indicated zero-based input poll. Commands
at the same boundary run in list order. Use a procedure that returns within
the scheduler boundary, and leave at least one later input poll in the movie.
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
  polls aligned to that checkpoint's observed input reads.

The recipe key covers its inputs and the exact runtime binaries and replay code.
Rerunning an unchanged tree reuses completed measurements. A changed movie or
example reruns that recipe. Shared scenario code invalidates all scenarios.
Changing the wasm, ROM, runner or harness invalidates dependent replays.
`--only REGEX` runs a diagnostic subset under `build/portcov/partial`.
`--fresh` reruns the selection. A `build/STOP` marker skips queued runs and keeps
already completed cache entries.

Use `--through-tick` with `--only` to diagnose an archived movie through one
recorded, zero-based input poll. The diagnostic keeps the earlier frame
inputs and solar changes and writes a separate partial report. For example,
the `t77` divergence reproduced in a 1.9-second replay.

```sh
build/venv/bin/python tools/portcov/rebuild.py -j2 --only '^auto/t77$' --through-tick 1632
```

On the measurement machine with four workers, the first 320-recipe sweep
took 12 minutes 51 seconds, including report generation and a cached wasm
build. Updating the Floor Switch fixture reran the 212 testbench recipes
in 69 seconds while reusing all 108 movie measurements. A fully cached
rebuild took 6.5 seconds and reproduced the four reports byte for byte.

```sh
build/venv/bin/python -m unittest discover -s tools/portcov
node --test tools/portcov/measure.test.mjs
```
