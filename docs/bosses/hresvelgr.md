# Hresvelgr

Tags: #bosses #hresvelgr

Hresvelgr is the flying bird boss. Code: `src/bosses/hresvelgr/`, structure
`struct HresvelgrTravelActor` in `include/bosses/hresvelgr/hresvelgr_travel.h`
(0x7E8 bytes). The game's hint text (script 979, texts 1815-1832) says he flies
too high to hit from the ground. The player either grows the Solar Roots with
Earth attacks and fights from atop them, or uses a long sword. His grab-and-slam
attack is called Shrike Drop: dodge the dive, then drive him back.

## Objects and how they are created

| Object | Created by | Notes |
|---|---|---|
| `struct HresvelgrTravelActor` | `Hresvelgr_Create` (`Task_Create(9, sizeof)`), pointer in `gHresvelgr` | Opens with `struct Task`, a 0x30-byte gap and the scene-actor `SceneActorBody` at 0x48 (the same head as Ratatosk's). The task callback is `Hresvelgr_Update`. `Hresvelgr_InitFromScript` reads the script arguments (below). |
| Colliders | `Hresvelgr_InitBodyCollider` (`Hresvelgr_OnBodyContact`), `Hresvelgr_InitLowerBodyCollider` (`Hresvelgr_OnSecondaryContact`), `Hresvelgr_InitializeCollider` (`Hresvelgr_IgnoreContact`) | `attackCollider` and `bodyColliders[2]`. |
| Shot pools | `Hresvelgr_CreateShotPool` (`gDirectionBurstEmitter`), `Hresvelgr_CreateProjectilePool`, `Hresvelgr_CreateEffectPool`, `HresvelgrEffectPool_Create` | The `DirectionBurst_Emit*` functions fire bursts in fans, lines and spreads. |
| Falling actor | `Hresvelgr_CreateMovingProjectile` (`Task_Create(10, 0x13C)`) | `Hresvelgr_UpdateMovingProjectile`; `HresvelgrFallingActor_UpdateShutdown` ends it. |
| Motion entries | `HresvelgrMotion_Create*` | feather and motion bursts (`Hresvelgr_EmitRandomMotionBurst` and its siblings). |

`Hresvelgr_Destroy` and the `Hresvelgr_Destroy*Pool` functions free them.

Script keyword `s` (`Hresvelgr_InitFromScript`): health (default 1), `lowerBodyDamage`
(also passed to `SceneActors_SetHealthLimits` as the extra value), `bodyDamage` (to
`Hresvelgr_InitBodyCollider`), `flinchThreshold` (default 100), the damage kind for
`SceneActors_SetDamageCallback`, `unknown37A`. Keyword `E` is `experienceReward`. In
the full battle the values were 1,019 HP, 4, 1 and a threshold of 150.

## State machine

`Hresvelgr_UpdateBehaviorMode` picks one of three mode handlers by `actionMode`:
`Hresvelgr_UpdateActiveMode` (0, fighting), `Hresvelgr_UpdateSecondaryMode` (1,
reactions) or `Hresvelgr_UpdateTriggerMode` (2, scene commands). Each frame
`Hresvelgr_UpdateActiveMode` first asks `Hresvelgr_TryStartReaction` whether a
reaction must interrupt (defeat, flinch, ...); if not,
`Hresvelgr_UpdatePrimaryBehavior` runs the behavior in `actionPhase`
(`enum HresvelgrBehavior`) and `Hresvelgr_SelectNextBehavior` picks the next one
once the behavior sets `behaviorFinished`. A behavior asks for moves by writing
`requestedAnimation` (`enum HresvelgrMove`); `Hresvelgr_ApplyRequestedAction`
starts the move's handler, and the running move is `currentAnimation`.

### Behaviors (`sHresvelgrPrimaryBehaviorHandlers`, `enum HresvelgrBehavior`)

| # | Handler | Moves it requests |
|---|---|---|
| 0 | `Hresvelgr_UpdateHoverUntilFacing` | TARGET_MOTION, ALTERNATING_MOTION until `Hresvelgr_IsAngleInModeRange` |
| 1 | `Hresvelgr_UpdateAlternatingHover` | ALTERNATING_MOTION |
| 2 | `Hresvelgr_UpdateTravelVolley` | TARGETED_TRAVEL, NEAREST_POINT_TRAVEL, RANDOM_VOLLEY |
| 3 | `Hresvelgr_UpdateTravelBurstSequence` | travel, DIRECTIONAL, RECOIL_BURST, ADJACENT_RECOIL_BURST, RECOVERY |
| 4 | `Hresvelgr_UpdateTerrainManeuver` | travel, the four burst moves, RECOVERY |
| 5 | `Hresvelgr_UpdateRepeatedTravelVolley` | TARGETED_TRAVEL, RANDOM_VOLLEY, NEAREST_POINT_TRAVEL |
| 6 | `Hresvelgr_UpdateAscentBarrage` | ASCENT, BOUNDARY_BARRAGE, DELAYED_REPOSITION, TARGET_MOTION |
| 7 | `Hresvelgr_UpdateTetherSequence` | SIDE_TARGET, DIRECTIONAL, FACING_ACTION, TARGETED_TRAVEL (waits on `TetherActor_GetRequestStatus`) |
| 8 | `Hresvelgr_UpdateRepeatedCharge` | travel, GROUND_SLAM, ALTERNATING_MOTION, RECOVERY |
| 9 | `Hresvelgr_UpdateOpeningAttackCycle` | SIDE_TARGET, TARGET_SEQUENCE, DIRECTIONAL, TURNING_CHARGE, PLAYER_RELEASE, TIMED_POSE, BOUNDARY_SEQUENCE, ... |
| 10 | `Hresvelgr_UpdateAttackCycle` | the same, plus ALTERNATING_ORBIT |
| 11 | `Hresvelgr_UpdateHazardVisitBehavior` | HAZARD_VISIT (the Solar Roots, `hazards`) |

### Choosing the next behavior: `Hresvelgr_SelectNextBehavior`

`behaviorTable` (`enum HresvelgrBehaviorTable`) says which list is walked and
`behaviorIndex` the position in it:

* HEALTHY: `gHresvelgrHealthyBehaviors` = 0, 2, 7, 3, 1, 2, repeating;
* WOUNDED (health below `maxHealth / 2`): 0, 8, 7, 9, 0, 1, 4, 1, repeating;
* HEALTHY_AFTER_FLINCH: 1, 7, 6, 8, then back to HEALTHY;
* WOUNDED_AFTER_FLINCH: 11, 1, 7, 10, 0, 5, 1, 6, then back to WOUNDED.

A post-flinch list starts when a behavior ends while `recoveryFrames` is still
counting (the 60 frames after a flinch). In practice that is at once:
`Hresvelgr_UpdateRecoveryBurstThenResume` sets `behaviorFinished` and
`recoveryFrames = 60` when the flinch ends, and `Hresvelgr_UpdateSecondaryMode` calls
`Hresvelgr_SelectNextBehavior` in the same frame, so the post-flinch list replaces the
`savedPhase` it had just restored. `flinchDamage` is cleared at each flinch and each
time a list starts over at index 0; the attack cycles (behaviors 9 and 10) clear
`recoveryFrames` when they start. Measured in the full battle: 0, 2, 7, 3, 1, 2, 0, then the
flinch at 819 HP and 1, 7, 6, 8; back to the healthy list; below 509 HP the wounded
list, and after the flinch at 419 HP 11, 1, 7, 10, 0, 5, 1, 6.

### Reactions (`actionMode` 1)

`Hresvelgr_TryStartReaction` checks, in order: health 0 while `vulnerable` (flag 2
and the DEFEAT move), flag 2 (phase 5: defeat), flag 1 (phase 0: FLINCH),
flag 0x10000000 (phase 1: TIMED_POSE, three hits during move 33), flag 0x100000
(phase 2: MOTION_PHASE, the interrupted move is saved). The secondary handlers
(`sHresvelgrSecondaryBehaviorHandlers`) by phase:

| Phase | Handler | What it does |
|---|---|---|
| 0 | `Hresvelgr_UpdateRecoveryBurstThenResume` | plays FLINCH, then restores `savedPhase`, sets `recoveryFrames = 60` and `behaviorFinished` (so the post-flinch list starts) |
| 1 | `Hresvelgr_UpdateTimedPoseThenResume` | plays TIMED_POSE, then resumes `savedPhase` |
| 2 | `Hresvelgr_UpdateRestart` | when the move ends, restores `savedPhase`, `savedCallback` and `savedAnimation` |
| 3 | `Hresvelgr_WaitThenChangeBehavior` | COLLISION_REACTION for 60 frames, then phase 4 |
| 4 | `Hresvelgr_UpdateFlaggedBurstThenResume` | FLAGGED_MOTION_BURST, then resumes |
| 5 | `Hresvelgr_BeginDefeatAnimation` | DEFEAT; awards `experienceReward` on entry |

`Hresvelgr_BeginDamageReaction` (the damage callback for hits outside the colliders)
starts phase 3 with COLLISION_REACTION (kind 0, with a damage number), phase 4 with
FLAGGED_MOTION_BURST (kind 2) or phase 5 with the defeat sequence (kind 1).

### Scene commands (`actionMode` 2)

`Hresvelgr_UpdateTriggerBehavior` runs `Hresvelgr_CommandHoldStill`,
`Hresvelgr_CommandRest`, `Hresvelgr_CommandRandomAnimation` or
`Hresvelgr_CommandRisingProjectile`: each plays moves 28-31 and acknowledges the
command (`Trigger_ConsumePending`).

### Moves

`enum HresvelgrMove` (header) names the 38 entries of `sHresvelgrReactionHandlers`
after their handlers. `HresvelgrDebug_CycleAnimation` steps through them all
(`HRESVELGR_ANIMATION_COUNT`). Measured in the full battle
(`tools/portcov/recipes/pilot-hresvelgr-full-battle.json`, the struct dumped every
tick on the ROM; 22 of the 38 moves occur):

| Move | What it did in the fight |
|---|---|
| ASCENT (21) | rises from the hover height (y 832) to y 8192, out of reach, in about 230 frames |
| BOUNDARY_BARRAGE (22), DELAYED_REPOSITION (19) | the barrage from above and the return; then TARGET_MOTION brings him down to y 831 |
| FLINCH (34) | 27 frames in reaction mode, pushed about 196 units, right after flinchDamage passed 150 |
| TURNING_CHARGE (16) | runs 2,000 to 4,000 units at ground level (y 512); most hits in the attack cycle land here |
| BOUNDARY_SEQUENCE (18) | flies exactly 3,072 units straight out past the arena edge, then ALTERNATING_ORBIT (20) brings him back |
| GROUND_SLAM (26) | the sprite rises about 145 units above the hover height and drops below it |
| RECOIL_BURST (4), ADJACENT_RECOIL_BURST (6) | each steps back 50 units while firing |
| TARGET_MOTION (1) | the low hover where most player hits land |
| DEFEAT (38) | starts at 0 HP |

Shrike Drop: TURNING_CHARGE (`Hresvelgr_UpdateTurningCharge`) sets flag 0x20000000
when it comes within 0x3FFF (squared distance) of a player who can be caught (status
flag 0x40000 clear); the attack cycle (behaviors 9 and 10) then plays
PLAYER_RELEASE (`Hresvelgr_UpdatePlayerRelease`), which carries the caught player,
slams them down, shakes the camera and sets them down with
`Player_ApplyPositionRequest`.

## Damage and defeat

* `Hresvelgr_ApplyContactDamage` applies the hits the body colliders collected.
  Each hit adds to `flinchDamage`; the hit that takes it past `flinchThreshold`
  sets flag 1, and `Hresvelgr_TryStartReaction` then plays FLINCH (measured: 50 per
  hit, flinches at 819, 419, 219 and 19 HP with a threshold of 150). A modder changes
  the threshold with the fourth value of script keyword `s`.
* For 60 frames after a flinch `recoveryFrames` counts down:
  `Hresvelgr_UpdateCollisionPresentation` sets flag 4 (body colliders off) and,
  every other 4 frames, flag 16 (the flicker). `invulnerabilityTimer` does the same
  without the flicker.
* Sunlight: when neither timer runs and `Hresvelgr_GetEnvironmentalLevel` is nonzero
  (he is inside a sunlit area, `AreaEffect_IsPositionCovered`), he takes
  `sunLevel * 5` with sparks and song 0x12A, at most every 60 frames.
* A collider hit with flag 0x40 plays song 0x211 and no sparks.
* Defeat, in order: `Hresvelgr_ApplyContactDamage` clamps health to 0 and sets
  flag 2; `Hresvelgr_TryStartReaction` requests DEFEAT and enters reaction phase 5
  with `Hresvelgr_PlayDefeatSequence` (move 38); `Hresvelgr_BeginDefeatAnimation`
  awards `experienceReward`. The sequence: sequence 15 and song 0x4CF; after 8 loops
  (and once the player is not in action 12 or 38) the first event script, sequence
  20 and song 0x3E2; eight 30-frame steps drifting toward (0xB54, 0xB54) while
  shedding feathers; a fall to the ground with bounces; then bestiary entries 0, 3
  and 78 and the second event script.

## Unknowns

* `unknown18[0x30]` after the task header: on the ROM nothing stores there after
  `Task_Create`'s clear (watched over the full battle).
* `unknown358`-`unknown35C`, `unknown37A`, `unknown37E`, `unknown380`, `pad624`.
* Move names come from the handler names; the measured ones above agree with what
  he does, the other 16 are unmeasured.
* Several handlers still see the boss through other views: `struct StateActor`
  (`Hresvelgr_PlayDefeatSequence`, `Hresvelgr_Update`, the command handlers, ...),
  `struct HresvelgrDamage` (`Hresvelgr_ApplyContactDamage`, names aligned with the
  travel struct), `struct ColliderActor`, `struct SceneMover`,
  `struct ActorReaction`, and a private `struct OffsetActor` in
  `Hresvelgr_StepTowardTarget`.
