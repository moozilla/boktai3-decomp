# Source port coverage frontier

Tags: #port #coverage #tooling #scripts #actors

3,398 functions have no port entry in the ledger.
30 need an original body in the port build before a recipe can earn coverage.
Each group assigns a function to one candidate recipe. Counts are potential gains and need a replay.
A creator witness is the shortest strict replay that entered the attributed creator on both engines.
A code address load or table edge shows a possible callback. A door route is static and may require flags, an item, or a fight.
“Never called” means the scan found no inbound branch, recorded pointer, or known creator.
An empty caller or creator indicates missing static evidence.

| Class | Functions |
|---|---:|
| needs real play | 1,520 |
| never called | 750 |
| near a save | 655 |
| needs a peer or hardware | 352 |
| stageable | 121 |

## Port entries awaiting ROM agreement

195 entered originals still need a strict witness. Each listed recipe reaches the most gaps on the port for its unit.
Find the individual functions in [ledger.tsv](ledger.tsv) by filtering to rows with a port recipe and an empty ROM agreement cutoff.

| Category | Unit | Functions awaiting agreement | Port recipe and its entries |
|---|---|---:|---|
| Bosses | Hresvelgr | 37 | `auto/pilot-hresvelgr-defeat` (37) |
| Link and wireless | Link record panel | 16 | `actor/30AC` (16) |
| Menus, HUD and dialogue | Time result | 11 | `actor/0F87` (9) |
| Scene actors and NPCs | State actor kind 086121C4 (tentative) | 10 | `actor/BD3D` (9) |
| Effects and presentation | Scene particle | 8 | `actor/native:scene-particle` (8) |
| Monsters | Mimic | 8 | `actor/BEF5` (8) |
| Effects and presentation | Health restore effect | 7 | `actor/4CD8` (7) |
| Effects and presentation | Scene scheduled effect | 7 | `auto/pirate-island-scheduled-effect-teardown` (7) |
| Link and wireless | Link score panel | 6 | `actor/3960` (6) |
| Monsters | Ivy | 6 | `actor/DB8D` (6) |
| Scene actors and NPCs | Phase object | 6 | `actor/DB8D` (6) |
| Scene actors and NPCs | Child group | 5 | `actor/DB8D` (5) |

## Highest-yield groups

Filter [frontier.tsv](frontier.tsv) to available original bodies and sort by group rank for the complete recipe queue.

### 1. Player · 81 candidates

Player / Player. Needs real play.
Trace the first missing state or caller and record the input that selects it.
Entries to check include `Player_AddEventFlags` (0813B3AC), `Player_RollModifierBonus` (0813E324), `Player_GetTargetFlag7Bonus` (0813E35C), `Player_GetTargetFlag8Bonus` (0813E374).
TSV group `needs real play / Player / unattributed`.

### 2. Armor · 51 candidates

Monsters / Armor. Near a save.
`auto/dark-castle-outcome` entered `Armor_Create` on both engines with agreement through poll 1,841.
Start with `bank/0005` and reach scene 2803 (Last corridor before the seal). Route `2803`.
Trigger `Armor` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1628`, `1629`, `1630`, `1631`, `1632`, `1633`, `1634`, `1635`.
Entries to check include `Armor_SpawnPairedProjectiles` (0818573C), `Armor_UpdatePairedProjectileAttack` (081857E0), `Armor_UpdateScriptedAttack` (08185858), `Armor_UpdateDelayedAction12` (0818591C).
TSV group `near a save / Armor / E043`.

### 3. RFU SDK 1024 · 46 candidates

Libraries / RFU SDK 1024. Needs a peer or hardware.
Closest recorded recipe is `auto/lane9-rfu-cancel`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Entries to check include `STWI_read_status` (082440D8), `STWI_send_ResetREQ` (0824419C), `STWI_send_LinkStatusREQ` (082441C0), `STWI_send_SystemStatusREQ` (08244208).
TSV group `needs a peer or hardware / RFU SDK 1024 / auto/lane9-rfu-cancel at 08223BC0`.

### 4. Wireless connection controller · 42 candidates

Link and wireless / Wireless connection controller. Needs a peer or hardware.
Closest recorded recipe is `bank/0086`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Entries to check include `WirelessController_ResetPeerExchange` (08034178), `WirelessController_SetLocalInput` (080341B0), `WirelessController_ConsumePeerRefreshRequest` (08034240), `WirelessController_RebuildAvailablePeerList` (08034270).
TSV group `needs a peer or hardware / Wireless connection controller / bank/0086 at 08033E18`.

### 5. Vanargand · 41 candidates

Bosses / Vanargand. Near a save.
`auto/reachability-vanargand-part-contact` entered `Vanargand_Create` on both engines with agreement through poll 1,790.
Start with `bank/0001` and reach scene 6554 (Sabata's dream: Vanargand). Route `6554`.
Trigger `Vanargand` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `6160`, `6437`, `6557`, `13052`.
Entries to check include `Vanargand_UpdateMode13` (081A7614), `VanargandPair_RunSelectionScript` (081A7664), `Vanargand_UpdatePairEntry` (081A7FC0), `Vanargand_UpdateTimedMode6` (081A81B8).
TSV group `near a save / Vanargand / 7C56`.

### 6. Ratatosk · 40 candidates

Bosses / Ratatosk. Near a save.
`auto/ratatosk-5965-sword-contact` entered `Ratatosk_Create` on both engines with agreement through poll 1,704.
Start with `bank/0001` and reach scene 6554 (Sabata's dream: Vanargand). Route `6554`.
Trigger `Ratatosk` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1687`, `5968`, `6431`.
Entries to check include `Ratatosk_FindActiveTargetNearestReference` (081F333C), `Ratatosk_UpdateEightDirectionAnimation` (081F3618), `Ratatosk_BeginDirectionalReaction` (081F5120), `Ratatosk_UpdateDirectionalRecovery` (081F51D8).
TSV group `near a save / Ratatosk / 1E93`.

### 7. Link player · 38 candidates

Link and wireless / Link player. Needs real play.
Trace the first missing state or caller and record the input that selects it.
Entries to check include `Player_DestroySixParticleEffects` (08239130), `Player_InitSixParticleEffects` (08239150), `Player_UpdateConvergingParticles` (082391A8), `sub_082392E8` (082392E8).
TSV group `needs real play / Link player / unattributed`.

### 8. Player · 36 candidates

Player / Player. Needs real play.
Closest recorded recipe is `staged/2FA5`.
Replay the nearest reached call site `Player_BeginDirectionalCue` and vary the input or state guarding the missing path.
Entries to check include `LinkPlayer_SetScaledDirectionalVelocity` (08238300), `Player_SetSecondaryActionFlags` (08238450), `Player_GetSecondaryActionFlags` (08238460), `Player_StopLocalActionSounds` (082384C8).
TSV group `needs real play / Player / staged/2FA5 at 08158F04`.

### 9. Nidhoggr · 35 candidates

Effects and presentation / Large scene animation controller (tentative). Near a save.
`auto/nidhoggr-4906-middle-cannon` entered `Nidhoggr_Create` on both engines with agreement through poll 1,778.
Start with `bank/0045` and reach scene 4906. Route `4906`.
Trigger `Nidhoggr` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `4909`, `6421`.
Entries to check include `SceneAnimation_UpdateSlotAnimation23` (08191ECC), `Nidhoggr_UpdateOneShotAnimation2F` (08192240), `Nidhoggr_UpdateOneShotAnimation30` (081922CC), `Nidhoggr_UpdateOneShotAnimation31` (08192358).
TSV group `near a save / Large scene animation controller (tentative) / B06E`.

### 10. Scripted message actor 08612344 (tentative) · 32 candidates

Scene actors and NPCs / Scripted message actor 08612344 (tentative). Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `SceneCharacter_OnStateChange` and vary the input or state guarding the missing path.
Entries to check include `SceneCharacter_SetWalkTargetToCurrentPosition` (081CC6CC), `SceneCharacter_StartTimedState17` (081CC794), `SceneCharacter_StartTimedState19` (081CC7EC), `SceneCharacter_WaitForState1D` (081CC894).
TSV group `needs real play / Scripted message actor 08612344 (tentative) / bank/0000 at 081CC610`.

### 11. Wireless Game Restart Session · 31 candidates

Link and wireless / Wireless game items and display (tentative). Needs a peer or hardware.
Start with `bank/0086` and reach scene 6595. Route `6595`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Recorded GCL procedures `1656`.
Entries to check include `WirelessGame_GetRoundCount` (080397AC), `WirelessGame_InitDisplayAndLinkCallbacks` (08039834), `WirelessGame_RestartSession` (08039870), `WirelessGameItem_SetRandomArcVelocity` (08039920).
TSV group `needs a peer or hardware / Wireless game items and display (tentative) / 8D63`.

### 12. Player · 30 candidates

Player / Player. Needs real play.
Closest recorded recipe is `staged/1488`.
Replay the nearest reached call site `sub_08231EF8` and vary the input or state guarding the missing path.
Entries to check include `Player_UpdateActionFacingSide` (08238238), `Player_SetAnimationIndex` (08238280), `Player_SetTetherMode` (082383D4), `Player_PlayLocalSong` (08238470).
TSV group `needs real play / Player / staged/1488 at 08231EF8`.

### 13. State actor kind 086121C4 (tentative) · 30 candidates

Scene actors and NPCs / State actor kind 086121C4 (tentative). Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `SceneCharacter_OnStateChange` and vary the input or state guarding the missing path.
Entries to check include `StoryCharacter_UpdateAnimation13State` (081C73D0), `StoryCharacter_StartAnimation23State` (081C81A4), `StoryCharacter_UpdateAnimation24State` (081C8254), `StoryCharacter_StartAnimation25State` (081C8310).
TSV group `needs real play / State actor kind 086121C4 (tentative) / bank/0000 at 081CC610`.

### 14. Axe · 28 candidates

Monsters / Axe. Near a save.
`auto/axe-3998-sword-and-orbit` entered `Axe_Create` on both engines with agreement through poll 34,039.
Start with `auto/axe-3998-sword-and-orbit` and reach scene 3998. Route `3998`.
Trigger `Axe` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1626`, `1627`.
Entries to check include `Axe_OnSecondaryColliderContact` (080F757C), `Axe_UpdateTargetWindup` (080F8E68), `Axe_UpdateTargetLunge` (080F8FFC), `Axe_OnAnimationReset` (080F9374).
TSV group `near a save / Axe / 2D30`.

### 15. Scene Npc · 28 candidates

Scene actors and NPCs / Scene NPC. Near a save.
`auto/story-actor-3254-dialogue-advance` entered `Otenko_CreateFromScript` on both engines with agreement through poll 1,589.
Start with `bank/0000` and reach scene 2201. Route `2201`.
Trigger `Scene Npc` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1035`, `1676`, `6317`, `6587`, `6615`, `8796`, `8804`.
Entries to check include `Otenko_UpdateAnimation17` (081CEA54), `Otenko_UpdateAnimation3AtCurrentPosition` (081CEABC), `Otenko_UpdateAnimation20` (081CEB24), `Otenko_UpdateAnimation23` (081CEBB8).
TSV group `near a save / Scene NPC / BB34`.

### 16. Hresvelgr · 25 candidates

Bosses / Hresvelgr. Near a save.
`auto/bank0023-continue` entered `Hresvelgr_Create` on both engines with agreement through poll 1,841.
Start with `bank/0023` and reach scene 3588. Route `3588`.
Trigger `Hresvelgr` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1681`, `6409`, `12942`.
Entries to check include `Math_ApproachEighth` (0819AF14), `Hresvelgr_SelectPlayerAnimation` (0819BF34), `Hresvelgr_OnBodyContact` (0819C0D0), `Hresvelgr_BeginDamageReaction` (0819C29C).
TSV group `near a save / Hresvelgr / C077`.

### 17. Actor graphics and basic states (tentative) · 25 candidates

Scene actors and NPCs / Actor graphics and basic states (tentative). Needs real play.
Closest recorded recipe is `auto/count-3247-bat-curtains`.
Replay the nearest reached call site `SceneActorState_DispatchPhaseHandler` and vary the input or state guarding the missing path.
Entries to check include `sub_08022694` (08022694), `SceneActorState_Acknowledge` (080236C0), `SceneActorState_AdvanceToState1C` (08023770), `SceneActorState_AdvanceToState1E` (0802383C).
TSV group `needs real play / Actor graphics and basic states (tentative) / auto/count-3247-bat-curtains at 08023D5C`.

### 18. Skeleton · 23 candidates

Monsters / Skeleton. Near a save.
`auto/skeleton-3232-revival` entered `Skeleton_Create` on both engines with agreement through poll 4,274.
Start with `bank/0003` and reach scene 2744 (Level-up lesson). Route `2744`.
Trigger `Skeleton` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1510`, `1511`, `1512`, `1513`, `1514`, `1515`, `1516`, `1517`.
Entries to check include `SceneActorControl_RestartBehavior57` (080B5724), `Skeleton_BeginStationaryPursuit` (080B57C0), `Skeleton_HandleVisibilityRequest` (080B5AA4), `Skeleton_InitializeCategoryProfile` (080B7350).
TSV group `near a save / Skeleton / AD03`.

### 19. Wireless Trade Menu · 22 candidates

Link and wireless / Wireless trade and selection menu (tentative). Needs a peer or hardware.
`auto/lane9-rfu-no-adapter` entered `WirelessTradeMenu_Create` on both engines with agreement through poll 2,540.
Start with `bank/0086` and reach scene 6595. Route `6595`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Recorded GCL procedures `1658`.
Entries to check include `WirelessGameMenu_LoadBackground` (080380C4), `WirelessGameMenu_SetStatusPanelState` (08038128), `WirelessGameMenu_SignalStatusPanel` (08038138), `WirelessGameMenu_UpdateHealthIndicators` (08038148).
TSV group `needs a peer or hardware / Wireless trade and selection menu (tentative) / AF33`.

### 20. Grid Attack Actor · 21 candidates

Scene actors and NPCs / Grid attack actor (tentative). Near a save.
`auto/nidhoggr-4915-deep-grid` entered `NidhoggrDuel_Create` on both engines with agreement through poll 1,580.
Start with `bank/0046` and reach scene 4915. Route `4915`.
Trigger `Grid Attack Actor` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `4339`, `4862`, `4918`, `6425`.
Entries to check include `NidhoggrDuel_OnBodyCollision` (08029904), `NidhoggrDuel_OnDamage` (08029CC0), `NidhoggrDuel_EmitSpriteParticles` (08029EB4), `NidhoggrDuel_UpdateDamageHold` (0802A4F4).
TSV group `near a save / Grid attack actor (tentative) / 917F`.

### 21. Player cue · 20 candidates

Player / Player cue. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `PlayerCue_Dispatch` and vary the input or state guarding the missing path.
Entries to check include `PlayerCue_UpdateAim` (08151484), `PlayerCue_UpdateRunTo` (081516C0), `PlayerCue_UpdateRunOverlay` (0815196C), `Player_UpdateThreePhaseBaseAnimationAction` (08151988).
TSV group `needs real play / Player cue / bank/0000 at 0815D6B0`.

### 22. Tagged Scene Npc · 18 candidates

Scene actors and NPCs / Tagged scene NPC. Near a save.
`auto/storage-2538-equipped-guard` entered `Kuro_CreateTagZeroFromScript` on both engines with agreement through poll 2,178.
Start with `bank/0007` and reach scene 2553. Route `2553`.
Use the native menu or story trigger for registry key `D774` and record the inputs that select the missing path.
Recorded GCL procedures `1790`.
Entries to check include `Kuro_SetTargetToCurrentPosition` (081D1720), `Kuro_UpdateMode18` (081D174C), `Kuro_UpdateMode19` (081D1778), `Kuro_UpdateMode22` (081D17F8).
TSV group `near a save / Tagged scene NPC / D774`.

### 23. HealthBurstEffect_Create · 18 candidates

Effects and presentation / Health burst effect. Needs real play.
Closest recorded recipe is `bank/0015`.
Replay the nearest reached call site `SceneHud_FinishPageExit` and vary the input or state guarding the missing path.
Entries to check include `FlickerParticle_UpdateSecondaryMotion` (0823511C), `FlickerParticle_StartSecondaryBurst` (08235174), `FlickerParticle_UpdatePool` (08235294), `HealthBurstEffect_UpdateFadeOut` (082352C8).
TSV group `needs real play / Health burst effect / 08235D68`.

### 24. RFU SDK 1024 · 17 candidates

Libraries / RFU SDK 1024. Needs a peer or hardware.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Entries to check include `STWI_set_MS_mode` (082440C4), `STWI_send_VersionStatusREQ` (082441E4), `STWI_send_ConfigStatusREQ` (08244250), `STWI_send_DataReadyAndChangeREQ` (08244534).
TSV group `needs a peer or hardware / RFU SDK 1024 / unattributed`.

### 25. Player · 17 candidates

Player / Player. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `Player_UpdateActionModeMovement` and vary the input or state guarding the missing path.
Entries to check include `Player_HasRequiredEnergy` (0813F89C), `Player_TickModeParticles` (08141404), `Player_UpdateHeldInteraction` (081432DC), `Player_UpdateHeldEnergyBurst` (08143604).
TSV group `needs real play / Player / bank/0000 at 0815788C`.

### 26. Scene effect · 17 candidates

Effects and presentation / Scene effect. Needs real play.
Closest recorded recipe is `staged/382F`.
Replay the nearest reached call site `SceneEffectQueue_UpdateEffects` and vary the input or state guarding the missing path.
Entries to check include `ShadowActor_UpdateTransition` (0819804C), `SceneEffect_UpdateFinishAnimation` (081980FC), `SceneActor_SetSavedPositionOffset` (08198158), `ShadowActor_UpdateThreeStageAction` (081981C8).
TSV group `needs real play / Scene effect / staged/382F at 08199094`.

### 27. Singleton Slot7 · 16 candidates

Bosses / Vanargand head. Near a save.
`auto/vanargand-head-ending-outcome` entered `VanargandHead_Create` on both engines with agreement through poll 4,169.
Start with `bank/0070` and reach scene 6165. Route `6165`.
Trigger `Singleton Slot7` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `6313`, `6314`, `6587`.
Entries to check include `sub_081EEE30` (081EEE30), `sub_081EEEBC` (081EEEBC), `VanargandHead_EnterIdleState` (081EF14C), `VanargandHead_EnterAlternateMovementState` (081EF1F4).
TSV group `near a save / Vanargand head / 5856`.

### 28. Sword · 16 candidates

Monsters / Sword. Needs real play.
Closest recorded recipe is `staged/DB8D`.
Replay the nearest reached call site `Sword_InitAttackComponents` and vary the input or state guarding the missing path.
Entries to check include `ActorPhase_OrbitParent` (080F4B94), `Sword_UpdateHorizontalWaveReturn` (080F4FA8), `Sword_UpdateDepthWaveReturn` (080F508C), `Sword_DecelerateReturn` (080F5170).
TSV group `needs real play / Sword / staged/DB8D at 080F6F90`.

### 29. ScriptedColliderActor_Create · 15 candidates

Effects and presentation / Large fragment effect. Needs real play.
Trace the first missing state or caller and record the input that selects it.
Entries to check include `LargeFragmentEffect_OnCollision` (0812CE90), `LargeFragmentEffect_InitCollider` (0812CE94), `LargeFragmentEffect_UpdateCollider` (0812CF30), `SceneSlot_Allocate` (0812CF50).
TSV group `needs real play / Large fragment effect / 0812D390`.

### 30. Group Objects · 15 candidates

Field objects and hazards / Group objects (tentative). Stageable.
`auto/staged-field-object-destroys` entered `BatFlock_CreateTask` on both engines with agreement through poll 2,638.
Closest recorded recipe is `auto/staged-field-object-destroys`.
Add a fixture for `E534` with its recorded arguments and assert one of the missing handlers.
Entries to check include `BatFlockBat_SetFacingAnim` (0800FA5C), `BatFlockBat_UpdateAnimation` (0800FAB8), `BatFlockBats_StartStraightAdvance` (0800FC28), `BatFlockBats_StartLaunch` (0800FE98).
TSV group `stageable / Group objects (tentative) / E534`.

### 31. Ghoul · 14 candidates

Monsters / Ghoul. Near a save.
`auto/reachability-vorn-hidden-recovery` entered `Ghoul_Create` on both engines with agreement through poll 4,287.
Start with `bank/0002` and reach scene 2698 (Opening cell / first chest tutorial). Route `2698`.
Trigger `Ghoul` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1496`, `1497`, `1498`, `1499`, `1500`.
Entries to check include `Ghoul_UpdateDyingState` (08086A2C), `Ghoul_UpdateDeathAnimation` (08086AFC), `Ghoul_UpdateHiddenRecovery` (08086B6C), `Ghoul_UpdateDisplacementRecovery` (08089168).
TSV group `near a save / Ghoul / 05A5`.

### 32. Mummy · 14 candidates

Monsters / Mummy. Near a save.
`auto/reachability-vorn-hidden-recovery` entered `Mummy_Create` on both engines with agreement through poll 4,287.
Start with `bank/0031` and reach scene 4017. Route `4017`.
Trigger `Mummy` through its native encounter and record inputs for the missing state or reaction.
Recorded GCL procedures `1502`, `1503`, `1504`.
Entries to check include `Mummy_OnUnusedState` (080D0EB8), `Mummy_UpdateHiddenRecovery` (080D1CD0), `Mummy_UpdateRevival` (080D1EA0), `Mummy_UpdateDying` (080D203C).
TSV group `near a save / Mummy / 6913`.

### 33. RFU SDK 1024 · 14 candidates

Libraries / RFU SDK 1024. Needs a peer or hardware.
Closest recorded recipe is `auto/lane9-rfu-cancel`.
Exercise the missing send, receive, disconnect, or hardware state with a peer or device fixture.
Entries to check include `STWI_send_SC_EndREQ` (08244354), `STWI_send_DataTxREQ` (0824445C), `STWI_send_DataTxAndChangeREQ` (082444A4), `STWI_send_MS_ChangeREQ` (08244510).
TSV group `needs a peer or hardware / RFU SDK 1024 / auto/lane9-rfu-cancel at 080364C0`.

### 34. ActorGlyphTrail_Create · 14 candidates

Scene actors and NPCs / Actor glyph trail. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `PlayerCue_Dispatch` and vary the input or state guarding the missing path.
Entries to check include `ActorGlyphTrail_SetState` (082377A8), `ActorGlyphTrail_UpdateAnchor` (082377B8), `ActorGlyphTrail_UpdateParticles` (08237938), `ActorGlyphTrail_EmitParticle` (08237A28).
TSV group `needs real play / Actor glyph trail / 08237E7C`.

### 35. FragmentBurst_Create · 14 candidates

Effects and presentation / Fragment burst. Needs real play.
Closest recorded recipe is `auto/b29`.
Replay the nearest reached call site `DebrisMote_UpdatePool` and vary the input or state guarding the missing path.
Entries to check include `FragmentBurst_RunCompletionScript` (081281B4), `FragmentBurst_OnContact` (081281CC), `sub_081281D0` (081281D0), `FragmentBurst_NoOpState` (08128264).
TSV group `needs real play / Fragment burst / 081287D4`.

### 36. FragmentEffect_Create · 14 candidates

Effects and presentation / Fragment effect. Needs real play.
Trace the first missing state or caller and record the input that selects it.
Entries to check include `FragmentEffect_OnColliderContact` (0812C310), `FragmentEffect_InitCollider` (0812C314), `FragmentEffect_UpdateCollider` (0812C3B0), `sub_0812C3D0` (0812C3D0).
TSV group `needs real play / Fragment effect / 0812CAAC`.

### 37. Link selection · 14 candidates

Link and wireless / Link selection. Needs real play.
Closest recorded recipe is `staged/1745`.
Replay the nearest reached call site `ScriptPanel_PollSelection` and vary the input or state guarding the missing path.
Entries to check include `LinkSelection_WaitForEmptySlots` (0810A9D0), `SceneSelection_WaitForSlotTransition` (0810AACC), `LinkSession_OnStageIconComplete` (0810ABAC), `SessionMenu_CreateStageIconDisplay` (0810ABC0).
TSV group `needs real play / Link selection / staged/1745 at 08109DF8`.

### 38. Radial burst effect · 14 candidates

Effects and presentation / Radial burst effect. Needs real play.
Closest recorded recipe is `bank/0000`.
Replay the nearest reached call site `Player_UpdateActionModeMovement` and vary the input or state guarding the missing path.
Entries to check include `sub_08235DB0` (08235DB0), `sub_08235E20` (08235E20), `CallbackGroup_EmitAtPosition` (08235EE0), `RadialBurstEffect_UpdateBurstParticle` (08236024).
TSV group `needs real play / Radial burst effect / bank/0000 at 0815788C`.

### 39. Scene HUD · 14 candidates

Menus, HUD and dialogue / Scene HUD. Needs real play.
Closest recorded recipe is `auto/axe-3998-sword-and-orbit`.
Replay the nearest reached call site `SceneHud_DispatchSelectedAction` and vary the input or state guarding the missing path.
Entries to check include `SceneHud_BeginSelectedActionTransfer` (0816DBAC), `SceneHud_BeginRandomActionReturn` (0816DC78), `SceneHud_FinishRandomActionReturn` (0816DD70), `PauseDisplay_BeginRandomTransition` (0816F240).
TSV group `needs real play / Scene HUD / auto/axe-3998-sword-and-orbit at 0816FB0C`.

### 40. Actor Ensure Controller · 13 candidates

Scene actors and NPCs / Actor animation controller (tentative). Near a save.
`auto/tutorial-1480-otenko-curve` entered `TutorialOtenko_EnsureController` on both engines with agreement through poll 2,244.
Start with `bank/0086` and reach scene 6595. Route `6595`.
Use the native menu or story trigger for registry key `8AAB` and record the inputs that select the missing path.
Recorded GCL procedures `1482`.
Entries to check include `TutorialOtenkoPalette_UpdateFade` (081E3550), `TutorialOtenko_OnControllerIdle` (081E5604), `TutorialOtenko_UpdateAppearanceAnimation` (081E59CC), `TutorialOtenko_UpdateCompactEntryAnimation` (081E5C4C).
TSV group `near a save / Actor animation controller (tentative) / 8AAB`.
