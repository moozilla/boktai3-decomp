# Port versus ROM differences, part 7 (nested solar interrupts, the entered-without-agreement six), 2026-12-06

Tags: #port #coverage #timing #solar

Follows [part 6](port-differences-6_2026-12-06.md). Branch `claude/wk-diff7` (from main). Polls are
zero-based input polls. All figures measured; long runs under `nice -n 10`.

Regression: `node tools/portcov/tests/port_differences_7.mjs --wasm build/port/game/game-blocks.wasm`
checks section 2.

| Commit | Change |
|---|---|
| `b92853d6f9` | observer `solar-exposure-v1`, a reviewed outcome for `lane9-solar-exposure-timestamp` |
| `0247745600` | nested solar interrupts: harness nest points as data-access counts, `solarIrqs.nested`, port preemption points (`port/build_game.py` `add_preempt`, `port/game/game.c`), `solar-sensor-midroom` re-recorded |
| `74bb0dbc9e` | `tests/port_differences_7.mjs`; README `solarIrqs` |
| `3bc4a6767b`, `5590b9e436` | `lane9-solar-exposure-timestamp`: solar schedule, lag VBlank schedule, outcome samples under them; nest table to 16384 |
| `ee44b7ef0c` | `solar_irqs.mjs record` settles the schedule (section 1) |
| `e8b968abaf` | BUGS.md L5 (L4 when committed; renumbered at the merge with main) |
| `9d43671ec8`, `73a20db965` | the outcome audit's recipe run replays `solarIrqs`; the audit is a replay dependency |
| this commit | the note; coverage tables regenerated |

## 1. The 14 functions entered without agreement

Eight are the linear-mote pool (BUGS.md D4, dead in the ROM; entered only by the testbench's
port-only fixture). They cannot agree: the ROM never calls them. The other six:

| Function(s) | Witness on the port | Port vs ROM | Why no agreement |
|---|---|---|---|
| `Solar_SaveExposureTimestamp`, `Solar_HasExposureCooldownElapsed` | `lane9-solar-exposure-timestamp` (198,541 polls) | **differed** (below) | no reviewed outcome; with one, the ROM differed |
| `Ivy_OnUpdateIdle` | `staged/DB8D` | agree through the close (2358) | first entered at 2359, one poll after the staged outcome's close |
| `StoryCharacter_StartAnimStep`, `MessageActor_WaitForState5D` | `staged/C281` | agree through the close (2093) | entered about 5 polls after the close (the move sequence's exit procedure 5963) |
| `SceneActorReaction_ApplyCategoryDamage` | testbench `actor/*` only | no ROM run reaches it | its caller agrees only in `skeleton-3232-revival`; no play reaches the category damage |

Only the solar pair hid a real difference; for the other four the engines agree as far as
the closing observation reaches, and the gap is evidence, not behavior (staged-frontier-8 has the
same reading).

**Solar exposure.** The recipe had no reviewed outcome. New observer `solar-exposure-v1`
(`scene_observers.mjs`): the time `Solar_SaveExposureTimestamp` stores (GameState 0x4F0-0x4FC),
the 0x502 counter that grows in strong light and decays otherwise, and the exposure (0x504),
which `Solar_HasExposureCooldownElapsed` clears after 180 seconds. With that outcome the ROM
differed: at poll 197736 its exposure was 29980, the port's 29990 (exposure grows by 10 every
64 polls of sunlight; the ROM was one step behind). The projection could not see it.

Cause: the recipe changes the sensor (frame 2559: bright, frame 197960: dark) and carried no
solar interrupt schedule, so the sensor reading reached the game at different polls on the two
engines (part 6 section 1, the timer 3 latency). Timing input not recorded. Fix, in three steps:

1. The ROM's solar schedule (`solar_irqs.mjs record --write`). The ledger's run then rejected it:
   `record` had stopped after the first round in which the ROM completed, even though the
   schedule it had just recorded was not the one the port ran with, and the ROM's script follows
   the port's poll frames (sync 3897: committed 39694, ROM 39693). `record` now stops only when the
   ROM records again the schedule the port ran with, and starts from the committed one.
2. With that schedule the port stalled at 21 syncs in the first 30,000 polls and missed 35 nest
   points: at the stall the port's timer 3 slot held `InterruptsAndVideo_OnUnusedInterrupt`
   (the solar timer was shut down) while the ROM was at `Solar_GetMeasurement`. The RTC sync,
   driven by lag VBlanks, stops and restarts the measurement, so without the ROM's lag VBlanks
   the port's sequence of solar calls was not the ROM's. With `vblanks.mjs record` (18 pairs) and
   the solar schedule recorded under it the port follows all 393,944 syncs, stalls 0, delivers
   all 7,590 nested calls (the recipe file is 1.1 MB).
3. The outcome audit's own port run (check (a): the closing predicate false at poll 0, true at
   the close) replayed `vblanks` but not `solarIrqs`, so the stored second differed on the port
   alone. It now replays both for the recipe run (controls still without, as before). A reused
   measurement had kept controls from the older audit script; the audit is now a dependency of
   the replay key.

Result: `lane9-solar-exposure-timestamp` passes with ROM match through poll 198540 and its
reviewed outcome (`yes: outcome:solar-exposure-v1`): the exposure reaches 30000 at poll 197801,
`Solar_SaveExposureTimestamp` stores 12:00:21 there and 12:00:25 at the last bright poll 198039,
the counter decays from 2390, and the exposure stays 30000 at the close because
`Solar_HasExposureCooldownElapsed` returns 0 (180 seconds have not passed). Both functions agree
in ordinary play.

## 2. Nested solar handler calls (the intensity residual of part 6)

**What the schedule missed.** About one timer 3 handler call in a thousand runs nested in the
previous one: another interrupt (VCount with SoundMain) delays the outer call until the timer
overflows again, and IntrMain lets timer 3 interrupt its own handler. The outer call then
finishes with the values it loaded before the inner call ran. Where it was interrupted decides
what is lost. For `Solar_OnTimerInterrupt` (08243D28):

* before its first data access (PC D2A): nothing; the same as two calls in a row;
* after reading the pins, before writing the GPIO shadow: the inner call clocks the sensor
  first and the outer call's light bit is the stale one;
* after writing the GPIO shadow (most cases): the inner call writes the same shadow value again
  (no clock edge), then both toggle the shadow, so one rising edge is lost while the counter
  still counts two;
* between loading and storing the shadow (DDE) or the counter (DF4): one toggle or one
  increment is lost.

Part 6 logged only the PC of the outer call's last memory access, and its hooks missed the
handler's 16-bit stores (`strh` to GPIO and TM3CNT), so the nest point was ambiguous.

**Model.** The CPU takes an interrupt between two instructions; for the handler's result what
matters is how many of its data accesses (loads and stores other than literal-pool loads, push
and pop) came before. So:

* harness: per active handler level, the count of data accesses and the last address. Store
  hooks are now installed with `solarirqs`. DMA accesses are excluded (`accessSource ==
  mACCESS_DMA`): a sound FIFO refill runs in the middle of an instruction and its accesses carry
  the CPU's PC (one record had K = 24 until this). Nested entries are logged `n N PC K A`.
* movie: `solarIrqs.nested` = `[[N, K, A], ...]`, handler call N came after K data accesses of
  the call it interrupted, the K-th at address A. `compareSchedule` checks it like the counts.
* port build (`port/build_game.py` `PREEMPTIBLE`, `add_preempt`): the replayed handler gets
  `port_preempt_point(0)` at entry and `port_preempt_point(address)` after each data access
  (loads and stores not to its own locals, and `port_bus_*` calls). The calls are opaque, so
  clang keeps the accesses in source order and reloads globals across them, which is what agbcc
  emitted for this function (the access sequence is identical: GPIO load, shadow load, GPIO
  store, period load, TM3CNT store, light-bit store, measuring load, phase load, then per case).
* port runtime (`port/game/game.c`): per handler level an access count; at the K-th access of
  the call the schedule names, the port runs the handler from IntrMain's timer 3 slot, nested.
  A, compared with the port's own K-th address, checks that the two compilers' sequences
  match. Missed nest points are counted (`nestMissed`) and `measure.mjs` rejects the replay.

The model is not a special case of the recipe: the handler is the one whose interrupt the port
already replays (part 6 keys the replay on the same address), and every nest point comes from
the ROM. It would apply unchanged to another handler added to `PREEMPTIBLE` if the ROM showed it
nesting.

**Result** (`solar-sensor-midroom`, 5,908 polls, the whole sensor state compared at every
poll: intensity, level, phase, counter, pin, GPIO shadow, measuring flag, result):

| Port condition | Polls differing | Intensity differs | Nested calls delivered |
|---|---:|---:|---:|
| part 6 schedule (no nest points) | 3,830 (first 974) | 205 | - |
| nest points as PC (first attempt, store16 not hooked) | 3,830 | 205 | 53 of 145 |
| nest points as access count, stores hooked | 33 (first 2067) | 0 | 144 of 145 |
| and DMA excluded | **0** | **0** | **145 of 145** |

## 3. Live solar schedule, serial transfers

Neither adds ledger functions directly. The live pilot without a schedule affects how the pilot
plays, not which functions a committed recipe agrees on. The 23 `Serial` functions and the link
menu exchanges in the frontier need a peer: mGBA without a link driver answers multiplayer mode
as a lone child (SI high), so the game never becomes parent and never starts a transfer on either
engine; the byte-link functions (`Serial_OpenByteLink` and its group) have no caller in the
source. A peer would need two harness instances in lockstep. Not attempted.

## Numbers

Full ledger rebuild, `rebuild.py -j2` under `nice -n 10`: 1,011 recipes, 83 minutes (the harness
changed, so every ROM run was redone; only 12 records were cached). Compared with the committed
tables (`build/wkdiff7/cmp.py`, not committed): 2 gained, 0 lost, 0 changed kind.

| C progress inventory | Before | After |
|---|---:|---:|
| entered on the port | 8,864 | 8,864 |
| entered with ROM agreement | 8,850 | 8,852 |
| agreed in ordinary play | 7,629 | 7,631 |
| agreed, staged on both only | 1,221 | 1,221 |
| entered without agreement | 14 | 12 |
| of those, not dead in the ROM | 6 | 4 |

Gained (ordinary play, `lane9-solar-exposure-timestamp`): `Solar_SaveExposureTimestamp`,
`Solar_HasExposureCooldownElapsed`. `solar-sensor-midroom` still passes and is credited with the
re-recorded schedule. The 12 left: the 8 dead linear-mote functions, `Ivy_OnUpdateIdle`,
`SceneActorReaction_ApplyCategoryDamage`, `StoryCharacter_StartAnimStep`,
`MessageActor_WaitForState5D`.

After merging main (PRs 1140-1142), rebuilt again under `nice -n 15`: 1,017 recipes, 8 minutes,
963 cached; the 54 new or changed recipes (main's 46 re-taken pilots, its 6 new pilot recipes,
`lane9-rfu-cancel`, `pilot-continuous`) all pass with a ROM match under this harness and outcome
audit. Against main's committed ledger: 8,931 agreed (main 8,926, +5), 7,800 ordinary (7,795),
1,131 staged (1,131), 12 entered without agreement (14), 0 lost. Two of the five are the solar
functions above; the other three (`SceneActors_HandleDamageReaction`,
`SceneActorState_UpdateAction22`, `SceneActors_UpdateShrinkingReaction`) come from main's
`pilot-continuous` extensions committed after main's ledger was taken (witness poll 254,323 vs
202,501), not from this branch.

A second merge (PR 1143, `pilot-bike-exchange-weather-items` and two dead-code groups) and a cached
rebuild (1,018 recipes, 1,017 cached, 22 s): 8,935 agreed against main's 8,930 (+5, the same five),
7,809 ordinary (7,804), 1,126 staged (1,126), 12 entered without agreement (14), 0 lost.

## Port-only bugs found

* `solar_irqs.mjs record` could write a schedule the ROM does not reproduce (section 1).
* The harness's nest log missed the handler's 16-bit stores and counted DMA accesses.

## What could not be checked

* That clang and agbcc make the same data accesses in the same order is checked only where
  nests happen (the address in each nest point is compared). The sequences of all paths through
  the handler were compared by hand (section 2) and every nest point in both solar recipes
  (145 + 7,590) matched; a path no recipe nested in is unverified.
* The nest model assumes nothing between two data accesses matters to the outcome. True for this
  handler (registers are saved and restored by IntrMain); an instruction with two data accesses
  (`ldm`, `swp`) would need care.
* Recipes other than the two solar ones run the solar handler too, but carry no schedule; the
  port takes its own timer 3 interrupts there (part 6's latency) and never nests. Part 6's lag
  scan found no projection that depends on it; this pass did not rescan.
* `Ivy_OnUpdateIdle` and the C281 pair: the engines agree through each outcome's close; past it
  the ROM harness does not capture, so their agreement after the close is unmeasured.

## Hand-off

Open, in order of value:

* **`Ivy_OnUpdateIdle` (1).** An empty update callback entered at 2359, one poll after
  `staged/DB8D`'s reviewed close (2358, the Sword task's last change). A staged "acts" outcome
  that closes at the first poll where the task's current update callback has run (with a sample
  that the state is unchanged) would credit it; that is a rule change in
  `tools/testbench/staged_outcomes.py` affecting every staged actor, to be done by that lane with a
  full staged rerun, not one recipe.
* **C281 (2).** `StoryCharacter_StartAnimStep` and `MessageActor_WaitForState5D` run in the move
  sequence's exit procedure 5963, about 5 polls after `staged/C281` closes on the task's
  destruction, and in the bank 0068 load itself (which the load-only control rules out). An
  outcome needs a field they write (the story character's animation step, the message actor's
  state) and a close after 5963.
* **`SceneActorReaction_ApplyCategoryDamage` (1).** Needs play: its caller
  `SceneActorBehavior_DispatchFlaggedCategory` agrees only in `skeleton-3232-revival`.
* **Solar schedules for other recipes.** Every recipe that changes the sensor (`"solar"` in the
  movie) and has an outcome reading solar state should carry `solarIrqs` and, where the RTC sync
  restarts a measurement, `vblanks`. `solar_irqs.mjs record --write` then `vblanks.mjs record
  --write` then `solar_irqs.mjs record --write` again; check `build/wkdiff7/stalls.mjs`-style
  stats (stalled 0, nestMissed 0) before committing. The 1.1 MB schedule of
  `lane9-solar-exposure-timestamp` suggests a run-length form of `syncs` if more long ones come.
* **Schedule check by function.** The schedule stores only handler counts per sync. Storing the
  ROM's sync function index (the harness already logs it, `s K N F`) and checking it on the port
  would have named the RTC-sync divergence at once instead of a stall count.
* **Serial peer / live solar.** Section 3: no ledger gain without a two-instance link.

Scratch (`build/wkdiff7/`, not committed): `gsfields.mjs` prints chosen GameState fields per poll
on the port, `stalls.mjs` prints where the port stalls or misses nest points following a
recipe's schedule, `add_expo_outcome.py` wrote the outcome samples.
