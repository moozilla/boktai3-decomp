# Source port coverage frontier

Tags: #port #coverage #tooling #scripts #actors

2,480 functions have no ROM agreement and no port entry in the ledger, or are entered on the port only and proven dead in the ROM (69; [dead_code.py](../tools/portcov/dead_code.py)).
52 need an original body in the port build before a recipe can earn coverage.
Each group assigns a function to one candidate recipe. Counts are potential gains and need a replay.
A creator witness is the shortest strict replay that entered the attributed creator on both engines.
A code address load or table edge shows a possible callback. A door route is static and may require flags, an item, or a fight.
“Never called” means the scan found no inbound branch, recorded pointer, or known creator, or the function belongs to a reviewed dead-code group whose only callers are each other or sit behind a reviewed condition that never holds (docs/BUGS.md).
An empty caller or creator indicates missing static evidence.

| Class | Functions |
|---|---:|
| never called | 1,180 |
| needs real play | 799 |
| near a save | 379 |
| needs a peer or hardware | 107 |
| stageable | 15 |

## Port entries awaiting ROM agreement

700 entered originals still need a strict witness. Each listed recipe reaches the most gaps on the port for its unit.
Find the individual functions in [ledger.tsv](ledger.tsv) by filtering to rows with a port recipe and an empty ROM agreement cutoff.

| Category | Unit | Functions awaiting agreement | Port recipe and its entries |
|---|---|---:|---|
| Libraries | RFU SDK 1024 | 62 | `auto/crossover-rfu-decline` (62) |
| Link and wireless | Wireless game items and display (tentative) | 41 | `auto/crossover-rfu-combat` (39) |
| Link and wireless | Wireless connection controller | 27 | `auto/crossover-rfu-signal-loss` (22) |
| Bosses | Ratatosk | 25 | `auto/staged-ratatosk-scene-commands` (23) |
| Effects and presentation | Large scene animation controller (tentative) | 22 | `auto/pilot-nidhoggr-deck-flyby` (21) |
| Link and wireless | Wireless trade and selection menu (tentative) | 22 | `auto/crossover-rfu-combat` (22) |
| Effects and presentation | Scene effect | 17 | `auto/crossover-rfu-fruit` (17) |
| Player | Player | 16 | `auto/crossover-rfu-form` (4) |
| Link and wireless | RFU manager | 15 | `auto/crossover-rfu-signal-loss` (15) |
| Link and wireless | Link selection | 14 | `auto/bike-race-cable-peer` (14) |
| Scene actors and NPCs | State actor kind 086121C4 (tentative) | 14 | `auto/staged-npc-story-states` (9) |
| Effects and presentation | Fragment burst | 13 | `auto/crossover-rfu-local-defeat` (13) |

## Highest-yield groups

Filter [frontier.tsv](frontier.tsv) to available original bodies and sort by group rank for the complete recipe queue.

### 1. Player · 88 candidates

Player / Player. Needs real play.
Closest recorded recipe is `staged/2FA5`.
Replay the nearest reached call site `Player_BeginDirectionalCue` and vary the input or state guarding the missing path.
Entries to check include `Player_RollModifierBonus` (0813E324), `Player_GetTargetFlag7Bonus` (0813E35C), `Player_GetTargetFlag8Bonus` (0813E374), `Player_GetTargetFlag9Bonus` (0813E38C).
TSV group `needs real play / Player / staged/2FA5 at 08158F04`.

### 2. Player · 32 candidates

Player / Player. Near a save.
`auto/pilot-vanargand-first-break` entered `Player_Create` on both engines with agreement through poll 1,496.
Start with `bank/0000` and reach scene 2201. Route `2201`.
Trigger `Player` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `904`, `1003`, `1682`, `3835`, `6549`, `6587`, `6615`.
Entries to check include `Player_IsActionBlocked` (0813B318), `Player_CallEventScript` (0813B374), `Player_CallCompletionScript` (0813B3CC), `Player_ModifyValueByRemainingLife` (0813E208).
TSV group `near a save / Player / F5EB`.

### 3. RFU SDK 1024 · 25 candidates

Libraries / RFU SDK 1024. Needs a peer or hardware.
Closest recorded recipe is `auto/crossover-rfu-adapter`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Entries to check include `STWI_send_SP_StartREQ` (08244378), `STWI_send_SP_PollingREQ` (0824439C), `STWI_send_SP_EndREQ` (082443C0), `STWI_send_CP_StartREQ` (082443E4).
TSV group `needs a peer or hardware / RFU SDK 1024 / auto/crossover-rfu-adapter at 08223BC0`.

### 4. Player · 25 candidates

Player / Player. Needs real play.
Trace the first missing state or caller and record the input that selects it.
Entries to check include `PlayerCue_UpdateSetupSequence` (081481E4), `Player_UpdateWaveringMovement` (08148318), `Player_UpdateDirectionRecovery` (08148608), `Player_UpdateTimedMovementRecovery` (081487B4).
TSV group `needs real play / Player / unattributed`.

### 5. Axe · 24 candidates

Monsters / Axe. Near a save.
`auto/pilot-axe-fade-attack-cycle` entered `Axe_Create` on both engines with agreement through poll 32,428.
Start with `auto/axe-3998-sword-and-orbit` and reach scene 3998. Route `3998`.
Trigger `Axe` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1626`, `1627`.
Entries to check include `Axe_OnSecondaryColliderContact` (080F757C), `Axe_OnAnimationReset` (080F9374), `Axe_UpdateTurnAnimation` (080F93E0), `Axe_UpdateWaitingAnimation` (080F9694).
TSV group `near a save / Axe / 2D30`.

### 6. Wireless connection controller · 23 candidates

Link and wireless / Wireless connection controller. Needs a peer or hardware.
Closest recorded recipe is `auto/crossover-rfu-adapter`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Entries to check include `WirelessController_SetLocalInput` (080341B0), `WirelessController_RebuildAvailablePeerList` (08034270), `Wireless_StartParentSearch` (08034CA0), `Wireless_SelectParentFromInput` (08034E18).
TSV group `needs a peer or hardware / Wireless connection controller / auto/crossover-rfu-adapter at 080364C0`.

### 7. Hresvelgr · 18 candidates

Bosses / Hresvelgr. Near a save.
`auto/bank0023-continue` entered `Hresvelgr_Create` on both engines with agreement through poll 1,841.
Start with `bank/0023` and reach scene 3588. Route `3588`.
Trigger `Hresvelgr` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1681`, `6409`, `12942`.
Entries to check include `Hresvelgr_SelectPlayerAnimation` (0819BF34), `Hresvelgr_OnBodyContact` (0819C0D0), `Hresvelgr_UpdateTerrainManeuver` (0819D4D8), `Hresvelgr_UpdateOpeningAttackCycle` (0819DAB4).
TSV group `near a save / Hresvelgr / C077`.

### 8. Player cue · 18 candidates

Player / Player cue. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `PlayerCue_Dispatch` and vary the input or state guarding the missing path.
Entries to check include `PlayerCue_UpdateAim` (08151484), `PlayerCue_UpdateRunTo` (081516C0), `PlayerCue_UpdateRunOverlay` (0815196C), `Player_UpdateThreePhaseBaseAnimationAction` (08151988).
TSV group `needs real play / Player cue / bank/0000 at 0815D6B0`.

### 9. Armor · 17 candidates

Monsters / Armor. Near a save.
`auto/armor-3466-straight-approach` entered `Armor_Create` on both engines with agreement through poll 2,245.
Start with `bank/0005` and reach scene 2803 (Last corridor before the seal). Route `2803`.
Trigger `Armor` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1628`, `1629`, `1630`, `1631`, `1632`, `1633`, `1634`, `1635`.
Entries to check include `Armor_SpawnPairedProjectiles` (0818573C), `Armor_UpdatePairedProjectileAttack` (081857E0), `Armor_UpdateAction30` (08185E30), `Armor_UpdateFacingAction32` (08185F44).
TSV group `near a save / Armor / E043`.

### 10. Skeleton · 16 candidates

Monsters / Skeleton. Near a save.
`auto/pilot-skeleton-3232-fight` entered `Skeleton_Create` on both engines with agreement through poll 3,653.
Start with `bank/0003` and reach scene 2744 (Level-up lesson). Route `2744`.
Trigger `Skeleton` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1510`, `1511`, `1512`, `1513`, `1514`, `1515`, `1516`, `1517`.
Entries to check include `Skeleton_InitializeCategoryProfile` (080B7350), `Skeleton_UpdateScriptWaitState` (080B911C), `SceneActorReaction_TickQueuedContact` (080BA13C), `Skeleton_ShedBones` (080BA268).
TSV group `near a save / Skeleton / AD03`.

### 11. Singleton Slot7 · 16 candidates

Bosses / Vanargand head. Near a save.
`auto/vanargand-head-ending-outcome` entered `VanargandHead_Create` on both engines with agreement through poll 4,169.
Start with `bank/0070` and reach scene 6165. Route `6165`.
Trigger `Singleton Slot7` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `6313`, `6314`, `6587`.
Entries to check include `VanargandHead_UpdateEndingIdle` (081EEE30), `VanargandHead_UpdateFinalIdle` (081EEEBC), `VanargandHead_EnterIdleState` (081EF14C), `VanargandHead_EnterAlternateMovementState` (081EF1F4).
TSV group `near a save / Vanargand head / 5856`.

### 12. Linked effect · 16 candidates

Effects and presentation / Linked effect. Needs real play.
Closest recorded recipe is `bank/0021`.
Replay the nearest reached call site `Armor_DispatchBehaviorUpdate` and vary the input or state guarding the missing path.
Entries to check include `ActorEffect_OrientFromPositions` (0812A558), `LinkedEffect_ApplyVariant` (0812A60C), `ActorEffect_InitColliders` (0812A660), `LinkedEffect_UpdateColliders` (0812A760).
TSV group `needs real play / Linked effect / bank/0021 at 08186BF8`.

### 13. PlayerBurst_Create · 16 candidates

Player / Player burst. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `PlayerContact_UpdateThresholdEvent` and vary the input or state guarding the missing path.
Entries to check include `PlayerBurst_SetStateCallback` (0815F7E0), `PlayerOrbitEffect_UpdateParticle` (0815F7F4), `PlayerBurst_UpdateParticle` (0815F8F8), `PlayerOrbitEffect_SpawnParticle` (0815F934).
TSV group `needs real play / Player burst / 0816033C`.

### 14. Link player · 15 candidates

Link and wireless / Link player. Needs real play.
Closest recorded recipe is `staged/2FA5`.
Replay the nearest reached call site `Player_BeginDirectionalCue` and vary the input or state guarding the missing path.
Entries to check include `LinkPlayer_EmitConvergingParticle` (082392E8), `LinkPlayer_EmitStatusParticles` (08239D38), `LinkPlayer_FlushPendingEffects` (08239E6C), `ActorEffect_TestStatusFlags` (0823A550).
TSV group `needs real play / Link player / staged/2FA5 at 08158F04`.

### 15. ActorGlyphTrail_Create · 14 candidates

Scene actors and NPCs / Actor glyph trail. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `PlayerCue_Dispatch` and vary the input or state guarding the missing path.
Entries to check include `ActorGlyphTrail_SetState` (082377A8), `ActorGlyphTrail_UpdateAnchor` (082377B8), `ActorGlyphTrail_UpdateParticles` (08237938), `ActorGlyphTrail_EmitParticle` (08237A28).
TSV group `needs real play / Actor glyph trail / 08237E7C`.

### 16. Radial burst effect · 14 candidates

Effects and presentation / Radial burst effect. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `Player_UpdateActionModeMovement` and vary the input or state guarding the missing path.
Entries to check include `RadialBurstEffect_DrainEnergyAndStartCue` (08235DB0), `RadialBurstEffect_UpdateRisingParticle` (08235E20), `CallbackGroup_EmitAtPosition` (08235EE0), `RadialBurstEffect_UpdateBurstParticle` (08236024).
TSV group `needs real play / Radial burst effect / bank/0000 at 0815788C`.

### 17. Vanargand · 13 candidates

Bosses / Vanargand. Near a save.
`auto/pilot-vanargand-first-break` entered `Vanargand_Create` on both engines with agreement through poll 1,496.
Start with `bank/0001` and reach scene 6554 (Sabata's dream: Vanargand). Route `6554`.
Trigger `Vanargand` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `6160`, `6437`, `6557`, `13052`.
Entries to check include `Vanargand_UpdateMode13` (081A7614), `VanargandPair_RunSelectionScript` (081A7664), `Vanargand_UpdateVariantEntry` (081A8378), `Vanargand_UpdateTimedAlternateTransition` (081A8888).
TSV group `near a save / Vanargand / 7C56`.

### 18. Bee · 11 candidates

Monsters / Bee. Near a save.
`auto/pilot-continuous` entered `Bee_Create` on both engines with agreement through poll 430,181.
Start with `auto/axe-3998-sword-and-orbit` and reach scene 3905. Route `3905`.
Trigger `Bee` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1557`, `1558`, `1559`.
Entries to check include `Bee_ResetIdleAnimation` (080921B0), `Bee_ReturnToPlayerWhenStopped` (08092814), `Bee_StartMoveToBody` (080929A4), `Bee_ResetRoute` (08092BD4).
TSV group `near a save / Bee / E131`.

### 19. Ghoul · 11 candidates

Monsters / Ghoul. Near a save.
`auto/pilot-white-forest-vorn-dark-fang` entered `Ghoul_Create` on both engines with agreement through poll 2,295.
Start with `bank/0002` and reach scene 2698 (Opening cell / first chest tutorial). Route `2698`.
Trigger `Ghoul` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1496`, `1497`, `1498`, `1499`, `1500`.
Entries to check include `Ghoul_UpdateDeathAnimation` (08086AFC), `Ghoul_UpdateDisplacementRecovery` (08089168), `Ghoul_UpdateDiscThrow` (08089340), `Ghoul_ResumeDelayedChase` (080898FC).
TSV group `near a save / Ghoul / 05A5`.

### 20. Golem · 11 candidates

Monsters / Golem. Near a save.
`auto/pilot-pirate-green-key-sword` entered `Golem_Create` on both engines with agreement through poll 26,312.
Start with `auto/b26` and reach scene 3373 (Clay Golem first-appearance room). Route `3373`.
Trigger `Golem` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1506`, `1507`, `1508`, `9737`.
Entries to check include `Golem_ResetCombatState` (080C4F9C), `Golem_ClearControlFlag` (080C515C), `Golem_UpdateRevivalReturn` (080C5F60), `Golem_UpdateRevival` (080C6010).
TSV group `near a save / Golem / 98EC`.

### 21. Grid Attack Actor · 11 candidates

Scene actors and NPCs / Grid attack actor (tentative). Near a save.
`auto/nidhoggr-4915-deep-grid` entered `NidhoggrDuel_Create` on both engines with agreement through poll 1,580.
Start with `bank/0046` and reach scene 4915. Route `4915`.
Trigger `Grid Attack Actor` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `4339`, `4862`, `4918`, `6425`.
Entries to check include `NidhoggrDuel_OnBodyCollision` (08029904), `NidhoggrDuel_UpdateIdleState` (0802A758), `NidhoggrDuel_UpdateAnimationNineState` (0802A7A8), `NidhoggrDuel_UpdateRandomAnimationState` (0802A8CC).
TSV group `near a save / Grid attack actor (tentative) / 917F`.

### 22. ActionFlashBurst_Create · 11 candidates

Effects and presentation / Action flash. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `Player_UpdateActionModeMovement` and vary the input or state guarding the missing path.
Entries to check include `ActionFlashBurst_RemoveGlowSprite` (0823669C), `ActionFlashBurst_InitGlowSprite` (082366A8), `TimedSprite_UpdateFrames` (0823674C), `ActionFlashBurst_UpdateGlowRise` (08236790).
TSV group `needs real play / Action flash / 08236AD0`.

### 23. Hud · 10 candidates

Menus, HUD and dialogue / HUD. Near a save.
`auto/pilot-vanargand-first-break` entered `Hud_Create` on both engines with agreement through poll 1,496.
Start with `bank/0000` and reach scene 2201. Route `2201`.
Use the native menu or story trigger for registry key `CC28` and record the inputs that select the missing path.
Recorded GCL procedures `1268`, `1271`, `1273`, `6338`.
Entries to check include `SceneHud_RefreshActionKeyframes` (081785F4), `SceneHud_DrawSlotMarkers` (081786A0), `SceneHud_DrawSlotMeter` (0817871C), `SceneHud_RefreshGameplayDisplay` (08178820).
TSV group `near a save / HUD / CC28`.

### 24. Ivy · 10 candidates

Monsters / Ivy. Near a save.
`auto/pilot-continuous` entered `Ivy_Create` on both engines with agreement through poll 430,181.
Start with `auto/b26` and reach scene 3377 (Ivy tutorial passage). Route `3377`.
Trigger `Ivy` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1588`.
Entries to check include `Ivy_OnSecondaryContact` (080ED39C), `Ivy_BeginRelease` (080EDEA8), `Ivy_UpdateRestartFlags` (080EE148), `Ivy_WaitForHold` (080EFEA0).
TSV group `near a save / Ivy / 1744`.

### 25. Mummy · 10 candidates

Monsters / Mummy. Near a save.
`auto/reachability-vorn-hidden-recovery` entered `Mummy_Create` on both engines with agreement through poll 4,287.
Start with `bank/0031` and reach scene 4017. Route `4017`.
Trigger `Mummy` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1502`, `1503`, `1504`.
Entries to check include `Mummy_OnUnusedState` (080D0EB8), `Mummy_UpdateDeath` (080D211C), `Mummy_ResumeRouteAfterRecovery` (080D2194), `Mummy_UpdateDisplacementRecovery` (080D2584).
TSV group `near a save / Mummy / 6913`.

### 26. Actor graphics and basic states (tentative) · 10 candidates

Scene actors and NPCs / Actor graphics and basic states (tentative). Needs real play.
Closest recorded recipe is `auto/count-3247-bat-curtains`.
Replay the nearest reached call site `SceneActorState_DispatchPhaseHandler` and vary the input or state guarding the missing path.
Entries to check include `SceneActorState_Acknowledge` (080236C0), `SceneActorState_AdvanceToState1C` (08023770), `SceneActorState_AdvanceToState1E` (0802383C), `SceneActorState_AdvanceToState24` (080238F8).
TSV group `needs real play / Actor graphics and basic states (tentative) / auto/count-3247-bat-curtains at 08023D5C`.

### 27. Link effect · 10 candidates

Effects and presentation / Link effect. Needs real play.
Closest recorded recipe is `auto/b26`.
Replay the nearest reached call site `PileDriver_InitScheduledAction` and vary the input or state guarding the missing path.
Entries to check include `DirectionalActor_GetForwardPosition` (0819AAF4), `SceneOrbitHazard_SetState` (0819AB64), `SceneOrbitHazard_TransitionIfComplete` (0819AB78), `SceneOrbitHazard_UpdateOrbit` (0819AB90).
TSV group `needs real play / Link effect / auto/b26 at 080592F4`.

### 28. Projectile task · 10 candidates

Effects and presentation / Projectile task. Needs real play.
Closest recorded recipe is `bank/0023`.
Replay the nearest reached call site `TimedEffect_SpawnProjectile` and vary the input or state guarding the missing path.
Entries to check include `ProjectileTask_StartDirectionalAnimation` (081D85F8), `ProjectileTask_StepTimedSequence` (081D873C), `ProjectileTask_StartTimedImpact` (081D8B98), `ProjectileTask_UpdateGrowingImpact` (081D8CF0).
TSV group `needs real play / Projectile task / bank/0023 at 081DA810`.

### 29. SpriteNotice_Create · 10 candidates

Effects and presentation / Scene scheduled effect. Needs real play.
Trace the first missing state or caller and record the input that selects it.
Entries to check include `SceneScheduledEffect_Shutdown` (08122DF0), `SequencedSprite_StepAnimation` (08122DF4), `SceneAnimatedEffect_ReleaseEntry` (08122F38), `SpriteNotice_AllocateSlot` (08122F78).
TSV group `needs real play / Scene scheduled effect / 08122FC4`.

### 30. SolarBomb_Create · 10 candidates

Field objects and hazards / Solar bomb. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `Player_UpdateActionModeMovement` and vary the input or state guarding the missing path.
Entries to check include `SolarBomb_SetState` (08233B60), `SolarBomb_UpdateGather` (08233B78), `SolarBomb_UpdateCountdown` (08233CAC), `MovingEffect_AdvanceLifetime` (0823405C).
TSV group `needs real play / Solar bomb / 08234354`.

### 31. libgcc runtime · 10 candidates

Libraries / libgcc runtime. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `Time_CalculateModifiedJulianDate` and vary the input or state guarding the missing path.
Entries to check include `Libgcc_ConvertDoubleToUint32` (0824930C), `__pack_d` (08249558), `__unpack_d` (082496A0), `__fpadd_parts_dp` (08249778).
TSV group `needs real play / libgcc runtime / bank/0000 at 08229468`.

### 32. Wireless connection controller · 9 candidates

Link and wireless / Wireless connection controller. Needs a peer or hardware.
Closest recorded recipe is `auto/crossover-rfu-adapter`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Entries to check include `WirelessController_RestoreLocalInput` (080341B8), `WirelessController_PollInputExchange` (080341E0), `Wireless_BuildParentUniPacket` (0803559C), `Wireless_ExchangeChildNiPacket` (080362E0).
TSV group `needs a peer or hardware / Wireless connection controller / auto/crossover-rfu-adapter at 080367B4`.

### 33. Ballistic sprite effect · 9 candidates

Effects and presentation / Ballistic sprite effect. Needs real play.
Closest recorded recipe is `bank/0071`.
Replay the nearest reached call site `Modifier_InitFourthSourceEffect` and vary the input or state guarding the missing path.
Entries to check include `SoundDelay_Update` (08138FE0), `BallisticSpriteEffect_UpdateLaunch` (08139028), `BallisticSpriteEffect_UpdateManager` (08139298), `BallisticSpriteEffect_DestroyManager` (081392DC).
TSV group `needs real play / Ballistic sprite effect / bank/0071 at 0811F874`.

### 34. MP2K (m4a) · 9 candidates

Libraries / MP2K (m4a). Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `ply_xcmd` and vary the input or state guarding the missing path.
Entries to check include `ply_xxx` (08231334), `ply_xwave` (08231348), `ply_xtype` (08231390), `ply_xatta` (082313A4).
TSV group `needs real play / MP2K (m4a) / bank/0000 at 08231314`.

### 35. Pursuing actor · 9 candidates

Scene actors and NPCs / Pursuing actor. Needs real play.
Trace the first missing state or caller and record the input that selects it.
Entries to check include `TwinSpriteEffect_EmitTrail` (0812B424), `TimedEffect_UpdateVisibility` (0812B5D0), `SwooshProjectile_RemoveTrailSprites` (0812B610), `SlashEffect_UpdateColliders` (0812B77C).
TSV group `needs real play / Pursuing actor / unattributed`.

### 36. Actor Ensure Controller · 8 candidates

Scene actors and NPCs / Actor animation controller (tentative). Near a save.
`auto/tutorial-1480-otenko-curve` entered `TutorialOtenko_EnsureController` on both engines with agreement through poll 2,244.
Start with `bank/0086` and reach scene 6595. Route `6595`.
Use the native menu or story trigger for registry key `8AAB` and record the inputs that select the missing path.
Recorded GCL procedures `1482`.
Entries to check include `TutorialOtenkoPalette_UpdateFade` (081E3550), `TutorialOtenko_OnControllerIdle` (081E5604), `TutorialOtenko_OnAnimationNoOp` (081E8370), `TutorialOtenko_UpdateFinishingAnimation` (081E9574).
TSV group `near a save / Actor animation controller (tentative) / 8AAB`.

### 37. Ratatosk · 8 candidates

Bosses / Ratatosk. Near a save.
`auto/ratatosk-5965-sword-contact` entered `Ratatosk_Create` on both engines with agreement through poll 1,704.
Start with `bank/0001` and reach scene 6554 (Sabata's dream: Vanargand). Route `6554`.
Trigger `Ratatosk` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1687`, `5968`, `6431`.
Entries to check include `Ratatosk_UpdateLongTimedPose` (081F56F0), `SceneActor_BeginTimedAnimation` (081F5870), `SceneActor_UpdateAnimation33Timer` (081F5A64), `SceneActor_UpdateState28Command` (081F76D8).
TSV group `near a save / Ratatosk / 1E93`.

### 38. SpiralBurst_Create · 8 candidates

Effects and presentation / Spiral burst. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `Player_UpdateActionModeMovement` and vary the input or state guarding the missing path.
Entries to check include `SpiralBurst_SetState` (082343A0), `SpiralBurst_UpdateParticles` (082343B8), `SpiralBurst_OnTaskUpdate` (0823450C), `SpiralBurst_OnTaskDestroy` (08234520).
TSV group `needs real play / Spiral burst / 082347C8`.

### 39. Sword · 8 candidates

Monsters / Sword. Needs real play.
Closest recorded recipe is `auto/pilot-pirate-green-key-sword`.
Replay the nearest reached call site `Ivy_OnChildContact` and vary the input or state guarding the missing path.
Entries to check include `Sword_UpdateHorizontalWaveReturn` (080F4FA8), `Sword_UpdateDepthWaveReturn` (080F508C), `Sword_DecelerateReturn` (080F5170), `Sword_UpdateThrustDelay` (080F54D4).
TSV group `needs real play / Sword / auto/pilot-pirate-green-key-sword at 080F4708`.

### 40. Sword · 8 candidates

Monsters / Sword. Needs real play.
Closest recorded recipe is `staged/DB8D`.
Replay the nearest reached call site `ChildGroup_UpdateAlternatingCallbacks` and vary the input or state guarding the missing path.
Entries to check include `Sword_InitWaveAttack` (080F4CC4), `ActorPhase_BeginLunge` (080F4CFC), `Sword_UpdateHorizontalWaveFlight` (080F4E30), `Sword_UpdateDepthWaveFlight` (080F4EEC).
TSV group `needs real play / Sword / staged/DB8D at 080F40C8`.
