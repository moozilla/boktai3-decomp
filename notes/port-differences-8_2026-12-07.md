# Port versus ROM differences, part 8 (solar schedules for every recipe, nest depth, access order), 2026-12-07

Tags: #port #coverage #timing #solar

Follows [part 7](port-differences-7_2026-12-06.md). Branch `claude/wk-diff8` (from main). Polls are
zero-based input polls. All figures measured; long runs under `nice -n 10`.

**The harness changed** (`tools/emu/harness.c`: nest lines carry the interrupted call's depth,
interrupts inside the other solar functions are logged as depth 0, new `solartrace` command), so
every ROM run of the ledger was redone. `src/` and `include/` are unchanged.

Regression: `node tools/portcov/tests/port_differences_8.mjs [--wasm W] [--long]` (sections 1-3);
`tools/portcov/test_portcov.py` for the cache keys (section 6).

| Commit | Change |
|---|---|
| `85432cad10` | compact solar schedules (`varint-brotli-1`), `record` compares the whole sensor state at every poll, access-order trace (`solar_irqs.mjs order`) |
| `ab31fb6306` | recording a recipe records its solar schedule (`tools/pilot/recipe.mjs`, `stage_recipe.py`); `solar_irqs.mjs report` |
| `dbe21f93b9` | nest points record the depth of the interrupted call (harness, schedule, port) |
| `65f545471d` | `lane9-solar-exposure-timestamp` re-recorded with depths (1.1 MB to 33 KB); `ram_close.mjs` |
| `6077cb68dc` | ledger SUMMARY names the ROM-matched replays without a solar schedule; `tests/port_differences_8.mjs` |
| `19c6a33121`, `970b83c4bf` | `record` names the first sync where the port's solar calls leave the ROM's; BUGS.md I1 `AnimSprite_InitLinked` |
| `9f0b054da0` | the replay and controls keys follow the import graph and the mGBA library content (section 6) |
| `fac78e95d0` | interrupts inside the other solar functions: nests at depth 0 (section 1) |
| `640f02d03b` | `rebuild.py --explain ID`; node keyed by content; two-directory key test (section 6) |
| `0b4b055dc8` | nests carry the ROM's sync count (`varint-brotli-2`) |
| later commits | schedules for every recipe; ledger; this note |

## Numbers

| | branch start (main then) | main at merge (54ed80daea) | after |
|---|---|---|---|
| agreed | 8,935 | 8,962 | 8,962 |
| ordinary | 7,809 | 7,837 | 7,837 |
| staged | 1,126 | 1,125 | 1,125 |
| entered on the port only, no agreement | 12 | 15 | 15 |
| replays | 1,018 | 1,024 | 1,024 |

`coverage/ledger.tsv` is byte-identical to main's: no function gained or lost credit. The
schedules change what the port's hidden sensor state is, not what the credited projection saw.
With main's reach changes (wk-dead2, PR 1153, and the later reach audit, merged at
7:21) the never-called class is 1,096 (794 before; 1,099 with PR 1153 alone);
`dead_code.proven()`'s new checks pass.

## 1. Solar schedules for every recipe

**How many recipes it matters for.** Without a schedule the port takes its own timer 3
interrupts (about 22 a frame to the ROM's 20), so the sensor's whole state (GPIO shadow, phase,
interrupt counter, measuring flag, result; `solar_irqs.mjs` REGIONS) is compared poll by poll.
Of the 527 movie recipes measured without a schedule, the state differs at some
poll in 523 (all but those that never start the sensor), and the reading itself (the
intensity or level the game uses) in 14: b26, b29s, b40-dark-trance-sunlight-outcome, v26, t77,
six pilot-hresvelgr recipes, pilot-pirate-pile-driver-shadow,
reachability-dark-castle-purification-orb and reachability-player-resource-dash-bright. So the schedule matters
for practically every recipe's hidden state, and for the reading in about one in forty.

**Recording it is part of recording a recipe.** `tools/pilot/recipe.mjs` (after `writeRecipe`,
unless `--no-timing`) and `stage_recipe.py --write` run `solar_irqs.mjs record --write`. `record`
replays the recipe on the port and the ROM until the ROM records again the schedule the port ran
with, the port follows it (not ahead, no stall, no overrun, no nest missed) and the sensor state
agrees at every poll; when the ROM reproduces the schedule but the port cannot follow it, it
records the lag VBlanks (`vblanks.mjs`) and goes on. It writes only a settled schedule, keeps the
recipe's own layout (only `solarIrqs` and `vblanks` change, one line each at the end) and leaves
`build/portcov/solar-irqs/NAME/summary.json` (`solar_irqs.mjs report` sums them).

**Compact.** `varint-brotli-2`: LEB128 varints, Brotli, base64. The exposure recipe went from
1.1 MB to 39 KB; the sweep added about 2.4 MB to the recipes (2.06 MB of `solarIrqs`, 0.34 MB
of `vblanks`; the 513 recipe files hold 5.4 MB in all).

**The sweep.** 513 of 531 recipes settled (143 of them with new lag VBlanks); pilot-continuous
was left alone (wk-pilot-h's). The 18 not settled keep no schedule (the port takes its own
interrupts there, as before; the ledger SUMMARY lists the ROM-matched replays without one):

| Recipes | Polls where the sensor state differs (first) | Best explanation |
|---|---|---|
| b29s, b35, b36, b37, b38, b40, b40-frost-axe-outcome, b44 (one family, same save) | 7,575 to 150,155 (16302) | the ROM stops and restarts the measurement (Stop, Disable, ShutdownTimer, Start, Enable, InitTimer: a `Solar_PauseMeasurement` / `Solar_ResumeMeasurement` pair, from an RTC read or a save transfer) two polls before the port. With the recorded lag VBlanks the port follows the schedule up to there; the game event itself comes earlier on the ROM. Most likely the lag VBlank's position inside the frame: the ROM's lag VBlank fires mid-frame, the port applies it at the frame wait. Not modelled. |
| staged-armor-scene-commands, staged-armor-t5-cloud, staged-armor-t9-frost, staged-npc-story-states, staged-registry-crows, staged-registry-ghoul, staged-registry-skeleton-variants, lane9-solar-minimum-staged | 1 to 3 (2216, 1839, 1667, 2588, 2150, 6759, 2150, 7186) | at one poll the port's measuring flag is still 1 and its interrupt counter one higher (the ROM ended the measurement one handler call earlier); the reading is the same, the handler counts match and no nest is near (t9-frost, poll 1667: syncs 3116-3117). Unexplained: an interrupt the harness does not log (one that leaves other code and lands between two solar accesses), or the sensor device's clock timing. |
| vanargand-coffin-bike-start-prompt | 0 | the port runs one sync past the schedule at the last poll (overrun 1); the state agrees everywhere. |
| t77-implicit-intro-control | 0 | the ROM run ends `different` at poll 1633 (the implicit-battery control; its ROM run is meant to differ). |

**Depth.** A nested call can interrupt a call that is itself nested. The exposure recipe has two
nests at the same access count of the same outer call, the second after the first returned; the
port delivered the second inside the first inner call (whose third access is the same GPIO
store), and from poll 128,287 the sensor differed at 52 polls. Nests record the depth (`n N PC K
A D`), the port places a nest only at that depth; exposure then agrees at all 198,541 polls.

**Depth 0.** About 80 recipes that load a save the same way differed from poll 1428 to their end
by one in the interrupt counter. `Solar_InitTimer` sets IME last, and `Solar_StartMeasurement`
clears the counter after `Solar_Enable` returns: the ROM took a timer interrupt in between,
which the clear undid; the port delivered every call at the next sync, after the clear. The
harness now logs an interrupt that lands while the code it left was solar code as a nest at
depth 0 (K data accesses since the last sync; any access by other code than the BIOS vector and
IntrMain ends that), the port puts preemption points in the ten solar functions and delivers
them there. `Solar_StopMeasurement` and the `Solar_Disable` it calls both read the enabled flag
first, so a depth-0 nest at one access matched in either (12 recipes ran ahead); each nest now
carries the count of syncs the ROM had logged.

## 2. The four evidence gaps

* **`Ivy_OnUpdateIdle`** (entry 0 of `gUnk_08606434`, dispatched by `Ivy_DispatchState` from
  `Sword_UpdateTask`): in `staged/DB8D` the Sword enters state 0 at poll 2359, one poll after
  the staged outcome closes (2358, its last move). An honest outcome needs the Sword's control
  state in the staged task watch, and `staged_outcomes`' rule is global; not done.
* **`StoryCharacter_StartAnimStep`, `MessageActor_WaitForState5D`**: entered at poll 1399 of
  `bank/0068` (Paradise, first visit) during the save load, where the scene is static (no input
  changes the projection), so no outcome there passes the load-only control; in `staged/C281`
  they come at 2098, five polls after the destroyed-task close (2093), which needs a new
  observation. Not done.
* **`SceneActorReaction_ApplyCategoryDamage`** needs category 11-13 (12 and 13 are the Axe) and
  hit attribute bit 0x100000. Only the testbench's forced `s.damage` reaches it. No recipe
  enters `ApplyStaggerDamage` or `EndHitCheckDefeat`, the other bit-20 branches, so the bit never
  reaches a scene actor in recorded play. The only constant source of 0x100000 contact
  attributes in C is `ProximitySequence_EmitBurst` (pollen flower, variant 0); the catalog has
  the Axe (2D30) only in scene 3998 and the pollen flower (98CB) never there. No known play
  reaches it; attributes that come from data tables are not excluded.

## 3. The handler's access order

`solar_irqs.mjs order RECIPE` logs every handler call's data accesses (count and FNV-1a hash
of the addresses) on both engines (`port_solar_trace`, harness `solartrace`) and compares them
call by call. midroom: 124,935 calls, 6 distinct sequences, 0 differ. exposure: 4,081,147 calls,
8 sequences, 0 differ (before the depth fix, call 2,637,009 took the 14-access path against the
ROM's 17). By reading the handler, 9 paths are reachable; all but the not-measuring path (7
accesses) were seen; the phase-3-and-up path (10 accesses) cannot be reached.

## 4. The closing poll: RAM beyond the projection

`tools/portcov/ram_close.mjs RECIPE` dumps EWRAM and IWRAM at the closing poll on both engines
and groups the differing bytes by symbol (`--show SYMBOL` lists them). On
`solar-sensor-midroom`, `bank0029-axe-contact` (both with schedules) and
`bank0002-prison-crate` the classes are the same, none read by play:

* `gSoundInfo` (about 2.2-2.8 KB, mixer state and PCM buffer: sound timing), `gCgbChans`,
  `gMPlayMemAccArea`;
* the allocator's heap (about 130-145 bytes at a 0x60 stride): copies of uninitialized stack
  bytes, traced to `AnimSprite_InitLinked` (BUGS.md I1, extended);
* `gScriptVm` (32-40 bytes): saved stack pointers (port 0x003FFFxx, ROM 0x03007Dxx);
* `gEEPROMConfig` (the port's own config pointer), two bytes after `gTransferSavedRuntimeFlag`.

Without schedules, prison-crate also differs in `gVBlankFrameCounter`, `gSunClock`, the solar
variables and three bytes of `gGameStateStorage`.

## 5. Ledger

Full rebuild after merging main 54ed80daea and `make disasm`: every ROM run redone (the harness
changed), 48 minutes with `-j4`. 513 replays carry a schedule (6,541,497 syncs, 67,211,529
handler calls); 135 use recorded lag VBlanks (7 before). The SUMMARY lists the 18 recipes
without a schedule by name.

One verdict had to be kept by hand: `lane9-link-unlock-fresh-save`'s reading judgment
(`tests/outcome_audit_c.json`, "the outcome ... does not check the unlock") lapses when the
recipe's blob changes, and adding the schedule changed it, so the recipe briefly earned credit.
Its outcome did not change, so the judgment's blob was moved to the new file (checked: only `solarIrqs` and `vblanks` differ). Its first reason is out of date:
with the schedule and lag VBlanks the port now reaches all 35,691 polls; the second still holds.
Nine other `fail` judgments had already lapsed on main (their recipes changed after the
judgment); left as they are.

## 6. Cache keys

The audit (notes/audit_2026-12-07.md) found inputs missing from the replay and controls keys.
`module_closure()` now follows the relative imports of the entry scripts (run.mjs, measure.mjs,
movie_outcome.mjs, romcache.mjs, the outcome audit, projection.mjs, session.mjs, gameapi.mjs,
run-game.mjs, rom.mjs); a missing target is an error. That adds `solar_log.mjs`,
`vblank_log.mjs` and the testbench's `runner.mjs`, `menus.mjs`, `support.mjs`, `gcl.mjs`,
`native.mjs`, `replay.mjs` and `scenario.mjs` to every key; scene_observers.mjs stays keyed by
the layouts a recipe names. The conformance and controls keys use the closure of their scripts.
The mGBA libraries and node enter by name and content (`outside_digests`), not by their
absolute folder. The change moves the runtime digest, so it invalidates every cached replay
(and every controls and conformance entry, which hold the replay key): all 1,014 replays of
the ledger (`--plan` in this tree: 0 of 1,014 in the cache). In this branch the harness and
port changes invalidate them anyway.

**The cache that missed completely for wk-frontier13.** Not reproducible as a key problem: a
fresh checkout of main 8ca0e16f4d in another directory (`git worktree add`, own build) computes
for `auto/b26` the cache file `efb94f56…`, which is in the saved cache
(`build/claude-run/cache`), and its `--plan` against that cache finds 1,013 of its 1,014 replays. Every input is the same on both sides; the only
absolute path in the key was node's (now keyed by content). So the 0 of 1,013 came from that
worker's side: most likely its cache was written under the key before PR 1146 (those names can
never match the new ones), or its prepared build differed. `rebuild.py --explain ID` now prints
every input of a replay's key with its digest, to diff two checkouts directly; test:
`test_replay_key_is_the_same_in_another_directory`.

## What could not be checked

* The testbench's staged and menu scenarios and the bank/checkpoint replays carry no schedule
  (they are not recipe files); their sensor state was not measured. The bank/checkpoint ones are
  uncredited.
* The 18 recipes above; for the 8 with one to three differing polls the cause is not found.
* Item 2: no honest outcome for the three functions, no play for the fourth (above).
* The access-order check covers the handler only, on midroom and exposure; the ten other solar
  functions are checked indirectly (the nest address A must match, and 513 recipes settled).
* ram_close was sampled on three recipes only.

## Hand-off

1. **The 16302 family** (8 recipes from one save): find who pauses the measurement at poll 16302
   on the ROM (`Clock_ReadValidatedRtcDateTime` or a save transfer through
   `Save_SuspendRuntimeForTransfer`) and why it comes two polls later on the port. `record`
   prints `syncDiffers`; `build/wkdiff8/cut.py` (scratch, not committed) cut b44 to 20,000 frames
   for a 4-minute repro. If it is the lag VBlank's place in the frame, the lag schedule needs a
   scanline, not only a wait.
2. **The one-poll measuring-flag differences** (8 staged recipes): run `record --keep` and log
   both engines' handler calls around the poll (`solar_irqs.mjs order` on a copy carrying the
   unsettled schedule), to see whether the ROM's handler took the end-of-measurement path one
   call earlier with the same inputs (then an interrupt the harness misses) or with a different
   GPIO read (then the sensor model).
3. **Item 2 outcomes**: the Sword's control state in the staged task watch would let
   `staged/DB8D` close at 2359 (`Ivy_OnUpdateIdle`); `staged/C281` needs an observation five
   polls past the destroyed-task close.
4. **Recording**: new recipes get a schedule from `recipe.mjs` / `stage_recipe.py --write`; a
   recipe that does not settle is reported and kept without one. `solar_irqs.mjs report` sums
   the summaries in `build/portcov/solar-irqs/`.
5. **Lapsed reading judgments**: nine `fail` judgments in `tests/outcome_audit_c.json`
   (lane9-clock-doll-monday/sunday, lane9-link-unlock-input, lane9-stop-return, the four
   reachability-coffin-bike recipes, reachability-screamer-defeat) name an older blob than the
   recipe on main, so they no longer apply. Re-read them, and consider making a recipe change
   that leaves the outcome alone keep the judgment (as done here by hand for one).
