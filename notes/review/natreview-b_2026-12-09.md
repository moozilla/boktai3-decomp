# natreview-b: independent review of the nat2 source-quality branches (2026-12-09)

Tags: #phase3 #naturalize #review

## Hand-off

* Reviewed `claude/wk-nat2-scene`, `-effects`, `-objects` and `-misc`, each against its merge
  base with origin/main (`64d39c1725` for all four). Every function a lane note claims as fixed or
  excused was read in the diff; the machine-readable verdicts are in `notes/review/natreview-b.tsv`.
* **One dodge and one invalid excuse, both on wk-nat2-objects.** Revert `187ec88654`
  (StateActor_SetCommandState) and `c03ef2283d` (ClearMotion excuse; replace with `ZeroFill8`).
  Everything else is accepted. One scene "fix" removes no warning (RestoreInactiveDefaults).
* All changed units match, no new lint warnings or errors anywhere, group B unchanged in all four
  branches. The `AGBCC_ALIAS_TRACE` patch rebuilds and is code-neutral with the knob unset.
* Nothing in the reviewed branches was changed by this review.

## Totals

| branch | claimed fixed | natural | dodge | not a fix | claimed excused | valid | invalid |
|---|---|---|---|---|---|---|---|
| wk-nat2-scene | 8 | 7 | 0 | 1 | 1 (4 sites) | 1 | 0 |
| wk-nat2-effects | 13 | 13 | 0 | 0 | 2 | 2 | 0 |
| wk-nat2-objects | 10 | 9 | 1 | 0 | 2 | 1 | 1 |
| wk-nat2-misc | 7 | 7 | 0 | 0 | 1 | 1 | 0 |
| **all** | **38** | **36** | **1** | **1** | **6** | **5** | **1** |

(effects' 13 includes MagicCannonDeparture_StartFadeIn, outside the target list; objects' 10
includes Kuro_Create, which lost one of its two const-locals.)

## Reverts

| branch | commit | what | why |
|---|---|---|---|
| wk-nat2-objects | `187ec88654` | SceneCharacter_WaitForState0EAndResume and STATE_COMMAND_RESTART through `StateActor_SetCommandState` | dodge: every call (one direct, ten macro expansions) passes 1. With plain `p->state = 1; p->timer = 0; p->enterCommand = 1;` the function is 5 instructions off (the 1 must be set before the 0), so the helper exists only to park the constant in a parameter. Unlike the SceneNpc/Otenko setters, no caller varies the state. |
| wk-nat2-objects | `c03ef2283d` | `concession-ok(const-local)` on LootDeposit's ClearMotion | invalid excuse: `ZeroFill8(dest)` from `global.h` (the SDK's `CpuFill32(0, dest, 8)`) matches LootDeposit_UpdateMemberFall. The SDK macro is what the original wrote, as TickRandomMotion and Memory_Clear now show; land that instead. |

## Verdicts

| branch | function | claimed | verdict | reason |
|---|---|---|---|---|
| scene | SceneActorControl_Begin (header) | fixed | natural | zero parameter gone; ten callers pass three arguments |
| scene | MonsterInit_ClearMotion (header) | fixed | natural | literal zero |
| scene | ActorStatus_Particles (header) | fixed | natural | union replaced by a plain ContactPosition copy |
| scene | SceneActorControl_ApplyRecoveryContact | fixed (const-local) | natural | unused zero local deleted |
| scene | SceneActorControl_ReflectTerrainProbe | fixed | natural | `s32 value` holds a computed negation; plain `x = -x` is 9 insns off (ldrh for ldrsh). Not a constant carrier |
| scene | SceneActorControl_TickRandomMotion | fixed | natural | shared ZeroFill8 (SDK CpuFill32) |
| scene | SceneActorControl_RestoreInactiveDefaults | fixed (partly) | **not a fix** | literal 0 store is right, but the const-local `one` stays; lint unchanged (already in the residue TSV) |
| scene | ResetControl (HaltPlacementFlaggedActors) | fixed | natural | zero parameter dropped |
| scene | SceneActorTerrain_GetNeighborCell | excused x4 | valid | ROM 08076BE0/08076C0E keep identical arms; the upper two sites keep a dead kind load (08076BA4, 08076BCC). Nit: those two comments cite the lower addresses |
| effects | BallisticSpriteEffect_DestroyManager | fixed | natural | indexed for loop |
| effects | BallisticTrail_OnStop | fixed | natural | plain stores |
| effects | FollowingSpriteEffect_OnStop | fixed | natural | plain stores |
| effects | ActorGlyphTrail_HideParticles | fixed | natural | typed parameter, indexed loop |
| effects | StagedEffect_WaitForScript | fixed | natural | existing StagedEffect_SetState (about nine callers, states vary) |
| effects | BlinkingSprite_UpdateExpiry | fixed | natural | literal 1 |
| effects | SunDiscPool_SpawnDisc | fixed | natural | direct test, literal zeros |
| effects | SceneTransition_BeginOffsetMove | fixed | natural | ContactPosition_Set: 7 calls, x/y vary; the same set operation exists in 5+ other units. Plain stores to a local struct are 35 insns off |
| effects | SceneTransition_BeginVectorTween | fixed | natural | same |
| effects | SceneTransition_BeginFirstScroll | fixed | natural | same, counter renamed from `zero` to `i` |
| effects | MagicCannonDeparture_StartFadeIn | fixed | natural | same |
| effects | SpriteParticle_AllocateSlot | fixed | natural | counted loop |
| effects | SceneEffect_InitializeEmitterOptions | fixed | natural | indexed loops; `actors[1]`, so `i < 1` is the bound (ARRAY_COUNT would read better) |
| effects | EnemyAttackParticle_Emit | excused | valid | ROM 0820D7BC compares with 4 and keeps two identical call blocks |
| effects | TimedEffect_UpdateManager | excused | valid | ROM keeps `movs r2,#0; cmp r2,#0` at 081DA5B6 and passes r2 on. Nit: comment cites 081DA5B2 |
| objects | Otenko_StartProjectedMove | fixed | natural | zero local deleted (it repeats the OtenkoActor setter sequence but does not use the new helpers; `k` stays group B) |
| objects | setOperation x2 (Wireless handshakes) | fixed | natural | always-zero parameter dropped |
| objects | WirelessGameItems_QueueLocalItem | fixed | natural | existing SetCount (variable pendingFlag elsewhere) and EnterState |
| objects | StoryCharacter_CreateFromScriptEntry | fixed | natural | file-local SceneNpc setters, arguments vary |
| objects | SceneCharacter_PlaceFromScript | fixed | natural | SceneNpc setters: ~13 calls each, states and callbacks vary |
| objects | SceneCharacter_CommandFromScript | fixed | natural | same |
| objects | Otenko_CreateFromScript | fixed | natural | OtenkoActor pair, 5 calls each, varying; Otenko_CommandFromScript writes the same sequence with a variable |
| objects | Kuro_Create | fixed (1 of 2) | natural | file-local setters, varying |
| objects | SceneCharacter_WaitForState0EAndResume | fixed | **dodge** | see Reverts (`187ec88654`) |
| objects | ClearMotion (LootDeposit_UpdateMemberFall) | excused | **invalid** | see Reverts (`c03ef2283d`) |
| objects | Actor_SetFrontBackAnimation | excused | valid | ROM 0802DC86 loads the drawable kind and discards it |
| misc | CoffinBike_StopFromScript | fixed | natural | SetState is identical to CoffinBike_DispatchCommands.c's inline (6 callers, varying callbacks) |
| misc | CoffinBike_UpdateRecoilReturn | fixed | natural | same |
| misc | CoffinBike_UpdateStaggerReturn | fixed | natural | same (nit: four file-local copies belong in coffin_bike.h) |
| misc | Player_StartStatusTimer | fixed | natural | plain switch, indexed store; VisualBonusFlag pre-existing |
| misc | PlayerContact_GetOffsetPosition | excused | valid | ROM 08159308 tests the side byte, both arms kept |
| misc | Memory_Clear | fixed | natural | SDK CpuFill32 |
| misc | Sprite_RenderScaledList | fixed | natural | grouping loops gone; advance before each `continue` is period style (borderline: chosen for p's use count, but no constant or name is parked) |
| misc | Sprite_RenderCameraRelativeList | fixed | natural | same |

## Verification

| branch | units checked (`tools/check.py`) | result | lint on changed files vs merge base |
|---|---|---|---|
| scene | 85 (every C file including the three changed headers, plus changed C) | 85 OK | const-local 9 to 3, duplicate-branches 4 to 0, local-union 2 to 1; literal-local 17 and literal-param 41 unchanged; grouping-loop error 1 unchanged |
| effects | 11 changed units, plus 8 random includers of contact_position.h (it only gained an inline) | all OK | const-local 14 to 0, duplicate-branches 1 to 0, literal-local 17 to 8; literal-param 4 unchanged |
| objects | 120 (changed C plus every unit including or using the three changed headers' helpers and STATE_COMMAND_RESTART) | 120 OK | const-local 12 to 1, duplicate-branches 1 to 0; literal-local 17 and literal-param 21 unchanged |
| misc | 7 | 7 OK | grouping-loop errors 4 to 0, const-local 4 to 0, duplicate-branches 1 to 0; literal-local 4 and literal-param 9 unchanged |

No file gained a warning or error in any branch. The concessions.py runs included the compiler
kinds (dead-code, proved-zero).

`AGBCC_ALIAS_TRACE` (wk-nat2-misc, `tools/scope/agbcc.patch`): rebuilt with
`tools/scope/build_agbcc.sh` (25 s, clean). With the knob unset, scope reports MATCH for
Sprite_RenderScaledList, Sprite_RenderCameraRelativeList, Memory_Clear, Player_StartStatusTimer,
SceneActorTerrain_GetNeighborCell, TimedEffect_UpdateManager, SceneCharacter_CommandFromScript and
SceneActorTarget_TryBeginRouteReaction. With `=1` it prints 47 queries for
TargetRegistry_RegisterActor. The patch only adds a getenv-gated print and string assignments
around `true_dependence`; I found no path that changes the result. Note: `=gSceneLinkList`
prints nothing on the landed unit, because its volatile reads never enter cse's table. The
trace is meant for non-volatile drafts.
