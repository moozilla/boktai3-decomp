# Hresvelgr

Tags: #bosses #hresvelgr

Hresvelgr is the flying bird boss. Code: `src/bosses/hresvelgr/`, structure
`struct HresvelgrTravelActor` in `include/bosses/hresvelgr/hresvelgr_travel.h`
(0x7E8 bytes; its first 0x174 bytes are the boss base, `struct BossActor base`, see
`include/bosses/boss_actor.h`). The game's hint text (script 979, texts 1815-1832) says he flies
too high to hit from the ground. The player either grows the Solar Roots with
Earth attacks and fights from atop them, or uses a long sword. His grab-and-slam
attack is called Shrike Drop: dodge the dive, then drive him back.

## Objects and how they are created

| Object | Created by | Notes |
|---|---|---|
| `struct HresvelgrTravelActor` | `Hresvelgr_Create` (`Task_Create(9, sizeof)`), pointer in `gHresvelgr` | Opens with the boss base (`base`: task, scene-actor body at 0x48, the controller and move machines, hit and target bookkeeping), the same 0x174 bytes as every boss; its own members start at 0x174. The task callback is `Hresvelgr_Update`, which also counts `base.effectTimer` every frame (the sway reads its low byte as a sine angle). `Hresvelgr_InitFromScript` reads the script arguments (below). |
| Colliders | `Hresvelgr_InitBodyCollider` (`Hresvelgr_OnBodyContact`), `Hresvelgr_InitLowerBodyCollider` (`Hresvelgr_OnSecondaryContact`), `Hresvelgr_InitializeCollider` (`Hresvelgr_IgnoreContact`) | `attackCollider` and `bodyColliders[2]`. |
| Shot pools | `Hresvelgr_CreateShotPool` (`gDirectionBurstEmitter`), `Hresvelgr_CreateProjectilePool`, `Hresvelgr_CreateEffectPool`, `HresvelgrEffectPool_Create` | The `DirectionBurst_Emit*` functions fire bursts in fans, lines and spreads. |
| Falling actor | `Hresvelgr_CreateMovingProjectile` (`Task_Create(10, 0x13C)`) | `Hresvelgr_UpdateMovingProjectile`; `HresvelgrFallingActor_UpdateShutdown` ends it. |
| Motion entries | `HresvelgrMotion_Create*` | feather and motion bursts (`Hresvelgr_EmitRandomMotionBurst` and its siblings). |

`Hresvelgr_Destroy` and the `Hresvelgr_Destroy*Pool` functions free them.

Script keyword `s` (`Hresvelgr_InitFromScript`): health (default 1),
`lowerBodyDamageShift` and `bodyDamageShift` (a hit on the lower body or the body does its
cost shifted right by this much; both also go to the colliders, and the lower body's to
`SceneActors_SetHealthLimits` as the extra value), `flinchThreshold` (default 100), the
damage kind for `SceneActors_SetDamageCallback`, `hitContactHundredths`. Keyword `a`:
the attack collider's `attackPower`, `attackKnockback`, `attackInvincibility` (default 50,
80, 60), then the shot, effect and projectile pool sizes, `releaseHeight` and
`backgroundState`. Keyword `E` is `experienceReward`. In the full battle the `s` values
were 1,019 HP, shifts 4 and 1, a threshold of 150 and `hitContactHundredths` 2; the `a` values
were 5, 40 and 60 (the probe on `Collider_SetAttackProperties` saw exactly these for the
attack collider).

## State machine

The two machines are the boss base's (`base.actionMode` -> `actionPhase` for the
controller, `base.actionState` with `actionCallback` for the move; `boss_actor.h`).
`base.stepFlags` (`enum HresvelgrStepFlags`) holds requests for the rest of the frame,
cleared before each controller step: SKIP_MOVE (1) makes `Hresvelgr_RunStateCallback`
mark the move finished instead of running it, the frame `Hresvelgr_UpdateRestart` put it
back; COUNTER (2) turns a hit into a counter (below); CENTER_CAMERA (4) puts camera slot 8
on the boss itself instead of between him and the player
(`Hresvelgr_UpdateCollisionPresentation`). Measured: COUNTER during TARGET_SEQUENCE and
DIRECTIONAL in the attack cycle, CENTER_CAMERA with it during DIRECTIONAL and during every
COLLISION_REACTION (the Dark Fang bites); SKIP_MOVE did not occur. The other bosses only
clear the byte.
`Hresvelgr_UpdateBehaviorMode` picks one of three mode handlers by `base.actionMode`:
`Hresvelgr_UpdateActiveMode` (0, fighting), `Hresvelgr_UpdateSecondaryMode` (1,
reactions) or `Hresvelgr_UpdateTriggerMode` (2, scene commands). Each frame
`Hresvelgr_UpdateActiveMode` first asks `Hresvelgr_TryStartReaction` whether a
reaction must interrupt (defeat, flinch, ...); if not,
`Hresvelgr_UpdatePrimaryBehavior` runs the behavior in `actionPhase`
(`enum HresvelgrBehavior`) and `Hresvelgr_SelectNextBehavior` picks the next one
once the behavior sets `behaviorFinished`. A behavior asks for moves by writing
`base.actionAnimation` (`enum HresvelgrMove`); `Hresvelgr_ApplyRequestedAction`
starts the move's handler, and the running move is `base.actionState`.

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

`Hresvelgr_BeginDamageReaction` is the damage callback for hits outside the colliders
(the Dark Fang bite). The shared `SceneActors_ApplyDamage` calls it after taking the damage
minus `base.defense` from health: kind 0 for a hit he survives, 1 for one that kills, 2 for
an attack of another kind, which leaves health alone. Kind 0 starts phase 3 with
COLLISION_REACTION (with a damage number), kind 2 phase 4 with FLAGGED_MOTION_BURST, kind 1
phase 5 with the defeat sequence. Measured in the Dark Fang fight: 100 per bite, each a
COLLISION_REACTION.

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
| TURNING_CHARGE (16) | runs 2,000 to 4,000 units at ground level (y 512); the four sunlight hits of the attack cycle landed here |
| BOUNDARY_SEQUENCE (18) | flies exactly 3,072 units straight out past the arena edge, then ALTERNATING_ORBIT (20) brings him back |
| GROUND_SLAM (26) | the sprite rises about 145 units above the hover height and drops below it |
| RECOIL_BURST (4), ADJACENT_RECOIL_BURST (6) | each steps back 50 units while firing |
| TARGET_MOTION (1) | the low hover where most sunlight hits landed |
| TARGETED_TRAVEL (24), NEAREST_POINT_TRAVEL (25) | fly to `target` at `travelSpeed`, set to the distance / 40.8 (`Hresvelgr_SetTargetPosition`; measured 41-49 over 21 travels, higher for short ones where the speed is rounded down); straight travels arrive in about 43 frames, longer ones when he must first turn (2 angle units a frame) |
| DEFEAT (38) | starts at 0 HP |

Shrike Drop: TURNING_CHARGE (`Hresvelgr_UpdateTurningCharge`) sets flag 0x20000000
when it comes within 0x3FFF (squared distance) of a player who can be caught (status
flag 0x40000 clear); the attack cycle (behaviors 9 and 10) then plays
PLAYER_RELEASE (`Hresvelgr_UpdatePlayerRelease`), which carries the caught player,
slams them down, shakes the camera and sets them down with
`Player_ApplyPositionRequest`.

## Damage and defeat

* How he actually loses health in the recorded fights: through sunlight and the Dark Fang
  bite, never through the colliders. In the full battle all 21 health drops (50 each, the sun
  level 10 times 5) are the sunlight path below (`sunlightCooldown` is set to 60 at each);
  in the Dark Fang fight each bite takes 100 through the damage callback. The probes on
  `Hresvelgr_OnBodyContact` and `Hresvelgr_OnSecondaryContact` never fired in four fights
  (full battle, slam loop, Dark Fang, shot contact), so the hit bookkeeping below is read
  from the code only.
* The body colliders' callbacks (`Hresvelgr_OnBodyContact`, `Hresvelgr_OnSecondaryContact`)
  only record the hit: `bodyHitDamage` / `lowerBodyHitDamage` (the cost shifted right by
  the damage shift), the reaction flags, `hitDirection`, `invulnerabilityTimer` (the
  hitting collider's response value) and the debris and spark requests; they ignore hits
  while `recoveryFrames` runs.
* `Hresvelgr_ApplyContactDamage` applies them once a frame (the body's hit, else the
  lower body's). A hit with debris shakes the sprite for 15 frames (`renderShake`; the
  flinch, RANDOM_MOTION_BURST and FLAGGED_MOTION_BURST start it at 8, COLLISION_REACTION
  at 6, measured); the hit palette (bank 0x2F7) shows for 10 (`paletteRestoreTimer`). While
  `HRESVELGR_STEP_COUNTER` is set in `base.stepFlags` (the attack cycles set it in their
  approach steps) a hit whose stat-reward flags are exactly 16 does no damage and sets flag
  0x04000000 instead, which sends the cycle to its step 3 (MOTION_PHASE, then the turning
  charge).
  Each hit adds to `flinchDamage`; the hit that takes it past `flinchThreshold`
  sets flag 1, and `Hresvelgr_TryStartReaction` then plays FLINCH (measured with sunlight
  hits of 50: flinches at 819, 419, 219 and 19 HP with a threshold of 150; sunlight damage
  counts toward the flinch like any other). A modder changes
  the threshold with the fourth value of script keyword `s`.
* For 60 frames after a flinch `recoveryFrames` counts down:
  `Hresvelgr_UpdateCollisionPresentation` sets flag 4 (body colliders off) and,
  every other 4 frames, flag 16 (the flicker). `invulnerabilityTimer` does the same
  without the flicker.
* Sunlight: when neither timer runs and `Hresvelgr_GetEnvironmentalLevel` is nonzero
  (he is inside a sunlit area, `AreaEffect_IsPositionCovered`), he takes
  `sunLevel * 5` with sparks and song 0x12A, at most every 60 frames (`sunlightCooldown`,
  counted down every frame). This is the damage the full battle is won with; a modder
  changes it in `Hresvelgr_ApplyContactDamage`.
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

* `base.unknown18` after the task header: on the ROM nothing stores there after
  `Task_Create`'s clear (watched over the full battle).
* `unknown37E`, `unknown380`, `pad624`; `flinchPending` (0x329: a forced flinch, read by
  `Hresvelgr_ApplyContactDamage`, no writer found).
* The hit bookkeeping (`bodyHitDamage` ... `hitDirection`, `debrisPending`, `sparksPending`):
  named from the code; no recorded fight hits the body colliders.
* Move names come from the handler names; the measured ones above agree with what
  he does, the other 16 are unmeasured.
* The move handlers and commands that call the shared inlines (`StateActor_ConsumeActionEntry`,
  `Hresvelgr_PlayDefeatSequence`, the command handlers, ...) still take
  `struct StateActor *`, the shared code's type for the same bytes, as the Count's do.
