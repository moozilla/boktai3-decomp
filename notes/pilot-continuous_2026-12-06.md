# Continuous pilot playthrough from New Game

Tags: #tooling #port #coverage #pilot #play #sealed-prison #san-miguel

Lane `claude/wk-pilot-e`: start the one continuous playthrough that
[docs/DONE.md](../docs/DONE.md) item 3 proposes as the ordinary-play finish line, and measure
what it costs. Every frame is pad input on the source port from power-on with an erased
cartridge; no bank save is ever loaded. Each kept segment was replayed on the ROM (mGBA
harness) and matched the port at every input poll.

## Hand-off (superseded)

**The current hand-off is in [pilot-continuous_2026-12-07.md](pilot-continuous_2026-12-07.md)**
(lane `wk-pilot-h`: the coffin escort, story 57 on). The section below is the state at story 56.

* **Head:** `tools/portcov/recipes/pilot-continuous.json`, 234,631 frames from New Game with an
  erased cartridge, story 55 in 3254 (Ancient Tree, the Count beaten), no damage taken since
  story 46 and no healing item used. `node tools/pilot/continuous.mjs status` prints it, with
  the head checkpoint (`build/pilot/continuous/checkpoints/`, not committed; a fresh worktree
  verifies the first segment from power-on and writes one).
* **3141 solved** (lane `wk-pilot-g`): the weight switch latches its shutter open on a
  one-frame tap, a bug of the original game (docs/BUGS.md L4); see the 3141 section below.
  **3199 solved**: switches that drop a rock on their own square. **The Count solved**: Dark
  Trance once the gauge fills (the sword alone meets his flash-windup drain). Sections below.
* **Room tool:** `python3 tools/pilot/room.py SCENE [--story N] [--json]` (or
  `node tools/pilot/room.mjs SCENE STORY`) prints the room as a puzzle from the scripts:
  doors with their conditions at that story, shutters and what raises or lowers them, floor
  switches with their mechanism (held, LATCH BY TAP, together, counter, TRAP), blocks, floor
  traps and where they drop Django, timed challenges, items, enemies with spawn conditions and
  attack kinds, story setters and tests, the next beat with its route, hint texts. Read it
  first in any blocked room. Test: `node --test tools/pilot/room.test.mjs`.
* **Story 56** (kept): the CD22 trap of 3254 runs `trinity_count_gone_scene` (proc 2896,
  cutscene 28, finish proc 2861 sets 56) only when gs[0x85c] == 6, the saved tether mode:
  Django must be pulling the Count's coffin. `continuous/coffin-out.mjs` takes hold of it and
  drags it out (19,540 frames in 3254: the drag is slow; the bank 0014 escort took as long).
  The generic router walked out without it and wandered for 10,000 frames (beat scene null).
* **Open blocker: story 57.** Source: 3192's CD23 arrival (proc 3195, from 3199) runs proc
  2954 -> cutscene 187 (Otenko, the Solar Barrier; finish sets 57) only with tether mode 6, so
  the coffin must be pulled 3238 -> 3232 -> 3199 -> 3192, each time through CD22.
  `DOORS=CD22,CD22,CD22 GOAL=57 node tools/pilot/continuous.mjs play
  tools/pilot/continuous/coffin-out.mjs --dry` pulls it into 3232 (366 frames, re-grabs on
  arrival), but on reaching 3199 there is no coffin at all (`observe().coffin` null): it did
  not follow through 3232's CD22. Traced (`build/pilot/probe/coffin-trace.mjs`, prediction
  confirmed): it comes loose at (2676, 2028) on the way down from y 768 to 512, with the
  grip run down from 594 to 278 in 320 frames, and `dragTo` then walks Django out alone.
  Next step, source first: the grip and the drop (`TetherActor_*`, `tactics/coffin.mjs`
  `restOnLanding`: grip reloads with a 128-frame warning and a damaging recovery burst), then
  make the drag stop when the coffin comes loose (`stopIf: !attached`), re-grab, and rest
  when the grip is low. Then 58 (3124, cutscene 19), 59 (shared cutscene 228).
  `advance` has no coffin handling (a walk releases A and drops it; `Pilot.dragTo` holds it). The coffin and the Pile
  Driver come somewhere here: `tactics/coffin.mjs`, `tactics/pile-driver.mjs` and the bank
  segments in `tools/pilot/segments/` have tactics. A boss with no pilot tactic: check
  `tools/pilot/segments/` first, then `boss.mjs`; a boss the sword is too weak for: Dark Trance
  (`tactics/dark-trance.mjs`).
* **ROM harness:** if a keep fails with "unknown command fasttick", `tools/emu/harness` is a
  stale link; `make -f tools/emu/Makefile build/emu/harness` (rom.mjs prefers that one).
* **Uncommitted at hand-off:** none, unless the "Status at the end" line below says otherwise.
* Probe generators (not committed) lived in `build/pilot/probe/`: `room.mjs` (map, lifts,
  observe), `walk2.mjs` (navigate with a trace), `candle.mjs`, `sun.mjs`, `sensor.mjs`. Each
  plays from the head with `advance` to a scene, then reports; run with `--dry`.

### 3141, the weight switch: solved by reading the game (lane `claude/wk-pilot-g`)

Lane rule: no probe without a stated prediction from the source. What the source says:

* **Shutter states** (`include/objects/scene_object_slot.h`, `SlidingDoors_InitLiftPlacement`,
  `SlidingDoors_UpdateRaising`, `SlidingDoors_BeginLowering`): a lift shutter's variant is 1
  while lowered (closed, cell flags 3, height + 1), 2 while rising, 0 once fully raised (open,
  cell flags 0xA), 3 while lowering. `SlidingDoors_ScriptDeactivate` lowers variants 0 and 2,
  so a fully raised shutter *does* drop on release: the previous lead ("raised stays up") was
  wrong as stated. `SlidingDoors_ScriptActivate` raises variants 1 and 3.
* **The switch** (proc 3144/3145/3146, `FloorSwitch_UpdateOccupancy`, `FloorSwitch_Create`):
  option d = 0, so any frame without a body in the square releases it. The first press does not
  activate: it schedules (Script_ScheduleOnce, delay 2) `begin_event`, a 60-frame pan, and only
  then `SlidingDoors_ScriptActivate`, about 92 frames after the press. `begin_event` freezes
  Django two frames after the press.
* **So:** a release that lands before the activate step meets a variant-1 shutter and does
  nothing; the event then raises the shutter and nothing lowers it. The shutter latches open if
  Django is on the switch for one frame only. Holding it through the event (the earlier `shut`
  probe) raises it and the later release lowers it again. This is a bug of the original game
  (docs/BUGS.md L4). Later presses (r700[0xf0] = 5) activate at once and do not latch.
* **Evidence before the probe:** the Autopilot's blank-save movie t77
  (`~/git/boktai3-decomp/.claude/worktrees/autopilot-story-cd95a8/build/autopilot/t77/movie.json`)
  crossed 3141 at story 48. Replayed on today's port with a per-frame trace
  (`build/pilot/probe/t77.mjs`, not committed): Django is on the switch for exactly frame
  206,239 (z 1784, then pushed back to 1796), the event starts at 206,241, cell (6,1) opens at
  206,358 and stays open while Django fights the mummy (35 damage) and walks out at 207,570.
* **Prediction, then one probe** (`build/pilot/probe/latch.mjs`, 2.5 minutes): from (6,7),
  step north until the switch reports pressed, reverse at once; the cell opens after the event
  and CD23 leads to 3148. Confirmed on the first trial (1 frame on the switch, life unchanged).
* **What the route needs:** the scene graph has no other way to 3148 (a BFS over every door of
  `stages.json`, conditions ignored, from 3112 without 3141's CD23 reaches neither 3148, 3154,
  3192 nor 3219). The story-49 setter is 3148's arrival cutscene 185.
* **What a normal player has here** (head against bank 0011, story 45, and 0012, story 49, by
  `build/pilot/probe/diff.py` and `bags.py` over the save regions): the same abilities (slots88
  [0, -1, 2, -1]: no Pile Trap either way), so no item or ability is the intended weight. The
  head lacks what the banks' player picked up in side rooms: the Luna lens (1), swords 1 and 2,
  gun frame 2 and accessories 11, 12, 28, 28; level 6 against 8, life 150 against 160. None is
  needed for 3141. The intended weight is still unknown (the mummy, blind and following
  footsteps, is the likely one; the latch makes it moot).
* **The mummy** (Bok kind 11, Ghoul family; `Ghoul_UpdateAimedDiscThrow`): the disc spawns at
  throw-animation frame 5 (control 0x23) and flies 30 frames; it aims at Django only when he is
  within 45 degrees of the mummy's facing (snapped to four directions) at that frame, otherwise
  it lands one cell ahead of the mummy. General ranged-enemy tactic: stay off its four facing
  axes while it is in 0x23, or strike before frame 5; the lookahead (90-frame attack horizon)
  does this by trial and killed it with no damage.
* **Tactic:** `tools/pilot/tactics/switch-latch.mjs` (`latchShutter`), tried first by
  `advance` for a release switch in front of a blocked door; after a latch the walk goes straight
  through (leaving the room loses the latch). `tools/pilot/room.py` flags such switches as
  `LATCH BY TAP` from the scripts alone.

### 3199, "Look out above!": switches that drop a rock (story 52 to 53)

* **Symptom:** the first story-53 dry run took 30 damage in 3199 on the walk to CD23 (attack
  area 62/356 frames) and failed the standards.
* **Source:** proc 3202 places six floor switches; every press handler (3204 to 3209) calls
  `proc_1231(n, x, 1024, z, 30)` -> `proc_1232` -> `FallingObject` (type 4, flags 2, speed 100,
  power 30, force 48) at the center of its own square, and only then counts toward the item
  counter r700[0x2bc] (above 5: `ancient_tree_3199_items`). The release handlers are empty.
  `FallingObject_UpdateFalling` drops 100 units a frame from y 1024, so the object lands about
  8 frames after the press, with a 60 x 80 x 60 attack box on the center
  (`src/objects/hazards/falling_objects.c`). Every press drops a new one.
* **Map** (`build/pilot/probe/map3199.mjs`): column 6 is wall except rows 3 and 7, and the door
  cell (1,5) is reached only through (3,5), whose only neighbor is the switch at (4,5). So
  one switch must be crossed; the other five are optional (the item puzzle).
* **Prediction:** keeping off five switches and crossing (4,5) by stepping onto the east edge
  of its square, standing still while the rock lands on the center (128 units away), then
  walking on without leaving the square, takes no damage.
* **Tactic** (`tools/pilot/tactics/drop-switch.mjs`; `room.py` reports such switches as `TRAP`,
  `room.mjs` `trapCells`): `advance` keeps the door walk off trap switch cells and, when one
  closes the only path (`trapToCross`), crosses it that way (`crossDropSwitch`).

### The Count (3247, story 53 to 55): the flash windup drain

* **Symptom:** `tools/pilot/continuous/count.mjs` (the bank tactic `tactics/count.mjs`) beat
  the Count from the head, 30 of 30 strikes, but in 4,000 frames (bank 0013's player: 15
  strikes, 1,530 frames) and with 34 damage, over the 18 budget. With the default 2,400-frame
  fight it did not finish.
* **Measured** (`build/pilot/probe/count-dmg.mjs`, a per-frame life watch through the new
  `Pilot.onSample` hook, and `PILOT_TRACE=1`): 29 of the 34 came 1 every 10 frames while the
  Count, 330 units away at life 157 of 503, was in `SceneActorAnimation_UpdateFlashWindup`,
  with no hazard near Django; every lookahead option cost at least 5 over its horizon.
* **Source:** the windup starts a `BackgroundFlash`; `BackgroundFlash_UpdateFlickering` calls
  `PlayerContact_ApplySyntheticContact` on Django every 10 frames wherever he stands, until the
  windup ends or `actionTryUpdate` (`Count_ApplyPendingDamage`) reports a stagger. During the
  windup the Count has state flag 0x100000, so each damaging hit counts toward `hitThreshold`
  (5, the spawn's fourth `health` value); the fifth calls `Count_UpdateSwayReaction`.
* **Refuted on the way:** "fight in sunlight" (the forced-hit path of `Count_ApplyPendingDamage`
  when gGameState+0x876 > 0). With `setSunWhenIdle(64)` the arena's gauge read 10 (0 without),
  yet the fight was identical to the frame (same strikes, same 34 damage, same end frame), so
  that path did not fire here (the guard or the flag reading is not yet understood) and the
  sun is not what the bank fight had more of. The difference is the bank player's damage
  (level 8, swords 1 and 2).
* **First try, a blind rush** (close to 110 and swing every 12 frames through the windup):
  the drain stopped (one 1-point tick), but each close swing drew a 5-point knock-back (mode
  29) about every 80 frames: 26 damage.
* **Second try, `lookaheadFight({ unavoidable })`** (new, general, kept): while a screen-wide
  drain is on, standing still is trialed first and its cost becomes the bar that an attack or
  an approach must not exceed, instead of zero. `defeatCount` passes the windup as
  `unavoidable` and closes in from 120 units. Close in still drew the knock-backs, so it
  waited out most of the drain: 34 again.
* **Solution: damage, the thing the bank player had more of.** Prediction: the trance gauge
  (940 at the arena) fills during the sword phase; Black Django's Dark Fang
  (`tactics/dark-trance.mjs`, which beat the Iron Armor) bites far harder than an 18-point
  sword hit and ends the fight before the windup. Confirmed: `defeatCount(p, frames,
  { trance: true })` transforms when the gauge is full and the trial of the transformation is
  clear, then fights with `fangOptions`: 8 of 8 strikes, the Count beaten in 1,641 frames,
  no damage (the bites heal Django to 150), story 55.

### 3141 before (previous lane's probes, kept for the record)

The story-49 setter is 3148 (cutscene 185), and the only way in at story 48 is 3141's CD23
(1536-1792, 256-512; 3154 and 3219 are reached only through 3148). Probes are in
`build/pilot/probe/` (not committed); each plays from the head with `advance` to 3141 and runs
with `continuous.mjs play PROBE --dry`.

* **Script** (`python3 tools/assets/gclview.py 3141 3142 3143 3144 3145 3146`): proc 3144
  places shutter 0xa31e at CD23 and floor switch 0x5fc0 (origin 1536,256,1536, so cell (6,6);
  `d=0 s=0 f=0`, tile 0xb0bc). Press runs proc 3145: the first time a camera event
  (`begin_event`, pan, `SlidingDoors_ScriptActivate`, area flag 1 bit 6, about 210 frames);
  later presses just activate. Release runs proc 3146, `SlidingDoors_ScriptDeactivate`: the
  shutter closes again. Cutscene 183 (story 48) pans to the switch: Otenko, "A weight
  switch... you can activate one by placing a heavy object on top of it, but for weight
  switches with a cross mark..." (text 8955 to 8957, cut off). Proc 3143: one enemy, 0x56b
  kind 11, a **Mummy** (text 8947 to 8951: blind, hears footsteps), patrolling
  (1920,1152)-(1920,896)-(1408,896)-(1408,1152).
* **Occupancy** (src/objects/floor_switch/FloorSwitch_UpdateOccupancy.c): any scene body with
  flags bit 1 clear inside the 256 square (0 to 32 above) holds it; a kind-0 body (Django)
  counts unless actionMode 3. Option `d` (+0x8E) would keep it down `d` ticks after the
  occupant leaves; here it is 0 (probe `hold`): it releases the next tick. No timed dash.
* **Map** (probe `map`, 256-unit cells, z rows): the switch is a one-cell dead-end alcove
  (6,6), open only to the south (6,7); (6,5) is wall. The way to the door is (6,7), along row 7
  to column 4 or 8, up to row 4, then (6,3), (6,2), the shutter cell (6,1). About 8 cells.
  Django on the switch opens (6,1); stepping off shuts it (probe `shut`); walking to CD23 from
  the switch ends at z 542, in front of the shut door (probe `pile`).
* **Bodies in the registry** (probe `k7`): Django f5eb (kind 0), the mummy 56b (kind 4), the
  Pile Trap marker f5ec (kind 7, at 0,0: the player's Pile Trap, `PileTrap_TryPlace` drops it
  on Django's cell) and Otenko 9cfe (kind 7, at 754,1656, from the cutscene). No block, crate,
  coffin or roaming object.
* **Ruled out:**
  * A block (`holdSwitchWithBlock`): none in the room.
  * The Pile Trap (a kind-7 body placed on Django's cell would hold any switch): not learned.
    gGameState slots88 = [0, -1, 2, -1] (Dash, Dark Trance), and Select+L cycles 0 and 2 only
    (probe `abil`). The Pirate Island recipe `pile-trap-4572-solar-pile` has it much later.
  * Killing the mummy on the switch: `clearRoom` kills it with no damage in 812 frames
    (probe `kill`), but its body moves to (0,0) at once and it did not revive in 2,400
    frames. A dead mummy weighs nothing.
  * Luring the mummy: it reacts to Django only within about 250 units, then throws discs
    (10 per hit, `Ghoul_UpdateAimedDiscThrow`) or swings (5); it never followed Django to the
    switch (probes `mummy`, `lead`; `lead` died at 2529,1133 from discs). Noise in the alcove
    with the mummy 460 units away drew nothing (probe `decoy`). `tactics/switch-lure.mjs`
    (lead, fight downed on the switch, then the door, all as checkpointed trials) is general
    but has no working case; `advance` calls it only after the block tactic fails.
* **Not yet tried:** the bank save after this point is checkpoint 0012 (3154, story 49); 0011
  is story 45 (3095). Build them (`python3 tools/assets/saves.py bank --make`, needs
  `../boktai3trans/saves`) and compare gGameState slots88 (+0x88), bags and area flags with
  the head: if 0012 has a learned ability or an item the head lacks, the room wants it (and
  its source is an earlier side room). Also check `tools/portcov/recipes/` and bank recipes
  for one that crosses 3141 at story 48 (none found by a grep for 3141/3148: only
  staged-registry and coffin recipes mention it), and the cross-mark tile 0xb0bc.
* **Lead worth following first:** `SlidingDoors_ScriptDeactivate` starts lowering only a slot
  whose variant is `SCENE_OBJ_INACTIVE` or `SCENE_OBJ_ACTIVATING`. If a shutter that finished
  rising is in neither state, release does nothing once it is fully open. Probe `shut` held the
  switch 400 frames (the first-press camera event runs inside that) and then walked to CD23
  with the default enemy avoidance: "out of frames" after 1,500 frames, and Django had no
  position at the end (dead or in a game over; the mummy's discs probably). Repeat it with the
  mummy killed first (`clearRoom`, 0 damage) and read slot 0xa31e's variant in the 0x85e6 pool
  before and after the release: if the shutter stays up, the room is "kill the mummy, stand
  on the switch until the shutter is up, walk out", and `advance` needs only a longer hold.

## The driver

`tools/pilot/continuous.mjs` keeps a chain of segments.

* **State.** The chain head is the committed recipe
  `tools/portcov/recipes/pilot-continuous.json`: one growing movie from power-on, battery
  `{"erased": true}` (8 KiB of FF, both engines). `tools/pilot/continuous/chain.json` lists the
  kept segments (frames, polls, start and end story/scene/life, play score, scripted damage,
  healing policy, wall-clock seconds of play including search, and of ROM verification).
  Nothing else carries state: `play` opens the pilot with `from` = the head movie, the port
  replays it exactly (about 2,000 to 4,000 frames per second headless) and the segment's
  generator continues from that frame. That replay is the checkpoint; resuming costs seconds.
* **Keeping.** A segment is kept when its objective returns true, its score passes
  `tools/pilot/standards.mjs` (or the segment's declared policy), and the ROM replay of the
  whole movie matches the port at every input poll of the new segment (earlier polls were
  checked when their segment was kept). The driver then appends an `expectedOutcome` review at
  the closing poll (scene, story, player life), rewrites the recipe and appends to chain.json.
  `--dry` runs a generator from the head without keeping anything (exploration probes).
* **One growing recipe, not one per segment.** A segment can only start from power-on (no save
  is loaded), so a per-segment recipe would repeat every earlier segment's input; the ledger
  replays one ordinary run from New Game with a reviewed outcome at every segment boundary. The
  cost is that `rebuild.py --only pilot-continuous` replays the whole movie (90 s for 74,000
  frames).
* **Goals from game state.** `tools/pilot/story.mjs` `advance` plays room by room toward the
  scene whose script raises the story counter to its next value (tools/assets/story.py), routed
  over `build/assets/stages.json` doors with their conditions evaluated now. The bank saves
  (`tools/portcov/bank.json`) serve only as a map: when the next beat's room is done or its
  setter cannot be reached, the door toward the next bank checkpoint's scene is preferred.
  `tools/pilot/continuous/beat.mjs` is the generic segment (`GOAL=story [SCENE=] [HEAL=n]`);
  boss rooms get their own segment module (`bronze-armor.mjs`).

### General tactics added (not room scripts)

| Capability | Where | First needed |
|---|---|---|
| Title, New Game, password prompt, name entry, intro | `untilControl` (menus.js policy `gameStart: 'new'`) | 6554 |
| Evade an unbeatable scripted enemy until its timer | `lookaheadFight` with no target | Vanargand dream 6554 |
| Take the items the beat room places (story item pickups) | `openItems` + `lib.collect` | 2698 solar fruit, story 4 |
| Push blocks / break crates when a door has no path | `p.navigate(..., { allowPush, allowBreak })` | 2724, 2776 |
| A shut door in a room with enemies (trap room) | clear the room with the lookahead, retry | 2744, story 12 to 14 |
| Fight only what comes within 200 units of the route | `navigate stopIf` + lookahead, unnamed contact fight | 2731 spiders, 2789 ghouls |
| Levers: crates with a toggle script | `observe` switches `kind: 'lever'`, `lib.hitAt`, wait for the script | 2782 iron grate |
| Sweep the room for area triggers | `unwalked` cells, door boxes excluded | beat rooms |
| Town and world maps | `lib.hub` + `lib.chooseHub`, least-visited entry first in a beat town | San Miguel 2553 |
| Talk to each person, twice on a second visit | `lib.people` + `lib.interact` | San Miguel tour (10 facility flags + proc 2301's second talk) |
| Spend level-up points as they come | `lib.spendStatPoints` | 2799 |
| Scripted damage reported separately | `standards.sampleFrame(..., scripted)`: script control (gEngineFlags 0x200) or a message open | Lita's "shock therapy" |
| Healing items only by a segment's declared policy, outside fights | `advance({ heal })`, counted in `healingItems` | after Lita |
| Light a scripted Breakable (candlestick) with an owned lens carrying its state's flag | `breakerMeans` (tools/autopilot/breakers.py data) + `lightBreakable` (Quick Change, Solar Gun, `hitAt` from 2/1/3 cells) | 2984's B88C (Flame; story 36 to 38) |
| Explore when the beat room wants a means the bags lack: open chests, least-visited doors, until the bags change | `explore` in `advance`, `closedChests` | Flame lens chest in 2999 |
| Charge the gun: hold the sensor in light while a shot waits for energy, charge where the player's sun flag (0x10) shows | `needEnergy`, `p.setSun`, `lib.chargeEnergy` | 2973 street, for 2984's shot |
| A delayed counterattack: the attack trial looks `attackHorizon` (90) frames ahead | `lookaheadFight` | 3112/3124 skeletons |
| Step out of a corner: two-leg escape search when every single move costs life | `lookaheadFight({ escape })` | 3124 |
| Walk with a lookahead: trial 60 frames of the route, fight on damage | `guardedNavigate` in `advance` | 3112 skeleton lunges |
| A downed undead is not a foe (life 1, control 0x39 until it revives) | `downed`, `foes` | 3124 (14,000 frames of re-fights before) |
| Enemy avoidance blocks the only path: retry without it | `Pilot.navigate` | 3091 to 3095 |
| Release floor switches: hold with a block, or lure an enemy onto it (work in progress) | `holdSwitchWithBlock`, `tactics/switch-lure.mjs` | 3141 |
| A shutter that latches on a one-frame tap (room.py `LATCH BY TAP`): tap, walk straight through | `tactics/switch-latch.mjs` in `advance` | 3141 |
| Switches that drop a rock on press (room.py `TRAP`): keep off; cross the one on the only path from its edge | `tactics/drop-switch.mjs`, `room.mjs trapCells` | 3199 |
| Damage everyone takes whatever Django does (a screen-wide drain): the cost of standing still is the bar | `lookaheadFight({ unavoidable })` | the Count's flash windup |
| A boss the sword is too weak for: Dark Trance when the gauge fills | `defeatCount(..., { trance })`, `tactics/dark-trance.mjs` | the Count |

## Incremental verification (lane `claude/wk-pilot-f`)

Each kept segment used to be verified by replaying the whole movie from power-on on both
engines (177 s at 195,692 frames, growing with the head). Now the check of a new segment
starts from the previous segment's verified end:

* **Checkpoint.** When a segment is kept, the verification run also writes its end state:
  the harness's new `savefull` command (an mGBA savestate with the cartridge save data as
  extdata, so a fresh harness can `loadstate` it) after the last poll, and the port session's
  snapshot (live wasm stack, module data, GBA regions; about 200 KiB gzipped) at the same
  point. `tools/pilot/checkpoint.mjs` stores both in
  `build/pilot/continuous/checkpoints/poll-NNNNNNN/` with SHA-256 of each file, of the movie
  prefix (keys and sensor log) and of the game.wasm, and the lux in effect.
* **Use.** The next segment's ROM replay loads the state (the tick count restarts at 0) and
  replays only the new polls; the port replays the first 60 polls from power-on (to reach the
  main loop's VBlank wait, where the snapshot was taken: a snapshot restores memory, not the
  wasm call stack), jumps to the snapshot and plays the new frames. The pilot itself also
  jumps to the head checkpoint instead of replaying the head movie (`NOJUMP=1` replays).
  A checkpoint is used only when every hash agrees; otherwise the check starts at power-on.
  chain.json records `verifiedFrom` for each segment.
* **Full replays stay.** `node tools/pilot/continuous.mjs verify` replays the whole movie from
  power-on on both engines, compares every poll, and rewrites the head checkpoint; the
  chained checkpoint's game state must come out identical (CPU, timers, DMA, GPIO, I/O other
  than sound and serial, palette, OAM, VRAM, IWRAM, EWRAM, save data: a replay through a
  savestate differs from an unbroken one only in mGBA's audio buffers, sound registers and
  RCNT, 17 bytes measured). `play` runs it by itself before a segment whenever 5 segments
  have been kept since the last one, and every hand-off runs it. The results are in
  chain.json `fullChecks`. The ledger's own rebuild of the recipe is a power-on replay too.
* **Test.** `node --test tools/pilot/checkpoint.test.mjs` (40 s): polls 19,000 to 21,000
  verified from a checkpoint match (2.0 s against 19.1 s from power-on), end in the same game
  state as the unbroken replay, and four corruptions are caught: a flipped byte in the ROM
  state (hash), Django's life changed in the ROM half and rehashed (first poll differs),
  the same in the port half, and the same change in both halves (passes the segment
  comparison; the full replay's end state differs).
* First full replay at the story-46 head: 195,664 polls, match, 180 s (port and mGBA).
* Hand-off full replay at the story-47 head: match, 195 s, and the chained checkpoint's game
  state came out the same as the unbroken replay's.

## Take standards and where they were relaxed

The take standards of `tools/pilot/standards.mjs` hold for every kept segment: room and fight
damage at most 12% of max life, at least 75% of strikes connect, attack-area overlap at most 8%,
no healing items. Two separations were added, and one per-segment policy:

* **Scripted damage is not room damage.** Damage taken while a script holds the player
  (gEngineFlags 0x200) or a message is open is counted as `scriptedDamage`, not against the room
  budget. The case: in San Miguel, Lita's "shock therapy" scene sets Django's life to 1 as part of
  the story (text 2928). No input can avoid it. The story-32 segment recorded 94 scripted damage:
  that scene plus the life already lost before it.
* **Healing items by declared policy.** After that scene the player stands at 1 life, so the
  story-32 segment declares `heal: 4` (policy `{healingItems: 4}`). Between rooms and never in a
  fight, when life is under half, the pilot uses an item from the pause menu. Three solar fruit
  were used (43 to 95, then 1 to 53 to 105). Every later segment declares the same policy; none
  has used an item since.
* Damage accepted within the normal budget: 2 in 2731 (spider contact), 2 in 2789 (Ghoul
  contact), 3 in the Bronze Armor fight (32/32 swings connected), 9 in 2973 (Lifeless Town
  undead, 7% of 130).

## Segments kept

Each was played on the port, then the whole movie replayed on both engines; all match
(strict portcov-v3 comparator, every poll from the segment start). Play seconds include the
generator's searches; verify seconds are the port replay plus the mGBA replay.

| Segment | Frames | Story | End scene | Room damage | Scripted | Heals | Play s | Verify s |
|---|---|---|---|---:|---:|---:|---:|---:|
| new-game | 0 to 7,558 | 0 to 1 | 6554 | (unscored) | 0 | 0 | 3 | 7 |
| dream-vanargand | to 17,962 | 1 to 2 | 2698 | 0 | 0 | 0 | 31 | 17 |
| story-5-scene-2705 | to 20,656 | 2 to 5 | 2705 | 0 | 0 | 0 | 6 | 20 |
| story-7 | to 24,142 | 5 to 7 | 2712 | 0 | 0 | 0 | 10 | 23 |
| story-8 | to 27,845 | 7 to 9 | 2731 | 0 | 0 | 0 | 12 | 26 |
| story-14 | to 41,078 | 9 to 14 | 2744 | 2 | 0 | 0 | 23 | 38 |
| story-18 | to 47,087 | 14 to 18 | 2759 | 0 | 0 | 0 | 41 | 44 |
| story-19-scene-2782 | to 52,405 | 18 to 19 | 2782 | 0 | 0 | 0 | 13 | 46 |
| story-23 | to 57,375 | 19 to 23 | 2799 | 2 | 0 | 0 | 19 | 52 |
| bronze-armor | to 61,052 | 23 to 24 | 2803 | 3 | 0 | 0 | 260 | 56 |
| story-30 | to 76,956 | 24 to 30 | 2537 (world map) | 0 | 0 | 0 | 20 | 72 |
| story-32 (HEAL=4) | to 145,957 | 30 to 33 | 2961 Lifeless Town | 0 | 94 | 3 | 53 | 136 |
| story-40 (HEAL=4) | to 165,879 | 33 to 40 | 3011 | 9 | 0 | 0 | 117 | 183 |
| story-43 (HEAL=4, NEAR=320) | to 176,823 | 40 to 43 | 3087 | 9 | 0 | 0 | 134 | 163 |
| iron-armor (HEAL=4) | to 192,073 | 43 to 45 | 3095 | 0 (22/22 strikes) | 0 | 0 | 87 | 174 |
| story-46 (HEAL=4, NEAR=320) | to 195,692 | 45 to 46 | 3107 | 0 | 0 | 0 | 50 | 177 |
| story-47 (HEAL=4, NEAR=320) | to 202,530 | 46 to 47 | 3112 | 0 | 0 | 0 | 147 | 91 (from poll 195,664) |
| story-49 (HEAL=4, NEAR=320, HORIZON=80) | to 212,470 | 47 to 49 | 3148 | 0 (26/26 strikes; 3141 by latch) | 0 | 0 | 209 | 205 (power-on) |
| story-51 (same) | to 216,808 | 49 to 51 | 3154 (Trinity's chest run) | 0 | 0 | 0 | 3 | 4 |
| story-52 (same) | to 220,958 | 51 to 52 | 3192 | 0 (21/21) | 0 | 0 | 124 | 4 |
| story-53 (same) | to 228,031 | 52 to 53 | 3238 (bank 0013, before the Count) | 0 (37/37; 3199 rock switch crossed from its edge) | 0 | 0 | 221 | 7 |
| count (HEAL=4, FIGHT=9000, trance) | to 234,631 | 53 to 55 | 3254 (the Count beaten) | 0 (8/8, Dark Fang) | 0 | 0 | 64 | 7 |
| coffin-out-56 (DOOR=CD22) | to 254,352 | 55 to 56 | 3238 (the Count's coffin out of 3254) | 0 | 0 | 0 | 5 | 19 |

Totals: 202,530 frames (56 minutes of game time), story 0 to 47, 1,026 s of play and 1,325 s
of verification. The story-47 check started from the story-46 checkpoint (ROM half; the port
half was refused because game.wasm had been relinked, so the port replayed from power-on). The story-32 segment is long because the first San Miguel tour visits every
facility twice (55,000 scored frames of walking and talking).

## Rates (measured at the story-43 head)

* **Kept play:** 176,823 frames (49 game minutes), story 0 to 43, in about 2 h 45 min of
  worker time (20:05 to 22:50 UTC, one worker, including every failed attempt and diagnosis).
  That is about 64,000 kept frames per worker-hour.
* **Wall-clock per 1,000 kept frames:** 56 s of worker time all-in. Machine time alone (play
  plus ROM verification of kept segments) is 742 + 883 s, so 9.2 s per 1,000 frames; failed
  attempts and `--dry` probes roughly double that.
* **Tokens per 1,000 kept frames:** not metered in this session. Estimate: the session used
  about two full context windows (one compaction), on the order of 400,000 fresh tokens plus
  cached re-reads, so roughly 2,000 to 3,000 fresh tokens per 1,000 kept frames. Most went to
  diagnosis (GCL reading, probes), not to play.
* **Ordinary-play agreement:** `rebuild.py -j2 --entry-only --only pilot-continuous` on the
  story-43 recipe: pass, ROM match, 3,584 symbol functions entered, 3,583 with ROM agreement
  (290 s). `tools/pilot/newly_agreed.py`: **8 functions newly agreed in ordinary play**
  compared with the committed coverage/ledger.tsv. 3 had no agreement before
  (ProjectileEffect_DestroyManager, ProjectileEffect_OnColliderExpire, SlotRegistry_RemoveSprite)
  and 5 move from staged to ordinary (PauseMenu_ReadDirectionRepeat,
  InventoryGrid_UpdateStatPreview, Presentation_CommitListValues,
  Presentation_UpdateAllocationSelection, MenuSelection_ProcessConfirmation). About **3 per
  worker-hour**. This stretch is already well covered by the Autopilot and bank recipes, so the
  ledger gain is small. The value of the run is that every frame is ordinary play from power-on.
* **Story-46 head** (`rebuild.py -j1 --entry-only --only pilot-continuous`, 318 s): pass, ROM
  match, 3,718 functions entered, all agreed. `newly_agreed.py`: the same 8 as at story 43, so
  **0 new** for stories 43 to 46 (the Iron Armor and Lifeless Town are covered by the bank
  recipes). Lane `wk-pilot-f` so far: 0 new per worker-hour.

* **Lane `wk-pilot-g`** (21:31 to 00:21 PST, one worker, including the 3141, 3199, Count and
  coffin source reading, the room tool and every probe): 51,822 kept frames (story 47 to 56,
  7 segments), about **18,000 kept frames per worker-hour**, a third of the early-game rate:
  each new room mechanism costs a source read and a tactic. Machine time for the kept
  segments: 626 s play, 246 s verification, plus a 225 s full power-on replay (match at
  234,631). Ledger at the story-52 head (`rebuild.py -j1 --entry-only --only
  pilot-continuous`, 362 s): pass, ROM match, 3,913 functions entered, all agreed;
  `newly_agreed.py`: **0 new** (Ancient Tree is covered by the bank recipes), so 0 per
  worker-hour.

### Whole-game estimate

The game runs to about story 192 (story.json). The Autopilot needed 732,000 frames to reach
story 82; this run needed 177,000 for 43 (the first 43 values are shorter than later ones).

* **Frames:** remaining 149 story values at 5,000 to 9,000 frames each, plus side trips: 0.8 to
  1.5 million more frames, 1.0 to 1.7 million in all (4.5 to 8 hours of game time).
* **Worker time:** at today's 64,000 kept frames per worker-hour, 13 to 25 more hours if
  blockers keep their rate. Each new area brings 3 to 6 new blockers. About half of today's
  time went to blockers, and the general tactics carry over, so the low end needs later areas
  to reuse them. Boss rooms with existing pilot tactics (`tools/pilot/tactics/`) are quick;
  bosses without one cost 1 to 2 hours each. **Range: 15 to 35 worker-hours** to the credits,
  about 60 to 140 kept segments.
* **Machine time:** verification replays the whole movie, so it grows with the head: at 1.5
  million frames a segment's ROM check takes about 20 minutes. Past story 80 the driver
  should check each new segment from the previous segment's verified end: an mGBA state saved
  there, and the port resumed at the same poll. That is a one-time change to `replay`, which
  today starts both engines at power-on. The ledger's own replay of the whole recipe stays a
  power-on run.

## Port and ROM differences met (not fixed; port/core untouched)

* **Solar sensor change during a measurement.** Recipe: the story-40 attempt from the story-33
  head (`GOAL=40 HEAL=4 beat.mjs`, with an immediate `p.setSun`). The sensor went from lux 232 to
  64 at frame 158,503 while Django stood in 2984. First difference: tick 158,484 (frame 158,512),
  field `sun` (gGameState+0x876, the level Solar_UpdateMeasurement stores): port 0x0A00, ROM 0.
  The ROM's sensor converts over many timer interrupts (docs/SOLAR_SENSOR.md); the port reads the
  new threshold at once, so the new level arrives earlier on the port. **Way around:**
  `Pilot.setSunWhenIdle` holds a sensor change until gSolarEnabled is 0 (about 30 frames of each
  room transition), so both engines start their next measurement with the same light.
  Main now records a sun-sensor schedule for ledger recipes (PR 1133); live pilot play has
  none yet, so the pilot still changes the sensor only during room transitions.

No bug in the original game was found in this stretch (docs/BUGS.md unchanged).

## Blockers, ranked by how often they stopped play

Counted as stops of a segment attempt (an attempt that ended without its objective, or failed
the keep gate) from New Game to story 43, about 30 attempts in all.

| Rank | Blocker | Stops | Where | Fixed by (general tactic) |
|---:|---|---:|---|---|
| 1 | A room puzzle the router cannot see: blocks, crates, a lever, a candle | 6 | 2724, 2776, 2782, 2984 | push/break retry; levers from crate toggle scripts; Breakables lit with a lens |
| 2 | Routing that is right by scene but wrong by entrance or state: two doors into one scene, a locked door, a door shut by a trap | 6 | 2744, 3073/3078 (lifts), 3035 (Red Key) | trap-room clear; entrance blame (`otherEntrance`); key detour (locks.json) and `openKeyDoor` |
| 3 | Fight damage over the 12% budget | 4 | 3028 skeletons, 2731 spiders, 3095 Iron Armor | route fights stop earlier (`NEAR=320`); unnamed contact fights; boss segments with the lookahead |
| 4 | Story setters that need more than walking in: conversations, a second conversation, an item pickup in a room the objective fires in | 4 | San Miguel tour (10 facilities + proc 2301), 3087 key | talk to everyone twice; key detour |
| 5 | Means the bags lack (a lens; gun energy with the sensor in shade) | 2 | Flame lens in 2999, energy for the 2984 shot | explore mode (chests); charge in a sunlit room |
| 6 | Scripted damage and the healing it forces | 1 | Lita (San Miguel) | scripted damage reported apart; declared healing policy |
| 7 | A port/ROM difference | 1 | sensor change in 2984 | change the sensor during a transition |
| 8 | Ping-pong between two rooms with no progress | 2 | 2553/2537, 2973/2984 | idle stop after 40 new-scene arrivals; failures cleared on a story beat |

Story 47 to 53 (lane `wk-pilot-g`) added: a room puzzle the router cannot see (rank 1) twice,
3141's latching shutter and 3199's rock switches, each solved from the scripts first and then
one predicted probe; tool or harness faults (a stale ROM harness, a stack overflow in the
checkpoint replay) twice; the walk standard's attack area once (3112, fixed by HORIZON=80).

Most stops were found in one attempt and fixed in one to three more; none needed a
room-specific script except the boss segments, which are parameterized (`boss.mjs`).
