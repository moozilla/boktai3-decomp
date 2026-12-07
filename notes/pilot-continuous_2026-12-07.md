# Continuous pilot playthrough, continued (lane `claude/wk-pilot-h`)

Tags: #tooling #port #coverage #pilot #play #ancient-tree #coffin

Continues [the 2026-12-06 note](pilot-continuous_2026-12-06.md) (driver, verification,
standards, segments to story 56, rates and blockers up to there). Same rules: ordinary play
from power-on on an erased cartridge, every kept segment replayed on the ROM and matched at
every input poll.

## Hand-off (current)

* **Head:** `tools/portcov/recipes/pilot-continuous.json`, 297,593 frames from New Game,
  story 58 in 3112 (Trinity's cutscene 19 in 3124 after the Count's coffin was pulled
  3192 -> 3187 -> 3177 -> 3154 -> 3148 -> 3141 -> 3124), life 126 of 170, no healing item used
  since story 32. `node tools/pilot/continuous.mjs status` prints it.
* **Full power-on replay:** last run at the story-56 head, 254,352 frames, match, 249 s (port and
  mGBA, every poll). Stories 57 and 58 (to 297,593) were each checked from their start
  checkpoint (ROM and port halves).
* **Next: story 59**, a shared cutscene (228) reached from 6201, 6211, 6239 or 6248 (story.py
  `via`; `nextBeat` takes the nearest). Run
  `GOAL=59 HEAL=4 NEAR=320 HORIZON=80 node tools/pilot/continuous.mjs play tools/pilot/continuous/beat.mjs`.
* **Sword:** still sword 0. 3187's sword 2 was not on the floor (Django stood on its cell, no
  item task, bags unchanged); its flag (0x1010102 / 32) may need more. Unresolved.
* **ROM harness:** `make -f tools/emu/Makefile build/emu/harness` if a keep fails with "unknown
  command fasttick". A fresh worktree also needs `python3 port/build_game.py`,
  `python3 port/agent/gametypes.py` (else "unknown symbol Input_UpdatePadStates") and
  `python3 tools/assets/stages.py json`.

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
  (docs/BUGS.md L5).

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
| story-58 (same settings) | 261,595 to 297,593 | 57 to 58 | 3112 | 12 (3177 skeleton; 105/105 strikes) | 0 | 926 | 45 (from the 261,567 checkpoint) |

Attempts that did not keep: a coffin-out dry run with the 551-frame trial bug (let go and grabbed
nine times in place); a dry run that pulled it through but took 90 in 3199 from three rocks
(drag and stand-clear walked onto trap switches: now kept off); two advance attempts that rested
the coffin beside 3232's skeletons (131 and 55 damage: now a rest waits until nothing is within
reach and the fight comes first). For story 58: four dry runs that ping-ponged 3192/3187/3199
(no backtracking memory, door-box grabs, dodging in place in 3177) and four 3177 probes.
