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
| `struct HresvelgrTravelActor` | `Hresvelgr_Create` (`Task_Create(9, sizeof)`) | Opens with `struct Task`, a 0x30-byte gap and the scene-actor `SceneActorBody` at 0x48 (the same head as Ratatosk's). The task callback is `Hresvelgr_Update`. `Hresvelgr_InitFromScript` reads the script arguments (health, damage values, the shot/effect/projectile pool sizes, the experience reward `-E`). |
| Colliders | `Hresvelgr_InitBodyCollider` (`Hresvelgr_OnBodyContact`), `Hresvelgr_InitLowerBodyCollider` (`Hresvelgr_OnSecondaryContact`), `Hresvelgr_InitializeCollider` (`Hresvelgr_IgnoreContact`) | `attackCollider` and `bodyColliders[2]`. |
| Shot pools | `Hresvelgr_CreateShotPool` (`gDirectionBurstEmitter`), `Hresvelgr_CreateProjectilePool`, `Hresvelgr_CreateEffectPool`, `HresvelgrEffectPool_Create` | The `DirectionBurst_Emit*` functions fire bursts in fans, lines and spreads. |
| Falling actor | `Hresvelgr_CreateMovingProjectile` (`Task_Create(10, 0x13C)`) | `Hresvelgr_UpdateMovingProjectile`; `HresvelgrFallingActor_UpdateShutdown` ends it. |
| Motion entries | `HresvelgrMotion_Create*` | motion bursts (`Hresvelgr_EmitRandomMotionBurst` and its siblings). |

`Hresvelgr_Destroy` and the `Hresvelgr_Destroy*Pool` functions free them.

## State machine

`Hresvelgr_UpdateBehaviorMode` picks one of three mode handlers:
`Hresvelgr_UpdateActiveMode`, `Hresvelgr_UpdateSecondaryMode` or
`Hresvelgr_UpdateTriggerMode`. In active mode, `Hresvelgr_UpdatePrimaryBehavior`
runs a behavior. Then `Hresvelgr_SelectNextBehavior` picks the next one when the
behavior reports it is finished (`behaviorFinished`).

### Behaviors (`sHresvelgrPrimaryBehaviorHandlers`)

| # | Handler | Moves it requests |
|---|---|---|
| 0 | `Hresvelgr_UpdateHoverUntilFacing` | TARGET_MOTION, ALTERNATING_MOTION until `Hresvelgr_IsAngleInModeRange` |
| 1 | `Hresvelgr_UpdateAlternatingHover` | ALTERNATING_MOTION |
| 2 | `Hresvelgr_UpdateTravelVolley` | TARGETED_TRAVEL, NEAREST_POINT_TRAVEL, RANDOM_VOLLEY |
| 3 | `Hresvelgr_UpdateTravelBurstSequence` | travel, DIRECTIONAL, RECOIL_BURST, ADJACENT_RECOIL_BURST, RECOVERY |
| 4 | `Hresvelgr_UpdateTerrainManeuver` | travel, the four burst moves, RECOVERY |
| 5 | `Hresvelgr_UpdateRepeatedTravelVolley` | TARGETED_TRAVEL, RANDOM_VOLLEY, NEAREST_POINT_TRAVEL |
| 6 | `Hresvelgr_UpdateAscentBarrage` | ASCENT, BOUNDARY_BARRAGE, DELAYED_REPOSITION |
| 7 | `Hresvelgr_UpdateTetherSequence` | DIRECTIONAL, TARGETED_TRAVEL (waits on `TetherActor_GetRequestStatus`) |
| 8 | `Hresvelgr_UpdateRepeatedCharge` | travel, GROUND_SLAM, ALTERNATING_MOTION, RECOVERY |
| 9 | `Hresvelgr_UpdateOpeningAttackCycle` | FACING_ACTION, SIDE_TARGET, TARGET_SEQUENCE, TURNING_CHARGE, PLAYER_RELEASE, TIMED_POSE, BOUNDARY_SEQUENCE, ... |
| 10 | `Hresvelgr_UpdateAttackCycle` | the same, plus ALTERNATING_ORBIT |
| 11 | `Hresvelgr_UpdateHazardVisitBehavior` | HAZARD_VISIT (the Solar Roots, `hazards`) |

`Hresvelgr_SelectNextBehavior` walks four tables, chosen by health and by a
contact flag:

* healthy: `gHresvelgrHealthyBehaviors` = 0, 2, 7, 3, 1, 2;
* below half health: `sHresvelgrWoundedBehaviors` = 0, 8, 7, 9, 0, 1, 4, 1;
* contact while healthy: 1, 7, 6, 8;
* contact while wounded: 11, 1, 7, 10, 0, 5, 1, 6.

The secondary handlers (`sHresvelgrSecondaryBehaviorHandlers`) are
`Hresvelgr_UpdateRecoveryBurstThenResume`, `Hresvelgr_UpdateTimedPoseThenResume`,
`Hresvelgr_UpdateRestart`, `Hresvelgr_WaitThenChangeBehavior`,
`Hresvelgr_UpdateFlaggedBurstThenResume` and `Hresvelgr_BeginDefeatAnimation`.
Each plays one move, then returns to `savedPhase`.

### Moves

`enum HresvelgrMove` (header) names the 38 entries of
`sHresvelgrReactionHandlers`. `Hresvelgr_ApplyRequestedAction` starts the move
in `requestedAnimation`. `HresvelgrDebug_CycleAnimation` steps through them all
(`HRESVELGR_ANIMATION_COUNT`). PLAYER_RELEASE (`Hresvelgr_UpdatePlayerRelease`)
carries the caught player and sets them down with `Player_ApplyPositionRequest`.
It is the slam half of Shrike Drop. TURNING_CHARGE and the travel moves make the
dive.

## Damage and defeat

* `Hresvelgr_ApplyContactDamage` applies hits from the body colliders. Flag 0x40
  on a collider marks a special case; a zero hit plays song 0x12A.
  `Hresvelgr_BeginDamageReaction` starts the reaction move COLLISION_REACTION.
* At 0 health, `Hresvelgr_PlayDefeatSequence` unlocks bestiary entries 0, 3 and
  78 and plays the defeat sounds. The experience reward is `experienceReward`.

## Unknowns

* `unknown18[0x30]` after the task header; `unknown358`-`unknown35C`,
  `unknown37A`, `unknown37E`, `unknown380`, `pad624`.
* What sets the contact flag that `Hresvelgr_SelectNextBehavior` tests; the
  three behavior modes past active mode.
* Move names come from the handler names; nobody has matched them to the
  sprite sequences yet.
* Several handlers still see the boss through views (`struct OffsetActor`,
  `struct StateActor`, `struct ColliderActor`, `struct SceneMover`) instead of
  `struct HresvelgrTravelActor`.
