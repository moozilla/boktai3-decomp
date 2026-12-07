# Continuous pilot playthrough, continued (lanes `claude/wk-pilot-h`, `-i`, `-j`)

Tags: #tooling #port #coverage #pilot #play #ancient-tree #coffin

Continues [the 2026-12-06 note](pilot-continuous_2026-12-06.md) (driver, verification,
standards, segments to story 56, rates and blockers up to there). Same rules: ordinary play
from power-on on an erased cartridge, every kept segment replayed on the ROM and matched at
every input poll.

## Hand-off (current, lane `claude/wk-pilot-k`, on top of `-j` below)

* **Done (item 3's first half):** the navigator now honors `stopIf` every frame.
  `tools/autopilot/lib/world.js`: `stepTo` checks `opts.stopIf` before each frame and, when
  a `stopIf` is given, presses one frame at a time (two as before without one) and returns
  `{ reached: false, reason: 'stopped' }`; `safeStep` checks it first and does not fall back
  to `searchTo` after a stopped step (it still restores the fall snapshot); `navigate`
  returns `stopped` right after a stopped step, and the failed-step `g.until` wait (60..600
  frames) ends on `stopIf` too. Not changed: `searchTo`'s beam search (narrow cells and
  falls) still runs to its depth; if 3452's platforms take that path, the next stop is there.
  No limits, budgets, scores or `chain.json` touched.
* **Test:** `tools/autopilot/world-stop.test.mjs` plants a cell ~500 frames long and a
  `stopIf` that turns true at frame 20: the walk ends by frame 21 (and walks to the end
  without one). `node --test` in `tools/autopilot`: the new file passes; `story-skills`
  fails only "live pressure plates use the center" (it loads only `floor-switches.js`, which this
  change does not touch). `tools/pilot`: `checkpoint`/`reassess` pass;
  `room.test.mjs` and `test.mjs` fail in this worktree because `room.py` needs the built
  base (`tools/worktree.sh --here` could not run in this lane), not from this change.
* **Next:** re-apply the hazard guard of item 3 (b) in `guardedNavigate` (return the plain
  walk only when `!p.metrics || left <= 0`; with no foes and no `observe().hazards`, walk
  `chunk` frames unguarded and loop; else the usual trial), then from a built worktree run
  `GOAL=75 node tools/pilot/continuous/beat.mjs` (3452 is reached at 381,568). Check with a
  `--dry` log per chunk that a 12-frame chunk now lasts 12 frames.

## Hand-off (lane `claude/wk-pilot-j`)

* **Head:** 374,446 frames from New Game, story 74, scene 3457, life 93 of 180.
* **Full replay** (start of the lane, fresh worktree, no checkpoint): `continuous.mjs verify`
  through 370,061, every one of the 370,033 polls compared: match, 378 s.
* **3441's attack areas were a measuring error** (fixed in general, not by a limit). Probe
  (`onSample` logging the hazards on every in-danger frame of the GOAL=74 walk): every one
  was a golem's attack collider in its charge state (`Golem_UpdateAttackProperties`, motion
  flag 0x100: flags 0x2301, contactFlags 0, power 14 and 16) with Django 800 to 1,000 units
  away (Django (2580, 3690); golems at (3396, 3712) and (2490, 2688), boxes 64 x 120 x 64).
  The pilot's `overlaps` read any collider with flag 0x200 as a span from its offset (0) to
  its position, so a charging golem "covered" the whole room toward the origin. The game
  never does that: `Collision_ProcessPairs` tests every pair with `Box_Overlaps` (center at
  position + offset, `PositionList_UpdateTranslatedCoordinates`; half extents summed into an
  s16), and the segment test `Collider_TestSegmentCollision` has no caller (no reference in
  the code or data). `overlaps` now is that test for every collider (test.mjs has the 3441
  case). The golems are real threats when touched (default state contactFlags 0x10 and a
  power from the actor's attack table; charge power scales with speed), but neither run came
  near one.
* **Story 74 kept** (`story-74`, `GOAL=74 beat.mjs`, unchanged segment): 370,061 -> 374,446,
  3413 -> 3431 -> 3436 -> 3629 -> 3441 -> 3457. Damage 0 in every room, 0 attack-area
  frames, no life gain, no item; ROM match from the 370,033 checkpoint (no sensor change).
* **Story 75 (armor in 3466) not kept yet.** 3457's CD25 is at y 1024; Django arrives at
  entrance 7 (CD22, y 512), where it has no path. It is reached from entrance 9 (CD24, y 768),
  the arrival from 3452's CD23: 3457 CD23 -> 3446 CD23 -> 3452 CD23 -> 3457 -> CD25.
  1. `GOAL=75 beat.mjs`: 40 rooms 3457 <-> 3441 and rejected (`no story progress`). advance
     skipped CD25 for the visit only, then took the fewest-hops door, CD22 to 3441, whose only
     way back is entrance 7 again. Fix in `advance`: a goal door with no path is also
     recorded for the arrival entrance (`scene@entrance:box`, which `routeDistances` already
     honors), so the route goes round by 3446 and 3452.
  2. With that, the route went 3457 -> 3446 -> 3452, but 3452 cost 31 (budget 21). Probe
     (`p3452`, plain walk through the three CD23s, every life drop logged): 3 x 9 from trap
     shots (`TimedSpriteEffect_OnColliderContact`, power 9, 8 x 32 x 8, flying along the lanes
     x 2432 and z 2176; Django's path ran up the x lane) and 4 from the slime's body
     (`Slime_ApplyBodyHit`). The shots start about 50 frames after Django's control returns
     (hazard count 0 -> 2 -> 4 while he stands at the entrance, then 3-4 all the way; no
     enemy until the slime appears near (2432, 1920)), so `guardedNavigate` walks plain (it
     guards only while `foes` is non-empty).
  3. Two tries to guard on hazards too both failed the same way (walkHit 27 at 382,116 in
     3452, then the slime fight; not kept, reverted): (a) `guardedNavigate` guarding when
     `observe().hazards` is non-empty (the walk had started plain at entry, before the shots);
     (b) the same plus an unguarded walk in 12-frame chunks that looks again. (b) should have
     run 60-frame trials once the shots were up; it took the same hit at the same frame.
     **Cause found** (a `--dry` run with a log per chunk inside `guardedNavigate`, version
     (b)): the trials did run (381,628: 60 frames, hurt 0), but the "12-frame" chunk after it
     walked about 300 frames and took 18, and later trials lasted 64 and 174 frames. The
     autopilot navigator (`tools/autopilot/lib/world.js` `navigate`, line ~450) checks
     `stopIf` only once per path cell, before each cell's walk, not per frame, so neither the
     chunk nor the trial length is what `guardedNavigate` asks for on long or slow cells
     (3452's moving platforms). **Next step:** make the per-cell walk honor `stopIf` every
     frame (the cell walk is `safeStep(cx, cz, opts)`, and a failed step
     waits 60 to 600 frames in `g.until`; both need `opts.stopIf` in their loops; this is shared with the Autopilot, so
     run `node --test tools/autopilot/*.test.mjs`), then re-apply the hazard guard of (b) (not
     committed: in `guardedNavigate`, return the plain walk only when `!p.metrics || left <= 0`;
     with no foes and no `observe().hazards`, walk `chunk` frames unguarded and loop; else the
     usual trial) and run `GOAL=75 beat.mjs` (3452 is reached at 381,568, about 2.5 minutes
     from the checkpoint). Alternative: a 3452 segment that keeps off the lanes (the shots
     fly along x 2432 and z 2176 only).
     Then the armor in 3466 (836 HP; the Autopilot needed Dark trance as soon as the gauge
     was full, notes/autopilot-continuous_2026-11-26.md "Armor in 3466").
  4. Also wasted: the first CD25 failure with a bat present runs the `doorShut` branch
     (`clearRoom`, 4,800 frames; the bat at y 1288 is out of reach), and the route first
     tries 3441 and 3446's CD22 (both land at 3457's lower floor) before 3452: about 7,000
     frames from 374,446 to 3452.
* **Not done:** the two untraced 18-damage hits (3413 at story 73, 3386 at story 70). With no
  checkpoint before them a trace needs a port replay from power-on to the room plus a damage
  hook; not cheap in this lane's time.
* No lookahead search beyond `advance`'s usual fight and walk trials. No bugs of the original
  game found (docs/BUGS.md unchanged).

## Hand-off (previous, lane `claude/wk-pilot-i`)

* **Head:** 370,061 frames from New Game, story 73, scene 3413, life 93 of 180.
* **Full replay:** `continuous.mjs verify` replayed the whole movie from power-on through
  370,061 and compared port and ROM at every input poll (370,033 polls): match, 356 s, chained
  ROM state same (chain.json fullChecks). Stories 70, 71 and 73 are inside it.
  `node tools/pilot/continuous.mjs status`.
* **Story 70 kept** (`story-70`, `GOAL=70 beat.mjs`): 346,522 -> 356,879, 3377 -> 3386 ->
  3391 (lift at CD42) -> 3395 -> 3400 -> 3413. Damage 18, all in 3386 (6,880 frames: 9 on a
  blind walk-on after three dangers with no foe near, 9 in ghoul fights; room budget 21), 0 in
  3400 (the navigator now routes round its two popbuds' trigger range). No life gain, no
  item. **Max life 170 -> 180** at 346,934: advance spent a level-up's two stat points.
  Checkpoint replay matched every poll (346,494 -> 356,851).
* **Story 71 kept** (`story-71`, `GOAL=71 beat.mjs`): 356,879 -> 360,266, 3413 -> 3616 ->
  3422, 0 damage, no life gain, no item; checkpoint match. 3413's talk to proc 40190 used
  about 1,300 frames with no lines (a candidate for the dialogue-waste lane).
* **Next: story 73** (no 72 in story.py). `GOAL=72 beat.mjs` was rejected: 40 rooms between
  3413 and 3400 with no progress. Read: 73 is proc 3419, the completion script of the third
  hit switch in 3413 (proc 3416 -> proc_1090 -> `HitSwitch_AddFromScript`, at (3072,2560),
  (2304,2304), (2816,1792)); `HitSwitch_ReceiveCollision` counts only reaction flag 0x20, the
  Earth lens (lens 5), in a chest in 3425 behind blocks (as the Autopilot found:
  notes/autopilot-continuous_2026-11-26.md). `advance` has no hit-switch step. New segment
  `tools/pilot/continuous/earth-switches.mjs`: CD23 to 3425, collect, advance to 3413, hit
  the open switches with the lens. Prediction: lib.collect plans the pushes and takes the
  lens; three switch completions set 73. **Confirmed** on the first run (story 73), but
  rejected on `connected 0/15 strikes`: lens shots at switches were never credited. The
  strike counter now credits a player attack that raises a switch's hitCount (the hook on
  `HitSwitch_ReceiveCollision`, like quest barriers and cannon slots), and the segment fires
  only the hits still needed.
* **Story 73 kept** (`earth-switches-73`): 360,266 -> 370,061, 3422 -> 3425 (Earth lens,
  4,297 frames with the block pushes) -> 3422 -> 3616 -> 3413 (three switches, 3 hits each).
  12 strikes, 9 connected. Damage 18, all in 3413 (room budget 21 of 180), source not traced.
  No life gain, no item use. Checkpoint match.
* **Next: story 74** (proc 3283 in 3457, cutscene 33). The Autopilot's route from 3413 was
  3431, 3436, 3629, 3441, 3457; 3413's CD24 to 3431 had "no path" for advance before the
  switches were done (the third switch's completion raises a cell). `GOAL=74 beat.mjs`
  reached story 74 in 3457 at about 374,000 with 0 damage, but was rejected on the standard:
  **3441 attack area 123/518 frames** (limit 8%). Retry with `NEAR=400` (prediction: stopping
  to fight earlier keeps Django out of the attack areas) also failed: 144/1,073 (13%), one
  fight, no damage. Next: read what 3441's attack areas are (log `observe().hazards` owners
  and callbacks on each in-danger frame, as probe b3400b did for 3400) before a third try.
* **Story 67-68 kept** (`doors-cd23-67`, new `tools/pilot/continuous/doors.mjs`): 341,750 ->
  343,599. 3363's beat is its own CD23 (back into 3363 at entrance 58, whose arrival runs
  cutscene 32, story 67; then on to 3373, cutscene 188, story 68); `advance` never takes a door
  into its own scene and went CD22 <-> 6211 for 40 rooms. 0 damage, checkpoint match.
* **Story 69 kept** (`story-69`, beat.mjs): 343,599 -> 346,522, 3373 -> 3377, 0 damage, no
  item. **Max life 160 -> 170** at 344,011: advance spent a level-up's two stat points (not a
  life gain; life stayed 129). advance set the sensor back to shade (lux 232) at its first
  transition; with that change in the segment the checkpoint check failed on `sun` (tick
  345,846, port 0x0A00, ROM 0), so it was verified from power-on (`VERIFY=power-on`, 333 s,
  match). The sensor is now at shade again; later segments without a change verify from the
  checkpoint.
* **Coffin bike kept** (`coffin-bike-65`, `tools/pilot/continuous/bike.mjs`): 332,510 ->
  341,750, story 64 -> 65 -> 66. Unscored (no field player). The bike lost 75 of its 360 HP
  (two hits, at course x 20,658 and 22,209), no game over; Django's life unchanged. Lookahead
  search: the head chase's `ride` (each lane input for 8 frames, best of six 60-frame
  continuations). ROM match from the 332,482 checkpoint (no sensor change in it). A first
  `GOAL=65 beat.mjs` run reached story 66 only after three game overs on the bike (it only
  pressed buttons to get unstuck) and was not kept (unscored, no field player).
* **Purification kept** (`purify-count`, `tools/pilot/continuous/purify.mjs`): 325,304 ->
  332,510, story 59 -> 63 -> 64. Damage budget 19 a room; 0 damage, no life gain, no item.
  Verified by a replay of the whole movie from power-on (`VERIFY=power-on`, 319 s; the
  segment's polls compared, all match). See "The Count's purification" below.
* **dragTo wasted about 18,000 frames per scripted dialogue** (fixed in `pilot.mjs` dragTo,
  outside the accounting): A stayed held through navigate's dialogue handling, so
  advanceText's taps had no edge and each page waited 20 x 900 frames. In the kept legs this
  is 3124's 20,815 frames (leg 1) and 6201's 18,950 (leg 3): about 36,000 frames that a replay
  of legs 1-3 with the fix would save. **Left for a later lane. How to redo:** every segment
  after story-57 depends on the movie before it, so drop `escort-leg-1` and everything after it
  from chain.json (keep the dropped entries in a note, as `build/pilot/i/drop58.py` did for
  story-58), restore `tools/portcov/recipes/pilot-continuous.json` to the 261,595-frame head
  (git history: the recipe at the story-57 commit), then replay in order: `LEG=1`, `LEG=2`,
  `LEG=3 ... escort.mjs`, `VERIFY=power-on ... purify.mjs`, `bike.mjs`, `DOORS=CD23 GOAL=67
  doors.mjs`, `VERIFY=power-on GOAL=69 beat.mjs` (both sensor changes need the power-on
  check). Rooms decided by trial may pick differently; check each keep's damage again. About
  an hour of wall time; it saves about 36,000 frames (10 game minutes).
* **Leg 3 kept** (`escort-leg-3`): 300,022 -> 325,304, 3011's ring -> 2984 -> 2973 -> 2969 ->
  2961 -> 6201's trap, story 59. Damage budget 19 a room; damage 9, all in 2973 (plain pull
  88, rush pull 9 kept; fight-first 9; guards 700 and 1,200 failed). 2969: plain pull 12, rush
  pull 0 kept. No life gain, no item, ROM match. 6201's goal is not a door (its CD22 is the way
  back to 2961; the first run shuttled 6201 <-> 2961 and was rejected): it is the trap area
  4CA7 entered with the coffin pulled (`scene_6201_trap`, gs[0x85c] == 6); the escort reached
  it 189 frames after entry. Rooms (frames): 3011 299, 2984 413, 2973 2,610, 2969 2,329, 2961
  567, 6201 18,950 (the dragTo dialogue wait above). Play 658 s, verify 24 s.
* **Leg 2 kept** (`escort-leg-2`): 291,426 -> 300,022, 3107's ring -> 3095 -> 3091 -> 3035 ->
  3028 -> 3016 -> 3011's ring, 0 damage in every room, no life gain, no item, ROM match from
  the 291,398 poll. Clock used 7,475 of 18,000 (10,525 left on entering 3011). Rooms (frames):
  3107 177, 3095 673, 3091 695, 3035 747, 3028 3,401 (plain pull: 138 damage counted,
  life down 18; rush pull 33; kept: clear first with a 300-frame fight, 0), 3016 2,360 (plain pull
  3 damage; kept: rush pull, 0), 3011 429. Play 482 s, verify 9 s.
* **Story 58 replaced.** The `story-58` segment (to 297,593, coffin in 3112 with 2,307 frames
  of clock, unable to reach the ring) was dropped and replaced by `escort-leg-1`
  (`LEG=1 ... play tools/pilot/continuous/escort.mjs`): 261,595 -> 291,426, 0 damage in every
  room, no life gain, no item, ROM match from the 261,567 checkpoint. Route and why: "3177
  cannot be crossed under the clock; 3219 can" below. Clock left at 3107's ring: 10,010.
  The dropped segment's last max-life level-up (160 -> 170 at 276,773) is not in the new
  timeline.
* **Full power-on replays:** **346,522 frames, the current head: port and ROM compared at
  every one of the 346,494 input polls from power-on, all match**, chained ROM state the same,
  328 s (`continuous.mjs verify`, recorded in chain.json `fullChecks`). Earlier: 325,304 (the
  story-59 head), 261,595 (the story-57 head), and 297,593 twice on the replaced story-58
  timeline (restored in `fullChecks` from e9b71ad6d6 and marked `superseded`; `sinceFull`
  skips superseded checks). An earlier version of this hand-off said every poll had been
  compared from power-on after the purification; that was wrong for the coffin-bike and
  story-67 polls (checkpoint checks only) until this replay.
* **What is stored and what was only observed.** The escort legs' per-room figures (room
  entries with the clock left, every `escortRoom` trial with frames, damage and life drop, the
  kept pick, ring arrivals) are now stored with each leg in chain.json (`trials.rows`, taken
  from the kept runs' logs). The clock and trial figures quoted elsewhere in this note for the
  dropped story-58 timeline, the 3177 probes and the other probes (pd*, r3391*, b3400) were
  observed during the runs and are not stored; their logs were temporary.
* **Life gains** (pilot accounting from main, `continuous.mjs gains`): dream-vanargand scene
  +820, story-32 items +156 (3 potions), iron-armor drain +43, count drain +20 (Dark Fang
  bites: the Dark Trance mechanic; both segments now declare `lifeGains: { drain: N }`).
  None since.
* **Lookahead search:** every escort room is played by trial (`escortRoom`): plain pull,
  clear first, guarded pulls; a clean trial is kept as played. Rooms decided by it in leg 1:
  all plain except 3112 (guard 700: let go and fight whenever a mummy stands within 700).
  In leg 2: 3028 (clear first) and 3016 (rush). In leg 3: 2973 and 2969 (rush).
* **Next: story 70** (3413, cutscene 196), route 3377 -> 3386 -> 3391 (CD42) -> 3395 -> 3400
  (CD25) -> 3413. Found on the way:
  1. `GOAL=70 beat.mjs` went 40 rooms without progress: 3391's CD42 is a **lift door**
     (door_949 -> proc 950 wants Django at the ledge height, gs[0x32] within 255 of 5 << 8; a
     moving platform waits in the door box at the floor, and the planner counts its cell as
     occupied). Probe r3391c (prediction: step on with the d-pad and stand, it lifts and CD42
     fires): confirmed, about 170 frames. `advance` now calls `rideLift` when a door walk fails.
  2. With the lift: story 70 reached at 356,xxx but rejected on the room standard: **3400 took
     27** (budget 20) from its bats while walking to CD25 (walkHit 27 with no foe in the guard's
     list: the bats are not counted by `close`), 3386 took 9 in 5,613 frames of ghoul fights. Max
     life went 170 -> 180 on the way (a level-up's points).
  3. `CLEAR=1 GOAL=70` (prediction: clearing each room first kills 3400's bats before the walk):
     failed. 3386's clear went into a loop of `danger` stops with nothing near (life 129 ->
     123). After 20 minutes of wall time and no new frame logged for 10, at about 357,000, it was
     stopped.
  4. Why the guard missed the bats: they are category 18 fliers at y 732 against Django's 512,
     and `close` kept only foes within 128 in y. Now 240 (less than one terrain level). Probe
     b3400 confirmed the bats; but with 240 the run was identical (walkHit 27, foes []), so
     prediction 1 (the bats) failed.
  5. Probe b3400b/c logged the hit: three colliders of power 27 at y 640,
     `TimedSpriteEffect_OnColliderContact`, owned by slots of a `ProjectilePool_Update` task
     (probe b3400e). Prediction 2 (Ivy-named callback) and 3 (pollen flowers) failed; back to
     the code: the pool's emitter is a **popbud** (`ProjectileEmitter_WaitForPlayerApproach`,
     a 180-frame volley when Django comes within nearRadiusSquared, default 768). Popbuds have
     no enemy category, so neither `foes` nor the hazard scan sees them before they fire.
  6. General fix: `proximityEmitterCells` (tools/autopilot/lib/floor-traps.js) lists the
     trigger cells of live popbuds and pollen flowers; the navigator gives them cost 40.
     Probe b3400f (prediction 5: the route goes round and takes no volley): 2 popbuds, the
     walk reached CD25 and 3413 with no hit. Confirmed.
  7. 3386's stuck CLEAR run: `advance`'s walk loop got `danger` from the trial with no foe
     near and answered each with a 90-frame `clearRoom` that has nothing to fight, 16 legs
     over. Now after three such blind dangers in a row it walks on unguarded.

## The Count's purification (story 59 to 64), read from the game and probed

* **Where.** 6201 holds the Pile Driver at story 59 (`gPileDriver`, center (1900,1900),
  approach (2244,2244), four generators at 1406/2434 x 1996/1844 and 1844/1996 x 1406/2434);
  its continue proc goes to 6195, the purification field. Story 63 is proc 6192 (shared_6184)
  when the darkness (gGameState+0x618, 2000) reaches 0; cutscene 29 then sets 64 and leaves
  for the world map.
* **Docking.** Probe pd3 (prediction: a drag toward the center starts the rig's script within
  400 frames): the script took the coffin (mode 12, phase 3, generators state 2) but the drag
  ran 18,292 frames: the dragTo bug above. With the fix: 588 frames.
* **Sunlight.** The gun is empty indoors (energy 0, sun 0). The sensor may change only during a
  transition (`setSunWhenIdle`), so Django goes out to 2961 and back (about 300 frames). Three
  kept-gate failures, all at the first poll with the new sun level (port 0, ROM 0x0A00, ticks
  325,635 / 325,563 / 325,755), with the change on the way out, the way out plus a wait, and
  the way back. A replay of the third attempt's movie from power-on matched at every poll
  (probe fullrep), so the difference comes from resuming both engines at the head checkpoint
  (their saved solar measurement phases disagree), not from the play. Fix:
  `VERIFY=power-on` for a segment with a sensor change; the checkpoint itself is unchanged.
* **Generators.** One gun shot each from 240 units inside its home toward the center
  (PileDriverSubject_ApplyContact: any contact in state 2; limit 1); the sun refills the gun
  between shots. Probe pd5: all four state 4 in 361 frames; `armGenerators`.
* **Purification.** Darkness falls about 4 a frame while the generators burn; the shadow
  (rig) breaks one now and then (state 6, then 2), and darkness still reached 0 with two
  broken (probe pd7, no re-arming). The only damage: PileDriver_TickHazardSpawner drops an
  AnimatedHazard on Django's position every 600 frames (scheduledInterval) that strikes 47
  frames later where it was dropped (power 15; pd7 took 30 standing still, pd10 took 30
  pacing between two cells, since the pacing came back over the drop). `holdPurification`
  stands on the open cell farthest from the generators and the center and walks to a second
  cell 380-640 units away on each drop (scheduledFrame resets): 0 damage (pd11 and the kept
  run). 6195 lasted 2,386 frames.
* **Spent where:** 6201 before the trip 101, 2961 188, 6201 1,968 (dock 539, generators 389,
  walk to the approach and the entry script 1,436), 6195 2,386, cutscene 29 in 6201 2,302.

## Hand-off of lane `claude/wk-pilot-h` (superseded)

* **Head:** `tools/portcov/recipes/pilot-continuous.json`, 297,593 frames from New Game,
  story 58 in 3112 (Trinity's cutscene 19 in 3124 after the Count's coffin was pulled
  3192 -> 3187 -> 3177 -> 3154 -> 3148 -> 3141 -> 3124), life 126 of 170, no healing item used
  since story 32. `node tools/pilot/continuous.mjs status` prints it.
* **Full power-on replay:** at the story-58 head, 297,593 frames, match, 384 s (port and mGBA,
  every poll, `continuous.mjs verify`; chained ROM state the same).
* **Blocked: story 59.** 6201's trap (`scene_6201_trap`) sets it only with the coffin pulled
  (gs[0x85c] == 6), and 6201 is 12 rooms from the head: 3112 -> 3107 -> 3095 -> 3091 -> 3035 ->
  3028 -> 3016 -> 3011 -> 2984 -> 2973 -> 2969 -> 2961 -> 6201. What the code says (see "Story 59:
  the escort clock" below): a 300 s `CountdownTimer` runs from Otenko's last tether ring (rings
  in 3192, 3107, 3011); at 0 proc 857 sends the coffin back to its home ring. **The head has
  2,217 frames left**, in 3112, one room short of 3107's ring, because the kept story-58 segment
  spent about 14,500 frames in one navigate leg in 3124 after cutscene 19. 3112 holds two
  mummies (grab and swing, 7 to 12 a hit) on the way from the CD23 entrance to CD22.
* **Probes for story 59 (prediction -> result):**
  1. Run as is (escort with `carryTo`) -> pull through 3112: mummies cost 51 while pulling, all
     three doors given up, a heal used; rejected.
  2. Probe p3112, `clearRoom` with the coffin down -> the lookahead kills both mummies without
     damage: confirmed, 0 damage in 1,440 frames.
  3. Run with a 1,800-frame clear first (grab whenever the idle counter ran low) -> clear, then
     pull: the mummies outlived 1,800 frames, the coffin was lost.
  4. Run, grab only when the coffin starts to crawl -> same, lost.
  5. Run, clear first only with the coffin away from doors -> no clear (it lies at the door),
     mummies 30, gave up.
  6. Run, every carry fight through `keptFight` -> lost at frame 299,900.
  7. Probe p3112, per-frame trace -> the coffin rose (state 5) at 299,900 on flat floor while
     pulled: not terrain (cell flags 0) but the clock's proc 857. Mechanism found.
  8. Run, drag into 3107's ring first and no clear while the clock runs -> mummies 30 in 3112,
     gave up before the ring.
* **Story-58 replays tried after that (head kept at story 58 meanwhile):**
  9. Replay 58 with a clear-first in every room -> faster to 3124: 3187's clear spent the grip
     3177 needed; 3177 cost 57; rejected.
  10. Clear-first not where skeletons stand -> same 3187 clear (the clock already runs from
      3192's ring, so "only under the clock" did not separate them); 3177 cost 57; rejected.
  11. Clear-first only as a retry of a room given up (advance rewinds to the room's door and
      carries again with it), and drag into a ring first while the clock runs -> 3192's ring
      step stops the clock (`ring: true`) but shifts every later frame: 3177's skeletons hit on
      both tries (24), 3199's rocks/patrol 30; ping-pong 3187/3192; rejected.
  The kept story-58 path went through 3177 for 12 only by its timing. **Stopped probing here.**
* **Mechanism summary for the next worker:** the obstacle is two-fold and both parts are read
  from the scripts and C: (a) the 300 s escort clock from the last ring (procs 851/855/857/9891/
  9892, `gCountdownTimer`), and (b) 3177's two skeletons (one at its post (6,6), one patrolling
  (6..7, 9..11)) that stand on the only way from the CD23 entrance to CD22 (the west column
  (5,8)) and get up again after being struck down (`Skeleton_UpdateDefeat`: hidden timeout,
  control 0x39), so they cannot be cleared for good with the sword in hand (sword 0; 3187's
  sword 2 was not on the floor). A 16-cell pull needs one rest (grip 600 frames = about 11
  cells) inside their reach.
* **Recommended next step:** drop the story-58 keep (restore
  `tools/portcov/recipes/pilot-continuous.json` and `tools/pilot/continuous/chain.json` from
  commit 59cc05811f, head 261,595) and replay story 58 with the 3124 stall found and fixed, so
  the clock starts after cutscene 19 with most of its 300 s; then pull 3124 -> 3112 (clear the
  mummies first while the coffin lies at the entrance: 1,440 frames measured) -> 3107's ring
  within the 18,000 frames. Each later leg (3107 -> 3011: 6 rooms; 3011 -> 6201: 5 rooms) has a
  fresh 300 s. The alternative from the current head is to let the clock run out (the coffin
  returns to its home ring, 3192) and fetch it again, 8 rooms.
* **Life increases:** story 58 raised max life 160 -> 170 (a level-up's stat points spent at
  frame 276,773, `stats` in the log); life itself stayed 126 (no healing item, no pickup).
  Story 57: none.
* **Sword:** still sword 0. 3187's sword 2 was not on the floor (Django stood on its cell, no
  item task, bags unchanged); its flag (0x1010102 / 32) may need more. Unresolved.
* **ROM harness:** `make -f tools/emu/Makefile build/emu/harness` if a keep fails with "unknown
  command fasttick". A fresh worktree also needs `python3 port/build_game.py`,
  `python3 port/agent/gametypes.py` (else "unknown symbol Input_UpdatePadStates") and
  `python3 tools/assets/stages.py json`.

## The escort clock, measured (lane `claude/wk-pilot-i`)

A per-frame replay of the kept story-58 movie on the port (`r708[0xd4]`, `gCountdownTimer`,
r708[0x1c0] bits 4-5, the coffin; probe not committed) corrects the hand-off above:

* **The clock starts at 3192's ring, not at cutscene 19.** It was loaded with 18,000 at
  frame 262,220, the moment the coffin left 3192's ring (proc 9892), and ran through every
  room after: 17,784 entering 3187, 17,203 entering 3177, 7,810 leaving 3177 (3177 alone took
  9,393 frames of it), 5,632 entering 3141, 4,370 entering 3124, 2,824 at the trap.
* **Cutscenes and room transitions freeze it.** From 278,201 to 296,993 (18,792 frames:
  cutscene 19 and its dialogue) `r708[0xd4]` stayed 2,824 with no `CountdownTimer` alive.
  The "14,500-frame drag overrun in 3124" did not spend the clock; it was the cutscene.
  The scene changes to 3112 at its end (story 58 is read there first).
* So the first leg is 3192's ring -> 3187 -> 3177 -> 3154 -> 3148 -> 3141 -> 3124 (trap) ->
  3112 -> 3107's ring, **eight rooms in 18,000 frames of play**. Redoing story 58 "with the
  overrun dropped" alone gains nothing; the leg needs 3177 (and 3112) done fast.
* From the head (3112, 2,307 frames shown by the timer at 297,593): a plain drag to CD22 is
  hit by a mummy (7 to 15) and loses the coffin at every start delay 0..400 (probe p3112);
  fighting the mummy on the path first took 2,229 frames (two crawl re-grabs) and the clock
  ran out on the way to the ring (probe p3112b, both mummies: same). The head cannot reach
  3107's ring; the coffin would go back to 3192.

**3187's "sword 2" is a map.** Category-6 stage items with flags 0x1010102 are maps:
proc 1122 (the pickup) with `(flags >> 16) & 0xff == 1` calls `GameState_SetMapRevealFlag(item)`
and prints "You got Map A/B!" (items 1..8 by parity). Proc 1120 (create_item) does not place
it when `route_flag_state()` (proc 1201) is 0, i.e. while any of r708[0x6e.2][0..2] is set
(`(flags >> 24) == 1`). There is no sword to fetch; the head's weapon stays sword 0.
`advance`'s sword pickup (story.mjs `equipSword`) reads category 6 as swords and is wrong.

**Enemies on the escort route at story 58** (room.py with the head's r708[0x6e.2] = 0;
every exit is CD22):

| Leg | Room | Foes present | What clears them | Kept-run frames | Budget |
|---|---|---|---|---:|---:|
| 1 | 3192 (ring) | none on the way out | - | 220 | 300 |
| 1 | 3187 | none (mummy, hooded figure only when 6e[0..1] are 0: they are listed, not met on the kept run) | - | 680 | 800 |
| 1 | 3177 | 2 skeletons (light phase; ghouls in the dark phase) at a post (1664,1664) and a patrol (1664..1920, 2432..2944), 180 HP | sword to 1 HP: down about 900 frames, then up again; for good only by an elemental finish (text 8983) | 9,393 | 4,500 |
| 1 | 3154 | none | - | 600 | 700 |
| 1 | 3148 | patrol (not met on the kept run) | - | 1,750 | 1,800 |
| 1 | 3141 | 1 | - | 1,360 | 1,400 |
| 1 | 3124 | to the CD22 trap; cutscene freezes the clock | - | 1,830 | 1,900 |
| 1 | 3112 | 2 mummies, grab and swing 7..15 | sword (no revival) | - | 3,500 |
| 1 | 3107 | none; ring box 92C4 (768..1024, 1536..1792), 1,200 units from the CD23 entrance | - | - | 600 |
| 2 | 3107 -> 3095 -> 3091 -> 3035 | none (3095's skeletons and 3035's mummy need 6e[0..1]) | - | - | 1,200 each |
| 2 | 3028 | 2 skeletons; revival 20,000 (never) while r708[0x147.3] == 0, else 300 | sword | - | 3,500 |
| 2 | 3016 | 2 spiders, contact bite | sword | - | 2,000 |
| 2 | 3011 | none; ring | - | - | 800 |
| 3 | 3011 -> 2984 | none (ghoul needs 6e[0]) | - | - | 1,500 |
| 3 | 2973 | 2 skeletons (revival from the template) | sword, then pass while down | - | 4,000 |
| 3 | 2969 | 3 crows (spiders need 6e[0]) | - | - | 2,000 |
| 3 | 2961 -> 6201 | none; 6201's trap sets story 59 with the coffin pulled | - | - | 2,500 |

Leg sums: leg 1 about 13,000 with 3177 at 4,500 (18,000 available); leg 2 about 11,000;
leg 3 about 10,000. The skeletons and mummies are the whole problem.

**Dark Trance is not an option for 3177** in a story-58 replay: the trance gauge is 213 of
1,000 there (it is full only at the current head). Plain sword fights with the coffin down cost
nothing: the lookahead downed both 3177 skeletons for 0 damage (first at 1,026 frames, both by
1,624); each stays down about 900 frames.

### 3177 cannot be crossed under the clock; 3219 can

Probes from the old movie at 3177's entrance (263,139, clock 17,203), each a written
prediction, every strategy played by trial (`tools/pilot/tactics/escort.mjs`):

1. Plain pulls with start delays and short fights -> through for 55 damage at best (2,409
   frames); Django dies (138) on most. Predicted <= 20: failed.
2. Pull to a staging cell, fight both skeletons down, pull past -> deaths (138) and runs to
   the clock's end. Failed.
3. Never pull with a standing foe within 500..1,200 units -> 0 damage but no way through in
   6,000 frames: both skeletons converge on Django, each fall lasts about 900 frames, and the
   grip runs out (lock, 430 frames) in the gap. Failed.
4. Dark Trance: the gauge is 213 there and gained 500 in 5,000 frames of fighting. Not usable.

Mechanism, from the scripts: the skeletons are light-phase spawns (`is_dark_light_phase`,
SunClock phases 0/4/5 are dark: ghouls instead), killed for good only by an elemental finish
(`Skeleton_UpdateDefeat`: `hitAttributes & 0x100017`; text 8983), and Django has energy 0 in
the tree. So the leg goes round 3177: **3192 -> CD24 3219 -> CD23 3148 (entrance 9) ->
3141 -> 3124**, one room fewer.

3219 and 3148 hold two one-time puzzles that close that way with the coffin; both are solved
ahead **without the coffin, while it lies in 3192's ring (the clock stopped)**:

* 3219: four `SceneIndicator` spike floors (power 15) on cells (4,5) (4,6) (4,7) (5,7) block
  CD22 -> CD23 while floor switch 4 (1280,1024) is up (proc 3221). The block at (1792,1024)
  pushed west twice sits on it (proc 3222 sets r708[0x147.4], read on later entries). A pull
  over the spikes lost 135 life in a probe. The Axe Armor (80 HP) falls to the lookahead in
  278 frames for no damage; it is back on every entry.
* 3148: its block (2048,512) closes the corridor from CD24; one push west (proc 3152 sets
  r708[0x147.5]). With it in place the pull stood still holding on until the grip locked and
  the coffin's burst hit Django three times (45 each). `haul` now lets go on 'no path'.
* 3148's two hooded figures (ghosts) were passed for 0 damage by the plain pull (1,315 frames).

## The coffin escort (story 56 to 57), read from the game

Story 57 is set on arrival in 3192 from 3199 (proc 3195) only while gs[0x85c] == 6, the saved
tether mode: the Count's coffin must be pulled 3238 -> 3232 -> 3199 -> 3192.
`python3 tools/pilot/room.py SCENE` now prints a `carry:` line for any script that tests it
(3192's arrival, 3254's CD22 trap).

What the code says (`src/objects/coffin/tether_actor.c`,
`src/player/interaction/Player_UpdateTetherMovement.c`):

* Pulling is player tether mode 6 while A is held; the coffin follows only then
  (`TetherActor_SelectNextState`). Letting go, or a hit that knocks Django back (mode 29), drops it.
* **Grip** (`secondaryValue`, 600 frames for this coffin) runs down one a frame while pulling,
  moving or not (`TetherActor_UpdateSecondaryLock`). At 0 it reloads to full and the coffin locks:
  128 frames of shaking, then the recovery state for 300 frames, the first 236 with a damaging
  burst 256 then 128 units round the coffin (`TetherActor_UpdateRecoveryState`). A rest costs
  about 430 frames, waited out 420 to 900 units away.
* **Left alone**, the coffin's own counter (`currentValue`, 1200 frames) runs down; at 0 it
  reloads and the coffin crawls toward its home (states 3 and 4). Fights with the coffin down must
  be short. The test that starts this counter compares the coffin's x with its home's z
  (docs/BUGS.md L7).

**The 3232 "drop" was not the slope.** The previous lane's trace stopped at the coffin coming
loose on the way down from y 768 to 512 with the grip at 278. A per-frame trace
(`build/pilot/probe/coffin-trace.mjs`, not committed) shows Django in mode 29 at the foot of the
slope with life 150 -> 138: the room's patrol (ghouls in the dark phase, skeletons in the light
phase, routes round (2944..3456, 2176..2688)) hit him. The grip had 278 frames left.

**Tactic** (`tools/pilot/tactics/carry.mjs`, `carryTo`):

* A guarded drag: the walk lookahead (`guardedNavigate`, now with a `move` option) with A held.
  A trial that would be hit stops the drag; Django lets go, the lookahead dodges or fights for a
  while, he grabs the coffin again and pulls on. An enemy within `near` stops it too.
* Before a leg whose path needs more grip than is left (52 frames a cell, measured), and only
  with no enemy within `near + 300`, rest: hold on in place until it locks, stand clear
  (`lib.standClear`, now with `avoidCells`), wait it out (dodging with the lookahead if an enemy
  comes), grab again with a full grip.
* Rock switches (room.py TRAP) are kept off by every move; 3199's switch at (4,5), the only way
  from the CD23 entrance, is crossed from its edge with the coffin in tow
  (`crossDropSwitch(..., { drag: true })`): the coffin trails about 150 to 220 units behind, so it
  enters the square while Django is still on it, the switch stays pressed and one rock falls,
  on the center, between them. Measured: no damage.

**Fixed on the way:** `guardedNavigate`'s 60-frame trial was not 60 frames. `lib.navigate`
checks its frame budget only between path legs, so a trial ran to the door (551 frames in 3232)
and reported damage far ahead as "danger" here, which made the carry loop let go and grab again
in place nine times. The trial is now held to its horizon by `stopIf`. This changes every
guarded walk from now on (kept segments are movies and are not affected).

## advance carries, and no longer wanders after a shared setter

* `advance` escorts a coffin once it is pulled, or when the next beat's room tests the saved
  tether mode (room.py `carry`), until a room has no coffin: every door is walked with `carryTo`,
  and talks and room sweeps are skipped meanwhile.
* `nextBeat` had no scene for story 56 (its setter, proc 2861, is the onfinish of cutscene 28 in
  a shared file), so the walk wandered for 10,000 frames. `tools/assets/story.py` now lists, for
  a setter with no scene, the scenes whose scripts reach it (`via`: callers upward, and cutscene
  starters for their onfinish procedures): story 56 -> 3243, 3254. `nextBeat(story, from)` takes
  the one fewest door hops away. The pilot regenerates `build/autopilot/story.json` and
  `build/assets/stages.json` when their generator script is newer.

## Story 58: the escort through the Ancient Tree

* `advance` tried 3219 first (fewest hops). Its Axe Armor cost 45 while the coffin was pulled, so
  the carry gave up at the room budget (12% of max life) and `advance` rewound to 3192's door
  checkpoint (`escort-a`/`escort-b`) and took 3187. A door given up this way stays failed when
  the room is entered by another door (`wrongEntrance`).
* **3177** (cells: two halves joined only by the west column (5,8)): the way from the CD23
  entrance to CD22 bends through a stationary skeleton at (6,6) and a patrol on (6..7, 9..11),
  about 16 cells, more than one grip. The guarded drag's trials were hit there with nothing near
  Django, and `carryTo` dodged in place eight times while the coffin's counter ran out. Now a
  'danger' with nothing near fights until a foe is down. `clearRoom`'s approach stepped straight
  at the nearest enemy and stuck in the east pocket's wall at (9,7); it now steps along the path.
  `grabCoffin` stops when a foe comes near (one unguarded walk among revived skeletons cost 112
  in a probe). Result: 12 damage in 9,489 frames.
* `grabCoffin` never walks into a door box: in 3199 the coffin lies just inside CD22, and a side
  of it in the box walked Django back to 3192 forty times.

## Story 59: the escort clock and Otenko's rings

The coffin was lost in 3112 three times in ways that looked like separate bugs (crawled off,
dropped into nothing). A per-frame trace showed it rising (state 5,
`TetherActor_BeginAuxiliaryState`) while pulled on flat floor, which led to the scripts
(`tools/assets/gclview.py 841 848 855 857 9891 9892`):

* **A 300-second clock.** Proc 855 spawns a `CountdownTimer` from r708[0xd4] on room load;
  its completion proc 857 sends the coffin back to its home (`TetherActor_StartAuxiliaryState`
  -> proc 16992). `gCountdownTimer.remaining` reads it.
* **Otenko's tether rings** (TetherRing, box 0x92C4, proc 851) are the checkpoints: the coffin
  entering one stops the clock and makes that ring home (proc 9891); leaving it restarts the full
  300 s (proc 9892, 300 from proc 856). On the way out of the Ancient Tree to 6201 (story 59's
  trap, which needs the coffin pulled) the rings are in 3192, 3107 and 3011.
* **The kept story-58 segment spent the clock.** Its 3124 drag ran 18,482 frames (the cutscene
  plus a navigate leg that did not end), so the story-58 head has 2,217 frames left, in 3112,
  one room short of 3107's ring.
* The coffin's own idle counter (currentValue, 1200) runs only while it lies idle, carries over
  between rooms, and is reloaded only when it runs out (it then crawls back toward its
  interaction target, state 3/4) or under a ring. Taking hold again does not reload it.

`carryTo` now drags into a ring first when the clock runs, skips the clear-first fight while it
runs, and fights with the coffin down only in `keptFight` (takes hold when it starts to crawl).

## Swords on the way

Stage items of category 6 are swords (item = the sword's kind, as gGameState's equipment
records hold it): 2755:0, 3011:1, 3187:2, 3606:3, 3670:4, 3960:5, 4090:6, 4473:7. The head had
only sword 0 (the bank player had 1 and 2). Sword 2 lies in 3187, on the route from 3192 to the
story-58 room (3124). `advance` now takes a sword placed in a room it passes (no enemy close, not
escorting) and equips it when it is newer than the one in hand (`equipSword`: the pause menu by
search; `inHandSword`: gGameState.inventory[itemSlot] -> equipment record kind,
`Player_RefreshActionEquipment`).

## Segments kept (this lane)

| Segment | Frames | Story | End scene | Room damage | Heals | Play s | Verify s |
|---|---|---|---|---:|---:|---:|---:|
| story-57 (HEAL=4, NEAR=320, HORIZON=80; beat.mjs, advance escorting) | 254,352 to 261,595 | 56 to 57 | 3192 | 12 (3232 skeleton during a fight before a rest; 25/25 strikes) | 0 | 163 | 8 (from the 254,324 checkpoint) |
| story-58 (same settings; dropped, lane i) | 261,595 to 297,593 | 57 to 58 | 3112 | 12 (3177 skeleton; 105/105 strikes) | 0 | 926 | 45 (from the 261,567 checkpoint) |
| escort-leg-1 (lane i) | 261,595 to 291,426 | 57 to 58 | 3107 (ring) | 0 | 0 | 427 | 30 (checkpoint) |
| escort-leg-2 (lane i) | 291,426 to 300,022 | 58 | 3011 (ring) | 0 | 0 | 482 | 9 (checkpoint) |
| escort-leg-3 (lane i) | 300,022 to 325,304 | 58 to 59 | 6201 | 9 (2973; budget 19) | 0 | 658 | 24 (checkpoint) |
| purify-count (lane i) | 325,304 to 332,510 | 59 to 64 | 2569 (map) | 0 | 0 | 3 | 319 (power-on) |
| coffin-bike-65 (lane i) | 332,510 to 341,750 | 64 to 66 | 3363 | unscored (bike 75 of 360) | 0 | 305 | 9 (checkpoint) |
| doors-cd23-67 (lane i) | 341,750 to 343,599 | 66 to 68 | 3373 | 0 | 0 | 1 | 2 (checkpoint) |
| story-69 (lane i) | 343,599 to 346,522 | 68 to 69 | 3377 | 0 | 0 | 33 | 333 (power-on) |

Attempts that did not keep: a coffin-out dry run with the 551-frame trial bug (let go and grabbed
nine times in place); a dry run that pulled it through but took 90 in 3199 from three rocks
(drag and stand-clear walked onto trap switches: now kept off); two advance attempts that rested
the coffin beside 3232's skeletons (131 and 55 damage: now a rest waits until nothing is within
reach and the fight comes first). For story 58: four dry runs that ping-ponged 3192/3187/3199
(no backtracking memory, door-box grabs, dodging in place in 3177) and four 3177 probes.
