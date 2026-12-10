# Continuous pilot playthrough, story 74 onward (lane `claude/wk-pilot-l`)

Tags: #tooling #port #coverage #pilot #play #ancient-tree

Continues [the 2026-12-07 note](pilot-continuous_2026-12-07.md) (head at story 74, 374,446
frames; 3452's trap shots blocked story 75). Same rules: ordinary play from power-on on an
erased cartridge, every kept segment replayed on the ROM and matched at every input poll,
life accounting stored with each segment, any damage traced or declared.

## Hand-off (current)

* **Head:** 430,210 frames from New Game, story 80, scene 3532 (red key taken), life 166 of 190.
* **Full replay from power-on after merging main** (PR 1184) through 386,239: every poll
  matched, 378 s; the port builds (`port/build_game.py`, link OK).
* **Full replay from power-on** through 383,177 (story 77): every poll matched, 366 s,
  chained ROM state the same (chain.json fullChecks).
* **Story 78 kept** (`doors-cd23-cd23-cd23-78`, `DOORS=CD23,CD23,CD23 GOAL=78 doors.mjs`):
  383,177 -> 386,239, 3634 -> 3478 -> 3641 -> 3645 (entrance 7) -> 3651 (beehive cutscene 193).
  10 damage, all in 3478: traced (chain.json `damageTrace`) as five 2-point drops 40 frames
  apart with no collider touching Django, five Luns hovering 70-80 units off: the status
  effect `Lun_HandlePlayerContact` queues (`Player_QueueStatusEffect`). Why named doors: a
  `GOAL=78 beat.mjs` run (not kept) took 3478's fewest-hops CD24 to 3645, whose entrance 9 has
  no path to CD23; the way back across 3478's moving floors killed Django (life 0 at about
  385,950).
* **Story 79 not kept yet.** Route: 3651 CD23 -> 3483 (crest blocks onto trap boxes 1123 and
  1124, then CD42 is a lift in the door cell) -> 3489 CD22 -> 3498 (spiders and a golem) CD23
  -> 3504 CD24 -> 3665 (entrance 7) CD23 -> 3670 CD24 -> 3522 (entrance 27, cutscene 197 sets
  79). Fixed on the way: the trap-box fill is now retried after a stopped walk (world.js;
  the chunked walk had spent 3483's one try mid-push), and `VIA=scene:box` names an exit
  (3489's fewest-hops CD23 lands in 3665 at entrance 9, which has no path to CD23). Runs:
  `VIA=3489:CD22` ping-ponged 3489/3498; adding `3498:CD23,3504:CD24`, 3498's CD23 walk ran
  out of frames after the room was cleared (0 damage). Cause: `guardedNavigate`'s unguarded
  walk ran in 12-frame chunks, and each restart lost the navigator's blocked-step detection
  (3498's step (11,10) -> (12,10) stalled 3,600 frames). Now one walk that stops when an enemy
  or hazard appears; with it 3498 -> 3504 crosses (k13 run, 0 damage).
* **3504's hit switches kept** (`switches-3504`, 386,239 -> 408,031, 0 damage, verified from
  power-on because it changes the sensor). Hitting both raises a step at (11,11) so CD24
  (to 3665) has a path. How:
  * Energy: the gun holds 12 indoors, one switch's worth (a shot costs 3; a sword cut with
    the Earth lens counts 0 hits). No Solar Fruit in the bags; 3504 has no sunlit cell.
  * 3510 (3504 CD23, hint 1662 "Solar Floors") charges: sensor set to sun on the way in,
    12 -> 60 in about 500 frames.
  * 3510 pulls Django toward a pit at (12,9): a DirectionalForce
    (`Player_ApplyDirectionalForce`, `gPlayerDirectionLatch` 0, magnitude 11-13, one of eight
    directions re-rolled now and then). Walking straight out fell short and into the pit, a
    game over (dry runs). The segment holds (11,6) and walks out only while the pull points
    north (direction 32/64/96 from `gPlayerBackgroundMode`).
  * 3504's row 12 carries a trap shot (9 a hit); `hitAt` got `notFrom` (cells not to stand
    in), fed by `projectileLaneCells()` sampled every frame. Bees come down near the second
    switch: the segment stops and clears them (`clearRoom`).
* **Story 79 kept** (`GOAL=79 VIA=3504:CD24,3665:CD23,3670:CD24 beat.mjs`): 408,031 ->
  410,696, 3504 -> 3665 (entrance 7) -> 3670 -> 3522. 4 damage in 3665 with an Ivy 22-110
  units off (room budget 22; cause not traced).
* **Story 80 kept** (`GOAL=80 LIGHT=3522,3675 VIA=3522:CD23,3675:CD23 beat.mjs`): 410,696 ->
  430,210, 0 damage, 7 of 7 strikes connected. The beat's scene is 3532 (the red key), so
  `advance` lit candles only there; `LIGHT` adds scenes on the way (3522's two, 3675's five,
  Flame lens). The first keep try was rejected at 0/7 strikes connected: the pilot had no
  hook for candles. A shot now connects when `LightFixture_OnHit` moves the slot's state.
* **Story 82 not kept; the GOAL=82 run was stopped by the coordinator** (11 hours with no
  output, CPU needed). Do not rerun plain `GOAL=82 beat.mjs`. What it was doing: segment
  `story-82` (`GOAL=82 beat.mjs`, from the head at 430,210, story 80, 3532), heading for
  3583 (3569's CD42 lift; the arrival cutscene sets 82). Its log reached 444,695: 3532 ->
  3682 -> 3675 -> 3522 (unlocked CD24 with the red key) -> 3694 -> 3538 (pedestal blocks
  filled, CD42 lift) -> 3543 (CD23 out of frames) -> 3705 -> 3709 (CD25 no path) -> 3548 ->
  3713 -> 3559, then chose 3559's CD23 toward 3553 and printed nothing more. A rerun
  (stopped too) had the same start.
  * Why it may never finish: the last step is a door walk in 3559 (or the room after it)
  that never returns. Most likely a searched step or a trap-box/push plan that loops
  without consuming its frame budget (the 3498 stall earlier this lane was a walk restarted
  in chunks; this one prints nothing, so no `idleRooms` check ever runs). Unverified: run it
  with `WALK_TRACE=3559` (story.mjs logs the navigator's plans and steps there) and a time
  limit.
  * Bags now hold a Solar Fruit (item 13, picked up in 3522), energy 54.
* **Exact next step:** `WALK_TRACE=3559 GOAL=82 nice -n 19 node tools/pilot/continuous.mjs
  play tools/pilot/continuous/beat.mjs --dry` under a wall-clock limit (kill after 30
  minutes) to see where 3559's walk hangs; then fix the hang (a frame budget that counts
  search frames) or name the route with `VIA=` (the Autopilot reached 3569 "round by 3718
  and 3724", notes/autopilot-continuous_2026-11-26.md "Story 82"). In 3569 the slope to the
  CD42 island appears after 3 Earth-lens hits on the switch at (12,11), reachable only from
  the CD25 side. Then Hresvelgr in 3588 (`tactics/hresvelgr.mjs`; Autopilot "Blocker:
  Hresvelgr": sun damage needs an area effect over the boss).
* **Kept this lane** (each matched the ROM at every poll of the segment):
  | Segment | Frames | Route | Damage | Life gains | Verified |
  |---|---|---|---:|---|---|
  | `story-74-scene-3466` (`GOAL=74 SCENE=3466 beat.mjs`) | 374,446 -> 378,860 | 3457 -> 3441 -> 3457 -> 3446 -> 3457 -> 3446 -> 3452 -> 3457 -> 3466 | 4 (3452, a slime's body on the flagged walk, cause recorded) | none | from power-on (no checkpoint in this worktree), 364 s |
  | `earth-armor` (new `tools/pilot/continuous/earth-armor.mjs`, `DRAIN_EVENTS=1 DRAIN_LIFE=91`) | 378,860 -> 379,512 | 3466, story 75 | 0 | one Dark Fang drain, +91 (89 -> 180), declared | checkpoint |
  | `story-76` | 379,512 -> 382,045 | 3466 -> 3583 -> 3472 | 0 | none (max life 180 -> 190: a level-up's points) | checkpoint |
  | `story-77` | 382,045 -> 383,177 | 3472 -> 3634 | 0 | none | checkpoint |
  | `doors-cd23-cd23-cd23-78` | 383,177 -> 386,239 | 3634 -> 3478 -> 3641 -> 3645 -> 3651 | 10 (3478, Lun contact status effect, traced) | none | checkpoint |
  | `switches-3504` | 386,239 -> 408,031 | 3651 -> 3483 -> 3489 -> 3498 -> 3504 -> 3510 -> 3504 | 0 | none | from power-on |
  | `story-79-via-...` | 408,031 -> 410,696 | 3504 -> 3665 -> 3670 -> 3522 | 4 (3665) | none | checkpoint |
  | `story-80-via-...-light-3522-3675` | 410,696 -> 430,210 | 3522 -> 3670 -> 3522 -> 3675 -> 3682 -> 3532 | 0 | none | checkpoint |
* **Earth Armor (836 HP), how:** arrive with the trance gauge full (it is), transform, bite.
  The first keep try used `transformWhenSafe` and was rejected (attack area 90/702 frames,
  8 damage): the armor's ground wave (action 6, a power-7 collider about 340 units out, 90
  frames) caught Django while the 8-frame lookahead between transform tries drifted toward
  it. New `transformAfterMove` (tactics/dark-trance.mjs) trials each direction for 0..96
  frames, then the transformation, and plays the shortest clean one: transformed 128 frames
  after control, then the Fang lookahead killed the armor in 370 frames with no damage.
* **Port build fix:** `port/build_game.py` checked the ROM double tables by `gUnk_` names;
  batch 63 named them (atanhi, PIo2, ...), so the port did not build on main. It now resolves
  each `extern const double` table through the symbol map.

## 3452's trap shooters

* **What they are** (probe `p3452`, 400 frames standing at the entrance, every hazard
  tracked): four pooled shots (`ProjectilePool_Update` slots, collider callback
  `TimedSpriteEffect_OnColliderContact`, power 9, bounds 8 x 32 x 8), two per lane, 24 units a
  frame. Lane 1: x = 2432 at y 736, flying +z and wrapping every 2,928 units; lane 2: z = 2176
  at y 992, flying +x. Two shots 1,464 apart per lane, so any point of a lane is crossed every
  61 frames. Django's body collider is 50 x 127 x 50 (offset y 127).
* **Why the walk was hit.** 3452's only way from CD22 to CD23 runs *along* both lanes: two
  cells of column 9 (lane 1, level 2, shot 224 above the floor) and four cells of row 8 (lane
  2, level 3, also 224 above). Walking the middle of a lane cell against the shots meets one
  every 40 frames, so no timing avoids it (the delay search below found none), and the
  hazard guard re-applied as the 12-07 note described only turned the hits into three blind
  dangers and an unguarded walk (31 and 22 damage in two dry runs).
* **Fix (general, tools/autopilot/lib):** `projectileLanes()` (floor-traps.js) reads the live
  pool shots and returns each straight lane with its cells (open cells whose floor is within
  320 below the shot); the navigator (world.js) costs those cells 40, like popbud triggers,
  and walks a lane cell 80 units off the line on Django's side (`laneAim`; `stepTo` takes
  an aimed point and corrects offsets over 8 units when aiming). 80 clears the shot (50 + 8)
  and fits a lane cell between walls. Plain walk through 3452: 31 -> 13 (one crossing, one
  slime). `guardedNavigate` now also guards on hazards and, with no enemy within 400, trials
  standing 8..64 frames before the walk and takes the first delay that costs nothing
  (`safeDelay`). With both: 3452 cost 4 (the slime's body, a recorded cause).
* `advance` no longer clears a room after a `no path` door failure (the walk planner does not
  count enemies as walls): 3457's CD25 from entrance 7 spent 4,800 frames on a bat out of
  reach. 3452 is now reached at 376,872 instead of 381,560.

## The two 18-damage hits, traced

A port replay of the kept movie from power-on with a per-frame life watch in 3386 and 3413
(probe `trace18`: `onSample` comparing life each frame and listing the colliders touching
Django), stored as `damageTrace` on the two segments in chain.json:

* **story-70, 3386 (18):** two ghoul attacks, frames 348,219 and 348,603
  (`Ghoul_OnAttackCollision`, power 7, 9 damage each), a ghoul standing on Django both times.
  Not a blind hit.
* **earth-switches-73, 3413 (18):** two trap shots on the same kind of lane as 3452's (z 2176
  at y 992, `TimedSpriteEffect_OnColliderContact`, power 9), frames 369,570 and 369,631, 61
  frames apart: Django stood in the lane (on level 3, 224 below the shots) while striking the
  third switch, and the next shot of the lane came round.
