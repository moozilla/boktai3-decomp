# Original-game bug sweep: monsters and bosses

Tags: #bugs #actors

## Handoff

The current queue contains 1,296 C units, 2,929 functions and 115,788 source
lines. It was generated with `tools/source_files.py`'s `load_units`, sorted
by first function address, and checked against both source directories. The
stale build queue has 1,082 paths and starts too late. The next unit is the
Nidhoggr duel (080297E8), followed by the Count's contact actors (080427FC).

## Catalog tally

- N (out-of-range reads or writes): N16, N17, N18.
- I (uninitialized data): I2.
- Other classes: zero.

I2 uses a ROM instruction check for the two reads and the box helper. Confirmed
the N16–N18 instruction and table facts against the ROM. Reachability comes
from the script and caller walks described in the entries. Existing coverage
shows the enclosing functions, without operand or branch coverage for these sites.

## Compiler warning inventory

The `dead-code` and `proved-zero` checks ran against all 1,296 units and printed
3 dead-code and 7 proved-zero warnings. This run only selected those two kinds.
Definitions and warnings are reviewed as the ROM-order source sweep reaches them.

## Units swept in ROM order

- 08021EA8 `src/bosses/count/actor_graphics_and_basic_states.c`
- 08024F2C `src/bosses/count/SceneActorAnimation_TransitionVariant.c`
- 080251C4 `src/bosses/count/SceneActorAnimation_UpdateChargeApproach.c`
- 0802533C `src/bosses/count/SceneActorAnimation_UpdateLungeAttack.c`
- 08025550 `src/bosses/count/SceneActorAnimation_UpdateHomingLunge.c`
- 08025714 `src/bosses/count/SceneActorAnimation_UpdateRecoilSlide.c`
- 080257D0 `src/bosses/count/SceneActorAnimation_UpdateChargeSlide.c`
- 0802592C `src/bosses/count/SceneActorAnimation_UpdatePlayerGrab.c`
- 08025CD4 `src/bosses/count/SceneActorAnimation_UpdateSwingLight.c`
- 08025D60 `src/bosses/count/SceneActorAnimation_UpdateSwingHeavy.c`
- 08025DEC `src/bosses/count/SceneActorAnimation_UpdateChargeShotRelease.c`
- 08025FFC `src/bosses/count/SceneActorAnimation_UpdateImpactHazard.c`
- 08026248 `src/bosses/count/SceneActorAnimation_UpdateImpactFinish.c`
- 0802634C `src/bosses/count/SceneActorAnimation_ResetActionState.c`
- 08026398 `src/bosses/count/SceneActorAnimation_UpdateImpactRelease.c`
- 08026488 `src/bosses/count/SceneActorAnimation_UpdateFlashWindup.c`
- 0802667C `src/bosses/count/SceneActorAnimation_UpdateFlashPulse.c`
- 08026780 `src/bosses/count/SceneActorAnimation_UpdateFlashAlternating.c`
- 08026908 `src/bosses/count/SceneActorAnimation_UpdateFlashAlternatingRepeat.c`
- 08026AA4 `src/bosses/count/SceneActors_UpdateRouteProjectileAttack.c`
- 08026C38 `src/bosses/count/SceneActors_UpdateTravelProjectileAttack.c`
- 08026DE0 `src/bosses/count/SceneActors_UpdateShrinkingReaction.c`
- 08026EB4 `src/bosses/count/SceneActors_UpdateKnockbackReaction.c`
- 08026FF0 `src/bosses/count/Count_UpdateSwayReaction.c`
- 08027214 `src/bosses/count/SceneActors_UpdateDeathReaction.c`
- 080277B8 `src/bosses/count/SceneActors_UpdateStationaryReaction.c`
- 08027824 `src/bosses/count/SceneActors_UpdateDirectionalTurn.c`
- 0802797C `src/bosses/count/SceneActors_UpdateEightDirectionTurn.c`
- 08027AD4 `src/bosses/count/SceneActors_UpdateContractingShake.c`
- 08027BF0 `src/bosses/count/SceneActors_UpdateExpandingShake.c`
- 08027CF8 `src/bosses/count/SceneActors_UpdateHazardAttack.c`
- 08027DAC `src/bosses/count/SceneActors_UpdateRestPose.c`
- 08027E44 `src/bosses/count/SceneActors_UpdateReleasePose.c`
- 08027F08 `src/bosses/count/SceneActors_UpdateSpecialPose.c`
- 08027FA0 `src/bosses/count/SceneActors_UpdateAnchoredReaction.c`
- 08028040 `src/bosses/count/SceneActors_UpdateUnmirroredReaction.c`
- 080280CC `src/bosses/count/SceneActors_UpdateSwarmAttack.c`
- 080282BC `src/bosses/count/SceneActors_UpdateBlinkReaction.c`
- 08028394 `src/bosses/count/SceneActors_RunUnpausedState.c`
- 080283BC `src/bosses/count/SceneActors_TryApplyRequestedState.c`
- 08028414 `src/bosses/count/SceneActors_SpawnDestructionParticles.c`
- 080284FC `src/bosses/count/Count_ApplyPendingDamage.c`
- 080287DC `src/bosses/count/Count_UpdateFrame.c`
- 080289FC `src/bosses/count/Count_UpdatePresentation.c`
- 08028DDC `src/bosses/count/Count_DecrementBarrierCount.c`
- 08028DFC `src/bosses/count/Count_GetBarrierCount.c`
- 08028E18 `src/bosses/count/Count_TriggerBackgroundFlash.c`
- 08028E6C `src/bosses/count/Count_TryQueueCommand.c`
- 08028EC0 `src/bosses/count/Count_QueueDefaultCommand.c`
- 08028F24 `src/bosses/count/Count_Update.c`
- 08028F48 `src/bosses/count/Count_Destroy.c`
- 08028F78 `src/bosses/count/Count_InitFromScript.c`
- 08029798 `src/bosses/count/Count_Create.c`
