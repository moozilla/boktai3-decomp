# Review rv-read-monsters-b (reviewer B), 2026-12-14

Tags: #review #monsters #readability

Branch `claude/wk-rv-read-monsters-b`, from `origin/claude/wk-rv-read-monsters-a` (reviewer A's
finished branch, which holds the worker's fourteen families and origin/main as of 01:20), with
current origin/main merged again (already up to date). Families reviewed here: golem, ivy, lun,
slime, ghost, octopus, spider (in that order); also the `FixedMonsterBase` proposal and the Sword
code in `src/monsters/ivy/`. Reviewer A's note: `notes/review/rv-read-monsters-a_2026-12-14.md`.

## Hand-off (keep current)

Done: golem, ivy (+ the Sword placement), lun. Next: slime. Method below; the scripts live in `build/rv/` (not committed):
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
