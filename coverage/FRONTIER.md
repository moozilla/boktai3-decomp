# Source port coverage frontier

Tags: #port #coverage #tooling #scripts #actors

3,008 functions have no ROM agreement and no port entry in the ledger, or are entered on the port only and proven dead in the ROM (8; [dead_code.py](../tools/portcov/dead_code.py)).
33 need an original body in the port build before a recipe can earn coverage.
Each group assigns a function to one candidate recipe. Counts are potential gains and need a replay.
A creator witness is the shortest strict replay that entered the attributed creator on both engines.
A code address load or table edge shows a possible callback. A door route is static and may require flags, an item, or a fight.
“Never called” means the scan found no inbound branch, recorded pointer, or known creator, or the function belongs to a reviewed dead-code group whose only callers are each other.
An empty caller or creator indicates missing static evidence.

| Class | Functions |
|---|---:|
| needs real play | 1,338 |
| never called | 740 |
| near a save | 485 |
| needs a peer or hardware | 377 |
| stageable | 68 |

## Port entries awaiting ROM agreement

21 entered originals still need a strict witness. Each listed recipe reaches the most gaps on the port for its unit.
Find the individual functions in [ledger.tsv](ledger.tsv) by filtering to rows with a port recipe and an empty ROM agreement cutoff.

| Category | Unit | Functions awaiting agreement | Port recipe and its entries |
|---|---|---:|---|
| Link and wireless | Link score panel | 6 | `actor/3960` (6) |
| Link and wireless | Link record panel | 3 | `actor/30AC` (3) |
| Link and wireless | Link session | 3 | `actor/33FF` (2) |
| Hardware, time and save | Solar | 2 | `auto/lane9-solar-exposure-timestamp` (2) |
| Menus, HUD and dialogue | Save menu | 2 | `actor/3960` (2) |
| Link and wireless | Link lobby panel | 1 | `actor/33FF` (1) |
| Monsters | Ivy | 1 | `actor/DB8D` (1) |
| Scene actors and NPCs | Scene actor reaction | 1 | `actor/0AC7` (1) |
| Scene actors and NPCs | Scripted message actor 08612344 (tentative) | 1 | `actor/C281` (1) |
| Scene actors and NPCs | State actor kind 086121C4 (tentative) | 1 | `actor/C281` (1) |

## Highest-yield groups

Filter [frontier.tsv](frontier.tsv) to available original bodies and sort by group rank for the complete recipe queue.

### 1. Player · 76 candidates

Player / Player. Needs real play.
Trace the first missing state or caller and record the input that selects it.
Entries to check include `Player_AddEventFlags` (0813B3AC), `Player_RollModifierBonus` (0813E324), `Player_GetTargetFlag7Bonus` (0813E35C), `Player_GetTargetFlag8Bonus` (0813E374).
TSV group `needs real play / Player / unattributed`.

### 2. RFU SDK 1024 · 46 candidates

Libraries / RFU SDK 1024. Needs a peer or hardware.
Closest recorded recipe is `auto/lane9-rfu-cancel`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Entries to check include `STWI_read_status` (082440D8), `STWI_send_ResetREQ` (0824419C), `STWI_send_LinkStatusREQ` (082441C0), `STWI_send_SystemStatusREQ` (08244208).
TSV group `needs a peer or hardware / RFU SDK 1024 / auto/lane9-rfu-cancel at 08223BC0`.

### 3. Link player · 43 candidates

Link and wireless / Link player. Needs real play.
Trace the first missing state or caller and record the input that selects it.
Entries to check include `Player_DestroySixParticleEffects` (08239130), `Player_InitSixParticleEffects` (08239150), `Player_UpdateConvergingParticles` (082391A8), `LinkPlayer_EmitConvergingParticle` (082392E8).
TSV group `needs real play / Link player / unattributed`.

### 4. Wireless connection controller · 42 candidates

Link and wireless / Wireless connection controller. Needs a peer or hardware.
Closest recorded recipe is `bank/0086`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Entries to check include `WirelessController_ResetPeerExchange` (08034178), `WirelessController_SetLocalInput` (080341B0), `WirelessController_ConsumePeerRefreshRequest` (08034240), `WirelessController_RebuildAvailablePeerList` (08034270).
TSV group `needs a peer or hardware / Wireless connection controller / bank/0086 at 08033E18`.

### 5. Player · 41 candidates

Player / Player. Near a save.
`auto/tether-ring-3107-box-edge` entered `Player_Create` on both engines with agreement through poll 1,540.
Start with `bank/0000` and reach scene 2201. Route `2201`.
Trigger `Player` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `904`, `1003`, `1682`, `3835`, `6549`, `6587`, `6615`.
Entries to check include `Player_IsActionBlocked` (0813B318), `Player_CallEventScript` (0813B374), `Player_CallCompletionScript` (0813B3CC), `Player_GetSelectedSlotActionScale` (0813B3E8).
TSV group `near a save / Player / F5EB`.

### 6. Player · 36 candidates

Player / Player. Needs real play.
Closest recorded recipe is `staged/2FA5`.
Replay the nearest reached call site `Player_BeginDirectionalCue` and vary the input or state guarding the missing path.
Entries to check include `LinkPlayer_SetScaledDirectionalVelocity` (08238300), `Player_SetSecondaryActionFlags` (08238450), `Player_GetSecondaryActionFlags` (08238460), `Player_StopLocalActionSounds` (082384C8).
TSV group `needs real play / Player / staged/2FA5 at 08158F04`.

### 7. Wireless Game Restart Session · 31 candidates

Link and wireless / Wireless game items and display (tentative). Needs a peer or hardware.
Start with `bank/0086` and reach scene 6595. Route `6595`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Recorded GCL procedures `1656`.
Entries to check include `WirelessGame_GetRoundCount` (080397AC), `WirelessGame_InitDisplayAndLinkCallbacks` (08039834), `WirelessGame_RestartSession` (08039870), `WirelessGameItem_SetRandomArcVelocity` (08039920).
TSV group `needs a peer or hardware / Wireless game items and display (tentative) / 8D63`.

### 8. Player · 30 candidates

Player / Player. Needs real play.
Closest recorded recipe is `staged/1488`.
Replay the nearest reached call site `EffectGroup_UpdatePrimaryParts` and vary the input or state guarding the missing path.
Entries to check include `Player_UpdateActionFacingSide` (08238238), `Player_SetAnimationIndex` (08238280), `Player_SetTetherMode` (082383D4), `Player_PlayLocalSong` (08238470).
TSV group `needs real play / Player / staged/1488 at 08231EF8`.

### 9. Actor graphics and basic states (tentative) · 25 candidates

Scene actors and NPCs / Actor graphics and basic states (tentative). Needs real play.
Closest recorded recipe is `auto/count-3247-bat-curtains`.
Replay the nearest reached call site `SceneActorState_DispatchPhaseHandler` and vary the input or state guarding the missing path.
Entries to check include `SceneActors_SpawnGrabParticles` (08022694), `SceneActorState_Acknowledge` (080236C0), `SceneActorState_AdvanceToState1C` (08023770), `SceneActorState_AdvanceToState1E` (0802383C).
TSV group `needs real play / Actor graphics and basic states (tentative) / auto/count-3247-bat-curtains at 08023D5C`.

### 10. Axe · 24 candidates

Monsters / Axe. Near a save.
`auto/pilot-axe-3998-fight` entered `Axe_Create` on both engines with agreement through poll 33,331.
Start with `auto/axe-3998-sword-and-orbit` and reach scene 3998. Route `3998`.
Trigger `Axe` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1626`, `1627`.
Entries to check include `Axe_OnSecondaryColliderContact` (080F757C), `Axe_OnAnimationReset` (080F9374), `Axe_UpdateTurnAnimation` (080F93E0), `Axe_UpdateWaitingAnimation` (080F9694).
TSV group `near a save / Axe / 2D30`.

### 11. Hresvelgr · 23 candidates

Bosses / Hresvelgr. Near a save.
`auto/bank0023-continue` entered `Hresvelgr_Create` on both engines with agreement through poll 1,841.
Start with `bank/0023` and reach scene 3588. Route `3588`.
Trigger `Hresvelgr` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1681`, `6409`, `12942`.
Entries to check include `Hresvelgr_SelectPlayerAnimation` (0819BF34), `Hresvelgr_OnBodyContact` (0819C0D0), `Hresvelgr_BeginDamageReaction` (0819C29C), `Hresvelgr_UpdateTerrainManeuver` (0819D4D8).
TSV group `near a save / Hresvelgr / C077`.

### 12. Wireless Trade Menu · 22 candidates

Link and wireless / Wireless trade and selection menu (tentative). Needs a peer or hardware.
`auto/lane9-rfu-no-adapter` entered `WirelessTradeMenu_Create` on both engines with agreement through poll 2,540.
Start with `bank/0086` and reach scene 6595. Route `6595`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Recorded GCL procedures `1658`.
Entries to check include `WirelessGameMenu_LoadBackground` (080380C4), `WirelessGameMenu_SetStatusPanelState` (08038128), `WirelessGameMenu_SignalStatusPanel` (08038138), `WirelessGameMenu_UpdateHealthIndicators` (08038148).
TSV group `needs a peer or hardware / Wireless trade and selection menu (tentative) / AF33`.

### 13. Grid Attack Actor · 21 candidates

Scene actors and NPCs / Grid attack actor (tentative). Near a save.
`auto/nidhoggr-4915-deep-grid` entered `NidhoggrDuel_Create` on both engines with agreement through poll 1,580.
Start with `bank/0046` and reach scene 4915. Route `4915`.
Trigger `Grid Attack Actor` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `4339`, `4862`, `4918`, `6425`.
Entries to check include `NidhoggrDuel_OnBodyCollision` (08029904), `NidhoggrDuel_OnDamage` (08029CC0), `NidhoggrDuel_EmitSpriteParticles` (08029EB4), `NidhoggrDuel_UpdateDamageHold` (0802A4F4).
TSV group `near a save / Grid attack actor (tentative) / 917F`.

### 14. Serial · 20 candidates

Link and wireless / Serial. Needs a peer or hardware.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Entries to check include `Serial_EnterCriticalSection` (0822253C), `Serial_LeaveCriticalSection` (08222548), `Serial_EnableTimer3Polling` (08222554), `Serial_DisableTimer3Polling` (082225AC).
TSV group `needs a peer or hardware / Serial / unattributed`.

### 15. Player cue · 20 candidates

Player / Player cue. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `PlayerCue_Dispatch` and vary the input or state guarding the missing path.
Entries to check include `PlayerCue_UpdateAim` (08151484), `PlayerCue_UpdateRunTo` (081516C0), `PlayerCue_UpdateRunOverlay` (0815196C), `Player_UpdateThreePhaseBaseAnimationAction` (08151988).
TSV group `needs real play / Player cue / bank/0000 at 0815D6B0`.

### 16. Armor · 18 candidates

Monsters / Armor. Near a save.
`auto/dark-castle-outcome` entered `Armor_Create` on both engines with agreement through poll 1,841.
Start with `bank/0005` and reach scene 2803 (Last corridor before the seal). Route `2803`.
Trigger `Armor` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1628`, `1629`, `1630`, `1631`, `1632`, `1633`, `1634`, `1635`.
Entries to check include `Armor_SpawnPairedProjectiles` (0818573C), `Armor_UpdatePairedProjectileAttack` (081857E0), `Armor_UpdateAction30` (08185E30), `Armor_UpdateFacingAction32` (08185F44).
TSV group `near a save / Armor / E043`.

### 17. HealthBurstEffect_Create · 18 candidates

Effects and presentation / Health burst effect. Needs real play.
Closest recorded recipe is `bank/0015`.
Replay the nearest reached call site `SceneHud_FinishPageExit` and vary the input or state guarding the missing path.
Entries to check include `FlickerParticle_UpdateSecondaryMotion` (0823511C), `FlickerParticle_StartSecondaryBurst` (08235174), `FlickerParticle_UpdatePool` (08235294), `HealthBurstEffect_UpdateFadeOut` (082352C8).
TSV group `needs real play / Health burst effect / 08235D68`.

### 18. RFU SDK 1024 · 17 candidates

Libraries / RFU SDK 1024. Needs a peer or hardware.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Entries to check include `STWI_set_MS_mode` (082440C4), `STWI_send_VersionStatusREQ` (082441E4), `STWI_send_ConfigStatusREQ` (08244250), `STWI_send_DataReadyAndChangeREQ` (08244534).
TSV group `needs a peer or hardware / RFU SDK 1024 / unattributed`.

### 19. Wireless connection controller · 17 candidates

Link and wireless / Wireless connection controller. Needs a peer or hardware.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Entries to check include `WirelessController_OnChildLinkEvent` (080347D8), `WirelessController_RequestReceiveIfCreated` (080349FC), `Wireless_UpdateUniAcknowledgedSlots` (08035320), `Wireless_ReceiveChildUniPacket` (0803536C).
TSV group `needs a peer or hardware / Wireless connection controller / unattributed`.

### 20. Scene effect · 17 candidates

Effects and presentation / Scene effect. Needs real play.
Closest recorded recipe is `staged/382F`.
Replay the nearest reached call site `SceneEffectQueue_UpdateEffects` and vary the input or state guarding the missing path.
Entries to check include `ShadowActor_UpdateTransition` (0819804C), `SceneEffect_UpdateFinishAnimation` (081980FC), `SceneActor_SetSavedPositionOffset` (08198158), `ShadowActor_UpdateThreeStageAction` (081981C8).
TSV group `needs real play / Scene effect / staged/382F at 08199094`.

### 21. Skeleton · 16 candidates

Monsters / Skeleton. Near a save.
`auto/pilot-skeleton-3232-fight` entered `Skeleton_Create` on both engines with agreement through poll 3,653.
Start with `bank/0003` and reach scene 2744 (Level-up lesson). Route `2744`.
Trigger `Skeleton` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1510`, `1511`, `1512`, `1513`, `1514`, `1515`, `1516`, `1517`.
Entries to check include `Skeleton_InitializeCategoryProfile` (080B7350), `Skeleton_UpdateScriptWaitState` (080B911C), `SceneActorReaction_TickQueuedContact` (080BA13C), `Skeleton_ShedBones` (080BA268).
TSV group `near a save / Skeleton / AD03`.

### 22. Singleton Slot7 · 16 candidates

Bosses / Vanargand head. Near a save.
`auto/vanargand-head-ending-outcome` entered `VanargandHead_Create` on both engines with agreement through poll 4,169.
Start with `bank/0070` and reach scene 6165. Route `6165`.
Trigger `Singleton Slot7` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `6313`, `6314`, `6587`.
Entries to check include `VanargandHead_UpdateEndingIdle` (081EEE30), `VanargandHead_UpdateFinalIdle` (081EEEBC), `VanargandHead_EnterIdleState` (081EF14C), `VanargandHead_EnterAlternateMovementState` (081EF1F4).
TSV group `near a save / Vanargand head / 5856`.

### 23. PlayerBurst_Create · 16 candidates

Player / Player burst. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `PlayerContact_UpdateThresholdEvent` and vary the input or state guarding the missing path.
Entries to check include `PlayerBurst_SetStateCallback` (0815F7E0), `PlayerOrbitEffect_UpdateParticle` (0815F7F4), `PlayerBurst_UpdateParticle` (0815F8F8), `PlayerOrbitEffect_SpawnParticle` (0815F934).
TSV group `needs real play / Player burst / 0816033C`.

### 24. Sword · 16 candidates

Monsters / Sword. Needs real play.
Closest recorded recipe is `staged/DB8D`.
Replay the nearest reached call site `Sword_InitAttackComponents` and vary the input or state guarding the missing path.
Entries to check include `ActorPhase_OrbitParent` (080F4B94), `Sword_UpdateHorizontalWaveReturn` (080F4FA8), `Sword_UpdateDepthWaveReturn` (080F508C), `Sword_DecelerateReturn` (080F5170).
TSV group `needs real play / Sword / staged/DB8D at 080F6F90`.

### 25. ScriptedColliderActor_Create · 15 candidates

Effects and presentation / Large fragment effect. Needs real play.
Trace the first missing state or caller and record the input that selects it.
Entries to check include `LargeFragmentEffect_OnCollision` (0812CE90), `LargeFragmentEffect_InitCollider` (0812CE94), `LargeFragmentEffect_UpdateCollider` (0812CF30), `SceneSlot_Allocate` (0812CF50).
TSV group `needs real play / Large fragment effect / 0812D390`.

### 26. RFU SDK 1024 · 14 candidates

Libraries / RFU SDK 1024. Needs a peer or hardware.
Closest recorded recipe is `auto/lane9-rfu-cancel`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Entries to check include `STWI_send_SC_EndREQ` (08244354), `STWI_send_DataTxREQ` (0824445C), `STWI_send_DataTxAndChangeREQ` (082444A4), `STWI_send_MS_ChangeREQ` (08244510).
TSV group `needs a peer or hardware / RFU SDK 1024 / auto/lane9-rfu-cancel at 080364C0`.

### 27. ActorGlyphTrail_Create · 14 candidates

Scene actors and NPCs / Actor glyph trail. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `PlayerCue_Dispatch` and vary the input or state guarding the missing path.
Entries to check include `ActorGlyphTrail_SetState` (082377A8), `ActorGlyphTrail_UpdateAnchor` (082377B8), `ActorGlyphTrail_UpdateParticles` (08237938), `ActorGlyphTrail_EmitParticle` (08237A28).
TSV group `needs real play / Actor glyph trail / 08237E7C`.

### 28. FragmentBurst_Create · 14 candidates

Effects and presentation / Fragment burst. Needs real play.
Closest recorded recipe is `auto/b29`.
Replay the nearest reached call site `DebrisMote_UpdatePool` and vary the input or state guarding the missing path.
Entries to check include `FragmentBurst_RunCompletionScript` (081281B4), `FragmentBurst_OnContact` (081281CC), `FragmentBurst_InitCollider` (081281D0), `FragmentBurst_NoOpState` (08128264).
TSV group `needs real play / Fragment burst / 081287D4`.

### 29. FragmentEffect_Create · 14 candidates

Effects and presentation / Fragment effect. Needs real play.
Trace the first missing state or caller and record the input that selects it.
Entries to check include `FragmentEffect_OnColliderContact` (0812C310), `FragmentEffect_InitCollider` (0812C314), `FragmentEffect_UpdateCollider` (0812C3B0), `FragmentEffectPool_AllocateSlot` (0812C3D0).
TSV group `needs real play / Fragment effect / 0812CAAC`.

### 30. Link selection · 14 candidates

Link and wireless / Link selection. Needs real play.
Closest recorded recipe is `staged/1745`.
Replay the nearest reached call site `ScriptPanel_PollSelection` and vary the input or state guarding the missing path.
Entries to check include `LinkSelection_WaitForEmptySlots` (0810A9D0), `SceneSelection_WaitForSlotTransition` (0810AACC), `LinkSession_OnStageIconComplete` (0810ABAC), `SessionMenu_CreateStageIconDisplay` (0810ABC0).
TSV group `needs real play / Link selection / staged/1745 at 08109DF8`.

### 31. Radial burst effect · 14 candidates

Effects and presentation / Radial burst effect. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `Player_UpdateActionModeMovement` and vary the input or state guarding the missing path.
Entries to check include `RadialBurstEffect_DrainEnergyAndStartCue` (08235DB0), `RadialBurstEffect_UpdateRisingParticle` (08235E20), `CallbackGroup_EmitAtPosition` (08235EE0), `RadialBurstEffect_UpdateBurstParticle` (08236024).
TSV group `needs real play / Radial burst effect / bank/0000 at 0815788C`.

### 32. Scene HUD · 14 candidates

Menus, HUD and dialogue / Scene HUD. Needs real play.
Closest recorded recipe is `auto/axe-3998-sword-and-orbit`.
Replay the nearest reached call site `SceneHud_DispatchSelectedAction` and vary the input or state guarding the missing path.
Entries to check include `SceneHud_BeginSelectedActionTransfer` (0816DBAC), `SceneHud_BeginRandomActionReturn` (0816DC78), `SceneHud_FinishRandomActionReturn` (0816DD70), `PauseDisplay_BeginRandomTransition` (0816F240).
TSV group `needs real play / Scene HUD / auto/axe-3998-sword-and-orbit at 0816FB0C`.

### 33. Vanargand · 13 candidates

Bosses / Vanargand. Near a save.
`auto/reachability-vanargand-part-contact` entered `Vanargand_Create` on both engines with agreement through poll 1,790.
Start with `bank/0001` and reach scene 6554 (Sabata's dream: Vanargand). Route `6554`.
Trigger `Vanargand` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `6160`, `6437`, `6557`, `13052`.
Entries to check include `Vanargand_UpdateMode13` (081A7614), `VanargandPair_RunSelectionScript` (081A7664), `Vanargand_UpdateVariantEntry` (081A8378), `Vanargand_UpdateTimedAlternateTransition` (081A8888).
TSV group `near a save / Vanargand / 7C56`.

### 34. Pause inventory · 13 candidates

Menus, HUD and dialogue / Pause inventory. Needs real play.
Closest recorded recipe is `checkpoint/lifeless-town-after-armor`.
Replay the nearest reached call site `Hud_UpdateInventoryMenuInput` and vary the input or state guarding the missing path.
Entries to check include `PauseInventory_GetItemCursorPosition` (08173864), `MotionSequence_BeginResetPrompt` (081738D0), `PauseInventory_BeginItemSwapSelection` (081739A8), `PauseInventory_BeginItemDiscardSelection` (08173A14).
TSV group `needs real play / Pause inventory / checkpoint/lifeless-town-after-armor at 08173B24`.

### 35. Wireless connection controller · 12 candidates

Link and wireless / Wireless connection controller. Needs a peer or hardware.
Closest recorded recipe is `auto/lane9-rfu-cancel`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Entries to check include `WirelessController_RestoreLocalInput` (080341B8), `WirelessController_PollInputExchange` (080341E0), `Wireless_BuildParentUniPacket` (0803559C), `Wireless_TryStartParentNiSend` (08035F5C).
TSV group `needs a peer or hardware / Wireless connection controller / auto/lane9-rfu-cancel at 080367B4`.

### 36. ChargedBurst_Create · 12 candidates

Effects and presentation / Charged burst. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `Player_UpdateActionModeMovement` and vary the input or state guarding the missing path.
Entries to check include `ChargedBurst_SetState` (082334F4), `ChargedBurst_UpdateConvergingSparks` (0823350C), `ChargedBurst_EmitSpark` (082335F0), `TimedDisplay_AdvanceIntro` (08233714).
TSV group `needs real play / Charged burst / 08233B00`.

### 37. Menu transition · 12 candidates

Menus, HUD and dialogue / Menu transition. Needs real play.
Closest recorded recipe is `auto/axe-3998-sword-and-orbit`.
Replay the nearest reached call site `SceneHud_DispatchSelectedAction` and vary the input or state guarding the missing path.
Entries to check include `MenuTransition_BeginSelectedWidget` (0816E2C8), `SceneMenuPanel_FinishMotionDelay` (0816E390), `PauseMenu_OnItemUseDelayUpdate` (0816E408), `MenuTransition_UpdateTimedMessage` (0816E440).
TSV group `needs real play / Menu transition / auto/axe-3998-sword-and-orbit at 0816FB0C`.

### 38. SpreadShot_Create · 12 candidates

Effects and presentation / Spread shot. Needs real play.
Trace the first missing state or caller and record the input that selects it.
Entries to check include `SpreadShot_ResolveTerrain` (08123194), `SpreadShot_NoopCollisionHook` (08125498), `SpriteNotice_CreateBetweenPositions` (0812549C), `SpreadShot_NoopTrailHook` (08125524).
TSV group `needs real play / Spread shot / 08125928`.

### 39. Bee · 11 candidates

Monsters / Bee. Near a save.
`auto/t77` entered `Bee_Create` on both engines with agreement through poll 732,877.
Start with `auto/axe-3998-sword-and-orbit` and reach scene 3905. Route `3905`.
Trigger `Bee` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1557`, `1558`, `1559`.
Entries to check include `Bee_ResetIdleAnimation` (080921B0), `Bee_ReturnToPlayerWhenStopped` (08092814), `Bee_StartMoveToBody` (080929A4), `Bee_ResetRoute` (08092BD4).
TSV group `near a save / Bee / E131`.

### 40. Ghoul · 11 candidates

Monsters / Ghoul. Near a save.
`auto/reachability-vorn-hidden-recovery` entered `Ghoul_Create` on both engines with agreement through poll 4,287.
Start with `bank/0002` and reach scene 2698 (Opening cell / first chest tutorial). Route `2698`.
Trigger `Ghoul` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1496`, `1497`, `1498`, `1499`, `1500`.
Entries to check include `Ghoul_UpdateDeathAnimation` (08086AFC), `Ghoul_UpdateDisplacementRecovery` (08089168), `Ghoul_UpdateDiscThrow` (08089340), `Ghoul_ResumeDelayedChase` (080898FC).
TSV group `near a save / Ghoul / 05A5`.
