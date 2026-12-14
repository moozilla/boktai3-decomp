# Review rv-read-monsters-a (reviewer A), 2026-12-14

Tags: #review #monsters #readability

Branch `claude/wk-rv-read-monsters-a`, from `origin/claude/wk-read-monsters` (the worker's
fourteen merged families) with current origin/main merged in (one conflict, `docs/INDEX.md`,
regenerated). Families reviewed here: armor, vorn, skeleton, axe, mummy, dog, centipede (in that
order). Reviewer B takes golem, ivy, lun, slime, ghost, octopus, spider.

## Hand-off (keep current)

Done: all seven families, the document test, the Crow/Bee claim, the final checks (below).
Nothing left. Method below; the measuring scripts live in `build/rv/` (not committed; recreate
from the description if the worktree is gone).

## Method

* Emulator: a port-coverage recipe (`tools/portcov/recipes/*.json`, a bank checkpoint plus
  key runs per input poll) converted to a `tools/emu/harness` script (`holdt` per key run,
  `fasttick 8219B24` on `Input_UpdatePadStates`, `rtc`/`lux` from the recipe), with a
  `tickdump` of the monster's members per poll. Registry monsters are read through
  `probemem` on their update; task monsters (Armor) through `task:8:<destroy>+OFF`.
  Offsets come from agbcc itself (a one-line `offsetof` table compiled with the repo's
  agbcc), not from the header comments.
* Linter: `tools/concessions.py --no-compiler` per family on an export of origin/main and on
  this branch, compared per file, kind and line text.
* Census: `tools/readability.py --list --class all src/monsters` on both trees, matched by
  address (names changed).

## Verdicts

| Family | Verdict | One line |
|---|---|---|
| armor | KEEP AND FIX | Layout confirmed by a fight log; 3 behaviors and 3 actions renamed from measurement; the Hits section missed the guard-depletion break |
| vorn | KEEP AND FIX | Run flags and actions confirmed; action 18 is the whole 240-frame side step, not its end; the theft itself not reached in play |
| skeleton | KEEP | Contact attack, cooldown reload, down/revival and the evasive hop measured as named; the linter's -2 is an honest merge of two copies of one predicate |
| axe | KEEP AND FIX | Every attack, control chain and flag measured as documented; the two health thresholds were named backwards (`lowHealthThreshold` is the higher one) |
| mummy | KEEP AND FIX | Leap/throw choice, bomb timers, dodge and follow flags measured as named; one doc wording fix (bomb speed uses the larger axis) |
| dog | KEEP AND FIX | Leap, breath, retreat flags and variants measured as named; the rush timer only runs on the route (doc now says so) |
| centipede | KEEP AND FIX | Segment loss, retreat/pursuit and spread chain measured as named; `attackFlags` 0x4 is "airborne, landing sound pending", not hit recovery (doc and header fixed) |

## Armor

**Structure.** The fight log reads `health` 0xB1C, `guardHealth` 0xB20, `flags` 0xB32, `kind`
0xB38, `behavior`..`actionReady` 0xB3C..0xB41, `circleDelay` 0xB45 and the 0x1120 block
through the task list (not through any function the worker cited), and every one behaves as
named: health falls by the hit's damage, flags bits switch exactly with the named events,
`behaviorCounter` counts frames from 1, the decision block's `step` byte and `attackCooldown`
halfword (0x1122) separate cleanly (180, counting down after each hit). No reader outside
`src/monsters/armor` uses `SceneCombatActor`. One layout; the twelve `Armor_Decide*` units still
use private views (`ArmorSelection`, ...), which the worker listed for the Fable list.

**Measured** (Bronze Armor, `pilot-sealed-prison-bronze-armor`, bank 0004, 4,608 polls):

| Name | Result | Evidence |
|---|---|---|
| `ARMOR_BEHAVIOR_INTRO_HOLD`, `INTRO`, `ARMOR_FLAG_SCRIPTED` | TRUE | flags 0x8001 in INTRO_HOLD for 324 polls, INTRO 233, then SCRIPTED clears and APPROACH starts |
| `ARMOR_BEHAVIOR_APPROACH` + `ARMOR_ACTION_WALK` | TRUE | distance to the player 2,172 -> 379 |
| `ARMOR_BEHAVIOR_FACE_AND_SLAM` / `FACE_AND_SWING` / `FACE_AND_SLAM_FORWARD` | TRUE | actions SLAM (9), turn then SWING (6), SLAM_FORWARD (29) at close range |
| `ARMOR_BEHAVIOR_RESET` / `ARMOR_ACTION_RESET` | RENAME -> `FLINCH` | starts on the poll of every unguarded hit (health drops, `ARMOR_FLAG_RECOIL` set), 23 polls, then the decision resumes; `Armor_ReceiveColliderContact` sets it for an unguarded hit |
| `ARMOR_BEHAVIOR_RESET_FAST` / action | RENAME -> `FLINCH_CRITICAL` | set by the same routine for a critical hit (`costFlags & 8`), guarded or not (read; no critical in the run) |
| `ARMOR_BEHAVIOR_GUARD_SLOW` / `ARMOR_ACTION_GUARD_SLOW` | RENAME -> `GUARD_BLOCK` | eleven times, each on a hit taken with `ARMOR_FLAG_GUARDING` (health -8, guard -16), 10 polls, then GUARD_HOLD; nothing "slow" about it |
| `ARMOR_BEHAVIOR_GUARD`, `GUARD_HOLD`, `ARMOR_FLAG_GUARDING`, `guardHealth` | TRUE | flags 3 while guarding; guard 180 -> 4 by 16 a hit |
| `ARMOR_BEHAVIOR_BREAK_ARMOR`, `ARMOR_ACTION_SHED_ARMOR`, `ARMOR_FLAG_ARMOR_BROKE` | TRUE | at guard -12: flags 0x143 -> 0x140 (ARMORED cleared, 0x100 set); health 240, above the threshold 180 |
| `ARMOR_BEHAVIOR_DEFEAT`, `ARMOR_FLAG_DEFEATED` | TRUE | at health 0, flags 0xC0, 70 polls, then the task is gone |
| `attackCooldown` (0x1122) | TRUE for most kinds, odd for Bronze | Bronze holds its guard (step 1) while it is above 0; set to 180 by each hit |

Document fix: "Hits" said the armor breaks only when health drops below `guardThreshold`; the
measured break was the guard-depletion branch. Rewritten with the measured sequence.

**Linter** (armor dir + header, `--no-compiler`): 103 -> 103, same kinds. Every changed line is a
literal spelled as an enum or a unit renamed (`Armor_UpdateAlignedChargeWithRecovery` ->
`Armor_DecideFlame`, ...); no warning disappeared.

**Census** (by address): hard->clean 38, minor->clean 42, hard->minor 8, minor->hard 1. Read five
that moved to clean: `Armor_DispatchBehaviorUpdate`, `Armor_BehaviorScriptedVisibility`,
`Armor_BeginPartSpinup`, `Armor_DampPartMovement`, `SpinningApproach_UpdateApproach`: all read
as plain code through named members now (they were private views with byte-offset names).
`Armor_BehaviorScriptedVisibility` makes the reported bug visible: it decrements
`behaviorCounter` and the dispatcher increments it after every call (left in Unknowns, not run).

## Vorn

**Structure.** `probemem` on `Vorn_OnRender` (the update the class installs) read the RoomActor
state/phase/behavior (0x2A8), `controlKind` (0x2B5), `health`, `tracking.distance`, `runFlags`
(0x6D4), `stolenSlot`/`stolenItem` (0x67C) and `grabCooldown` (0x6E8) at agbcc's offsets; all
take values consistent with their names (flags bits switch with the named events; the item stays
-1 with no theft). `field6D6`, `vector6E0` and the `unknown*` pads stay unnamed, as the worker
said; the `ChaseFlags40` / `VornResponseFlags` / `VornRetreatFlags` views of the flag words remain
(the worker records them as kept for the match; still counted).

**Measured** (`pilot-white-forest-vorn-dark-fang` cut at the Vorn's appearance in 4043, then 4,000
still frames; `pilot-vorn-3984-fight` for hits):

| Name | Result | Evidence |
|---|---|---|
| `VORN_RUN_UPHILL`, `VORN_ACTION_UPHILL_RUN`/`_TURN` | TRUE (detour), "uphill" unproven | flag 8 with behaviors 19/20 twice, 330-370 frames, x 1,961 -> 2,769; y stayed 256 |
| `VORN_ACTION_SIDE_STEP_END`, `Vorn_UpdateSideStepEnd` | RENAME -> `VORN_ACTION_SIDE_STEP`, `Vorn_WaitForSideStep` | the behavior lasts the whole 242-frame side step (control 0x26) and only then returns to patrol |
| `sideStepDuration` (240) | TRUE | 242 frames |
| "side step 160 units" (doc) | WRONG as stated | position unchanged during the step; the 160-unit destination is set, not travelled |
| `VORN_RUN_EVADING`, `VORN_ACTION_RUN_ROUTE`/`RUN_TURN`, control 0x25 `Vorn_UpdateEvadeWatch` | TRUE | set on the hit's frame, behaviors 15/16 |
| `VORN_RUN_AT_REST` | TRUE | added at the route's end (runFlags 6) |
| theft (`Vorn_BeginGrab`, `stolenItem`, `eatPending`) | not measured | no grab in either run (the player was never tracked while still) |
| `Vorn_LatchForeignPosition` / `Vorn_ClearForeignPosition` | RENAME -> `Vorn_OnOtherVornEvading` / `Vorn_OnOtherVornEvadeEnd` | read: they only set and clear `otherVornEvading` on messages 6 and 7 |

**Linter** 194 -> 194 per file and kind; the 63 changed lines are enum spellings and renamed
predicates (`LinkActive` -> `RetreatArrived`, ...), none removed.

**Census** (by address): hard->clean 9, minor->clean 11, hard->minor 8, minor->hard 1, hard
stays 36. Read five that moved to clean: `Vorn_EatStolenItem`, `Vorn_TickSound`,
`Vorn_ReadFleeDuration`, `Vorn_UpdateGrabSwing`, `Vorn_OnOtherVornEvading`: readable; the
first still clears its flag through a `mask` local and a pointer (`*flags = mask & *flags`),
which the census does not flag but a person would not write.

## Skeleton

**Structure.** `probemem` on `Skeleton_UpdateBehaviorCallbacks` read `category` (0x98),
`actionFlags` (0x6DC) and the three attack cooldowns (0x6F0-0x6F4) at agbcc's offsets; values
match the names (category 5 in 3232; flags bits switch with the named events). One layout.

**Measured** (`skeleton-3232-revival`, `pilot-skeleton-3232-fight`, two plain Skeletons each):

| Name | Result | Evidence |
|---|---|---|
| `SKELETON_BEHAVIOR_CONTACT_ATTACK` (phase 2, 0) | TRUE | entered at distance 57,000-75,000 (squared; `distanceThresholds[0]` is 80,000), 43 frames, control 3 then 62 |
| `contactAttackCooldown` | TRUE | reloaded to 180 when the attack starts, counts down one a frame |
| `SKELETON_ACTION_DOWN`, `SKELETON_CONTROL_DOWNED_WAIT` (0x39) | TRUE | health -14 -> 1, flag 0x10, control 0x39 for 602 frames, then controls 12, 13 (the restore pose) and full health 190: revived |
| `Skeleton_BeginEvasiveHop` (control 0x38) | TRUE | state 3 control 0x38 when the player closed in facing it, between attacks |
| `SKELETON_ACTION_ROUTE_STARTED` (0x2000) | TRUE | set when the patrol route starts |
| `SKELETON_ACTION_PROBE_APPROACH` (0x200), actions 16 then 15 | TRUE (weak names kept) | 16 stands 30 frames (onEntry control), 15 walks the probe route under control 0x3B with the flag set |
| windup, multi-hit, homing burst | not measured | only category 5 Skeletons in these rooms |

**Linter** 187 -> 185: `skeleton_main.c` had two identical inline predicates on `actionFlags &
0x200` (`ContextBlocked`, `IsFlag512Set`); the worker folded them into one
`Skeleton_IsProbeApproaching` used twice. That removes a single-use-predicate, its `mask` local
and a `TestBits(context, 0x200)` literal: better code, nothing hidden.

**Census** (by address): minor->clean 12, hard->clean 2, hard->minor 10, minor->hard 2, hard
stays 37. Read five that moved to clean: `Skeleton_TickActionCooldowns`,
`Skeleton_RestAfterAttack`, `Skeleton_ReadAttackCooldowns`, `Skeleton_InitVariantMotion`,
`SceneActorReaction_IsRangeReady`: clean to a person (named cooldowns and categories). The last
keeps a scene-wide name although it reads `struct Skeleton`; Dog and Ghoul call it too, so its
rename belongs with them.

## Axe

**Structure.** `probemem` on `Axe_OnRender`: `flags` (0xE4C), `attackCooldowns` (0xEB8),
`twinFlags` (0xCAB) at agbcc's offsets behave as named. One layout.

**Measured** (`pilot-axe-3998-fight`, 900 health):

| Name | Result | Evidence |
|---|---|---|
| `AXE_BEHAVIOR` SLAM, `AXE_FLAG_SLAM_ATTACK`, controls 0x31-0x34 | TRUE | flag 0x200 during 0x31/0x32, chain 49 -> 50 -> 51 -> 52 |
| vanish chain, `AXE_FLAG_VANISHING`, `AXE_FLAG_HIDDEN` | TRUE | 0x23 with 4, 0x24 with 0x44 for 62 frames, 0x25 |
| LUNGE, `AXE_FLAG_LUNGE_ATTACK`, `FLASH_RISING`/`FLASH_ACTIVE` | TRUE | 0x800 with 0x80, then 0x100; controls 0x35 -> 0x36 -> 0x33 |
| TWIN, `twinFlags`, controls 0x2A-0x2C | TRUE | at 372 health (half is 450), `twinFlags` 1 |
| `Axe_PickAttack` order | TRUE | LUNGE at 504 (below three quarters, slam cooling down), TWIN at 372 |
| `healthThreshold` / `lowHealthThreshold` | RENAME -> `halfHealth` / `threeQuarterHealth` | `lowHealthThreshold` = health - health/4 is the higher threshold; its header comment said "below healthThreshold" (wrong) |

**Linter** 92 -> 92, same kinds per file; the 36 changed lines are enum spellings and renames.

**Census** (by address): hard->clean 3, minor->clean 16, hard->minor 11, minor->hard 1, hard
stays 23. Read five that moved to clean: `Axe_RemoveTwin`, `Axe_SetTwinPosition`,
`Axe_EndThrowAttack`, `Axe_ReadScriptOptions`, `Axe_UpdateTwinColliders`: clean to a person
(renamed from "auxiliary sprite" to the twin, which is what they touch); `Axe_EndThrowAttack`
keeps a visible `*flags &= mask` steering idiom.

## Mummy

**Structure.** `probemem` on `Mummy_OnInteractionUpdate`: `maxBombSpeed`/`bombFuse` (0x6CC),
`bombCooldown`/`straightRouteCooldown` (0x6D0), `bombDodgeCooldown`/`bombWait` (0x6D4), `flags`
(0x6F2) at agbcc's offsets; script values (180, 32) land where named. One layout.

**Measured** (a Mummy met twice in `pilot-axe-3998-fight`):

| Name | Result | Evidence |
|---|---|---|
| `Mummy_SelectAttack`, leap (behavior 0, control 3) | TRUE | at squared distance 11,764 and 70,772 |
| bomb throw (behavior 1, control 0x26) | TRUE | at 149,000-189,000 |
| `bombWait` = fuse, `bombCooldown` = fuse + 30 | TRUE | 180 and 210 (first frame after: 179, 209) |
| `MUMMY_FLAG_FOLLOWING_AFTER_THROW`, actions 16/17/18 | TRUE | 0x1000 with control 0x27 right after the throw |
| `MUMMY_FLAG_DODGING_BOMB`, `bombDodgeCooldown` | TRUE | 0x400 each time the cooldown is reloaded to 30 |
| `straightRouteCooldown` | not exercised | stayed 0 |

Doc fix: the bomb speed is the larger axis distance over the divisor, not the horizontal
distance (`Mummy_ThrowBombVolley`).

**Linter** 166 -> 166, same kinds per file.

**Census**: minor->clean 7, hard->minor 9, hard stays 24. Read: `Mummy_IsAttackReady`,
`Mummy_SetBehaviorTable`, `Mummy_ResetMotionState`, `Mummy_StepAwayFromBomb` (clean to a person;
the last keeps a visible `mask &= *flags` steering idiom), and `Mummy_ThrowBombVolley` (moved
hard->minor; plain arithmetic with named members).

## Dog

**Structure.** `probemem` on `Dog_OnAuxiliaryUpdate`: `flags` (0x678), `rushTimer` (0x690),
`leapCooldown`/`breathCooldown` (0x698), `paletteOffset` (0x1E6) at agbcc's offsets. One layout.

**Measured** (`white-forest-axe-defeat`: two Hot Dogs, palette 3, two Hounds, palette 0;
`pilot-axe-3998-fight` for a second pass):

| Name | Result | Evidence |
|---|---|---|
| `DOG_BEHAVIOR_LEAP`, controls 0x22-0x24 | TRUE | 23 + 32 + 30 frames; `leapCooldown` reloaded |
| `DOG_BEHAVIOR_BREATH`, `DOG_FLAG_BREATH`, controls 0x25/0x26 | TRUE | flag 2 with the charge (31 frames) and blast; only the palette-3 Dogs |
| `DOG_FLAG_RETREATING`, actions 17/18 (`RETREAT`, `TURN_THEN_RETREAT`) | TRUE | flag 8 on entry |
| `DOG_FLAG_RETREAT_DONE`, action 19 `TURN_TO_TARGET` | TRUE | flag 4 added on arrival (flags 12) |
| `enum DogVariant` HOUND / HOT_DOG | TRUE for 0 and 3 | palette 0 never breathed; palette 3 breathed fire in White Forest |
| `rushTimer`, `DOG_FLAG_RUSH_DUE` | not reached | the timer counts only on the route (control kind <= 1); stayed at 600 in combat; doc corrected |

**Linter** 123 -> 123; one `literal-local` became a `const-local` because the local `z` was
renamed `zero` (`Dog_SelectRunProfile`): the same steering, still counted, under its true name.

**Census**: hard->clean 1, minor->clean 5, hard->minor 2, minor->hard 3, hard 30 (the worker's
33 -> 33 is right: this family moved little). Read: `Dog_IsAttackReady`, `Dog_UpdateLeapLanding`,
`Dog_UpdateRun`, `Dog_PlayWalkAnimation`, `Dog_OnBodyCollision`: readable; the walk and stand
players keep `if (controlEntered != 0) controlEntered = 0;`, visible steering.

## Centipede

**Structure.** `probemem` on `Centipede_OnUpdate`: `attackFlags` (0x8D0), `hitReactionTimer`
(0x8D6), `remainingSegments`/`healthPerSegment` (0x8EA/0x8EB) at agbcc's offsets; the
per-segment layout (0x128 at 0x3D4) gives segment 0 status at 0x4D9. One layout.

**Measured** (`pilot-white-forest-tarot-card`, `bank0029-axe-contact`):

| Name | Result | Evidence |
|---|---|---|
| `Centipede_RecoverFromSegmentLoss`, `hitReactionTimer` 240 | TRUE | each hit: behavior 5, timer 240 |
| `remainingSegments` = health / `healthPerSegment`, never below 2 | TRUE | 4 -> 3 (155/48) -> 2 (115), stays 2 at 75 and 35 |
| behaviors 7 `UpdateRetreat`, 8 `UpdatePursuit`, 6 `UpdateSpreadWander` | TRUE | 7 then 8 after each hit; 6 before every spread |
| controls 38 `SpreadWindup` (0x2), 39 `SpreadRelease`, 35/36/37 | TRUE | 38 for 30 frames with 0x2; 35 -> 36 -> 37 in phase 2 |
| `attackFlags` 0x4 "hit recovery" | WRONG -> airborne | set at the lunge launch with no hit (`hitReactionTimer` 0) and on knockback; cleared on landing by `Centipede_ScatterSegmentOffsets` with sound 0x3D4 |

**Linter** 119 -> 119, same kinds per file; the 28 changed lines spell segment statuses with
`enum TentacleSegmentStatus` names.

**Census**: hard->clean 3, minor->clean 3, hard->minor 5, minor->hard 2, clean->minor 1. Read:
`Centipede_InitSegmentUpdateState`, `Centipede_ShiftSegmentTrail`, `Centipede_AdvanceMotionPhase`,
`Centipede_UpdateRecoveryPace`, `CentipedeBody_GetDirectionFrame`: readable; `ShiftSegmentTrail`
keeps a `char mask` helper parameter, a small visible oddity.

## Crow and Bee claim

The worker said Crow and Bee each gained two hard functions "from renames in other families".
TRUE. `crow.c` and `bee.c` are unchanged against origin/main. The census moves are
Crow_UpdateDefeat, Crow_ApproachPlayer, Bee_UpdateDefeat and Bee_FollowWanderRoute (minor -> hard),
plus Crow_DisableAttackCollision, Bee_UpdateMovementStop, Bee_DisableMovement and
Bee_BeginMoveToPosition (clean -> minor). Each new finding is a `magic-number`: a literal
`0`/`1`/`~4` where other files now spell `SCENE_ACTOR_STATE_ACTIVE`/`WITHDRAWN` or
`CONTACT_COLLIDER_DISABLED` in the same role. `SCENE_ACTOR_STATE_WITHDRAWN` went from 0 users
in src on main to 5; `CONTACT_COLLIDER_DISABLED` from 29 files to 44. The constants already
existed. Crow and Bee did not get worse; the census now sees names they could adopt. This is
work for whoever takes those families, not a regression.

## Document test

Excerpt: the shared opening (through "## Families", fixed-monster template included) plus my
seven sections. Before = the doc at 91f60e1069; after = this branch. Eight questions, answered
by a fresh haiku subagent each time, from the excerpt only.

| # | Question | Verified answer | Before | After |
|---|---|---|---|---|
| 1 | Armor base and allocation | `SceneCombatActor`, `Task_Create(8, 0x1134)` | right | right |
| 2 | guarded non-critical hit | GUARD_BLOCK, comes off `guardHealth`; breaks when it reaches 0 | "not stated" (wrong) | right |
| 3 | Vorn action 18 | waits for the 240-frame side step, then patrol | "ends the side step" (wrong) | right |
| 4 | Axe at 900 health: lunge / twin | 675 / 450 | right | right |
| 5 | Mummy bomb speed | max(abs dx, abs dz) / height divisor, clamped 10..maxBombSpeed | "horizontal distance" (wrong) | right |
| 6 | bombCooldown at fuse 180 | 210 | right | right |
| 7 | Dog rush timer while fighting | no; only on the route | "keeps counting" (wrong) | right |
| 8 | Centipede `attackFlags` 0x4 | airborne, cleared on landing | "hit recovery" (wrong) | right |

Score: 3/8 before, 8/8 after.

## Final checks

Every touched unit matches (`tools/check.py`: 15 armor units, axe.c, vorn_think.c and
vorn_common.c, all 73 centipede units after the header comment). `nice -n 10 make -j4` ends
`build/boktai3.gba: OK`. `python3 tools/test_all.py` passes.
