# Grouping-loop sibling inventory, 2026-12-10

Tags: #matching #phase3 #concessions

This inventory lists linked function definitions with a ROM address in each
remaining grouping-loop source unit. `arm-none-eabi-readelf -sW` found the
same defined global function names in the corresponding `build/src` objects.
Local inline helpers are included in the comparisons when they supply the
shared statements. Single-function objects can still have matched siblings
in separate units in the same subsystem.

## BatFlockBat_Wander (08010514)

`src/effects/bat_flock.c`

- `BatFlockBat_Initialize` (0800F9C4)
- `BatFlockBat_Destroy` (0800FA40)
- `BatFlockBat_SetFacingAnim` (0800FA5C)
- `BatFlockBat_UpdateAnimation` (0800FAB8)
- `BatFlockBats_StartStraightAdvance` (0800FC28)
- `BatFlockBats_StartLaunch` (0800FE98)
- `BatFlockBats_StartConvergence` (0801010C)
- `BatFlockBats_StartActorChase` (08010298)
- `BatFlockBats_DispatchCommands` (0801037C)
- `BatFlockBat_Launch` (08010454)
- `BatFlockBat_ApproachTarget` (0801068C)
- `BatFlockBat_ConvergeOnTarget` (08010860)
- `BatFlockBat_Deactivate` (08010A34)
- `BatFlockBat_ChasePlayer` (08010A58)
- `BatFlockBat_AdvanceWithOffset` (08010C10)
- `BatFlockBat_AdvanceStraight` (08010D84)
- `BatFlockBat_HomeToTarget` (08010E44)
- `BatFlock_Update` (08010FD4)
- `BatFlock_Destroy` (080110E8)
- `BatFlock_Initialize` (08011118)
- `BatFlock_CreateTask` (080111A8)

## ClockEvents_Update (080192FC)

`src/system/clock/clock_events.c`

- `ClockEvents_RunScript` (080192D0)
- `ClockEvents_Destroy` (08019470)
- `ClockEvents_Initialize` (08019474)
- `ClockEvents_Create` (080194DC)

## ContactActor_UpdateRetreat (0804373C)

`src/bosses/count/ContactActor_UpdateRetreat.c`

This unit and its object define one ROM function.

## TetherActor_BeginAuxiliaryState (08049364)

`src/objects/coffin/tether_actor.c`

- `TetherActor_InitializeSegments` (080485FC)
- `TetherActor_UpdateSegments` (08048644)
- `TetherActor_RemoveSegments` (08048898)
- `TetherActor_CreateAuxiliarySprite` (080488B8)
- `TetherActor_RemoveAuxiliarySprite` (08048908)
- `TetherActor_UpdateShake` (08048930)
- `TetherActor_EmitDirectionalEffect` (080489A0)
- `TetherActor_EmitRandomEffect` (08048ABC)
- `TetherActor_EmitRingEffects` (08048BA8)
- `TetherActor_EmitPointEffect` (08048CB0)
- `TetherActor_UpdateGlow` (08048D70)
- `TetherActor_BlendPalette` (08048E0C)
- `TetherActor_SelectPalette` (08048EEC)
- `TetherActor_UpdatePalette` (08048F40)
- `TetherActor_UpdateMovingEffects` (08049020)
- `TetherActor_UpdateEffects` (0804914C)
- `TetherActor_SetState` (08049168)
- `TetherActor_SetHeadingEntry` (08049180)
- `TetherActor_SetCardinalEntry` (080491C4)
- `TetherActor_SetEntry` (08049234)
- `TetherActor_ApplyPendingEffect` (08049258)
- `TetherActor_UpdatePendingEffect` (080492A4)
- `TetherActor_TestInteractionPath` (080492B0)
- `TetherActor_SelectInteractionState` (080492F0)
- `TetherActor_AdjustSlopeMovement` (0804945C)
- `TetherActor_ClearInstance` (080497E4)
- `TetherActor_ClearExternalStatus` (080497F0)
- `TetherActor_TestMatchingStatus` (08049818)
- `TetherActor_TestNearbyInteraction` (08049840)
- `TetherActor_SetInteractionTarget` (08049B3C)
- `TetherActor_GetPosition` (08049B6C)
- `TetherActor_CopySampledPosition` (08049B88)
- `TetherActor_IsState` (08049BB8)
- `TetherActor_SetInteractionPathFromScript` (08049BE4)
- `TetherActor_ResetInteraction` (08049C90)
- `TetherActor_RequestPaletteBlend` (08049CB8)
- `TetherActor_CanStartInteraction` (08049CD8)
- `TetherActor_StartInteractionEffect` (08049D4C)
- `TetherActor_IsStateOne` (08049DFC)
- `TetherActor_GetParameter` (08049E24)
- `TetherActor_SetParameter` (08049E48)
- `TetherActor_BeginDetachedState` (08049E64)
- `TetherActor_BeginDisplayPositionState` (08049EBC)
- `TetherActor_GetStatusFlags` (08049F08)
- `TetherActor_TestStatusFlags` (08049F28)
- `TetherActor_GetStatusTag` (08049F54)
- `TetherActor_AddStatusFlags` (08049F78)
- `TetherActor_RemoveStatusFlags` (08049FA8)
- `TetherActor_CopyPosition` (08049FD8)
- `TetherActor_SetPosition` (08049FFC)
- `TetherActor_BeginKindFourStateNine` (0804A06C)
- `TetherActor_BeginKindFourStateTen` (0804A0A4)
- `TetherActor_RequestKindNineAction` (0804A0CC)
- `TetherActor_GetRequestStatus` (0804A118)
- `TetherActor_GetRequestMode` (0804A138)
- `TetherActor_BeginDirectedState` (0804A15C)
- `TetherActor_WriteTransformToScript` (0804A224)
- `TetherActor_SetTransformFromScript` (0804A294)
- `TetherActor_RequestPositionSample` (0804A3AC)
- `TetherActor_StartAuxiliaryState` (0804A3CC)
- `TetherActor_GetSavedKind` (0804A400)
- `TetherActor_GetConfiguredKind` (0804A418)
- `TetherActor_InitKindFromScript` (0804A430)
- `TetherActor_InitInteractionFromScript` (0804A4C8)
- `TetherActor_InitDisplayFromScript` (0804A600)
- `TetherActor_InitBodyFromScript` (0804A700)
- `TetherActor_InitChargeCollider` (0804A8D0)
- `TetherActor_InitSecondaryCollider` (0804A988)
- `TetherActor_InitStateParameters` (0804AA08)
- `TetherActor_AccumulateCharge` (0804AAB4)
- `TetherActor_UpdateChargeDecay` (0804AB40)
- `TetherActor_UpdateInteractionCooldown` (0804AB94)
- `TetherActor_UpdateChargeAndCooldown` (0804ABCC)
- `TetherActor_UpdateSecondaryColliderValues` (0804AC58)
- `TetherActor_OnChargeContact` (0804ACA8)
- `TetherActor_UpdateSampledPosition` (0804AD5C)
- `TetherActor_HandleFlaggedCell` (0804ADE0)
- `TetherActor_UpdateWorldPosition` (0804AF80)
- `TetherActor_TestTerrainTransition` (0804B1CC)
- `TetherActor_SelectNextState` (0804B324)
- `TetherActor_UpdateLockedShake` (0804B43C)
- `TetherActor_UpdateInteractionValue` (0804B58C)
- `TetherActor_UpdateIdleState` (0804B5E4)
- `TetherActor_BlockPlayerAcrossTerrain` (0804B6A4)
- `TetherActor_LimitPlayerDistance` (0804B964)
- `TetherActor_UpdateSecondaryLock` (0804BAE4)
- `TetherActor_UpdateFollowingState` (0804BB30)
- `TetherActor_TestStepPosition` (0804BCD4)
- `TetherActor_TestStepDelta` (0804BE20)
- `TetherActor_TestNearDelta` (0804BEE4)
- `TetherActor_UpdateRoamingState` (0804BF04)
- `TetherActor_UpdateWanderingState` (0804C104)
- `TetherActor_UpdateRecoveryState` (0804C304)
- `TetherActor_UpdateDisplayDeparture` (0804C5B4)
- `TetherActor_UpdateDisplayReturn` (0804C658)
- `TetherActor_UpdateAuxiliaryTransition` (0804C748)
- `TetherActor_UpdateDescendingState` (0804C9C8)
- `TetherActor_UpdateRapidDescendingState` (0804CA94)
- `TetherActor_UpdateBounceReturn` (0804CB4C)
- `TetherActor_UpdateKindNineRecoil` (0804CCB0)
- `TetherActor_UpdatePassiveState` (0804CDE8)
- `TetherActor_UpdateSpecialEntryTransition` (0804CE3C)
- `TetherActor_UpdateSpecialEntryState` (0804CE88)
- `TetherActor_UpdateDirectedEntryTransition` (0804CF08)
- `TetherActor_UpdateDirectedMovement` (0804CF5C)
- `TetherActor_UpdateDirectedState` (0804D094)
- `TetherActor_UpdateReverseDirectedMovement` (0804D120)
- `TetherActor_UpdateReverseDirectedState` (0804D270)
- `TetherActor_Tick` (0804D378)
- `TetherActor_Destroy` (0804D4B0)
- `TetherActor_InitializeFromScript` (0804D500)
- `TetherActor_CreateFromScript` (0804D5CC)

## PileDriverRig_TickRise (08059AC4)

`src/objects/pile_driver/PileDriverRig_TickRise.c`

This unit and its object define one ROM function.

## SceneActorRegistry_UpdateActors (08070FA8)

`src/scene/actor/registry/SceneActorRegistry_UpdateActors.c`

This unit and its object define one ROM function.

## MotionActor_DispatchRequestedState (0811A030)

`src/minigames/coffin_bike/MotionActor_DispatchRequestedState.c`

This unit and its object define one ROM function.

## Player_GetForceDirection (08140F40)

`src/player/movement/Player_GetForceDirection.c`

This unit and its object define one ROM function.

## DarkLoan_CreateHiddenDisplay (081BD854)

`src/ui/town/dark_loan.c`

- `DarkLoan_RelocateMapHeaderCopy` (081BC2BC)
- `DarkLoan_EnableAlternateRenderMode` (081BC2F0)
- `DarkLoan_ShowPrompt` (081BC320)
- `DarkLoan_ResetBackground` (081BC354)
- `DarkLoan_UpdateBalanceDigits` (081BC3B4)
- `DarkLoan_UpdateAdjustmentDigits` (081BC468)
- `DarkLoan_DrawPreview` (081BC5F0)
- `DarkLoan_HideSprites` (081BC664)
- `DarkLoan_SetState` (081BC694)
- `DarkLoan_BeginOpening` (081BC6AC)
- `DarkLoan_FinishOpening` (081BC76C)
- `DarkLoan_BeginAdjustment` (081BC820)
- `DarkLoan_BeginClosing` (081BC980)
- `DarkLoan_ShowCompletionMessage` (081BC9EC)
- `DarkLoan_BeginAlternateOpening` (081BCA74)
- `DarkLoan_HideDisplay` (081BCAF8)
- `DarkLoan_UpdateHidden` (081BCB14)
- `DarkLoan_UpdateOpeningAnimation` (081BCB18)
- `DarkLoan_ConfirmPreview` (081BCB58)
- `DarkLoan_UpdateConfirmation` (081BCBCC)
- `DarkLoan_GetSelectionGroup` (081BCCB0)
- `DarkLoan_UpdateAdjustment` (081BCCD4)
- `DarkLoan_WaitBeforeConfirmation` (081BD084)
- `DarkLoan_WaitAfterConfirm` (081BD118)
- `DarkLoan_WaitBeforeFade` (081BD184)
- `DarkLoan_CloseAfterDelay` (081BD1D0)
- `DarkLoan_UpdateClosing` (081BD23C)
- `DarkLoan_OnUpdate` (081BD2C0)
- `DarkLoan_OnDestroy` (081BD2D4)
- `DarkLoan_StartDisplayScript` (081BD300)
- `DarkLoan_InitializeProcedure` (081BD334)
- `DarkLoan_BuildDisplay` (081BD38C)
- `DarkLoan_GetDefaultRate` (081BD6D8)
- `DarkLoan_InitializeFromScript` (081BD708)
- `DarkLoan_Create` (081BD814)
- `DarkLoan_OpenDisplay` (081BD8E8)

## Otenko_EnterProjectedIdle (081D07D8)

`src/npc/otenko/Otenko_EnterProjectedIdle.c`

This unit and its object define one ROM function.

## TutorialOtenko_ConfigureInteractionChildFromScript (081E9E44)

`src/ui/title/tutorial_otenko.c`

- `TutorialOtenkoPalette_BeginFade` (081E34D0)
- `TutorialOtenkoPalette_UpdateFade` (081E3550)
- `TutorialOtenkoPalette_UpdateFadeAndNotify` (081E36FC)
- `TutorialOtenkoPalette_BeginReverseFade` (081E38C4)
- `TutorialOtenkoPalette_UpdateReverseFade` (081E394C)
- `TutorialOtenko_ProjectAndClampToScreen` (081E3B6C)
- `TutorialOtenko_TryInteraction` (081E3C60)
- `TutorialOtenko_SelectNearestInteraction` (081E3F38)
- `TutorialOtenko_SetInteractionControlFlag` (081E4174)
- `TutorialOtenko_RestoreSavedAnimationPlayback` (081E4188)
- `TutorialOtenko_UpdateScaleGrowth` (081E41B0)
- `TutorialOtenko_ArmRestIdleTransition` (081E41EC)
- `TutorialOtenko_UpdateIdleWait` (081E42C4)
- `TutorialOtenko_UpdateIdlePhaseRestoration` (081E43E8)
- `TutorialOtenko_BeginInteractionSoundSequence` (081E44D4)
- `TutorialOtenko_InitInteractionSoundDelay` (081E44F8)
- `TutorialOtenko_UpdateInteractionSoundDelay` (081E4518)
- `TutorialOtenko_BeginAnimationPhaseOne` (081E4560)
- `TutorialOtenko_BeginAnimationPhaseTwo` (081E4600)
- `TutorialOtenko_BeginAnimationPhaseThree` (081E46A0)
- `TutorialOtenko_BeginAnimationPhaseFour` (081E4740)
- `TutorialOtenko_BeginAnimationPhaseFive` (081E47E0)
- `TutorialOtenko_BeginAnimationPhaseSix` (081E4880)
- `TutorialOtenko_BeginAnimationPhaseSeven` (081E4920)
- `TutorialOtenko_BeginAnimationPhaseEight` (081E49C0)
- `TutorialOtenko_BeginScriptedAnimationPhaseNine` (081E4A60)
- `TutorialOtenko_SetAnimationPhase` (081E4B0C)
- `TutorialOtenko_BeginAnimationPhaseTen` (081E4BD4)
- `TutorialOtenko_BeginAnimationPhaseEleven` (081E4C74)
- `TutorialOtenko_BeginCompletionAnimation` (081E4D14)
- `TutorialOtenko_BeginCurveToPosition` (081E4DB4)
- `TutorialOtenko_BeginCurveToRest` (081E4EDC)
- `TutorialOtenko_BeginScriptedCurve` (081E4FB0)
- `TutorialOtenko_SetFacingAndIdle` (081E5098)
- `TutorialOtenko_BeginFadeAnimation` (081E51A4)
- `TutorialOtenko_BeginReverseFadeAnimation` (081E5264)
- `TutorialOtenko_BeginHide` (081E5324)
- `TutorialOtenko_BeginPositionedEffect` (081E53C4)
- `TutorialOtenko_BeginRadialBurst` (081E54C0)
- `TutorialOtenko_GetFacingDirection` (081E5560)
- `TutorialOtenko_SetSpritePriorityFromScript` (081E5594)
- `TutorialOtenko_SetPreviousAnimationStateFromScript` (081E55CC)
- `TutorialOtenko_OnControllerIdle` (081E5604)
- `TutorialOtenko_OnInteractionChildUpdate` (081E5608)
- `TutorialOtenko_OnInteractionChildDelay` (081E5648)
- `TutorialOtenko_OnInteractionChildRelease` (081E574C)
- `TutorialOtenko_OnEffectChildPaletteInit` (081E57A8)
- `TutorialOtenko_UpdateRotatingAnimation` (081E57EC)
- `TutorialOtenko_UpdateAppearanceAnimation` (081E59CC)
- `TutorialOtenko_UpdateCompactEntryAnimation` (081E5C4C)
- `TutorialOtenko_UpdateProjectedEntryAnimation` (081E5ED4)
- `TutorialOtenko_UpdateSilentProjectedEntryAnimation` (081E6150)
- `TutorialOtenko_UpdateShadowedRestAnimation` (081E63C4)
- `TutorialOtenko_UpdateLargeRestAnimation` (081E6604)
- `TutorialOtenko_HideAndResetChildren` (081E682C)
- `TutorialOtenko_MoveAlongCurveToRest` (081E692C)
- `TutorialOtenko_MoveAlongScriptedCurve` (081E6E0C)
- `TutorialOtenko_MoveTowardTarget` (081E728C)
- `TutorialOtenko_UpdateFadeAnimation` (081E78F4)
- `TutorialOtenko_UpdateReverseFadeAnimation` (081E7AA0)
- `TutorialOtenko_UpdateNotifyingAnimation` (081E7C3C)
- `TutorialOtenko_InitPaletteEffectPose` (081E7DFC)
- `TutorialOtenko_UpdateBlinkBurstDisappearance` (081E7F80)
- `TutorialOtenko_OnAnimationNoOp` (081E8370)
- `TutorialOtenko_UpdateRotatingAnimation2` (081E8374)
- `TutorialOtenko_UpdateRotatingAnimation3` (081E85B8)
- `TutorialOtenko_UpdateRotatingAnimation4` (081E87FC)
- `TutorialOtenko_UpdateRotatingAnimation5` (081E8A40)
- `TutorialOtenko_UpdateRotatingAnimation6` (081E8C84)
- `TutorialOtenko_UpdateRotatingAnimation7` (081E8EA8)
- `TutorialOtenko_UpdateRotatingAnimation8` (081E90EC)
- `TutorialOtenko_UpdateRotatingAnimation9` (081E9330)
- `TutorialOtenko_UpdateFinishingAnimation` (081E9574)
- `TutorialOtenko_UpdateRotatingGrowth` (081E97D4)
- `TutorialOtenko_UpdateRotatingShrink` (081E98E0)
- `TutorialOtenko_UpdateShadowlessFadeAnimation` (081E99EC)
- `TutorialOtenko_UpdateInactiveAnimation` (081E9BA0)
- `TutorialOtenko_UpdateRegionChildren` (081E9BA4)
- `TutorialOtenko_UpdateMotionPhase` (081E9C9C)
- `TutorialOtenko_DispatchAnimationPhase` (081E9CEC)
- `TutorialOtenko_UpdateInteractionMode` (081E9D10)
- `TutorialOtenko_CheckResourceLifetime` (081E9D3C)
- `TutorialOtenko_UpdateController` (081E9D84)
- `TutorialOtenko_DestroyController` (081E9DE4)
- `TutorialOtenko_ConfigureFromScript` (081EA1C0)
- `TutorialOtenko_InitializeController` (081EA4DC)
- `TutorialOtenko_RequestControllerRemoval` (081EA71C)
- `TutorialOtenko_EnsureController` (081EA730)
- `TimeDisplay_GetLightPhaseGroup` (081EA78C)
- `TimeDisplay_GetCurrentMonth` (081EA7CC)
- `TimeDisplay_InitBackgrounds` (081EA7F0)
- `TimeDisplay_InitAnimatedObjects` (081EA8A8)
- `TimeDisplay_HideAnimatedObjects` (081EA9B4)
- `TimeDisplay_RemoveAnimatedObjects` (081EAA20)
- `TimeDisplay_SetSelectionKeyframe` (081EAA80)
- `TutorialOtenko_HideAuxiliarySprites` (081EAAAC)
- `TutorialOtenko_UpdatePairedSpriteAnimation` (081EAAE4)

## Palette_ApplyObjectFade (08217430)

`src/engine/video/palette/Palette_ApplyObjectFade.c`

This unit and its object define one ROM function.

## ResourceRegistry_AllocateEntry (0821A184)

`src/engine/resource_registry.c`

- `ResourceRegistry_FindEntry` (0821A1C8)
- `ResourceRegistry_Initialize` (0821A20C)
- `ResourceRegistry_ClearEntries` (0821A218)
- `ResourceRegistry_RegisterResource` (0821A284)
- `ResourceRegistry_UnregisterResource` (0821A2AC)
- `ResourceRegistry_GetResource` (0821A2C4)

## Random_InitValueTable (082210B8)

`src/engine/video/anim/Random_InitValueTable.c`

This unit and its object define one ROM function.
