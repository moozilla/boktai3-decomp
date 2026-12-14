# Review: Ratatosk and Hresvelgr boss lane (rv-boss-ratatosk-hresvelgr), 2026-12-13

Reviewed `claude/wk-boss-ratatosk-hresvelgr` (worker note
`notes/boss-ratatosk-hresvelgr_2026-12-13.md`). The fixes are on
`claude/wk-rv-boss-ratatosk-hresvelgr`. Measurements come from the ROM in the headless
harness. The struct was dumped every tick over these recipes in
`tools/portcov/recipes/`: `pilot-ratatosk-full-battle`, `pilot-hresvelgr-full-battle`, a
Dark Fang fight, the Ratatosk defeat, the Trinity cutscene and bank save 0064
(7,000 ticks). The solar lux changes were replayed at the recipe's frames.

## Verdicts

| Item | Verdict | Notes |
|---|---|---|
| `struct Ratatosk` (`include/bosses/ratatosk/ratatosk.h`) | KEEP AND FIX | The offsets are right. `savedPhase/savedTime/savedState` held counter, frame and attack, so they are now `savedCounter/savedFrame/savedAttack`. `parameterED2` is now `experienceReward`. |
| Ratatosk labels `lowHealth`, `healthRatio` 0xE1, `contactHundredths` 0xE2 | KEEP | `lowHealth` flipped 0 to 1 when the ratio went 65 to 61 (1,937/4,040 HP). The ratio equals hp*128/max on every tick. `contactHundredths` stayed 0 in the fight. It is TRUE by use: it is passed to `PlayerStats_AddContactHundredths`, and Count has the same name at the same offset. |
| Ratatosk `animation`/`animationData` swap | KEEP | 0x32C is the resource that `ResourceHeader_Relocate` fills, and 0x34C is the `AnimSprite`. |
| Ratatosk private views | KEEP AND FIX | The last local views in GetBasePaletteBank, UpdateFadeIn, UpdateShrinkingAnimation and InitSprite were folded, and InitSprite's hidden return is now explicit (its pending patch was removed). The six headers left with no includer were deleted. |
| `struct HresvelgrTravelActor` | KEEP AND FIX | 0x324 was renamed `flinchDamage`, 0x32C/0x32E were renamed `behaviorTable/behaviorIndex`, and 0x374 was renamed `flinchThreshold`. The new `enum HresvelgrBehavior` and `enum HresvelgrBehaviorTable` replace the `OffsetActor` view in the five behavior-selection units, and `offset_actor_layout.h` was deleted. |
| Hresvelgr "contact" behavior tables | REVERT (name) | These are the post-flinch tables, selected by `recoveryFrames`. Measured: after the flinch at 819 HP the order was 1, 7, 6, 8, and after the flinch at 419 HP it was 11, 1, 7, 10, 0, 5, 1, 6. |
| `enum RatatoskMove` (36) | KEEP | STRETCH, DASH, KNOCKBACK, DEFEAT, SUN_ORB_SUMMON and VOLLEY were measured (see below). |
| `enum HresvelgrMove` (38) | KEEP AND FIX | 22 of the 38 moves occur in the fight, and they match their names except OSCILLATING_MOTION_BURST, which is FLINCH. FACING_ACTION and DIRECTIONAL are stationary, and those names are weak. 16 are unmeasured. |
| 93 function renames | KEEP AND FIX | 6 more renames below. I read ten units that moved to "clean": GetRandomMovementPoint, UpdateDirectionalRecovery, PlayAttachmentEffect, CommandTwirlThenIdle, UpdateInactiveWait, UpdateOpeningAttackCycle and four more. All ten are readable. |
| 0x30 gap at 0x18-0x47 "nothing touches" | KEEP (stores) | Watched in every run listed above. The only stores to it are `Task_Create`'s `Memory_Clear` (a BIOS fill) and heap reuse after the task died. It stayed zero on every tick. Nothing in `src/scene/actor/` or the port refers to it. Reads were not traced. |
| "Five bosses repeat 0x48-0x178" | REVERT (claim) | The framework-owned head ends at 0x174 (layout below). |
| `docs/bosses/ratatosk.md` | KEEP AND FIX | Fixed the PUPPETEER row (it said WHIP only), the shared-head range and half health. Added the defeat order, per-frame flags and the measured moves. |
| `docs/bosses/hresvelgr.md` | KEEP AND FIX (rewritten) | Added the flinch mechanics, the post-flinch tables, the reaction phases, sunlight damage, the defeat order, Shrike Drop, the measured moves and the remaining views. |

## The shared head (do not create the header yet; other lanes are in those directories)

Code from `src/scene/actor/scene_actors.c` touches only `struct StateActor`
(`include/npc/story_character/state_actor.h`) members 0x48 through 0x173. What each
boss keeps from 0x174:

| Boss | 0x174 | 0x178 |
|---|---|---|
| Ratatosk | `unknown174[8]` | own data from 0x17C |
| Count (`SceneGraphicsActor`) | `playerCount` | colliders |
| Sabata | `unknown152` runs to 0x178 | colliders |
| Vanargand (`VanargandPairAttack`) | effect coordinates | |
| Hresvelgr | `AnimSpriteResource` | |

The shared layout, 0x48 to 0x174:

| Offset | Member |
|---|---|
| 0x48 | body (`SceneActorBody`) |
| 0x90 | callbackFrame |
| 0x94, 0x96 | health, maxHealth |
| 0x98 | extraHealth |
| 0x9A | vulnerable |
| 0x9B | registrySlot |
| 0x9C | flags (per frame) |
| 0xA0 | lowHealth |
| 0xA1 | (byte) |
| 0xA2 | reactionPhase |
| 0xA3 | animationCompletions |
| 0xA4 | reactionTimer |
| 0xA8 | facing4/facing8 |
| 0xAA | actionAnimation |
| 0xAB | actionState |
| 0xAC | actionMode |
| 0xAD | actionIndex |
| 0xAE | actionPhase |
| 0xAF | actionFinished |
| 0xB0 | actionEnter |
| 0xB1 | actionChanged |
| 0xB2 | animationFinished |
| 0xB3 | locked |
| 0xB4, 0xB5 | shake |
| 0xB6 | animationOffset |
| 0xB7 | animationMirrored |
| 0xB8, 0xBA | animationSequence, previous |
| 0xBC, 0xC0 | contact |
| 0xC4 | actionTimer |
| 0xC8 | distance |
| 0xCC | requestedAngle |
| 0xD0 | targetPosition |
| 0xD8 | targetDistanceSquared |
| 0xDC | targetHeading |
| 0xE0 | targetMetricsValid |
| 0xE1 | healthRatio |
| 0xE2 | contactHundredths |
| 0xE4 | effectTimer |
| 0xE8, 0xEC | event scripts |
| 0xF0 | eventArguments |
| 0x100 | actionCallback |
| 0x104 | actionTryUpdate |
| 0x108 | actionReset |
| 0x10C | player |
| 0x110 | playerPosition |
| 0x114 | savedFacing |
| 0x118 | receiver2 (0x34 bytes, to 0x14B) |
| 0x14C | attachmentEffect |
| 0x150, 0x152 | effectParameter, effectDuration |
| 0x154-0x156 | ambient, intermittent and continuous effects |
| 0x158 | defense |
| 0x15C | damageEffect/registration |
| 0x16C | damageKind |
| 0x170 | damageCallback |

The bosses' names conflict inside the head. 0xE4 is `effectTimer` in the framework,
`swayAngle` (u8) in Hresvelgr and `presentationFrames` (u32) in Ratatosk. These must be
reconciled before a shared header exists.

## Names changed (with evidence)

| Old | New | Evidence |
|---|---|---|
| `attackDamage` (Hresvelgr 0x374) | `flinchThreshold` | Script keyword `s`, fourth value (default 100). It was 150 in the fight. When 0x324 passes it, flag 1 is set and move 34 starts. |
| `sequence`/`sequenceStep` (0x32C/0x32E) | `behaviorTable`/`behaviorIndex` | Walked by `Hresvelgr_SelectNextBehavior`. The measured order matches the tables. |
| 0x324 | `flinchDamage` | Grew by 50 per hit. Cleared at each flinch and at index 0. |
| `HRESVELGR_MOVE_OSCILLATING_MOTION_BURST`, `Hresvelgr_UpdateOscillatingMotionBurst` | `HRESVELGR_MOVE_FLINCH`, `Hresvelgr_UpdateFlinch` | Played at each of the four flinches (819, 419, 219, 19 HP). He is pushed about 196 units over 27 frames. |
| `Hresvelgr_ResetSequence` | `Hresvelgr_ResetBehaviorSelection` | Resets `behaviorTable`/`behaviorIndex`. |
| `Hresvelgr_UpdateAction{TwentyEight,TwentyNine,Thirty,ThirtyOne}Request` | `Hresvelgr_Command{HoldStill,Rest,RandomAnimation,RisingProjectile}` | These are scene-command handlers that play moves 28-31 and call `Trigger_ConsumePending`. These were the last numbered names. |
| "contact" tables | `sHresvelgr{Healthy,Wounded}AfterFlinchBehaviors` | Measured order (above). |
| Ratatosk `savedPhase/savedTime/savedState` | `savedCounter/savedFrame/savedAttack` | `Ratatosk_ApplyQueuedDamage` stores `actionCounter`, the frame and `actionPhase` (the attack). |
| Ratatosk `parameterED2` | `experienceReward` | `Player_AddExperience` at defeat frame 440. Keyword X, default 1000. |

These names were measured and are TRUE:
* Ratatosk:
  * `lowHealth`, `healthRatio`, `healthPhase` (phase 1 at 2,681 HP and phase 2 at 1,337, against thresholds of 2,777 and 1,388).
  * STRETCH (sets `scaleMode` 1).
  * DASH (1,000-2,000 units in 33, 65 or 130 frames, from `duration` 32, 64 or 128).
  * KNOCKBACK (about -150), DEFEAT, SUN_ORB_SUMMON, VOLLEY.
* Hresvelgr:
  * ASCENT (y 832 to 8192), DEFEAT, RECOIL_BURST (-50).
  * TURNING_CHARGE (about 4,000 units at y 512), BOUNDARY_SEQUENCE (exactly 3,072 units), GROUND_SLAM.
  * `flinchDamage`, `flinchThreshold`, `recoveryFrames` (counts down 60).

NEUTRALIZE candidates (left as they are): Hresvelgr FACING_ACTION and DIRECTIONAL.
The rename count is 6 functions plus members. Every touched unit matches.

## Nothing hidden

* `tools/concessions.py` on both directories: 181 warnings and 0 errors before, and the
  same after. The differences are respellings only (for example
  `SceneActorState_TestFlags` to `Ratatosk_TestFlags`, and enum names). No warning
  disappeared.
* The worker's readability census was confirmed:
  * Ratatosk: 26/123/23 to 123/38/11.
  * Hresvelgr: 81/120/33 to 145/62/27.
  * Most functions moved because the struct no longer opens with unknown bytes. The
    ten I read are genuinely readable.
* Steering that stays visible:
  * `Hresvelgr_UpdateFlinch` holds a `self` alias of `actor`. The original keeps two
    pointers, and without the alias one stack spill differs.
  * `Ratatosk_ApplyQueuedDamage` hand-inlines StartReaction in a block.

## Document test

The tester was haiku. It got only the document and the boss's `src` and `include`
directories. The "before" run used the worker branch's copies, and the "after" run used
a fresh agent.

Ratatosk:
1. Half health: `lowHealth`, who sets it, and the response.
2. The function that picks the next attack, and its inputs.
3. The healthPhase fractions.
4. The defeat in order.
5. The Puppeteer pull condition and the escape.
6. The tripled hit and its knockback.
7. The DASH duration member and where it is set.
8. The scene command to move path.

Hresvelgr:
1. What makes him flinch.
2. The threshold amount and where to mod it.
3. The next-behavior function and the table choice.
4. The 60 frames after a flinch.
5. The defeat in order.
6. The move out of reach and its behavior.
7. Shrike Drop in code.
8. Where health and contact damage are set.

| Boss | Before | After |
|---|---|---|
| Ratatosk | 7/8. Q5 could not say what sets `hitTimer`. The source carried the rest; the doc lacked `lowHealth`, the defeat order and the Puppeteer throw. | 7.5/8. Q5 still did not trace `hitTimer` into `Ratatosk_UpdateProjectileVolley`, though the doc now names it. |
| Hresvelgr | 3.5/8. Q2 and Q4 failed: no threshold, no edit point, no 60-frame window. Q3 used the wrong "contact" tables. Q1, Q5, Q7 and Q8 were partial. | 7.5/8. Q8 could not say how `bodyDamage` (the `mode` argument of `Collider_SetBodyProperties`) becomes a damage number. |

The second test found three more doc points, and those were fixed:
* The post-flinch list starts in the same frame the flinch ends.
* `flinchDamage` is also cleared at each flinch.
* The catch requires the player's status flag 0x40000 to be clear.

## What remains unreadable

* Hresvelgr views still in use:
  * `struct StateActor` casts (PlayDefeatSequence, Update, the command handlers).
  * `struct HresvelgrDamage` (ApplyContactDamage; its names are now aligned).
  * `ColliderActor`, `SceneMover`, `ActorReaction`.
  * A private `OffsetActor` in `Hresvelgr_StepTowardTarget`.
  * Folding them takes passing `struct HresvelgrTravelActor *` and checking each unit,
    as was done for the five selection units.
* Ratatosk views: `Ratatosk_ReflectShot`'s `PreviewProjectileOwner` (pad 0x1A8) and the
  particle views.
* Unknown members:
  * Hresvelgr 0x376 `lowerBodyDamage` (value 4) is also passed as the extra-health
    argument of `SceneActors_SetHealthLimits`, so the name is doubtful.
  * Hresvelgr `unknown358`-`35C`, `unknown37A`, `37E`, `380`.
  * Ratatosk `unknownB2`, `CD`, `E3`, `154`, `174`, `498`, `4A0`, `CBC`, `attackEA8`, `unknownE71`.
* Stale `symbols/header_dirs.csv` rows remain for the deleted headers. They were left for
  a cleanup lane.

## For the Fable list

* Hresvelgr move names come from the handlers. 16 are unmeasured, and FACING_ACTION and
  DIRECTIONAL describe nothing he visibly does. A recipe that reaches the wounded
  attack cycle with a hit player (the Shrike Drop catch) would settle PLAYER_RELEASE and
  TIMED_POSE.
* 0xE4 has three names across the bosses (`effectTimer`, `swayAngle`, `presentationFrames`).
  Choose one before the shared boss head is made.
