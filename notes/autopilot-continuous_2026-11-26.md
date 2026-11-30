# Continuous Autopilot replay through Lifeless Town

Tags: #port #autopilot #verification #scene

Each story run started with a blank cartridge save. `--verify` replayed the
recorded input polls on the original ROM and compared story, scene and player
position. The run used the source port and the worktree-local mGBA harness.

| Run | Story | Scene | Port frames | ROM functions executed |
|---|---:|---:|---:|---:|
| Initial eight-room run | 9 | 2738 | 36,115 | 2,140 |
| Terrain overlay repaired | 24 | 2814 | 69,581 | 2,653 |
| Town and bike task views restored | 41 | 3028 | 200,772 | 3,604 |
| Permanent skeleton defeats recognized | 42 | 3073 | 176,907 | 3,631 |
| Default continuous route | 50 | 3154 | 214,322 | 3,913 |
| Live floor-trap routing | 51 | 3154 | 212,902 | 3,893 |
| Count defeated, coffin escort | 57 | 3219 | 307,497 | 4,311 |
| Pile Driver purified | 64 | 2569 | 298,259 | 4,520 |
| Giant tree arena cleared | 70 | 2580 | 353,967 | 4,682 |
| Purple Slime scene, 3422 | 71 | 3616 | 416,573 | 4,717 |
| Earth lens, hit switches | 74 | 3446 | 437,560 | 4,763 |
| Armor in 3466, beehive | 78 | 3466 | 494,578 | 4,933 |
| Spider fix, 3522 entry event | 79 | 3670 | 646,101 | 4,958 |
| Candle shutters, red key in 3532 | 80 | 3532 | 663,284 | 4,977 |
| 3538 blocks, 3569 hit switch, lift to Hresvelgr | 82 | 3588 | 732,936 | 5,092 |

The Bronze Armor reward in scene 2803 reused storage after `Armor_Destroy`
unregistered the body. `TerrainOverlay_Update` still had that body in its
actor table. At 08003D00, the ROM kept the stale body in r4 and read
800010E0 into r1 as its sprite pointer. On wasm the same access trapped
at frame 69,282. The 08003C20 repair (now in `src/scene/terrain/terrain_overlay.c`
under `UBFIX`) validates each overlay entry against the live body registry. The guarded copy passed the stock 1,660-byte
unit check. A port rebuild with that overlay reached the seal chamber and
matched the original ROM.

The source layout pass renamed the `WorldMapMenu`, shop controller and
`CoffinBike` types. Using those recovered types restored the live cursor
and rider used by the existing planner. The run toured San Miguel at
story 30, healed from 1 to 41 life through the pause menu, and finished the
coffin bike course. It reached the skeleton fight in scene 3028, past the
previous endpoint in scene 3016.

The final ROM dump in 3028 had one of two defeats recorded by proc 1148.
Skeleton 118D had 1 HP, hidden control `0x39` and a revival delay of 20,000.
Skeleton 118C still had 133 HP. `Skeleton_UpdateDefeat` records a defeat
and disables revival at delays above 19,999, even though it leaves one HP.
The raw lock-on registry still listed the hidden actor, so matching its HP
alone left the planner targeting an actor the gate had already counted.
The target filter now checks the defeat state, control kind, action flag
and revival delay from the recovered skeleton type. It excludes the actor
from both registries. The continuous replay defeated both skeletons and
took the exit to scene 3035. The area trigger and dialogue there raised
story 42 before the player entered scene 3073.

The raw mGBA scene checkpoints are keyed to input polls. Saving through
the first poll that saw a scene captures its state after the transition.
All 102 scene checkpoint labels in the story-42 replay matched the actual
scene word in the saved EWRAM, covering 61 distinct scenes.
The execution-only trace mode retains all execution bitmaps and skips
80 MiB of read-map output per replay. A 706-tick comparison kept the same
execution maps, RAM dumps and screenshot. Full tracing took 1.086 seconds
and execution-only took 1.019 seconds in that check.

The default run proceeded through 3073, rode the return lift in 3078,
and collected key 44 in 3087. It unlocked the forward door in 3035,
defeated the armor in 3095, and reached story 50. The next key detour
led to scene 3161. Its CD23 approach crossed trap cell (4,3). GCL proc
3164 returned the player to scene 3154 at entrance 82, repeating the
same route until the room budget ran out. The story-50 endpoint matched
and all 133 checkpoint labels matched across 72 scenes.

The floor-trap planner reads the active `TileTriggerManager` slots and
excludes their horizontal contact squares. `FloorTrap_TickIdle` at 08107320
and `FloorTrap_ApplyContactEffects` at 08106E98 query the player within 128
units of the trap on each horizontal axis. The route around the four active
traps reached scene 3168 and collected the Yellow Key. The story event
returned the player to scene 3154 at story 51. All 120 saved entries match
their scene labels, covering 73 scenes. The 20 functions unique to the
story-50 run include the trap dispatcher, particles and cue animations.

The movies, function coverage, mGBA checkpoints and demo live under
`build/autopilot/` in the worker checkout. The terrain overlay repair is
in the source under `UBFIX`, so the port build needs no extra patch.

The port takes its code addresses from `build/boktai3.elf`. A worktree
without a built base clones the main checkout's ELF, which can predate the
function renames. Every renamed function then drops out of the port's code
table, and the first VBlank traps in `invoke` ("interrupt handler at unknown
address 0x8213fd9"). Build the ROM in the worktree before the port.

```sh
make disasm && python3 tools/build.py
build/venv/bin/python port/build_game.py -j2
build/venv/bin/python port/agent/gametypes.py --jobs 2
make -f tools/emu/Makefile build/emu/harness
node tools/autopilot/autopilot.mjs story --until-story 51 --verify --coverage
```

The default room budget is 96. `--scenes 8` reproduces the earlier smoke
budget. The story-51 run uses 91 rooms, so longer runs from a blank save
need `--scenes 400`.

## Past story 51 (2026-11-28, unverified)

Continuing from the story-51 movie, the planner reached story 54 in the
Count's arena (scene 3247). It entered with 37 of 100 life, and the Count
killed the player with 197 HP left. After Continue, the Count registers
only after its intro script runs. The room loop then saw no targets and no
doors, so it waited while the player took damage. Two general fixes
followed. Before a boss or curtain fight, the planner now heals to three
quarters of max life, using up to three items. When a boss is live in a
room where no door works, it fights again, up to three times per room. That run healed from 37 to 100 and beat the
Count with 29 life left. It reached story 57 in 3219 at frame 244,134 (port only, not yet
verified on the ROM). Story 58 is set in scene 3124 in the same dungeon. Exploration instead
left for the overworld and looped between the hubs 2569 and 2553.
A story-goal fallback (story.py: the scene that sets the next value) now
takes over after 24 rooms without a beat. It is still being tested.

Later the same night (still unverified): from a blank save the Count wins
only on later attempts. Life drops by about 45 per hit, more than a 60-frame
preview shows. After a fifth of the bar goes in one exchange, the fight now
previews 120 frames and weighs life at 8. Below half life it uses items from
the pause menu without idling afterward. A failed menu open is retried 20
steps later. Six Continue retries are allowed per room. From the story-54 checkpoint, the Count fell on
the fourth attempt. While the coffin is available, the planner routes to
the nearest escort target the story allows (the Pile Driver in 6201). It
keeps a cell away from live enemies, and from cells where dragging cost
life earlier in that room. The run then carried the coffin through 3219, 3148,
3141, 3124 and 3112 out to 6201. Story 58 still did not fire: 3124's CD22
trap requires tether mode 6 on entry. The next check is whether the drag was
attached at that door, or whether the door's proc 937 path ran instead.
A blank-save `--scenes 400 --until-story 57 --verify --coverage` run reached
story 57 in 3219 at frame 307,497 and matched the ROM, with 4,311 of 11,384
functions executed.
The previous one stopped at story 54 and matched the ROM with 4,158 of
11,384 functions executed.

### Coffin escort toward story 58 (in progress, port only)

The escort takes the Count's coffin from 3254 toward the Pile Driver in 6201. Story 58 plays only if
the player enters 3124's CD22 while dragging (tether mode 6). Two rooms on
the way drop the coffin. In 3177, a stationary ghoul at (1664,1664) blocks
the corridor and revives after defeat. In 3219, a strike trap and an axe armor
cover cells (4,6), (4,7) and (5,5), where the coffin falls. The planner now:
clears patrols with healing and no frame cap after a lost grip; avoids
doors that failed a drag twice; counts axe armors as fight targets;
treats live enemies and learned hazard cells as path costs; and tries
drag timings from 0 to 144 frames when the coffin lies by a hazard. No
timing got past 3219's trap. The next step is to read the strike trap slots
(`struct CollisionManager` slots: timer, delay, range) and pick a route or
moment from their live state, or to fight past the 3177 ghoul inside its
revival window.

### Coffin escort to the Pile Driver (story 58 to 64)

The coffin did not fall in 3219 because of the strike traps. It fell on four
scene-indicator spikes (`gSceneIndicators`, src/ui/hud/scene_indicator.c)
at cells (4,5), (4,6), (4,7) and (5,7). A player hook on
`Player_ApplyContactResponse` traced the hits to colliders owned by
`SceneIndicators_Update`. The spikes run in script mode 2. Floor switch 4
at (1280,1024) pauses them on press (`SceneIndicator_Pause`) and resumes
them on release. A puzzle block at (7,4) is meant to hold that switch.
`holdSwitchWithBlock` pushes a block onto any release switch beside live
mode-2 spikes. The push walk may cross the strike-trap cells, now a path
cost instead of a wall. Contact sets a strike trap off, but traps also
strike nearby players on a timer, so each crossing costs a hit.

Four smaller issues followed.

* The roaming coffin can end up wedged against the block. The plan then
  rolls back and first parks the coffin on the nearest cell clear of the
  push route.
* The switch counts as held only when a block sits on its cell. Before
  this check, the coffin itself pressed the switch, and dragging it off
  brought the spikes back.
* Spikes cost extra on foot and are walls while dragging.
* The coffin struggles on a cumulative drag timer.
  `TetherActor_UpdateSecondaryLock` counts `secondaryValue` down from
  600 frames. At zero the coffin locks, shakes for 128 frames and
  bursts: its `secondaryCollider` hits everything within 128 to 256
  units. The drag now lets go when `interactionLock` is set, stands
  clear (never inside a door box), waits for the coffin to settle and
  grabs it again.

3148's corridor is blocked by a block that cannot be pushed while the
player drags. With no path, the drag now lets go, pushes, and grabs the
coffin again. Only a block that holds a switch is protected from pushes.
A game over during a drag never continued. The drag held A in `g.keys`,
so the continue prompt never saw a new A press, and the menu soft-reset
to the title. The drag now stops at game over with A released.

Continue costs nothing here (money 0, cost 200). It restores 75 life,
which matters because the healing items ran out at the Count. From the
story-57 checkpoint, the coffin went through 3219, 3148, 3141 and 3124
attached, and 3124's CD22 trap raised story 58. The escort then ran out
through the town to 6201. There the existing purification skills drove
the Pile Driver (story 59 to 63) and the cutscene set 64.

At story 64, hubs 6 to 8 of 2569 timed out on every visit, and hub 0
always succeeded first. Hub 3 (the second coffin bike course, 6278) was
never tried. World-map entries that fail now go last for the rest of the
run. The ride set story 65, and the giant tree (3363, 3373, 3377) gave
66 to 69 in port-only runs.

The current blocker is 3386 at story 69, an arena with two ghouls and
bats. Numbered objects seal both door boxes until the enemy count
clears. With no healing items, Continue returns 75 life, and the fight
loses each time. Rooms where a fight ended in game over are now run past
instead of fought. That cannot open a sealed arena.

The story-64 milestone resumed the planner from a story-57 checkpoint
(`c57d`). That checkpoint came from an earlier blank-save run, not the
verified story-57 movie. `--from c57d --scenes 150 --until-story 64 --verify
--coverage` reached story 64 in 2569 at frame 298,259. The whole movie,
replayed from boot on the ROM, matched: 4,520 of 11,384 functions
executed, 209 more than at story 57. A fresh blank-save run with the new
spike costs took a different route earlier on. Its 3095 armor fight
stalled with the armor at 544 HP: the boss intro (dialogue 1925) never
played, and the preview chose to stand still. That run was stopped.

### Giant tree to story 70

Story 69 stopped at the 3386 arena (two Bok ghouls and bats). The room
seals both door boxes with numbered objects until its enemy count clears.
Three changes got past it:

* The plain weapon lost every exchange at 75 life. A crowd of four or
  more now gets a trance: Solar Django, else Dark Django (Solar did not
  take here). The trance gauge was full, and Dark Django cleared the
  arena with 15 to 30 life left.
* A target that takes no damage for 40 steps is ignored, and that ignore
  used to last the whole visit. A Bok is invulnerable while down
  (state 3). The last one was ignored for good, so the fight reported a
  win while the doors stayed sealed and the Bok kept hitting the player
  at the door. Ignores now lapse after 1,800 frames.
* The rule that ran past rooms whose patrols had won a fight only died
  at the sealed door, and was removed.

The run went on through 3391, 3400 and 3403 to 3413, which set story 70.
The frontier runs since the story-57 checkpoint are cuts and
continuations of one movie, so the story-70 movie is one continuous play
from a blank save. Replayed with `--scenes 0 --verify --coverage`, it
matched the ROM in 2580 at frame 353,967: 4,682 of 11,384 functions
executed.

Next blocker: story 71 is set in 3422. At story 64 the town hubs 2569
and 2553 can trade the player back and forth. Exploration rates each as
the other's way to unvisited scenes, and the door graph does not know
that the 6278 ride ends in 3363. A fresh continuation from c57d spent its
room budget in that loop, while the frontier run took hub 3 after hubs
6 to 8 failed. Later route nodes on the walk from the giant tree back to
3422 also die to patrols at low life. Learning ride and cutscene
destinations from observed scene changes, so routes can use them, would
remove the town loop.

### Story 71 in 3422

Three changes got the run from the giant tree to 3422:

* The checkpoint carried `3616:CD23`, the door into 3422, as
  unreachable from an earlier visit. It was locked then, but the story
  has since opened it. Unreachable marks now clear when the story
  advances, and when no route to the goal is left without them.
* Exploration that only re-enters known rooms (the 2569/2553 hub loop)
  now gives way to the story beat after 6 rooms instead of 24.
* A step blocked by an enemy waited 600 frames for a scripted event
  while the enemy hit the player (75 to 17 life in 3373). The wait now
  ends when life drops, and lasts 60 frames with an enemy within two cells.

Doors that lead somewhere other than stages.json says (a ride, a
cutscene exit) now add a learned copy of the door for routing. The copy
is saved in the movie as `learned`.

From the story-70 movie, the run went 3373, 3363, the town, back up the
tree, 3616 and 3422, where Otenko's Purple Slime scene set story 71.
Replayed with `--scenes 0 --verify --coverage`, it matched the ROM in
3616 at frame 416,573: 4,717 of 11,384 functions executed.

Story 73 is set by proc 3419. It runs when the third of three hit
switches in 3413 (proc 1090, `HitSwitch_AddFromScript`) completes.

### Earth lens and the 3413 hit switches (story 74)

* `HitSwitch_ReceiveCollision` counts only hits that carry reaction flag
  0x20, which in this game means the Earth lens. A new step reads
  `gHitSwitchManager` and finds the owned lens that carries the flag
  (breakers.json). It equips the lens through Quick Change or the menu
  and hits each open switch until it completes.
* The Earth lens is in a chest in 3425 (proc 3427, table text#9941 entry
  8), behind three blocks. Push the first block off the ramp's foot.
  Walk onto it from the level-2 ramp and push the second block off its
  pillar. The block tops then form a walk to the chest.
  `planPushes` used to treat every block as a wall. It now lets the player
  walk across a block top level with the floor. `interact` (`collect`)
  plans pushes when an item has no plain path.
* After story 71, strike traps walled off 3616 (no path to 3620 or
  3422). On foot they are now costly cells, not walls. They stay walls
  with the coffin in tow.
* When exploration only re-enters known rooms, the door back to the room
  just left goes last.

The run went 3425 (Earth lens), 3413 (all three switches completed, story
73), then 3431, 3436, 3629, 3441 and 3457, which set story 74. It ended
in 3446. Replayed with `--scenes 0 --verify --coverage`, it matched the
ROM at frame 437,560: 4,763 of 11,384 functions executed.

### Armor in 3466 to story 78

Story 75 is set once the armor in 3466 (836 HP) is beaten. Three things
had blocked it:

* The armor idles until struck. Every attack in a 60-frame preview
  scored as a loss, since the first hit wakes it and deals nothing. So
  the fight waited beside it for 6,000 frames, retried, and waited again.
  While a boss is untouched in a fight, or after 12 steps without damage,
  the search now tries six step-and-slash cycles in each of eight
  directions at a lower life cost. Gauge gained from hits counts toward
  the score.
* The armor rule entered Dark trance only after 8 steps without damage.
  Now it enters as soon as the gauge is full. Dark Django took the armor
  from 563 HP to 0 in about 10 steps.
* Heal searches ran mid-fight with nothing in the bags that heals,
  costing 16 life to one boss exchange. A failed search now sticks
  until the bags change.

Continue restores the room-entry state, so the trance gauge does not
build across deaths: the armor has to fall in one life. From the 3466
entry, the run beat it at the first attempt (story 75). It then went
through 3583 and 3634 (76, 77) and the beehive in 3651 (78). The room
budget ran out back at 3466. Replayed with `--scenes 0 --verify
--coverage`, it matched the ROM at frame 494,578: 4,933 of 11,384
functions executed.

Next: story 79 is set in 3522. Two more changes are in for the run there:

* Routes now skip door variants whose conditions are false at the
  current story. The shortest graph path to 3522 crossed 3569's CD42,
  which opens only at story 83.
* The input search can wait (16 or 48 frames) to cross the moving
  platforms in 3452.

## Story 79: the spiders in 3498 and the 3522 entry

The first runs past 3466 stopped matching the ROM in 3498's spider fight.
`tickdiff.mjs` (now with `--more N` to step past harmless stack padding)
put the first real split at tick 634,367, in the spider's heap record.
`Spider_SelectRouteEntryAwayFromTarget` runs from the approach probe and
the landing motion, sometimes with no tracking target. It still reads
`target->position.x` and `.z`. On the GBA that reads 0000000C and
00000010, which are in the BIOS. Those reads return the low half of the
last opcode the BIOS prefetched. A harness probe on the ROM read 0xC002
for both every time: the sensor's timer IRQ returns through E55EC002.
The port read zeros, so its spiders turned a different way. The port now
uses 0xC002 for a NULL target there, under `UBFIX`. The unit still
matches. An open-bus latch emulated for every low read in `port/hw`
was tried first. It took replays elsewhere through wild pointers into
`CpuSet`, so it was dropped.

On the fixed port the run reached 3522. Its entry event (dialogues 9056,
9058, 31) sets story 79, then the planner froze. It had opened the menu
to switch lenses for 3522's two candles while the event was starting.
Those candles stand in closed cells behind walls, out of reach of any
shot. Live candles now count only when the player can walk to an open,
non-pit cell in line with one, one to three cells away.
`world.hitReachable` does the check. The run let the event play out and
came back through 3670.
Replayed with `--scenes 0 --verify --coverage`, it matched the ROM at
frame 646,101: 4,958 of 11,384 functions executed.

## Story 80: candles from a moving floor, a ledge along a wall

3522's entry dialogue sends Django for a key. The route to it runs
through two candle shutters and a narrow ledge.

* 3522's CD23 opens once its two candles (proc_3527, proc_3528) are
  lit. They stand on wall cells across a pit, and the only cells in line
  with them, three to the south, are the track of the room's moving
  floor. The earlier attempts shot from fixed cells, or faced "up",
  which on this isometric screen is diagonal. `hitAt` now hands such
  targets to `hitFromMovingFloor`. It boards the floor at a stop with a
  reachable landing, faces the target and fires each time the floor
  carries the player into line. Then it rides back and steps off.
  `hitReachable` counts a track cell in line as reachable. Both candles
  lit with one Flame shot each.
* 3675 has five more candles (proc_3678) on CD23, all in line with its
  floor track, but the floor's landings lie past two cell gates at
  (11,6) and (12,6). Those cells are authored pits that a CellGate
  holds only while `PassageBarrier_TestPassage` passes: tether mode 4
  (`Player_UpdateTerrainSidestep`, flat against a wall) on coordinate
  axis 1 or 7, or the Redshroom's mode 5. Walking on drops the player.
  Pushing into the wall north of them enters the sidestep. Holding up
  (the wall's key and west together) slides along it. `navigate` now
  crosses a run of gated cells this way (`hugAcross`), and
  `floorGaps` no longer counts gate cells as moving-floor gaps.
* Live candles wait while one of the room's story arrivals is still
  due, so the candle menu no longer opens over 3522's entry event.

3675's CD23 led on through 3682 to 3532, where the red key's pickup
sets story 80.
Replayed with `--scenes 0 --verify --coverage`, it matched the ROM at
frame 663,284: 4,977 of 11,384 functions executed.

### Story 82: Hresvelgr's arena (3588)

The door beat for 82 is 3569's CD42 lift up to 3583, whose arrival
cutscene sets 82 and leads on to 3588. No story setter names a scene,
so the goal now falls back to the scene of a door whose condition is
`progress<82`. On the way:

* 3538: the two pedestal blocks each belong on one trap box (proc_1062:
  box 0x1123 waits for block 0xed83, 0x1124 for 0xefd2). `trapActors`
  reads the boxes' actors from gTerrainMap->traps. The trap-box fill
  plans each block onto its own box. Solved, proc_3541 lowers lift
  0x9873. A door whose navigate finds no path (or runs out of frames)
  tries the lift approach once more.
* 3569 falls apart into parts. The CD42 lift stands on a level-2 island
  that only a slope reaches, and the slope appears when the hit switch
  at (12,11) is struck three times (script 3572, r708[0x68.2]). The
  switch can be reached only from the CD25 side. The run had marked it
  tried, from an arrival that could not reach it, for the whole story
  beat. Hit switches are now tried per arrival and only when a cell in
  line is walkable. The route planner already went round by 3718 and
  3724 to that arrival.

Replayed with `--scenes 0 --verify --coverage`, it matched the ROM at
frame 732,936: 5,092 of 11,384 functions executed. (A movie this long
outran the ROM harness's fixed 15-minute limit. The limit is now 4 ms a
frame.) The run then lost to Hresvelgr five times. It came in on 36 of
100 life with 22 level-up points unspent, no accessory worn and nothing
in the bags that heals. The human checkpoint for the same spot has 220
life and stat 2 (strength) at 42.

New skills for that, run once at each room entry:

* `spendStatPoints`: unspent points (GameState +0x42) go on the status
  page, one at a time to the lower of life (row 0, ten life a point)
  and strength (row 2, which Player_CalculateActionStat scales).
* `equipAccessories`: a menu search on the equipment page that wears
  one more accessory while maximum life and energy do not drop.
* `refillAtCrystals`: strike the room's StrikeCrystals (kind 10 drops
  life) and walk round them until life is at 90%. 3569's took the run
  from 36 to 230 of 230 in 1,800 frames.

With those (life 230, strength 21) the run still loses: in 6,000
frames of fighting, Hresvelgr goes from 1,016 to about 940.

### Blocker: Hresvelgr (3588, story 82 to 83)

What the code says so far:

* `Hresvelgr_ApplyContactDamage` takes ordinary hits. It also takes
  5 × sun level (GameState +0x876) once every 60 frames while
  `Hresvelgr_GetEnvironmentalLevel` holds: an active area over the
  boss, or a pending player effect (gPlayerEffectPendingCount). The run
  plays at 232 lux (sun level 0), so that damage is always 0. At 64 lux
  (level 10) it would be 50 a second.
* 3588 adds an area sprite at (3584, 3584), kind 3, and four
  SolarRoots at (1920,2176), (2176,3200), (2432,2432) and (3200,1920).
  A root in state 0 counts attacks whose flags carry 0x20 (the EARTH
  lens, as for hit switches). At three it activates
  (AnimatedMarker_BeginActive: it takes its cell and shows orbiting
  particles), then cools down. In state 2, hits with flag 0x10 use up
  its `remaining`.
* Standing in the area at (14,14) in full sun did not draw the boss
  down or make it `solarReactive`; the player died there.
* Trinity is a coffin actor (proc_3596). Five hits on her lose the
  fight (`hresvelgrTrinityHits`).
* The human checkpoint has four gun frames (1, 3, 5, 8) and three
  swords; the run has frame 1 and sword 0. The run skips chests that
  hold them.

Next: find what moves the boss into an area effect (the roots' active
state, or a Solar Bomb as pending player effect). Run the fight in sun
while that holds.


### Past the blocker: runs from the savestate bank

Each run starts from a battery save made with
`tools/assets/saves.py make` from a bank checkpoint, then goes on with
`--save`. Bank saves hold no sensor baseline (SessionSave +4 is -2, so
every reading clamps to zero sun); the autopilot now writes a copy with
the default baseline of 230 into the run directory (`battery.sav`) and
continues it from the title menu (GameStart: continue, not a new game).
Rows here are separate from the table above: they start mid-game and are
verified on the ROM from the same battery save.

| Bank save | Story | Scene | Port frames | ROM functions executed |
|---|---:|---:|---:|---:|
| 0025 Pile Driver purified | 84 to 85 | 3452 | 38,456 | 2,438 |
| 0029 White Forest | 95 to 97 | 1928 | 95,763 | 2,805 |
| 0029 White Forest, Bomber and Trinity's wall | 95 to 99 | 3938 | 205,701 | 3,198 |
| 0029 White Forest, 3949 ice blocks | 95 to 99 | 3955 | 212,260 | 3,213 |

* 0023 "After Hresvelgr" (story 82, 3588, entrance 47) loads back into
  the fight. Hresvelgr is alive again, and the run lost it five times.
* 0024 "Coffin Checkpoint" (story 84, 3472) runs the coffin escort
  through 3466, 3457, 3472, 3634, 3645 and into 3478. In 3478 the drag
  to CD23 fails from (12,19), first with "lost grip" (one Game Over),
  then with "no path". The searched steps then crawl for minutes per
  cell. Blocker: story 84, scene 3478, coffin drag to CD23.
* 0029 "White Forest" (story 95) plays through the forest to story 97,
  scene 1928, and the ROM replay matches (scene, story and position).
  Longer runs from it stop in 2127 at story 97: no control for 30,000
  frames with a door or enemy in view.
* 0025 (story 84) purifies the Pile Driver (story 85) and walks on to
  3452. The ROM replay first differed: the port took up a change of light
  at once, the ROM only after a full measurement. mGBA samples the light
  when the game resets the sensor and counts against that sample; the
  port compared against the live value, so a change mid-measurement gave
  an in-between reading (44 where the ROM read 0, then 140). The port
  now latches the threshold at reset (`solar_sample`, port/hw), and the
  run matches on the ROM.
* 0029 again: talking to the Smith in 2126 opens the forge (2127), whose
  item description stays in a message window; the text skill pressed A
  for 30,000 frames. A window that shows the same string after two
  rounds of advancing is now treated as a menu and backed out of with B.
* Blocker past 0029: story 97 to 98 (Dark Castle, area 35). Trinity waits
  in 3931 at a wall she cannot break ("BOOM! and bust down the wall in
  one hit"). The wall is a QuestBarrier (proc_1091 at (512,512)); it
  breaks only on a contact whose statRewardFlags carry 0x200
  (QuestBarrier_RequestBreakOnContact), which only explosions set, and
  breaking it runs cutscene 55 (proc 3770, story 98). The player's
  explosion is the Bomber frame: action 10, projectile type 9, which
  TimedEffect_OnContact turns into Boss_FinalExplosions. The bank save
  owns frames 0, 2, 4 and 7. The Bomber is the item 3923 places at
  (2816,512) (place_random_items from data 9942; pickup flag 79 runs
  Otenko's cutscene 199 about it), and a mimic guards that spot when no
  goddess statue stands there. What hurts on the way is not the mimic but
  the corridor at cells (8,6) to (8,8), next to the two scene indicators
  0x33da and 0x33db at (2048,1536) and (2048,1792), with four category-17
  targets of 30 hp each (two MuspellHead tasks are live). The toggle crate
  0xa667 at (1536,2048) runs proc 3927, which pauses those indicators: the
  run now hits it (r708[0x2b8] reads 1 afterwards), but life still drains
  there. A solar Trance clears the targets; a plain fight deals nothing.
  The bank save's player has 220 life and runs out of healing items on the
  way, so each try dies or stops short (runs b31 to b35).
  New skills for this: a quest-barrier step that equips an explosive
  frame (gun.js explosiveFrames, equipFrame) and shoots any reachable
  QuestBarrier, and one retry per item after a full heal when the way to
  it costs more than a tenth of the life bar.
  The pickup retry now hits each toggle crate in the room once, fights
  what is left, heals, and goes on with a stop at half the remaining life.
  Food is not retried: it costs more healing than it gives back.
* After merging main (PR 1094 and later) the story-82 movie (t77) replays
  room for room until the Hresvelgr fight (3588, from frame 708,054), but
  the fight now ends differently on the port: the player falls and the
  game reloads the story-30 save at frame 732,906. It does so with and
  without the sensor latch. tickdiff probes at ticks 709,000 to 724,000
  failed ("Incomplete tick dump"), so the first differing tick is not
  known yet. Main's Hresvelgr code changed in that range (sub_0819B69C
  now calls abs(), which the port defines in port/game/libgcc.c).
* Past the 97 to 98 blocker (run b40 from 0029, verified on the ROM:
  scene 3938, story 99, 3,198 functions). In 3923 the pickup retry first
  steers around the Lun group (avoidEnemies) and only then fights; once the
  Bomber is held (frames 0, 2, 4, 7, 9; Otenko's line 9069) the run leaves
  by the door it came in, so a Game Over continue cannot take the pickup
  back. In 3931 the quest-barrier step equips frame 9 and shoots the wall:
  hitAt now takes `anyLevel` (the wall raises its own cell and no cell
  in line shares its floor; the grenade arcs, so any open floor in line
  will do), tried at distances 2, 3, 1 and 4. The wall broke on the second
  shot, cutscene 55 ran, and story 98 then 99 followed (3938, 3960, 3967).
  Blocker at story 99: in 3949 the walk to CD23 (to 3955) ends "at the
  box, no transition", and in 3960 CD24 (to 4006) has no path.
* Hresvelgr divergence narrowed: the port goes off the t77 recording in
  room 3148 (from frame 258,660), not in the fight. A port built from the
  tree before the 12:28 main merge (e1de06ac92, against today's ELF)
  replays all 732,878 ticks of t77 exactly; the current tree, with or
  without the sensor latch and with or without the 14:21 merge, does not.
  In 3148 a ghost's afterimage flag (ActorContact_TickAuxiliaryTimers and
  Ghost_EmitAfterimage, both unchanged in meaning) toggles on other
  frames, and a damage number appears that the ROM does not show, so the
  ghost's movement already differs. A git bisect over the merged
  naturalization commits (build plus tick replay per step) is running.
  tickdiff now compares the ticks both runs reached instead of stopping
  on an incomplete dump.
* 3949's door to 3955 is sliding doors (0x2280) that a release switch at
  (1280,1536) opens on press and closes on release, with two ice blocks
  (scene objects type 1: PuzzleBlock_UpdateObjectStep steps again after
  every cell, so a pushed block slides until stopped). When a door walk
  ends "at the box, no transition", "no path" or "out of frames",
  throughDoor now tries holdSwitchWithBlock with `door: true` (no spikes
  needed). planPushes models the slide (a type 1 block keeps going while
  the next cell is open, flat and one level below its top), the hold loop
  waits for the blocks to stay idle and in place before it checks the
  switch, and push() goes ahead from anywhere in the push cell. The plan
  is the intended one: block A west to the wall, block B north, then west
  against A onto the switch. Run b44 (from b40, until scene 3955) matches
  on the ROM. Next blocker: 3955 (story 99), where the switch box 4D9D
  (proc_1087, rolling IceBoulderPool, two more ice blocks at (2048,512)
  and (2048,768)) is not reached in time.
* Hresvelgr divergence, bisected over main's first-parent merges between
  e1de06ac92 (replays t77 exactly) and the 12:28 merge (port built in a
  side worktree against today's ELF, abs and the TextWindow return types
  patched in, then t77 replayed tick by tick): the first bad merge is
  b4e4ac1472 (PR 1084, naturalize batch 1). From it the ticks split at
  705,963 (port frame 706,004 against 705,991, just before the fight); a
  later batch (PR 1088 or 1090) adds the earlier split at 263,558 in 3148.
  The RAM of the batch-1 port differs from the ROM's well before 705,880
  (noise floor 46 KB), so the faulty C is still to be narrowed (heap
  globals bisection as for 3148, then a `watch` of the first differing
  word on the ROM). Bisecting the side branches' own commits misleads:
  they fork before the Spider UBFIX (57c1467e01) and all fail at 705,963.
* Hresvelgr divergence found and fixed. Two regressions came in with main's
  naturalize batches; each was bisected with a port build plus a t77
  tick replay per step, in a side worktree against today's ELF.
  1. PR 1084 (batch 1) dropped the Spider UBFIX (57c1467e01). The ticks
     split at 705,963. A later merge restored the UBFIX, so HEAD already
     had it.
  2. PR 1088 (batch 3), commit fc56fbf7b2 "TetherRing_IsTetherNearby: …
     use abs", split the ticks at 263,558 (the ghost in 3148, the dropped
     pickups and finally the lost Hresvelgr fight). With a tether inside the
     127-unit box but outside the circle, the function falls off the end.
     On the GBA r0 still holds TetherActor_GetPosition's result, a non-NULL
     pointer, so the caller reads "nearby". The rewrite's
     `#ifdef UBFIX return 0;` read "not nearby". The UBFIX now returns
     `(u32)tether`, and the unit still matches (an explicit return does not).
     t77 replays all 732,878 ticks exactly again and matches on the ROM
     (3588, story 82, 5,092 functions).
  Pattern for rewriters: a UBFIX for a function that falls off the end must
  return the value the ROM leaves in r0 on that path (read it from
  `scope.py rom FUNC`), never a guessed 0 or 1. When a rewrite drops locals
  that made the inherited value visible (here `result`, the call's return
  kept "live in r0"), keep the comment naming the inherited value.
  38 files carry UBFIX blocks. Most constant returns are in Init or Create
  functions whose callers ignore the value; the ones whose callers test
  the result deserve the same check.
* 3955 (story 99) blocker, analysed: the stepping box 4D9D at cell (3,3)
  stops the weather and leads on to 3960. An ice boulder (IceBoulderPool,
  variant 1, 20 hp, behavior 0x25) stands on that cell and registers as
  terrain, so the walk is "blocked 129 away" and contact costs life.
  IceBoulder_ApplyContactDamage takes 200 hp from a variant-1 boulder only
  on a contact whose reactionFlags carry 8. On the player's sword those bits
  come from the element callbacks (ActorFlags_GetResponseBits), and 8 is
  element mode 3 in Player_SelectActionVariant. The plain sword and the
  Bomber grenade did nothing in a probe. Next: find which equipment sets
  element 3 on the sword, equip it, and add an "ice boulder on a switch box"
  step. hitAt and push() now accept standing anywhere in the goal cell,
  because a target's body can keep the player off the cell's centre.

