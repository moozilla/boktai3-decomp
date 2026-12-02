# Source port coverage frontier

Tags: #port #coverage #tooling #scripts #actors

4,819 functions have no port entry in the ledger.
30 need an original body in the port build before a recipe can earn coverage.
Each group assigns a function to one candidate recipe. Counts are potential gains and need a replay.
A creator witness is the shortest strict replay that entered the attributed creator on both engines.
A code address load or table edge shows a possible callback. A door route is static and may require flags, an item, or a fight.
“Never called” means the scan found no inbound branch, recorded pointer, or known creator.
An empty caller or creator indicates missing static evidence.

| Class | Functions |
|---|---:|
| needs real play | 2,257 |
| near a save | 1,116 |
| never called | 750 |
| needs a peer or hardware | 352 |
| stageable | 344 |

## Port entries awaiting ROM agreement

285 entered originals still need a strict witness. Each listed recipe reaches the most gaps on the port for its unit.
Find the individual functions in [ledger.tsv](ledger.tsv) by filtering to rows with a port recipe and an empty ROM agreement cutoff.

| Category | Unit | Functions awaiting agreement | Port recipe and its entries |
|---|---|---:|---|
| Field objects and hazards | Roaming objects (tentative) | 20 | `actor/80E2` (10) |
| Field objects and hazards | Tether actor | 13 | `actor/E00D` (13) |
| Scene actors and NPCs | State actor kind 086121C4 (tentative) | 9 | `actor/BD3D` (9) |
| Effects and presentation | Scene particle | 8 | `actor/native:scene-particle` (8) |
| Effects and presentation | Shadow registry | 8 | `actor/73FE` (8) |
| Monsters | Mimic | 8 | `actor/BEF5` (8) |
| Effects and presentation | Health restore effect | 7 | `actor/4CD8` (7) |
| Effects and presentation | Scanline presentation (tentative) | 7 | `actor/B426` (7) |
| Menus, HUD and dialogue | Script prompt | 7 | `actor/A67B` (7) |
| Monsters | Ooze | 7 | `actor/DA0E` (7) |
| Scene actors and NPCs | Scene actor sequence | 7 | `actor/70B6` (7) |
| Effects and presentation | Fading particle groups | 6 | `actor/2B8C` (6) |

## Highest-yield groups

Filter [frontier.tsv](frontier.tsv) to available original bodies and sort by group rank for the complete recipe queue.

### 1. Nidhoggr · 95 candidates

Effects and presentation / Large scene animation controller (tentative). Near a save.
`auto/nidhoggr-form-two-effects` entered `Nidhoggr_Create` on both engines with agreement through poll 1,656.
Start with `bank/0045` and reach scene 4906. Route `4906`.
Trigger `Nidhoggr` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `4909`, `6421`.
Entries to check include `SceneAnimation_UpdateSlotSequenceSixReveal` (08190FA8), `SceneAnimation_UpdateSlotSequenceSixHide` (0819105C), `SceneAnimation_SetSlotFrameTwenty` (0819111C), `SceneAnimation_UpdateSlotSequenceSevenEffect` (0819117C).
TSV group `near a save / Large scene animation controller (tentative) / B06E`.

### 2. Ratatosk · 88 candidates

Bosses / Ratatosk. Near a save.
`auto/dark-castle-armor-combat-palette` entered `Ratatosk_Create` on both engines with agreement through poll 1,676.
Start with `bank/0001` and reach scene 6554 (Sabata's dream: Vanargand). Route `6554`.
Trigger `Ratatosk` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1687`, `5968`, `6431`.
Entries to check include `Ratatosk_FindPointNearestPlayer` (081F2F38), `Ratatosk_FindPointNearestReference` (081F2F64), `Ratatosk_FindPointFarthestFromPosition` (081F3084), `Ratatosk_GetPlayerOffsetFarthestFromSelf` (081F3130).
TSV group `near a save / Ratatosk / 1E93`.

### 3. Player · 81 candidates

Player / Player. Needs real play.
Trace the first missing state or caller and record the input that selects it.
Entries to check include `Player_AddEventFlags` (0813B3AC), `Player_RollModifierBonus` (0813E324), `Player_GetTargetFlag7Bonus` (0813E35C), `Player_GetTargetFlag8Bonus` (0813E374).
TSV group `needs real play / Player / unattributed`.

### 4. Armor · 78 candidates

Monsters / Armor. Near a save.
`auto/dark-castle-armor-combat-palette` entered `Armor_Create` on both engines with agreement through poll 1,676.
Start with `bank/0005` and reach scene 2803 (Last corridor before the seal). Route `2803`.
Trigger `Armor` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1628`, `1629`, `1630`, `1631`, `1632`, `1633`, `1634`, `1635`.
Entries to check include `Armor_UpdateFacingAction29` (0818561C), `Armor_SpawnPairedProjectiles` (0818573C), `Armor_UpdatePairedProjectileAttack` (081857E0), `Armor_UpdateScriptedAttack` (08185858).
TSV group `near a save / Armor / E043`.

### 5. Hresvelgr · 65 candidates

Bosses / Hresvelgr. Near a save.
`bank/0023` entered `Hresvelgr_Create` on both engines with agreement through poll 1,841.
Start with `bank/0023` and reach scene 3588. Route `3588`.
Trigger `Hresvelgr` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1681`, `6409`, `12942`.
Entries to check include `Math_ApproachEighth` (0819AF14), `Hresvelgr_HasCellOverride` (0819B9E4), `Hresvelgr_SelectPlayerAnimation` (0819BF34), `Collider_IgnoreCallback` (0819C024).
TSV group `near a save / Hresvelgr / C077`.

### 6. Vanargand · 62 candidates

Bosses / Vanargand. Near a save.
`auto/sabata-rider-command` entered `Vanargand_Create` on both engines with agreement through poll 1,403.
Start with `bank/0001` and reach scene 6554 (Sabata's dream: Vanargand). Route `6554`.
Trigger `Vanargand` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `6160`, `6437`, `6557`, `13052`.
Entries to check include `Vanargand_OnPartTrigger` (081A6EBC), `Vanargand_OnPartContact` (081A6EF8), `Vanargand_UpdateMode13` (081A7614), `VanargandPair_RunSelectionScript` (081A7664).
TSV group `near a save / Vanargand / 7C56`.

### 7. Scripted message actor 08612344 (tentative) · 54 candidates

Scene actors and NPCs / Scripted message actor 08612344 (tentative). Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `SceneCharacter_OnStateChange` and vary the input or state guarding the missing path.
Entries to check include `SceneCharacter_SetWalkTargetToCurrentPosition` (081CC6CC), `SceneCharacter_StartTimedState14` (081CC700), `SceneCharacter_WaitForTimedState15` (081CC72C), `SceneCharacter_WaitForTimedState16` (081CC760).
TSV group `needs real play / Scripted message actor 08612344 (tentative) / bank/0000 at 081CC610`.

### 8. State actor kind 086121C4 (tentative) · 53 candidates

Scene actors and NPCs / State actor kind 086121C4 (tentative). Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `SceneCharacter_OnStateChange` and vary the input or state guarding the missing path.
Entries to check include `StoryCharacter_UpdateAnimation13State` (081C73D0), `StoryCharacter_UpdateAnimation15State` (081C785C), `StoryCharacter_StartAnimation23State` (081C81A4), `StoryCharacter_UpdateAnimation24State` (081C8254).
TSV group `needs real play / State actor kind 086121C4 (tentative) / bank/0000 at 081CC610`.

### 9. Axe · 51 candidates

Monsters / Axe. Near a save.
`auto/axe-room-intro-transition` entered `Axe_Create` on both engines with agreement through poll 1,647.
Start with `auto/b40` and reach scene 3998. Route `3972 → 3992 → 3998`.
Trigger `Axe` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1626`, `1627`.
Entries to check include `Axe_OnSecondaryColliderContact` (080F757C), `Axe_LatchColliderContact` (080F7580), `Axe_OnBodyContact` (080F75C0), `SceneActor_AdvanceOffsetApproach` (080F7714).
TSV group `near a save / Axe / 2D30`.

### 10. RFU SDK 1024 · 46 candidates

Libraries / RFU SDK 1024. Needs a peer or hardware.
Closest recorded recipe is `auto/wireless-startup-and-exit`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Entries to check include `STWI_read_status` (082440D8), `STWI_send_ResetREQ` (0824419C), `STWI_send_LinkStatusREQ` (082441C0), `STWI_send_SystemStatusREQ` (08244208).
TSV group `needs a peer or hardware / RFU SDK 1024 / auto/wireless-startup-and-exit at 08223BC0`.

### 11. Wireless connection controller · 42 candidates

Link and wireless / Wireless connection controller. Needs a peer or hardware.
Closest recorded recipe is `bank/0086`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Entries to check include `WirelessController_ResetPeerExchange` (08034178), `WirelessController_SetLocalInput` (080341B0), `WirelessController_ConsumePeerRefreshRequest` (08034240), `WirelessController_RebuildAvailablePeerList` (08034270).
TSV group `needs a peer or hardware / Wireless connection controller / bank/0086 at 08033E18`.

### 12. Actor Ensure Controller · 41 candidates

Scene actors and NPCs / Actor animation controller (tentative). Near a save.
`auto/tutorial-otenko-controller` entered `TutorialOtenko_EnsureController` on both engines with agreement through poll 1,313.
Start with `bank/0086` and reach scene 6595. Route `6595`.
Use the native menu or story trigger for registry key `8AAB` and record the inputs that select the missing path.
Recorded GCL procedures `1482`.
Entries to check include `TutorialOtenkoPalette_BeginFade` (081E34D0), `TutorialOtenkoPalette_UpdateFade` (081E3550), `TutorialOtenkoPalette_UpdateFadeAndNotify` (081E36FC), `TutorialOtenkoPalette_BeginReverseFade` (081E38C4).
TSV group `near a save / Actor animation controller (tentative) / 8AAB`.

### 13. Link player · 38 candidates

Link and wireless / Link player. Needs real play.
Trace the first missing state or caller and record the input that selects it.
Entries to check include `Player_DestroySixParticleEffects` (08239130), `Player_InitSixParticleEffects` (08239150), `Player_UpdateConvergingParticles` (082391A8), `sub_082392E8` (082392E8).
TSV group `needs real play / Link player / unattributed`.

### 14. Scene Npc · 37 candidates

Scene actors and NPCs / Scene NPC. Near a save.
`auto/pirate-island-scene-message` entered `Otenko_CreateFromScript` on both engines with agreement through poll 1,403.
Start with `bank/0000` and reach scene 2201. Route `2201`.
Trigger `Scene Npc` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1035`, `1676`, `6317`, `6587`, `6615`, `8796`, `8804`.
Entries to check include `Otenko_UpdateAnimation17` (081CEA54), `Otenko_UpdateAnimation3AtCurrentPosition` (081CEABC), `Otenko_UpdateAnimation20` (081CEB24), `Otenko_UpdateAnimation21` (081CEB58).
TSV group `near a save / Scene NPC / BB34`.

### 15. Player · 36 candidates

Player / Player. Needs real play.
Closest recorded recipe is `actor/2FA5`.
Replay the nearest reached call site `Player_BeginDirectionalCue` and vary the input or state guarding the missing path.
Entries to check include `LinkPlayer_SetScaledDirectionalVelocity` (08238300), `Player_SetSecondaryActionFlags` (08238450), `Player_GetSecondaryActionFlags` (08238460), `Player_StopLocalActionSounds` (082384C8).
TSV group `needs real play / Player / actor/2FA5 at 08158F04`.

### 16. Grid Attack Actor · 34 candidates

Scene actors and NPCs / Grid attack actor (tentative). Near a save.
`bank/0046` entered `NidhoggrDuel_Create` on both engines with agreement through poll 1,841.
Start with `bank/0046` and reach scene 4915. Route `4915`.
Trigger `Grid Attack Actor` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `4339`, `4862`, `4918`, `6425`.
Entries to check include `NidhoggrDuel_RemoveSprite` (080297E8), `NidhoggrDuel_OnDamageCollision` (08029870), `NidhoggrDuel_OnBodyCollision` (08029904), `NidhoggrDuel_OnDamage` (08029CC0).
TSV group `near a save / Grid attack actor (tentative) / 917F`.

### 17. Inventory action transitions · 34 candidates

Menus, HUD and dialogue / Inventory action transitions. Needs real play.
Closest recorded recipe is `menu/accessory shop`.
Replay the nearest reached call site `Shop_TickModeMenu` and vary the input or state guarding the missing path.
Entries to check include `Shop_BeginEquipmentSwapPair` (0806055C), `Shop_BeginEquipmentSpecialMove` (08060660), `Shop_BeginEquipmentRemoveMove` (08060708), `Shop_BeginEquipmentCatalogMove` (080607B0).
TSV group `needs real play / Inventory action transitions / menu/accessory shop at 08061DA0`.

### 18. Singleton Slot7 · 32 candidates

Bosses / Vanargand head. Near a save.
`bank/0072` entered `VanargandHead_Create` on both engines with agreement through poll 1,841.
Start with `bank/0070` and reach scene 6165. Route `6165`.
Trigger `Singleton Slot7` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `6313`, `6314`, `6587`.
Entries to check include `sub_081EEE30` (081EEE30), `SceneMover_InterpolateScreenX` (081EEE34), `sub_081EEEBC` (081EEEBC), `VanargandHead_UpdateShakingDeparture` (081EEECC).
TSV group `near a save / Vanargand head / 5856`.

### 19. Wireless Game Restart Session · 31 candidates

Link and wireless / Wireless game items and display (tentative). Needs a peer or hardware.
Start with `bank/0086` and reach scene 6595. Route `6595`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Recorded GCL procedures `1656`.
Entries to check include `WirelessGame_GetRoundCount` (080397AC), `WirelessGame_InitDisplayAndLinkCallbacks` (08039834), `WirelessGame_RestartSession` (08039870), `WirelessGameItem_SetRandomArcVelocity` (08039920).
TSV group `needs a peer or hardware / Wireless game items and display (tentative) / 8D63`.

### 20. Player cue · 31 candidates

Player / Player cue. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `PlayerCue_Dispatch` and vary the input or state guarding the missing path.
Entries to check include `PlayerCue_UpdateStandDiagonal` (0814FC24), `PlayerCue_UpdateFaceSide` (0814FC54), `Player_UpdateRecoilAction` (08150C5C), `PlayerCue_UpdateAim` (08151484).
TSV group `needs real play / Player cue / bank/0000 at 0815D6B0`.

### 21. Player · 30 candidates

Player / Player. Needs real play.
Closest recorded recipe is `actor/1488`.
Replay the nearest reached call site `sub_08231EF8` and vary the input or state guarding the missing path.
Entries to check include `Player_UpdateActionFacingSide` (08238238), `Player_SetAnimationIndex` (08238280), `Player_SetTetherMode` (082383D4), `Player_PlayLocalSong` (08238470).
TSV group `needs real play / Player / actor/1488 at 08231EF8`.

### 22. Skeleton · 28 candidates

Monsters / Skeleton. Near a save.
`auto/b29` entered `Skeleton_Create` on both engines with agreement through poll 95,704.
Start with `bank/0003` and reach scene 2744 (Level-up lesson). Route `2744`.
Trigger `Skeleton` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1510`, `1511`, `1512`, `1513`, `1514`, `1515`, `1516`, `1517`.
Entries to check include `SceneActorControl_RestartBehavior57` (080B5724), `Skeleton_BeginStationaryPursuit` (080B57C0), `Skeleton_HandleVisibilityRequest` (080B5AA4), `Skeleton_TryBeginGuardedAttack` (080B6618).
TSV group `near a save / Skeleton / AD03`.

### 23. Player · 28 candidates

Player / Player. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `Player_UpdateActionModeMovement` and vary the input or state guarding the missing path.
Entries to check include `Player_HasRequiredEnergy` (0813F89C), `Player_CanSpendSharedResource` (0813F8B4), `Player_EmitPeriodicEffect` (081412A4), `Player_AccumulateAction` (081412C0).
TSV group `needs real play / Player / bank/0000 at 0815788C`.

### 24. Actor graphics and basic states (tentative) · 26 candidates

Scene actors and NPCs / Actor graphics and basic states (tentative). Needs real play.
Closest recorded recipe is `auto/t77`.
Replay the nearest reached call site `SceneActorState_DispatchPhaseHandler` and vary the input or state guarding the missing path.
Entries to check include `sub_08022694` (08022694), `SceneActorState_AdvanceToState02` (0802367C), `SceneActorState_Acknowledge` (080236C0), `SceneActorState_AdvanceToState1C` (08023770).
TSV group `needs real play / Actor graphics and basic states (tentative) / auto/t77 at 08023D5C`.

### 25. Wireless Trade Menu · 22 candidates

Link and wireless / Wireless trade and selection menu (tentative). Needs a peer or hardware.
`auto/wireless-startup-and-exit` entered `WirelessTradeMenu_Create` on both engines with agreement through poll 1,711.
Start with `bank/0086` and reach scene 6595. Route `6595`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Recorded GCL procedures `1658`.
Entries to check include `WirelessGameMenu_LoadBackground` (080380C4), `WirelessGameMenu_SetStatusPanelState` (08038128), `WirelessGameMenu_SignalStatusPanel` (08038138), `WirelessGameMenu_UpdateHealthIndicators` (08038148).
TSV group `needs a peer or hardware / Wireless trade and selection menu (tentative) / AF33`.

### 26. Palette transition · 22 candidates

Effects and presentation / Palette transition. Needs real play.
Trace the first missing state or caller and record the input that selects it.
Entries to check include `PaletteTransition_UpdateWobble` (081D39E0), `PaletteTransition_UpdateBlink` (081D3A98), `PaletteTransition_InitializeChainDisplays` (081D3B58), `sub_081D3C90` (081D3C90).
TSV group `needs real play / Palette transition / unattributed`.

### 27. Group Objects · 22 candidates

Field objects and hazards / Group objects (tentative). Stageable.
Closest recorded recipe is `bank/0000`.
Add a fixture for `E534` with its recorded arguments and assert one of the missing handlers.
Entries to check include `BatFlockBat_Initialize` (0800F9C4), `BatFlockBat_Destroy` (0800FA40), `BatFlockBat_SetFacingAnim` (0800FA5C), `BatFlockBat_UpdateAnimation` (0800FAB8).
TSV group `stageable / Group objects (tentative) / E534`.

### 28. Actor · 22 candidates

Scene actors and NPCs / Pooled actor controllers (tentative). Stageable.
Closest recorded recipe is `bank/0000`.
Add a fixture for `2D87` with its recorded arguments and assert one of the missing handlers.
Entries to check include `Actor_InitControllerFromScript` (0802CD04), `Actor_UpdateDrawable` (0802CF10), `Actor_PrepareStateUpdate` (0802CF40), `Actor_DispatchActionCallback` (0802CF44).
TSV group `stageable / Pooled actor controllers (tentative) / 2D87`.

### 29. Storage · 21 candidates

Menus, HUD and dialogue / Storage. Near a save.
`auto/b29` entered `Storage_Create` on both engines with agreement through poll 95,704.
Start with `auto/b29` and reach scene 2538. Route `2538`.
Use the native menu or story trigger for registry key `E02E` and record the inputs that select the missing path.
Recorded GCL procedures `2538`.
Entries to check include `Storage_FindEquippedItemSlot` (081BDA10), `MenuPanel_IsEntryAvailable` (081BDA44), `MenuPanel_IsEntryEmpty` (081BDAA8), `MenuPanel_ShowDescription` (081BDC34).
TSV group `near a save / Storage / E02E`.

### 30. Link effect · 21 candidates

Effects and presentation / Link effect. Needs real play.
Closest recorded recipe is `auto/b26`.
Replay the nearest reached call site `PileDriver_InitScheduledAction` and vary the input or state guarding the missing path.
Entries to check include `LinkEffect_UpdateEndpoints` (0819A698), `SceneEffect_CreateLinkedEntry` (0819A7B8), `LinkEffect_UpdateProjectileBurst` (0819A814), `LinkEffect_UpdateSecondOrb` (0819A954).
TSV group `needs real play / Link effect / auto/b26 at 080592F4`.

### 31. Result game tutorial (tentative) · 20 candidates

Minigames / Result game tutorial (tentative). Needs real play.
Trace the first missing state or caller and record the input that selects it.
Entries to check include `ResultTutorial_SlideMarkerIn` (0801D208), `ResultTutorial_BlinkPlayer` (0801D264), `ResultTutorial_BlinkTarget` (0801D2E4), `ResultTutorial_MovePlayer` (0801D354).
TSV group `needs real play / Result game tutorial (tentative) / unattributed`.

### 32. Armor · 19 candidates

Monsters / Armor. Needs real play.
Closest recorded recipe is `bank/0021`.
Replay the nearest reached call site `ActorController_UpdateAnimation` and vary the input or state guarding the missing path.
Entries to check include `Armor_SpawnScatterEffect` (08182548), `SceneActor_SpawnSpriteEffect` (081825D0), `Armor_UpdateWalkFast` (081828A0), `Armor_UpdateWalkFaster` (081828B0).
TSV group `needs real play / Armor / bank/0021 at 08184F04`.

### 33. Control Panel Begin Interaction · 18 candidates

Menus, HUD and dialogue / Control panel. Near a save.
Start with `bank/0000` and reach scene 2201. Route `2201`.
Use the native menu or story trigger for registry key `A864` and record the inputs that select the missing path.
Recorded GCL procedures `1003`.
Entries to check include `DarkGenerator_ClearPlayerInputHistory` (081C17EC), `DarkGenerator_ResetPlayerForInteractionPrompt` (081C1820), `DarkGenerator_UpdateGaugeIndicator` (081C1918), `DarkGenerator_ShowValueDisplay` (081C1A58).
TSV group `near a save / Control panel / A864`.

### 34. Tagged Scene Npc · 18 candidates

Scene actors and NPCs / Tagged scene NPC. Near a save.
`auto/b29` entered `Kuro_CreateTagZeroFromScript` on both engines with agreement through poll 95,704.
Start with `bank/0007` and reach scene 2553. Route `2553`.
Use the native menu or story trigger for registry key `D774` and record the inputs that select the missing path.
Recorded GCL procedures `1790`.
Entries to check include `Kuro_SetTargetToCurrentPosition` (081D1720), `Kuro_UpdateMode18` (081D174C), `Kuro_UpdateMode19` (081D1778), `Kuro_UpdateMode22` (081D17F8).
TSV group `near a save / Tagged scene NPC / D774`.

### 35. HealthBurstEffect_Create · 18 candidates

Effects and presentation / Health burst effect. Needs real play.
Closest recorded recipe is `bank/0015`.
Replay the nearest reached call site `SceneHud_FinishPageExit` and vary the input or state guarding the missing path.
Entries to check include `FlickerParticle_UpdateSecondaryMotion` (0823511C), `FlickerParticle_StartSecondaryBurst` (08235174), `FlickerParticle_UpdatePool` (08235294), `HealthBurstEffect_UpdateFadeOut` (082352C8).
TSV group `needs real play / Health burst effect / 08235D68`.

### 36. Octopus · 17 candidates

Monsters / Octopus. Near a save.
`auto/pirate-island-octopus-encounter` entered `Octopus_Create` on both engines with agreement through poll 1,723.
Start with `bank/0044` and reach scene 4855 (Third ship helm room). Route `4855`.
Trigger `Octopus` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1585`.
Entries to check include `Octopus_OnAttackContact` (080E98B0), `Octopus_UpdateCaptureAttack` (080E9C20), `SceneActorReaction_PlayEntry17` (080E9F88), `Octopus_UpdateHold` (080EA064).
TSV group `near a save / Octopus / 3F99`.

### 37. RFU SDK 1024 · 17 candidates

Libraries / RFU SDK 1024. Needs a peer or hardware.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Entries to check include `STWI_set_MS_mode` (082440C4), `STWI_send_VersionStatusREQ` (082441E4), `STWI_send_ConfigStatusREQ` (08244250), `STWI_send_DataReadyAndChangeREQ` (08244534).
TSV group `needs a peer or hardware / RFU SDK 1024 / unattributed`.

### 38. Enemy particle · 17 candidates

Monsters / Enemy particle. Needs real play.
Closest recorded recipe is `actor/84CF`.
Replay the nearest reached call site `Screamer_UpdateDamageParticles` and vary the input or state guarding the missing path.
Entries to check include `EnemyAttackParticle_UpdateLifetime` (0820D23C), `SceneOverlayEntry_Init` (0820D258), `EnemyAttackParticle_ReleaseSlot` (0820D2A0), `EnemyAttackParticle_UpdatePool` (0820D2C4).
TSV group `needs real play / Enemy particle / actor/84CF at 0820C9AC`.

### 39. Scene effect · 17 candidates

Effects and presentation / Scene effect. Needs real play.
Closest recorded recipe is `actor/382F`.
Replay the nearest reached call site `SceneEffectQueue_UpdateEffects` and vary the input or state guarding the missing path.
Entries to check include `ShadowActor_UpdateTransition` (0819804C), `SceneEffect_UpdateFinishAnimation` (081980FC), `SceneActor_SetSavedPositionOffset` (08198158), `ShadowActor_UpdateThreeStageAction` (081981C8).
TSV group `needs real play / Scene effect / actor/382F at 08199094`.

### 40. Warp Circle · 16 candidates

Field objects and hazards / Stacked actor (tentative). Near a save.
`auto/lost-paradise-move-sequence` entered `WarpCircle_CreateFromScript` on both engines with agreement through poll 1,806.
Start with `bank/0002` and reach scene 2698 (Opening cell / first chest tutorial). Route `2698`.
Trigger `Warp Circle` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `961`.
Entries to check include `WarpCircle_IsTetherNearby` (0805238C), `WarpCircle_TickDisabled` (08052640), `WarpCircle_RaiseLift` (08052660), `WarpCircle_HoldLift` (08052744).
TSV group `near a save / Stacked actor (tentative) / A8F1`.
