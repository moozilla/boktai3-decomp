# Review rv-read-monsters-b (reviewer B), 2026-12-14

Tags: #review #monsters #readability

Branch `claude/wk-rv-read-monsters-b`, from `origin/claude/wk-rv-read-monsters-a` (reviewer A's
finished branch, which holds the worker's fourteen families and origin/main as of 01:20), with
current origin/main merged again (already up to date). Families reviewed here: golem, ivy, lun,
slime, ghost, octopus, spider (in that order); also the `FixedMonsterBase` proposal and the Sword
code in `src/monsters/ivy/`. Reviewer A's note: `notes/review/rv-read-monsters-a_2026-12-14.md`.

## Hand-off (keep current)

Done: all seven families, the Sword placement, FixedMonsterBase, the document test (1/8 -> 8/8), the final checks.
`conv.py` (recipe -> harness script with `probemem` lines), `ana.py` (per-actor rows where a
watched column changes), `lint.sh` + `lintcmp.py` (linter per family, origin/main export in
`build/rv/main` vs this tree), `cencmp.py` (census by address).

## Method

* Emulator: a port-coverage recipe converted to a `tools/emu/harness` script (`holdt` per key
  run counted on `Input_UpdatePadStates` 08219B24, `rtc`/`lux` from the recipe), cut where the
  monster is on screen and extended with polls of no input so the monster acts on its own.
  `probemem` on the family's update (r0 = the actor) reads up to eight members per frame;
  offsets from `tools/struct_views.py` (agbcc's layout), not from header comments.
* Linter: `tools/concessions.py --no-compiler` per family on an export of origin/main and on
  this branch, compared per file and kind.
* Census: `tools/readability.py --list --class all src/monsters` on both trees, matched by
  address.

## Verdicts

| Family | Verdict | One line |
|---|---|---|
| golem | KEEP AND FIX | Roll, turn, slide, recenter, dash windup and dash measured as named; the doc had the roll's exits wrong (a reached cell leads to behavior 7, not 2) |
| ivy | KEEP AND FIX | Grab, hold, squeeze interval and escape presses measured as named; an escape goes to action COOL_DOWN, which the code spelled `IVY_BEHAVIOR_RELEASE` (wrong enum, same value) |
| lun | KEEP | Alert, chase, latch, drain steps, shake-off, throw and recovery measured as named; doc gained a measured run and the update-rate caveat |
| slime | KEEP AND FIX | Wait loop, split, charge and leap measured as named; the color enum was wrong (red is 4; the special color 3 is gray, not green): renamed |
| ghost | KEEP AND FIX | Fade-in, route flight, pursuit, circle, swoop, drain and recoil measured as named; the doc had the pursuit order wrong (first CIRCLE, then SWOOP) and missed the energy-0 end of the drain |
| octopus | KEEP AND FIX | Watch, shot, emerge, hold 180, throw, slam 120, sink measured as named; behavior 0 (GRAB) never runs, as the Ivy's; doc order of the shot and the 30-update grab wait fixed |
| spider | KEEP AND FIX | Walk, idle, pause, delayed restore and retreat measured as named; IDLE row incomplete; inline `Spider_BeginRecovery` renamed `Spider_BeginPause` |

## Golem

**Structure.** `probemem` on `Golem_OnUpdate` read `stamina`/`speed` (0x680), `dashMeter`
(0x688), `golemFlags` (0x628), `facingQuadrant`..`settleFrames` (0x68C) and `dashHitId` (0x634)
at agbcc's offsets, through the update (not a function the worker cited); every one behaves as
named. The deleted `GolemChargeContext` view is not missed: `stamina` at 0x680 is s16 and goes to
-10 in play (0xFFF6), so the signed type is right. One layout.

**Measured** (`pilot-ancient-tree-ivy-grab` cut at poll 4050 + 4,000 idle polls, two variant-0
Golems):

| Name | Result | Evidence |
|---|---|---|
| `GOLEM_BEHAVIOR_BEGIN_ROLL` / `ROLL`, `stamina` 120 | TRUE | 0x25 then 0x22 windup, then behavior 1 under 0x23 with stamina 0x78; speed +10 a frame |
| `GOLEM_BEHAVIOR_DASH_OR_ROLL`, `Golem_TurnAway` | TRUE | entered after a turn, control 0x26, stamina 120 -> 110; `stopPhase` 0 -> 1 -> 2, `settleFrames` to 15 |
| `GOLEM_BEHAVIOR_DASH_OR_RECENTER` | TRUE | entered at each cell reached, control 0x2B (speed -0x10 a frame, then 12 frames), stamina -30 and -30 again |
| `GOLEM_BEHAVIOR_WINDUP_THEN_ROLL` | TRUE | from 7 near the cell center, windup 0x22, then roll |
| `GOLEM_BEHAVIOR_DASH_WINDUP` (120 frames), `DASH` (0x200) | TRUE | meter 400 at stamina -10: behavior 4 for 121 frames, then 5 under 0x29 at speed 0x200 |
| `dashMeter`, `dashHitId`, `Golem_AddDashImpact` | TRUE | meter filled per cell by distance (0 -> 263 -> 326 -> 400); the dash hit the player after 17 frames: meter +200, `dashHitId` set, behavior 3 (0x27) |
| `GOLEM_FLAG_HIT` | TRUE | set by each hit; the next roll windup cleared it and lasted 3 frames instead of 69 |
| `stopPhase`, `settleFrames`, `rollHeading` | TRUE | as above; `rollHeading` takes only multiples of 0x40 |
| `Golem_Recover` (inline) | RENAME -> `Golem_BeginSlideStop` | it starts the slide to a stop at a reached cell (30 stamina) and hands over to behavior 7; nothing recovers |

Doc fixes: the behavior table said behavior 1 leaves "to 2 at each cell; 3 when stamina is 0";
measured, a reached cell leads to 7 (slide), a turn to 2, and an empty stamina mid-roll to
state 3 directly. Rows 2 and 7 now name the control they are entered under; a measured run is
quoted; the stamina numbers row names `Golem_TurnAway` / `Golem_BeginSlideStop`. The stale
"charge pursuit (tentative)" comment over `Golem_Roll` is replaced.

**Linter** (golem dir + headers, `--no-compiler`): 128 -> 128, same count per file and kind.

**Census** (by address): hard 25 -> 20, minor 20 -> 19; hard->clean 2, minor->clean 4,
hard->minor 3. Read the six that moved to clean: `Golem_SetReachableDestination`,
`Golem_HoldWindupPose` (clean to a person); `Golem_TrackTargetDestination` and
`Golem_TickFacingQuadrant` (readable; each parks its constants in a reused `mask` local, visible
steering the census does not flag); `Golem_ClearDestinationFlag` (readable, but tests state,
phase and behavior at once through `*(const u32 *)&actor->base.state & 0x00FFFFFF`, a type pun
the census does not see); `Golem_AlignRollTarget` (moved from hard because the placeholder view
types are gone, but still steered: a `u8 *heading` pointer, `*route` and `group->route` for the
same pointer, an `out` alias of `delta` with u16 casts; the worker listed it for the Fable list).

## Ivy

**Structure.** `probemem` on `Ivy_Update` read `captureFlags` (0x62C), `targetMissFrames` /
the `P` halfword (0x634), `startPresses`/`escapePresses`/`interval` (0x63C) at agbcc's offsets;
values match the script (`P` = 300, 10, 6) and the names. The folded `IvyDrawable` view is
`SceneActorAnimationSequenceDrawable.sprite.priority` (2 while up, 1 while holding: read in
`Ivy_UpdateHold`). One layout for the Ivy.

**Measured** (`pilot-ancient-tree-ivy-grab`, three Ivies, one grab):

| Name | Result | Evidence |
|---|---|---|
| `IVY_ACTION_WAIT_FOR_TARGET`, 30 frames, `IVY_CONTROL_GRAB` (3) | TRUE | player adjacent: state 3 under control 3 after the wait |
| `IVY_BEHAVIOR_HOLD`, `IVY_CONTROL_HOLD` (0x25), `IVY_CAPTURE_HOLDS_PLAYER` | TRUE | the grab landed 37 frames later: phase 2 behavior 1, `captureFlags` 2 |
| `startPresses`, `escapePresses`, `Ivy_PressesSinceGrab` | TRUE | start 18; the recipe's mashing freed the player at 7 presses past it (`escapePresses` 6) |
| `interval` | TRUE | the player lost 3 life every 10 frames while held (interval 10) |
| escape path `SetBehavior(actor, IVY_BEHAVIOR_RELEASE)` | WRONG ENUM -> `IVY_ACTION_COOL_DOWN` | `SceneActorChase_SetBehavior` selects phase 0: measured phase 0 action 2 (cool down) under 0x22, 32 frames, then action 0; the RELEASE behavior (phase 2) never ran |
| `IVY_ACTION_COOL_DOWN` (30 frames) | TRUE | as above |
| `unusedHoldValue` | RENAME -> `unusedTargetMissLimit` | 300 here; nothing reads it; the Octopus's identical code reads the same `P` slot as `targetMissLimit` and gives up after that many empty frames. Nothing to do with the hold |

Fixed: the two `SetBehavior(actor, IVY_BEHAVIOR_RELEASE)` calls (`Ivy_RetractAfterGrab`,
`Ivy_UpdateHold`) now say `IVY_ACTION_COOL_DOWN`, and the three literal `SetBehavior(actor, 0/1/3)`
calls say `IVY_ACTION_WAIT_FOR_TARGET` / `RISE` / `WITHER` (the action table they index);
`enum IvyAction` says it is what `SetBehavior` takes. Doc: the hold's exits, behavior 0 (no
setter in the tree: a landed grab installs HOLD itself), a measured paragraph, the `P` row.
`ivy.c` matches. The rise, the 180-frame hold limit, the drain of a held monster and the
defeat/revival were not reached.

**Linter** (ivy dir + headers): 65 -> 65, same count per file and kind (also after my fixes).

**Census** (Ivy proper, below 080F1C08): hard 13 -> 8, minor 14 -> 18; hard->clean 1
(`Ivy_InitializeContactColliders`: clean, sizes through the packed-position union), hard->minor
4 (`Ivy_UpdateActiveState`, `Ivy_Sink`, `Ivy_RetractAfterGrab`, `Ivy_BeginRelease`: readable;
what is left is the drawable view cast and a parked mask in `ClearHeld`). Only one function
moved to clean, so I read the four hard->minor ones too. The Sword part of the directory did
not move.

## The Sword code in `src/monsters/ivy/`

It belongs in `src/monsters/sword/`, in front of `ActorPhase_OrbitParent.c` (080F4B94). The
Sword's code is one contiguous run from 080F1C08 to `Sword_Create` (080F752C): the tail of `ivy.c` from
`Ivy_InitColorTransition` (080F1C08, right after `Ivy_Create` 080F1BD4) to 080F26B0, then
`ColorPulse_*.c`, `Ivy_UpdatePositionTransition.c`, `Ivy_WaitForSecondaryActionCompletion.c`,
`PhaseObject_*.c` (080F2700-080F3230), `child_group.c` (080F33BC-080F40C8) and `ivy_child.c`
(080F421C-080F4B54), then what already sits in `src/monsters/sword/`. `struct PhaseObject`
(`include/monsters/ivy/phase_object.h`) is a second view of `struct SwordTask`
(`include/monsters/sword/sword_task.h`): `struct_views.py` gives both 0xDA4 bytes and every
member at the same offset; they differ only in names and in signedness at 0x64/0x68/0x9C. The
move is: split `ivy.c` at 080F1C08 (the Ivy unit keeps 080ED328-080F1C07), move the rest into
`src/monsters/sword/`, fold `PhaseObject` into `SwordTask` (taking the better names from each),
retire `phase_object.h` / `ivy_phase.h`, and rename the misprefixed functions (`Ivy_*` past
080F1C08, `PhaseObject_*`, `ColorPulse_*`, `ChildGroup_*`, `IvyChild_*`) to `Sword_*`. It is a
layout and naming change with no ROM effect; the worker left it for the Sword owner and so do I
(the Sword family is not in either review's slice).

## Lun

**Structure.** `probemem` on `Lun_OnUpdate` read `flags` (0x3D4), `drainPeriod` /
`shakeOffTurns` / `effectBuildup` (0x3D8), `sway` / `shakeCount` / `shakeCounterStart` (0x3E4)
and `chaseDuration` / `chaseTimer` (0x440, 0x444) at agbcc's offsets; script values land where
named (`P` = 10, 10; `l` = 600 in `chaseDuration`, which confirms the worker's open question
that `Lun_Init` takes the `l` keyword's first value as the chase length). One layout.

**Measured** (`bank0029-axe-contact`, four Luns in White Forest). The room runs at 30 Hz, so
counts below are the Lun's own updates.

| Name | Result | Evidence |
|---|---|---|
| `LUN_ALERT_FOUND`, `LUN_CONTROL_ALERT`, `chaseTimer = chaseDuration` | TRUE | control 0x10 then 0x0A for 61 updates; `chaseTimer` 600 counting down one per update |
| `LUN_ACTION_TURN`, `LUN_BEHAVIOR_CHASE`, `Lun_StartOrRenewChase` | TRUE | after the alert, phase 0 action 1, then phase 2 behavior 1; `chaseTimer` back to 600 at each sighting |
| `LUN_BEHAVIOR_LATCHED`, `LUN_CONTROL_LATCHED` (0x23), `LUN_FLAG_LATCHED` | TRUE | flag 2 for the whole latch |
| `drainPeriod`, `effectBuildup` | TRUE | +3 (attack record 0's power) every 10 updates, eight steps |
| `shakeCount`, `shakeCounterStart`, `shakeOffTurns` | TRUE | the count followed the player's turns (0, 1, 4, 9, 11); at 11 > 10 the Lun let go |
| `LUN_ACTION_THROWN` (control 0x24), `LUN_ACTION_RECOVER`, `LUN_FLAG_GROUNDED` | TRUE | 29 updates in the air, then flag 1 and 61 updates on the ground, then WAIT |

Doc: a paragraph saying the timers count updates (30 Hz in these rooms) and a measured
paragraph; "Not checked in an emulator" in Unknowns narrowed to what was not reached (a
Klorofolun's drain, the effect at 100, hits, defeat, the hover bits). No name changed.

**Linter**: 62 -> 62, same count per file and kind.

**Census**: hard 19 -> 10, minor 12 -> 17; hard->clean 2, minor->clean 2, hard->minor 7. Read
the four that moved to clean: `Lun_UpdateLatched` (clean to a person, with a comment that
states the mechanic; keeps a visible `u32 mask = 0x20; mask |= ...` idiom), `Lun_GetFacingFrame`,
`Lun_Create` (clean), `Lun_UpdateChaseTimer` (readable; a hand-copied terrain-height switch and
a `{ u32 mask = 15; ... }` block remain, visible).

## Ghost

**Structure.** `probemem` on `Ghost_OnActorUpdate` read `flags` (0x558), `drainInterval` /
`drainDuration` / `drainCounter` (0x560), `particleStyle` / `drainElapsed` / `drainStart`
(0x5BC), `curveIndex` / `visibilityTimer` (0x5B0) and `giveUpTimer` (0x624) at agbcc's offsets;
script values land where named (`P` = 3, 10, `l` = 300). One layout.

**Measured** (`bank0029-axe-contact`, two Ghosts; the run cut at poll 12,700 and continued with
a turn every 153 frames):

| Name | Result | Evidence |
|---|---|---|
| `GHOST_FLAG_APPEARING`, `visibilityTimer` | TRUE | flag 0x20 at creation, the timer to 31, then the flag clears |
| `GHOST_ACTION_FLY`, `TURN` | TRUE | route flight between points |
| `GHOST_FLAG_PURSUING`, `giveUpTimer` = `giveUpDelay` | TRUE | set on the player's first move; 300 |
| `GHOST_BEHAVIOR_CIRCLE` | TRUE | entered first on pursuit (the doc said SWOOP) and after each swoop |
| `GHOST_ACTION_SWOOP` | TRUE | at each later move of the player while pursuing |
| `GHOST_BEHAVIOR_DRAIN`, `GHOST_CONTROL_DRAIN`, `GHOST_FLAG_SLOWING_PLAYER` | TRUE | a swoop that touched the player: phase 2 behavior 0 under 0x23, flags 0x90 |
| `drainElapsed`, `drainStart` (facing changes since the grab) | TRUE | +1 at each of my turns, 153 frames apart; the "struggle" reading of `facingChangeEffects` holds |
| drain end (doc: after `drainDuration` steps) | INCOMPLETE | it ended at the player's energy reaching 0 (4 of 10 turns): `Ghost_DrainPlayer` also ends on energy 0 |
| `GHOST_ACTION_RECOIL`, `GHOST_CONTROL_RECOIL` | TRUE | action 3 under 0x24, slowdown flag cleared, then TURN/FLY |

Fixed: the doc's flow (first sighting -> CIRCLE, later moves -> SWOOP, swoop -> CIRCLE; the drain
also ends at energy 0; give-up counted from the last swoop) and a measured paragraph; the
literal `1` in `Ghost_ReactToPlayerMovement` is `GHOST_BEHAVIOR_CIRCLE`, and its "confidence=low"
comment now states the measured rule; the `drainInterval` and `GHOST_FLAG_PURSUING` comments in
`ghost.h`. `ghost.c` matches. Not reached: hits and CHASE, giving up, sunlight, the scripted
table, the variant-1 status timer.

**Linter**: 113 -> 113, same count per file and kind.

**Census**: hard 18 -> 15, minor 21 -> 19; hard->clean 1, minor->clean 4, hard->minor 2. Read
the five that moved to clean: `Ghost_GetDirectionalFrame`, `Ghost_SetAfterimagePaletteWord`,
`Ghost_TickAttachmentTimer`, `Ghost_Create` (clean to a person); `Ghost_TickGiveUpPursuit`
(readable, but clears the timer with `state->giveUpTimer = ready;`, the tested flag's value 0
standing in for a literal: steering the census does not see).

## Octopus

**Structure.** `struct_views` gives `captureFlags` 0x62C, `targetMissFrames` / `targetMissLimit`
0x634 / 0x636, `startPresses` / `escapePresses` / `interval` 0x638-0x63A; the emulator read
`P` = 180, 8, 10 into limit, interval and escapePresses at those offsets, and `startPresses`
took the player's counter at each hold. One layout.

**Measured** (`octopus-4855-capture-throw`, `octopus-grab-release`, +1500 polls; three Octopuses):

| Name | Result | Evidence |
|---|---|---|
| `OCTOPUS_ACTION_WAIT_HIDDEN` -> `OCTOPUS_BEHAVIOR_WATCH` after 60, back after 300 | TRUE | 62 / 302 updates |
| `OCTOPUS_CONTROL_SHOOT` then `OCTOPUS_ACTION_EMERGE_THEN_GRAB` | TRUE | state 3 under 0x2D for 61, then action 4 under 0x29 |
| `OCTOPUS_ACTION_WAIT_ADJACENT` | TRUE | someone adjacent while hidden: action 2 under 0x29 |
| `OCTOPUS_BEHAVIOR_GRAB` (`Octopus_WaitForHold`) | NEVER RUNS | the grab is state 3 under control 3; contact selects HOLD directly (as the Ivy's GRAB) |
| `OCTOPUS_BEHAVIOR_HOLD`, `OCTOPUS_CONTROL_HOLD`, 180 | TRUE | 183 updates |
| `OCTOPUS_BEHAVIOR_THROW` / `FINISHING`, `SLAM` 120 | TRUE | behavior 2 under 0x26, behavior 4 under 0x28 for 121 |
| `OCTOPUS_ACTION_SINK` (rest 30), action 4 "up 180" | TRUE | 30; 181 |
| hold release | TRUE (branch) | one hold ended at 153 updates in SINK |
| `captureFlags` "only cleared" | TRUE | 0 throughout |

Fixed: the doc's "In the game" (the 30-update wait before the grab, the shot leading to
emerge-and-grab, the grab in state 3, escape by facing changes, 180 updates), behavior 0's
table row, a measured paragraph; the `OCTOPUS_BEHAVIOR_GRAB` and `startPresses` comments in
`octopus.h`. `octopus.c` matches.

**Linter**: 49 -> 47. literal-local 11 -> 8: the defeat's two hand-written drawable-flag blocks
(`u32 bit = 1`, `mask = ~2` twice) became the shared inline `ActorStatus_SetDrawableFlags(actor, 1)`
/ `ActorStatus_ClearDrawableFlags(actor, 2)` from `include/scene/actor/scene_actor_drawable_flags.h`
(on main before this work, used by five scene units), and `u32 bit = 0x800` was respelled
`u32 hidden = ROOM_ACTOR_PLACEMENT_HIDDEN` (still counted). literal-param 24 -> 25: the new
`SetDrawableFlags(actor, 1)` call is counted; the rest are respellings (0x800 named, `arg0` ->
`actor`). Nothing hidden.

**Census**: hard 17 -> 15, minor 13 -> 14, clean 16 -> 17 (hard->minor 2, minor->clean 2,
clean->minor 1: `Octopus_Submerge` now has two view casts). Read the two that moved to clean:
`Octopus_DisableAttackCollider`, `Octopus_GetHeldPose`; both clean to a person. (Only two moved.)

## Spider

**Structure.** `struct_views`: `wanderTimer` 0x628, `pauseFrames` 0x62A, `flags` 0x62C,
`coffinTimer` 0x62E. The emulator read `wanderTimer` counting down from 120, `pauseFrames`
60 + random (76-176) at each pause, `coffinTimer` 300, `flags` 0. One layout.

**Measured** (`bank0002-skeleton-encounter` +600 polls; two variant-0 Spiders, 9,490 updates):

| Name | Result | Evidence |
|---|---|---|
| `SPIDER_BEHAVIOR_NAVIGATE_TURN` / `NAVIGATE`, wander cooldown 120 | TRUE | 6 -> 7, `wanderTimer` 120 down |
| `SPIDER_BEHAVIOR_IDLE` (doc: "near the coffin pick a waypoint and pause") | INCOMPLETE | after 60 updates it pauses or walks whether or not a coffin is involved |
| `SPIDER_BEHAVIOR_PAUSE`, `SPIDER_CONTROL_PAUSE`, `pauseFrames` | TRUE | 15 under 0x22 for `pauseFrames` updates |
| `SPIDER_CONTROL_DELAYED_RESTORE` 60, then walk / stand | TRUE | state 3 under 0x0E for 61, then 7 (sprite placed) or 5 |
| `SPIDER_BEHAVIOR_RETREAT` / `RETREAT_TURN`, `SPIDER_CONTROL_RETREAT_GATE` | TRUE | 12 under 0x1A alternating with 13 for 300 updates, then 7 |
| inline `Spider_BeginRecovery` | WRONG | it starts the pause; renamed `Spider_BeginPause` (and `Spider_ResumeAlternate` -> `Spider_WalkOn`; both static inline, not in `functions.csv`) |

Fixed: the IDLE row, a measured paragraph, the "confidence=low" comment over
`Spider_UpdateIdleWander`, the two inline names (doc numbers table follows). `spider.c`
matches. Not reached: shots, hits, defeat, the drop, coffin, slowdown, pursuit.

**Linter**: 55 -> 55.

**Census**: hard 14 -> 11, clean 15 -> 18 (hard->clean 1, minor->clean 2, hard->minor 2). Read
the three that moved to clean: `Spider_OnBodyContact`, `Spider_Create` (clean);
`Spider_InitColliders` sets the collider offsets through a union word (`offset.words[0] =
0x800000`), a type pun the census does not see.

## The `FixedMonsterBase` proposal (notes/read-monsters_2026-12-13.md)

Checked with `tools/struct_views.py` (agbcc's layout) on all seven "exact" classes. **Every offset
holds**: task 0x00, age 0x18, initialPosition 0x1C, sprite 0x24, graphics 0x50, collider 0x6C,
body 0xC0, update 0x108, sequence 0x10C, class members from 0x11C. The types do not agree yet,
so a shared header would first need them unified:

| Offset | AxeArmor | DragonPuppy | PoisonHand | Statue | PinkSpineState | GarmrStatue | OrangeSpineActor |
|---|---|---|---|---|---|---|---|
| 0x18 | `s32 timer` | `u32 ticks` | `s32 age` | `s32 timer` | `u32 age` | `u32 age` | `u32 age` |
| 0x1C | `ContactPosition` | `ContactPosition` | `SceneVec` | `ContactPosition` | `ContactPosition` | `SceneVec` | `SceneVec` |
| 0x24 | `DisplaySequenceSprite` | `ContactSwarmSprite` | `ContactSwarmSprite` | `ContactSwarmSprite` | `ContactSwarmSprite` | union | union |
| 0x50 | `ContactSwarmGraphics` | same | same | same | same | `u8 [0x1C]` | `u8 [0x1C]` |
| 0xC0 | `SceneActorBody body` | `u8 terrainBody[0x48]` | same | same | `u8 body[0x48]` | `u8 terrainBody[0x48]` | `u8 unknownC0[0x48]` (passed to `SceneBody_Init`: it is the body) |
| 0x108 | `s32 (*)(struct AxeArmor *)` | `void *` | `void *` | `void *` | `void *` | `void (*)(void)` | `void *` |

Variants confirmed: Ooze and PollenFlower start `initialPosition` at 0x18 (no age); VulcanCannon
has the body at 0x1C; `FanCannon` has `age` at 0; `ScreamerState` has three colliders
(0x6C, 0xC0, 0x114) and its body at 0x168; `MuspellHead` two colliders (0x6C, 0xC0). Verdict:
the proposal's offsets are right; doing it means typing the body (`struct SceneActorBody` in
six classes), the sprite and graphics members, and choosing one name and signedness for 0x18.
Not done here (outside my families).

## Slime

**Structure.** `probemem` on `Slime_Update` read `launchCharge` / `launchThreshold` (0x3D4 /
0x3D6), `previousGround` / `halfHealth` (0x3D8 / 0x3DA), `waitTimer` / `flags` (0x408 / 0x40A) and
`paletteOffset` (0x1E6) at agbcc's offsets; `halfHealth` 66 for health 133, threshold 600. One
layout.

**Measured** (`pilot-pirate-island-coffin`, save 0047; also cut at poll 1300 with health poked):

| Name | Result | Evidence |
|---|---|---|
| wait loop 0x26 -> 0x22 -> 0x23 -> 0x24, hold 64-127, WAIT request 0x100 | TRUE | healthy Slimes near the player |
| split (+80 charge, piece with `SPLIT` / `LANDING_SOUND` in WANDER) | TRUE | 133 -> 5, piece health 5, flags 0x18 |
| `launchCharge` +1 per in-reach update while weakened, CHASE request 0x80 | TRUE | 0 -> 599 |
| leap: 0x2A (30) -> 0x2B -> 0x2C -> WANDER | TRUE | state 3; 31, 40, 27 updates |
| `enum SlimeColor` (0 red, 1 blue, 2 purple, 3 green) | WRONG | the red Slime on screen has color 4; the palette banks 0xCC + color read from RAM are 0 yellow, 1 green, 2 purple, 3 gray, 4 red, 5 blue; the Monster Book (`Bestiary_GetEntryForActor`, text 9838 + entry) gives 1 GREEN, 2 PURPLE, 4 RED, 5 BLUE |

Fixed: `enum SlimeColor` rewritten (six colors); the special color 3 is gray, so
`SLIME_COLOR_GREEN` (3) -> `SLIME_COLOR_GRAY`, `Slime_RollGreenHitFlags` -> `Slime_RollGrayHitFlags`
(`symbols/functions.csv`, two portcov test lists), `SLIME_GREEN_HIT_FLAGS_*` ->
`SLIME_GRAY_HIT_FLAGS_*`; the doc's `C` row, "Gray Slime", the hits paragraph and a measured
paragraph. `slime.c` matches. The t77 run, the only recipe that reached the gray Slime's code,
did not reach it again under the harness (a long erased-save recipe); the color came from the
palette instead. Not reached: crush, the gray Slime's hit flags, the idle loop 0x29.

**Linter**: 77 -> 77.

**Census**: hard 18 -> 13, minor 18 -> 19, clean 12 -> 16. Read the five that moved to clean:
`Slime_InitColliders`, `Slime_RollGrayHitFlags`, `Slime_OnUpdate`, `Slime_Create` (clean);
`Slime_TakeCrushHit` (readable; it stores health into `reactionSoundVariant`, which is what the
ROM does, not steering).

## Document test

Excerpt: the shared opening (through "## Families", fixed-monster template included) plus my
seven sections (`build/rv/excerpt.py`, not committed). Before = the doc at 91f60e1069 (as
reviewer A); after = this branch. Eight questions, answered by a fresh haiku subagent each time
from the excerpt only.

| # | Question | Verified answer | Before | After |
|---|---|---|---|---|
| 1 | Golem reaches its cell: next behavior, control, stamina | behavior 7 under 0x2B, 30 + 30 | "behavior 2", cost not stated (wrong) | right |
| 2 | Ivy after a player breaks free | action COOL_DOWN (30 frames in the code; 32 updates measured), then WAIT | "RELEASE behavior" (wrong) | right |
| 3 | Lun `drainPeriod` 10 in White Forest | 1/3 s: timers count updates, 30 Hz there | "0.17 s at 60 fps" (wrong) | right |
| 4 | Slime leap controls | 0x2A, 0x2B, 0x2C, then WANDER | right | right |
| 5 | red Slime's `paletteOffset` | 4 | "0" (wrong) | right |
| 6 | Ghost's first sighting; other drain end | phase 2 CIRCLE; the player's energy reaching 0 | "SWOOP"; "a hit" (wrong) | right |
| 7 | Octopus grab's state; behavior 0 used? | state 3 CONTROL_ONLY; never | not stated (wrong) | right |
| 8 | variant-0 Spider idle 60 frames, no coffin | random home waypoint; pause 3 in 4, else walk | "only near the coffin" (wrong) | right (a side remark misread the sprite-placement rule) |

Score: 1/8 before, 8/8 after.

## Final checks

Every touched unit matches (`tools/check.py`: golem_main_2.c, ivy.c, ghost.c, octopus.c,
spider.c, slime.c; 0 differing bytes). `nice -n 10 make -j4` ends `build/boktai3.gba: OK`.
`python3 tools/test_all.py` passes (an earlier run failed one portcov test only because this
worktree's `build/asm` predated the branch's Dog rename; `make` regenerated it).
