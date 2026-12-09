# Continuous pilot playthrough, story 74 onward (lane `claude/wk-pilot-l`)

Tags: #tooling #port #coverage #pilot #play #ancient-tree

Continues [the 2026-12-07 note](pilot-continuous_2026-12-07.md) (head at story 74, 374,446
frames; 3452's trap shots blocked story 75). Same rules: ordinary play from power-on on an
erased cartridge, every kept segment replayed on the ROM and matched at every input poll,
life accounting stored with each segment, any damage traced or declared.

## Hand-off (current)

* **Head:** 383,177 frames from New Game, story 77, scene 3634, life 180 of 190.
* **Kept this lane** (each matched the ROM at every poll of the segment):
  | Segment | Frames | Route | Damage | Life gains | Verified |
  |---|---|---|---:|---|---|
  | `story-74-scene-3466` (`GOAL=74 SCENE=3466 beat.mjs`) | 374,446 -> 378,860 | 3457 -> 3441 -> 3457 -> 3446 -> 3457 -> 3446 -> 3452 -> 3457 -> 3466 | 4 (3452, a slime's body on the flagged walk, cause recorded) | none | from power-on (no checkpoint in this worktree), 364 s |
  | `earth-armor` (new `tools/pilot/continuous/earth-armor.mjs`, `DRAIN_EVENTS=1 DRAIN_LIFE=91`) | 378,860 -> 379,512 | 3466, story 75 | 0 | one Dark Fang drain, +91 (89 -> 180), declared | checkpoint |
  | `story-76` | 379,512 -> 382,045 | 3466 -> 3583 -> 3472 | 0 | none (max life 180 -> 190: a level-up's points) | checkpoint |
  | `story-77` | 382,045 -> 383,177 | 3472 -> 3634 | 0 | none | checkpoint |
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
