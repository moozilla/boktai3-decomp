# Original-game bug sweep: monsters and bosses

Tags: #bugs #actors

## Handoff

The current queue contains 1,296 C units, 2,929 functions and 115,788 source
lines. It was generated with `tools/source_files.py`'s `load_units`, sorted
by first function address, and checked against both source directories. The
stale build queue has 1,082 paths and starts too late. Ghost, Lun and Crow
are reviewed. Resume with Spider (080A2048), then the Centipede units.

## Catalog tally

- N (out-of-range reads or writes): N16, N17, N18.
- I (uninitialized data): I2, I3.
- D (dead code): D31, D32.
- L (logic bugs): L10, L11.
- Updated existing C1 reachability evidence.
- Other classes: zero.

I2 uses a ROM instruction check for the two reads and the box helper. Confirmed
the N16–N18 instruction and table facts against the ROM. Reachability comes
from the script and caller walks described in the entries. Existing coverage
shows the enclosing functions, without operand or branch coverage for these sites.

## Compiler warning inventory

The `dead-code` and `proved-zero` checks ran against all 1,296 units and printed
3 dead-code and 7 proved-zero warnings. This run only selected those two kinds.
Definitions and warnings are reviewed as the ROM-order source sweep reaches them.

- `ContactActor_UpdateRetreat.c:68` (proved-zero): matching C for an unused
  constant load. The low two bits of the fixed random origin 0403B714 are zero.
  The ROM puts the origin in r8 without reading it. The OR expression is a
  decompilation workaround for that leftover, with no game-side bit-setting bug.
  See `notes/review/residue/nat2-bosses-a.tsv`.
- The remaining nine sites are still ahead in the queue.

## Checked leads

- The Nidhoggr duel already has N15, D27 and D28 in the catalog. Its target
  pointer overlap shares N18 with the Count. The reserved grid cell has its
  own I3 entry. The projected-display height setter guards a NULL display, so
  the shipped locked duel with `-C 0` is safe on that call.
- Five Count pool slot helpers fall off their non-void declarations
  (`ContactActor_InitializeSlot`, `ContactActor_DestroySlot`,
  `ContactActor_HideSlot`, `CountBats_InitializeSlot`, `CountBats_HideSlot`).
  Each caller ignores the result, so no new undefined result is consumed.
- Clang's supplemental syntax diagnostics ran over the queue with ARM types.
  Three Nidhoggr units have const declaration mismatches under Clang that
  are covered by decision 15. Its automatic diagnostics did not find the
  Count stack reads, which needed caller and ROM inspection.

- C1: parsed all 5,615 populated GCL slots with `gcx.Image` and
  `gclview.block`. Recursively counted 12,734 command nodes. All registry
  keys were constants and none was 60FB or 4E22. The Bat failure remains
  staged only.
- A source argument-count scan against C definitions reported one literal
  arity shortfall across the lane after filtering character-literal false
  positives, the Hresvelgr call already in L2. The scan covers named direct
  C calls and is a lead for the manual pass over function-pointer dispatch.
- Ghost dialogue: traced the effect callback through GCL 1156 and the
  state-2 dispatch. Decoded terrain 0980 for L11. The octant seam is in the
  ROM. The test case uses decoded floor and heading arithmetic.
- Ghost and Lun: drain/follow completion sends behavior 3 to phase 0, the
  five-entry primary table. The shorter drain/follow table belongs to phase 2.
  All four CCD3 forms and all three 680E forms supply a positive `-P` divisor.
- `Ghost_NoOp` (08095574) has no branch reference or embedded ROM word with
  either Thumb address spelling. It is covered by D3's general never-called class.

## Open leads

- `Ghoul_SelectRetreatRoutePoint` (0808AF38): skip-current-waypoint branch
  +0x10C jumps past the pointer advance at +0x120, so an eligible current
  point causes the remaining scan to reread it and fall back to random.
  The call from `Ghoul_BeginAlternateRoute` has no known caller. The other
  branch, via `Ghoul_UpdateProbeApproach` and `Bat_UpdateProbeReaction`,
  lacks an ordinary-play replay. Resolve whether a shipped Ghoul can
  enter primary behavior 15 with a later eligible route point.
- `Slime_ResolveBodyContact` (0808E2CC): angles 224–255 round into quarter
  4 and miss the four-case displacement switch. The bit-0x800 source is a
  moving puzzle block's step collider. Check a shipped block and Slime
  collision at that bearing before asserting ordinary reachability.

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
- 080297E8 `src/bosses/nidhoggr/duel.c`
- 080427FC `src/bosses/count/contact_actor_display.c`
- 08042E18 `src/bosses/count/ContactActor_UpdateTracking.c`
- 08042F44 `src/bosses/count/ContactActor_UpdateRoaming.c`
- 0804331C `src/bosses/count/ContactActor_UpdateRandomWalk.c`
- 080434A8 `src/bosses/count/ContactActor_UpdateBurst.c`
- 08043620 `src/bosses/count/ContactActor_UpdateReaction.c`
- 0804373C `src/bosses/count/ContactActor_UpdateRetreat.c`
- 08043A50 `src/bosses/count/ContactActor_UpdateAwaitHide.c`
- 08043A98 `src/bosses/count/ContactActor_UpdateInactive.c`
- 08043ACC `src/bosses/count/ContactActorPool_Update.c`
- 08043C24 `src/bosses/count/ContactActorPool_Destroy.c`
- 08043C4C `src/bosses/count/ContactActorPool_Initialize.c`
- 08043CE0 `src/bosses/count/ContactActorPool_Create.c`
- 08043D2C `src/bosses/count/ContactActorPool_Start.c`
- 08043F5C `src/bosses/count/ContactActorPool_RequestClear.c`
- 08043F64 `src/bosses/count/CountBats_ApplyHealthContact.c`
- 08043FAC `src/bosses/count/CountBats_IgnoreResourceContact.c`
- 08043FB0 `src/bosses/count/CountBats_InitializeSlot.c`
- 08044118 `src/bosses/count/CountBats_DestroySlot.c`
- 0804413C `src/bosses/count/CountBats_HideSlot.c`
- 08044174 `src/bosses/count/CountBats_SetDirectionalSequence.c`
- 080441CC `src/bosses/count/CountBats_UpdateIdle.c`
- 080441D0 `src/bosses/count/CountBats_UpdateAdvance.c`
- 08044290 `src/bosses/count/CountBats_UpdateTracking.c`
- 0804437C `src/bosses/count/CountBats_UpdateCharge.c`
- 08044480 `src/bosses/count/CountBats_UpdateReaction.c`
- 08044594 `src/bosses/count/CountBats_Update.c`
- 080447AC `src/bosses/count/CountBats_Destroy.c`
- 080447D4 `src/bosses/count/CountBats_Initialize.c`
- 08044814 `src/bosses/count/CountBats_Create.c`
- 08044854 `src/bosses/count/CountBats_SpawnCharge.c`
- 08044934 `src/bosses/count/CountBats_SpawnPairedAdvance.c`
- 08044AD4 `src/bosses/count/CountBats_SpawnPairedAdvanceCount.c`
- 08045D18 `src/bosses/nidhoggr/duel_minions.c`
- 08046880 `src/bosses/nidhoggr/duel_orbs.c`
- 08047F68 `src/bosses/nidhoggr/duel_bursts.c`
- 08084F44 `src/monsters/bat.c`
- 08085D58 `src/monsters/ghoul_states.c`
- 08086C1C `src/monsters/bat_restore.c`
- 08089168 `src/monsters/ghoul.c`
- 0808E208 `src/monsters/slime.c`
- 08091E54 `src/monsters/bee.c`
- 08095574 `src/monsters/ghost.c`
- 0809AE0C `src/monsters/lun.c`
- 0809ED00 `src/monsters/crow.c`
