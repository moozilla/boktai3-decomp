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
| `frontier.tsv` | Every unentered function, original-body availability, its nearest reached caller, a creator when known, and a recipe or save candidate. The `creator_witness` column gives a strict replay and closing poll when the creator has one. |
| `FRONTIER.md` | Ranked unentered groups, plus units where an existing port recipe can guide a strict witness. |

## What the counts mean

Function entries come from hooks emitted on the compiled source bodies. The
build writes a trace manifest bound to the wasm's SHA-256. A replacement has a
separate trace ID even if its debugger address is shared with an original body.
Original-body entry coverage includes boot and staging, and can include
observed entries before a scenario assertion, trap or movie fault.

Each recipe supplies one strict interval from boot through its closing input
poll. Both executors must complete the interval and agree at every poll under
`portcov-v3`. The projection includes scene, story, saved life, player-slot-0
life and position, and controller bits. It records three families of live
actors in oldest surviving spawn order within each family.

Equality alone earns no credit. The verifier review
([notes](../../notes/portcov-verifier-review_2026-12-02.md)) showed a two-poll
boot prefix pairing 328 functions and a staged procedure whose omission the
projection cannot see. A strict interval is credited only when both engines
also satisfy a **reviewed closing observation** at its final poll, and start
from the same battery bytes. Any of these counts as the reviewed observation:

| Recipe field | Checked against |
|---|---|
| `outcome` with `checks` | Named game fields in a ROM tick dump and on the port |
| `outcome` with a scene `observer` | The observer's fields in [scene_observers.mjs](scene_observers.mjs), the same way |
| `outcome` with observer `portcov-v3` | One boss or room actor (type, ID, HP, absence) and the player in each engine's projection |
| `expectedOutcome` | Projection fields, including the actor list, in each engine's projection |
| `stageWitness` | Before, after and the command-omitted control |
| A `*V1` field | Its targeted observer in [conformance/](conformance/), run after the replay |

`coverage/SUMMARY.md` lists strict intervals that earn no credit and why
(`no reviewed outcome`, `implicit battery`, a failed targeted outcome), and
how much equality alone would credit. Ordinary and staged unions are
computed independently, and an ordinary witness is kept over a shorter
staged one.

| Source | Actor record |
|---|---|
| Room enemy registry | Monster category, actor ID, position and HP |
| Scene actor manager | Resource type and variant (or the actor's destroy callback), actor ID and position. This family has no HP field. |
| Combat tasks | Type, task ID, position and HP for Count, Sabata, Hresvelgr, Ratatosk, Vanargand, Nidhoggr and Armor. The large Nidhoggr record includes total life, all nine part HP fields and both group HP fields. |

Presence bits distinguish an absent game state, variable bank or player.
The combat task type uses the original destroy callback, with a separate
range for Armor subtypes. Vanargand's head records the full 32-bit position
read by its movement and collider logic. The v3 projection covers the
three sources listed above. Its wire records are versioned independently
of the movie recipe format.

The ROM harness captures execution through the closing observation. The ledger
intersects those executions at original function entry addresses with port
entries in the same interval. A trap, unrun command, input mismatch or missing
sample rejects the interval. The ledger keeps the shortest passing witness
for each function in input polls, with recipe ID breaking ties. Port-only
staging can contribute original-body entries. Use `tickdiff` to diagnose
additional state after a failed comparison. Testbench authors should declare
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
When a creator has a strict witness, the frontier lists that replay alongside
any static save route. Start from the replay to reproduce the creator entry.

## Add or rerun a recipe

### Movie recipe format

Save new movies as JSON under `tools/portcov/recipes/`. Existing archive
files keep this format. Every `keyRuns` entry is `[keyMask, videoFrameCount]`.
Key masks use the low ten GBA key bits, with A at bit 0. Use a bank
battery reference `{"checkpoint":"0002","sha256":"…"}`, or the erased
EEPROM below for a new game. A `null` save leaves the initial storage
implicit: mGBA backs it with 512 bytes of `FF` followed by zeros while the
port erases all 8 KiB ([t77 first difference](../../notes/t77-first-difference_2026-12-02.md)),
so a null-save replay earns no agreement credit. Only the historical
`t77-implicit-intro-control` keeps it. The optional `solarBaseline` in a
battery reference is the header adjustment made by Autopilot.
Use `{"erased":true,"sha256":"…"}` to supply both engines with the same
explicit EEPROM contents. This generates 8 KiB of `FF` bytes and checks
the committed digest before replay.
Named battery derivations require their documented checkpoint, a pinned
derived digest, and a paired stage witness. The paired procedure notes
describe `dark-loans-overdue` (0032), `hresvelgr-return` (0023),
`octopus-slime-branch` (0038), `count-purification` (0016),
`nidhoggr-rematch` (0045), `ratatosk-rematch` (0065),
`ancient-tree-south-entry` (0021), `white-forest-dog-branch` (0031), and
`trinity-release` (0030), and `vanargand-dream-arena` (0001).
`skipPollFrames` lists the zero-based video frames with no input poll.
`tickKeyRuns` can supply the recorded poll inputs directly as pairs of
`[keyMask, inputPollCount]`, as in the checkpoint recordings.
`solar` lists `[videoFrame, rawSensorValue]` changes. These fields
use the same definitions as the archived movies.
`vblanks` is the ROM's recorded lag VBlank schedule, hardware timing like
the pad: `{"recorded": "tools/portcov/vblanks.mjs", "waits": [[K, N], ...]}`,
the VBlank handler count N at wait K wherever it is not one more than at the
previous wait. The port runs extra frames at the wait to reach it; every
check records the ROM's schedule again and fails if it differs. Write one
with `node tools/portcov/vblanks.mjs record RECIPE.json --write`
(notes/port-differences-5_2026-12-06.md, section 1).
`solarIrqs` is the same for the light sensor's timer 3 interrupts:
`{"recorded": "tools/portcov/solar_irqs.mjs", "format": "varint-brotli-2", "syncs": "...", "lux": [...], "nested": "..."}`,
the handler count's increase at each solar function entry and input poll, the
count after which each sensor change came, and each handler call that ran nested
inside the previous one as `[call, accesses, address, depth, sync]` (depth 0: inside
another solar function, after that many data accesses since the last entry,
as when `Solar_StartMeasurement` clears the counter after `Solar_InitTimer`
enabled the interrupt). `syncs` and `nested`
are unsigned LEB128 varints (nested as the call's increase over the previous
one, then accesses, address, the interrupted call's depth and the syncs before
it as an increase), Brotli-compressed and base64-encoded
(`encodeSolarSchedule` in `port/agent/session.mjs`; the older plain arrays
still read). Every movie recipe carries one: without it the port takes its own
timer interrupts, about 22 a frame to the ROM's 20, and the sensor's state
differs from the ROM's at most polls even where no credited function shows it
(notes/port-differences-8_2026-12-07.md section 1). Recording a recipe records it
(`tools/pilot/recipe.mjs`, `stage_recipe.py --write`); for any other recipe run
`node tools/portcov/solar_irqs.mjs record RECIPE.json --write`. It replays the
recipe on both engines until the ROM records again the schedule the port ran
with and the whole sensor state agrees at every poll, records the lag VBlanks
too when the port cannot follow the schedule without them, and writes nothing
when it does not settle (notes/port-differences-6_2026-12-06.md section 1, -7
section 2, -8).

Movies with Autopilot's synthetic `solarBaseline` header edit are staged
on both engines.

A reviewed movie outcome records named state at specific input polls. Supply
`"outcome":{"name":"Room entered","checks":[{"tick":2100,"state":{"scene":3955}}]}`
with a recorded input-poll schedule. The last check must be at the final poll.
Both engines must reach the stated values, in addition to passing the
continuous projection. Use the earlier checks to establish the initial state
and the transitions that distinguish the outcome. Supported state fields are
`scene`, `story`, `life`, `itemSlot`, `playerLife`, `playerEnergy`,
`playerX`, `playerY`, `playerZ`,
`hudUpdate`, `hudPageInput`, `hudPage`, `hudCursor` and `hudSelection`.
Callback values are original Thumb code words. An absent owner or missing
sample fails the check. When a prefix diagnostic clips the closing poll, it
omits the outcome checks from that diagnostic.
The ROM harness records the listed outcome polls. Unusually large lists use
a range dump so the command fits the harness's script line.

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

A movie with controller and sensor inputs from an ordinary battery or erased
EEPROM supplies ordinary play evidence. A `solarBaseline` header edit or a
named derivation makes it staged on both, even with no commands. Testbench operations that execute only
on the port are port-only evidence.

A movie with `"cablePeer": "bike-lobby"` is staged on both. It attaches a
scripted child on the SIO multiplayer bus. The game still performs the
transfers, handles serial interrupts, and admits the participant through its
original title and lobby code. Use the `bike-lobby-v1` outcome to check the
session state, participant count, all four slot words, and both ready
counters and panel glyphs. The ROM side needs the mGBA 0.11 SIO driver API.
The companion `bike-lobby-disconnected.diagnostic` uses the same input
poll keys with no peer and checks that the lobby stays empty.

The `rfu-adapter` and `rfu-crossover` cable peer options attach a Wireless
Adapter model at the console's serial connector. Both count as staged on
both engines. The first supplies adapter identification, configuration and
an empty search. The second supplies one synthetic child identity and SDK
acknowledgements for Boktai's NI sends. It carries one scripted application
round from handshake to result. The `rfu-crossover-win` option uses
the same child and has it report its own defeat. The corresponding
replay checks Boktai's awarded points and win counter. See `crossover-rfu-adapter.json`,
`crossover-rfu-peer.json`, and `crossover-rfu-round.json` for the observed
checkpoints. `crossover-rfu-decline.json` declines the child, resumes
search with zero connected slots, then powers the adapter down. The
`crossover-rfu-no-adapter.diagnostic` control enters the same menu
without a Wireless Adapter. `crossover-rfu-win.json` records the
winning round. `crossover-rfu-timeout.json` uses the
`rfu-crossover-timeout` profile, which lets Boktai's timer end the first
round before it exchanges the handshake for the second.
`crossover-rfu-selection.json` uses the winning child and changes the
local equipment, item and item mode through the HUD controls.
`crossover-rfu-combat.json` uses the timeout profile and drives a local
attack. It checks the damage, fruit animations, outgoing status packet
and the resulting score.
`crossover-rfu-form.json` uses `rfu-crossover-four-timeouts` to reach the
fifth round, then selects and applies a form unlocked after round four.
`crossover-rfu-local-defeat.json` uses the same peer to observe Boktai
running out of health and initiating the result exchange.
`crossover-rfu-fruit.json` uses `rfu-crossover-fruit` to send three
different fruit and check their scene effects through the result.
`crossover-rfu-signal-loss.json` lowers the child's signal strength
during play and follows Boktai's recovery timer and wireless error
screen through dismissal.
`crossover-rfu-recovery.json` restores the child's strength during
the recovery interval and checks the next status report and save.
`crossover-rfu-request-error.json` rejects the first round status
transfer and follows Boktai to its controller error screen.
`crossover-rfu-wrong-serial.json` presents an otherwise identical
child with RFU serial 0x002A and checks that Boktai disconnects the
slot without admitting it to the lobby.
`crossover-rfu-oversize-status.diagnostic` records that the port
rejects a 13-byte NI status packet one input poll after the ROM.
The strict comparison exposes the resulting position difference.

### What a bank battery is

An "ordinary battery" here is almost always a bank battery (`"checkpoint"` in the
recipe's `save`), and a bank battery is built, not written by the game.
`tools/assets/saves.py bank --make` (`write_sav`) takes each mGBA savestate of the
bank in `../boktai3trans/saves` (a state captured mid-room during someone's play,
not at a save point), copies its three game-state regions (the script variables,
GameState and the second GameState block) into both save copies of a template
battery (`tests/saves/ShinBok2.sav`, whose header it keeps), overwrites the first
GameState word with the script image's timestamp (0x42A05217), forces the "has
saved" bit (variables +0x6E bit 1) and writes fresh copy checksums. "Unedited" in
these notes means not edited after it was built this way. The game accepts such a
battery and continues from it, and both engines load the same bytes, so the strict
comparison holds; but no player could have produced exactly this battery by saving,
and the state it continues from (mid-room, with a forced saved bit) is not one the
game's own save writes. Only an erased battery (`{"erased":true}`, New Game from
power-on, as in the continuous playthrough `pilot-continuous`) starts from nothing
built. The ledger counts play from both as ordinary; SUMMARY.md reports how many
ordinarily agreed functions rest only on bank batteries, and the owner's ruling on
whether they need their own class is pending (docs/DONE.md).

[Tutorial Otenko](recipes/tutorial-otenko-controller.json) is a staged-on-both
example. It loads bank 0086, invokes procedure 1482 to create and configure the
controller, then lets the scheduler run the controller and its motion callbacks.
[Wireless startup](recipes/wireless-startup-and-exit.json) illustrates a movie
whose staged call changes when input is polled. Record `tickKeyRuns` with the
whole command list active. Keep `keyRuns` as the video-frame inputs and end the
recording on a poll that follows the last entry you want to credit.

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
Prepared build keys use the selected tools and their contents. Extra
search path entries that select the same tools keep the build reusable.
Movies with identical normalized inputs and batteries share one replay.
`--only REGEX` runs a diagnostic subset under `build/portcov/partial`.
`--fresh` reruns the selection. A `build/STOP` marker skips queued runs and keeps
already completed cache entries. `--cached-only` fails on a missing build or
recipe cache record before it starts any replay. `--plan` only counts the
replays the cache holds and the ones that would run.

A replay key depends on file contents only, so `build/portcov/cache` and
`romcache` copied into another checkout of the same sources are reused there.
Two prepared files carry checkout-dependent bytes and enter the key without
them: `types.json`'s `stamp` (source mtimes) and the trace manifest's `units`
and `module` digests (each unit's IR starts with its absolute ModuleID).
`scene_observers.mjs` enters a key as its code outside the `sceneObservers`
table plus the layouts the recipe names, so adding an observer for a new
recipe replays nothing else. The `reuse` records (across port rebuilds) still
compare those path-dependent unit digests, so they help only in the checkout
that wrote them.

Use `--through-tick` with `--only` to diagnose an archived movie through one
recorded, zero-based input poll. The diagnostic keeps the earlier frame
inputs and solar changes and writes a separate partial report.

```sh
build/venv/bin/python tools/portcov/rebuild.py -j2 --only '^auto/t77-implicit-intro-control$' --through-tick 1632
```

On the measurement machine with four workers, the 320-recipe baseline sweep
took 12 minutes 51 seconds, including report generation and a cached wasm
build. Updating the Floor Switch fixture reran the 212 testbench recipes
in 69 seconds while reusing all 108 movie measurements. A fully cached
rebuild took 6.5 seconds and reproduced the four reports byte for byte.

The 320-recipe strict v3 sweep took 43 minutes 35 seconds with one worker.
It reused three checkpoint measurements from an 11.5-second probe and
shared replays for ten duplicate recipe labels. Rebuilding all five
strict reports from cache took 6.4 seconds.

On 2026-12-06 the 686-recipe cold rebuild took 61 minutes with `-j2` under
`nice`, a fully cached one 9 seconds. ROM harness runs are cached
separately by their exact inputs (`romcache.mjs`), so after a port rebuild
that leaves observations unchanged only the port side replays: 14.1
minutes for the same corpus, with byte-identical reports.

```sh
build/venv/bin/python -m unittest discover -s tools/portcov
node --test tools/portcov/measure.test.mjs tools/portcov/replay.test.mjs tools/portcov/movie_outcome.test.mjs tools/portcov/romcache.test.mjs
```

## Measure whether a recipe shows a function (stubtest)

Reviewers withhold a credited function when a stub (do nothing, or a wrong return)
would change no sampled value. `stubtest.py` measures that instead of reading it.
`port/build_game.py --stub` builds `build/port/game-stub/game.wasm`, in which every
hooked game function is a wrapper with a run-time switch (`port/game/stub.c`). One
build serves every function: a stub costs one port replay, no rebuild.
`stub_preload.mjs` arms it in any node tool from `PORT_STUB=ADDRESS:MODE`.

```sh
build/venv/bin/python port/build_game.py --stub -j4
python3 tools/portcov/stubtest.py pair auto/reachability-item-shop-transactions SceneItemValue_CalculateItem
python3 tools/portcov/stubtest.py run -j4     # every sole pair into notes/stubtest/results.tsv
```

The port replays the recipe unstubbed and then with the function returning zero
(and, for a non-void function, its first argument or 1). A run is compared on the
portcov-v3 sample at every input poll, the reviewed outcome, stage-witness series
and the staged task's samples. `shown`: some variant changed a sample. `stall`: the
run stopped completing with no earlier change (the function matters for progress;
its effect is not sampled). `not-shown`: nothing changed. `not-entered`: the stub
never ran. For a recipe with a targeted `*V1` observer, a pair the projection
calls `not-shown` is run again through the observer (`conformance/X.mjs` under
`node --import stub_preload.mjs`, ROM side cached): an observer failure makes it
`shown`, a fault or timeout a `stall`. `run --pairs FILE` measures listed pairs again.

## Judgments and what they withhold

`tests/outcome_audit_c.json` holds one verdict per recipe stem, recorded in the
register (`judged.py --record`, `--check`). Testbench scenarios have no recipe
file; their verdicts are keyed by ledger ID (`staged/KEY`) and carry no blob.

| Verdict | Credit |
|---|---|
| `pass` | Every function the recipe agrees on, except those in its `notShown` list |
| `weak` | The same, less its `notShown` list; a weak verdict that names no function withholds all of the recipe's credit, so only functions another recipe credits keep it |
| `fail` | None (and the same content under any name fails) |
| `pending` | None until a reviewer reads it (a new recipe awaiting its first judgment) |

Since 2026-12-09 `notShown` lists are set from the stub test (docs/DECISIONS.md
rows 11-13): the measured not-shown functions are withheld, and a reviewer's
reading-only withholding is not. Pairs shown only by a stall or a desync stay
credited; they are listed in `notes/stubtest/shown_by_stall.tsv`, and
`coverage/SUMMARY.md` counts the functions whose credit rests only on them.
