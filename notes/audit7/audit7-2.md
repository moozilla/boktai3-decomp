# Audit 7, lane 2 (2026-12-09): never-judged credited recipes, index 2 mod 3

## Hand-off

* Branch `claude/wk-audit7-2`. All 196 recipes of this slice judged; verdicts in
  `notes/audit7/audit7-2.json` (`{"STEM": {verdict, notShown, reason, blob, soleCredits}}`;
  testbench scenarios are keyed `staged/XXXX` with `blob: null`, since they have no recipe file).
* Not done here, on purpose (the brief): `outcome_audit_c.json` and `outcome_judged.json` were not
  edited. The orchestrator merges the three lanes' JSON into the register and runs
  `judged.py --record`; every `notShown` name was checked against `symbols/functions.csv`.
* No replay was run (all work before 03:00 PST). Every verdict comes from reading the recipe's input,
  staging and outcome and the matched C of the functions it alone credits.
* Next step: merge into the register. Then `staged/XXXX` keys need a decision: `judged.py` keys
  verdicts by movie recipe stem, so testbench scenarios cannot carry one today (a tooling gap).

## How the slice was built

Credited recipes = rows with `yes:` in `coverage/SUMMARY.md` (611) minus every stem in
`outcome_audit_c.json` or `outcome_judged.json` (590 never judged, on main 64d39c1725), sorted by the
stem after `auto/` or `staged/`; this lane took indices 2, 5, 8, ... (196 recipes).
"Sole" functions: ledger rows with a ROM-agreement witness whose `port_recipes` contain exactly one
credited recipe. That is an approximation (it ignores the through-tick cut), but it found the
recipes that matter: 55 of the 196 credit 278 functions alone; 141 credit none.

## Counts

| | Recipes | Sole functions | Withheld (`notShown`) |
|---|---:|---:|---:|
| Credit functions alone | 55 (all `pass`) | 278 | 139 |
| Credit nothing alone, movies | 94 (78 pass, 15 weak, 1 fail) | 0 | 0 |
| Credit nothing alone, testbench scenarios | 47 (12 pass, 35 weak) | 0 | 0 |

Standard (re-reviews 2-7): a function is shown only if a stub (do nothing, or a wrong return)
would change a sampled value. Empty functions, palette/sprite/sound/particle/text work and writes
no sample reads earn no credit. A query whose true answer is 0 is not shown (a stub returning 0
stores the same).

The one `fail`: `pirate-island-outcome` samples only the title and the loaded save (scene 4572,
story 127, fixed position): a save loaded and nothing else. It credits no function alone.

`weak` (50): movie recipes whose samples show only a loaded save plus a walk step (five
`bankNNNN-continue`), a room reached (`b40-storage-equipment-outcome`, `bank0000-intro-npc`,
`lane9-record-book-sealed`, `pilot-vanargand-head-chase`, `reachability-solarsmith-tutorial`,
`reachability-warp-circle-ancient-tree`, `san-miguel-forge-tutorial`), a position only
(`pilot-dark-castle-cloud-armor`, `reachability-player-resource-dash-bright`), or a claim the
samples contradict (`pilot-vanargand-left-claw`: "strikes land" with boss HP 7316 in both
samples); and 35 testbench scenarios whose outcome is existence only (the staged task is present
from 1690; nothing it does afterwards is sampled). None of them credits a function alone, so
`weak` costs nothing today (and `rebuild.judgment_state` keeps credit for `weak` anyway; see
re-review 7's tooling gap).

## Recipes that credit functions alone

| Recipe | Sole | Verdict | Withheld | Functions withheld |
|---|---:|---|---:|---|
| `pilot-nidhoggr-deck-flyby` | 26 | pass | 24 | `Nidhoggr_CreateDistanceLimitedEffect`, `Nidhoggr_SelectRandomPart22AlternateAnimation`, `Nidhoggr_UpdateDistanceLimitedEffect`, `Nidhoggr_UpdateOneShotAnimation15`, `Nidhoggr_UpdateOneShotAnimation18`, `Nidhoggr_UpdateOneShotAnimation19`, `Nidhoggr_UpdateOneShotAnimation1A`, `Nidhoggr_UpdateOneShotAnimation1B`, `Nidhoggr_UpdateOneShotAnimation2F`, `Nidhoggr_UpdateOneShotAnimation30`, `Nidhoggr_UpdateOneShotAnimation31`, `Nidhoggr_UpdateOneShotAnimation32`, `Nidhoggr_UpdateOneShotAnimation33`, `Nidhoggr_UpdateOneShotAnimation34`, `Nidhoggr_UpdateOneShotAnimation35`, `Nidhoggr_UpdateOneShotAnimation36`, `Nidhoggr_UpdateOneShotAnimation37`, `Nidhoggr_UpdateOneShotAnimation39`, `Nidhoggr_UpdateOneShotAnimation3A`, `Nidhoggr_UpdatePartAnimation1C`, `Nidhoggr_UpdatePartAnimation1D`, `Nidhoggr_UpdatePartAnimation21`, `Nidhoggr_UpdatePartAnimation25`, `SceneAnimation_UpdateSlotAnimation23` |
| `staged-otenko-controller` | 20 | pass | 9 | `TutorialOtenkoPalette_BeginFade`, `TutorialOtenkoPalette_UpdateFadeAndNotify`, `TutorialOtenko_BeginScriptedAnimationPhaseNine`, `TutorialOtenko_InitPaletteEffectPose`, `TutorialOtenko_SetSpritePriorityFromScript`, `TutorialOtenko_UpdateBlinkBurstDisappearance`, `TutorialOtenko_UpdateFadeAnimation`, `TutorialOtenko_UpdateRotatingAnimation5`, `TutorialOtenko_UpdateRotatingAnimation9` |
| `staged-sound-camera-commands` | 17 | pass | 8 | `Camera_ClearSwayCounter`, `Palette_ClearGrayscale`, `Palette_RefreshObjectBanks`, `Sound_FadeInChannel12`, `Sound_FadeInChannel12FromScript`, `Sound_PauseChannel12FromScript`, `Sound_ResumePersistentSongsFromScript`, `Sound_SetPlayer10VolumeFromScript` |
| `staged-bat-flock-commands` | 15 | pass | 3 | `BatFlockBat_Deactivate`, `BatFlockBat_SetFacingAnim`, `BatFlockBat_UpdateAnimation` |
| `bank0070-vanargand-drain` | 12 | pass | 3 | `Player_GetCollisionData`, `PositionedEffect_EmitParticles`, `SceneParticle_CreateParticles` |
| `staged/DB8D` | 12 | pass | 9 | `ChildGroup_AdvanceLaunchCycle`, `ChildGroup_LaunchNextInactiveMember`, `ChildGroup_ShowDamageNumber`, `ChildGroup_UpdateAlternatingCallbacks`, `ColorPulse_ApplyContact`, `Ivy_UpdateDefeatBurst`, `Ivy_WaitForColorRelease`, `PhaseObject_BeginEntryMotion`, `PhaseObject_ConvergeEntries` |
| `staged-pooled-actor` | 10 | pass | 6 | `ActorPool_UnlinkObject`, `Actor_OnColliderContact`, `Actor_OnControllerDestroy`, `Actor_ShowDamageNumber`, `Actor_StartDamageFlash`, `MotionPool_Destroy` |
| `link-score-panel-session` | 9 | pass | 4 | `LinkMenu_DrawRandomizedFourDigitNumber`, `LinkScorePanel_HideSprites`, `LinkScorePanel_SetNumber`, `LinkScorePanel_UpdateRollingNumber` |
| `pilot-pause-map-options-accessories` | 9 | pass | 9 | `GameState_UnequipConsumableSlot`, `MapMenu_SelectDirection`, `MapScreen_RefreshAreaDisplay`, `MenuSelection_ProcessOptionInput`, `MenuSelection_RefreshOptionText`, `PauseMenu_UpdateConfigChoice`, `SelectionPanel_WaitConfirmDelay`, `StatusOptions_MapSelectionMask`, `StatusOptions_SaveOptions` |
| `staged-effect-object-destroys` | 9 | pass | 7 | `CallbackPool_Destroy`, `ClockEvents_Destroy`, `NumericOverlay_Destroy`, `PaletteFrames_Destroy`, `PoisonHand_Destroy`, `SceneMessageSprite_Destroy`, `ShadowRegistry_UnlinkEntry` |
| `staged-menu-script-prompt` | 8 | pass | 7 | `ScriptPrompt_Destroy`, `ScriptPrompt_DrawFooterText`, `ScriptPrompt_Initialize`, `ScriptPrompt_ResetDisplay`, `ScriptPrompt_SetFromScript`, `ScriptPrompt_Update`, `ScriptPrompt_UpdateSelection` |
| `pile-trap-4572-solar-pile` | 7 | pass | 0 | - |
| `staged-reference-queries` | 7 | pass | 4 | `PileDriver_WriteScriptStatus`, `SceneLifecycle_DisablePlayTimeCounter`, `Script_ConsumeOptionalKeywordValue`, `Terrain_GetFloorKindFromScript` |
| `staged-save-queries` | 7 | pass | 2 | `ForgingBook_HasDiscoveredAllItems`, `SaveData_GetUnusedStatus` |
| `pilot-dark-castle-dual-armor-break` | 6 | pass | 2 | `ActorPalette_FadeWhite`, `Armor_StartSlowWhiteFade` |
| `pilot-password-accepted-new-game` | 6 | pass | 0 | - |
| `pilot-white-forest-tarot-card` | 6 | pass | 4 | `Hud_DrawStatusMetersAndCounts`, `MenuTransition_UpdateTimedMessage`, `PauseMenu_OnItemUseDelayUpdate`, `SceneHud_IncreaseStatBonus` |
| `reachability-nidhoggr-duel-contact` | 6 | pass | 2 | `NidhoggrDuel_UpdateDeathAction`, `ProjectedDisplay_SetHeight` |
| `pilot-hresvelgr-dark-fang` | 5 | pass | 4 | `ActorAction_WaitThenChangeBehavior`, `ActorReaction_BeginCollisionPhase`, `HresvelgrState_Hold37`, `Hresvelgr_UpdateFlaggedMotionBurst` |
| `reachability-count-threshold-transition` | 5 | pass | 2 | `BackgroundFlash_BeginAlternating`, `BackgroundFlash_UpdateAlternating` |
| `staged-game-state-setters` | 5 | pass | 0 | - |
| `staged-otenko-motion-phases` | 5 | pass | 0 | - |
| `staged-scene-stimulus` | 5 | pass | 0 | - |
| `pilot-axe-3998-fight` | 4 | pass | 0 | - |
| `pilot-white-forest-vorn-dark-fang` | 4 | pass | 3 | `SceneActorReaction_BeginReactionSound`, `Vorn_HasActiveResponse`, `Vorn_ResumeReactionRoute` |
| `staged-registry-skeleton-variants` | 4 | pass | 0 | - |
| `link-lobby-answer` | 3 | pass | 0 | - |
| `reachability-accessory-shop-move` | 3 | pass | 3 | `Shop_BeginConsumableSwapPair`, `Shop_ClassifyConsumableMove`, `Shop_FindConsumableAssignment` |
| `staged-registry-ghosts` | 3 | pass | 2 | `Ghost_RequestVisibility`, `SceneActor_BeginLinkedIdleReaction` |
| `staged-registry-tentacle` | 3 | pass | 0 | - |
| `staged/6A37` | 3 | pass | 1 | `MagicCannonDeparture_OnDestroy` |
| `axe-3998-sword-and-orbit` | 2 | pass | 0 | - |
| `bike-shop-custom-rename-race` | 2 | pass | 2 | `ModifierMenu_ToggleSelection`, `Modifier_RemoveSelection` |
| `forging-book-navigation-open` | 2 | pass | 2 | `ForgingBook_IsItemDiscoveryRecorded`, `ForgingBook_SetItemNameText` |
| `lane9-eeprom-reload` | 2 | pass | 2 | `rfu_REQ_stopMode`, `rfu_STC_REQ_callback` |
| `lane9-solar-exposure-timestamp` | 2 | pass | 0 | - |
| `pilot-pirate-island-coffin` | 2 | pass | 2 | `FloatingEffect_Bob`, `FloatingEffect_ShrinkAway` |
| `reachability-solarsmith-earth-modifier` | 2 | pass | 2 | `PlayerAttackEffect_EmitPaletteFourTrail`, `Player_OnWeaponHitApplyEarth` |
| `reachability-vanargand-head-departure` | 2 | pass | 0 | - |
| `staged-armor-scene-commands` | 2 | pass | 2 | `Armor_UpdateTurnTriggerCompletion`, `DirectionalActor_UpdateVisibilityDelay` |
| `vanargand-interlude-approach` | 2 | pass | 2 | `Vanargand_UpdateActiveExitTransition`, `Vanargand_UpdateDelayedPartAnimation` |
| `bank0033-continue` | 1 | pass | 0 | - |
| `bank0046-duel-strike` | 1 | pass | 1 | `NidhoggrDuelBurst_OnContact` |
| `dark-castle-armor-combat-palette` | 1 | pass | 1 | `Armor_UpdateAlignedAttackDecision` |
| `pilot-lifeless-town-count` | 1 | pass | 0 | - |
| `pilot-lost-paradise-ooze` | 1 | pass | 1 | `Ooze_ReadScriptValueList` |
| `pilot-white-forest-frost-armor` | 1 | pass | 0 | - |
| `pirate-island-cannon-departure` | 1 | pass | 1 | `ShipWheel_RequestStop` |
| `staged-armor-t5-cloud` | 1 | pass | 0 | - |
| `staged-nidhoggr-cutscene-commands` | 1 | pass | 0 | - |
| `staged-npc-otenko-fade` | 1 | pass | 1 | `Otenko_DestroyTransitionEffect` |
| `staged-registry-mimic` | 1 | pass | 1 | `Mimic_ResetPursuitDrawable` |
| `staged/056E` | 1 | pass | 0 | - |
| `staged/1488` | 1 | pass | 0 | - |
| `staged/44BC` | 1 | pass | 1 | `ChallengeMenu_GetStoredRank` |

## Doubtful calls (least certain first)

* `staged/DB8D` (Sword): one end sample of the task position. Credited the landing-to-scatter
  teleport chain (y 732 = target + 350); the later attack updates may also move it, which one
  sample cannot order.
* `pilot-nidhoggr-deck-flyby`: 20 one-shot part animation steppers withheld. They set the done flags
  `Nidhoggr_UpdatePartSequences` waits on; if the deck form's departure waits on a part sequence, a
  stub would show. Not established without a trace.
* `pilot-hresvelgr-dark-fang`: four reaction handlers withheld; a stalled reaction might block later
  damage.
* `staged-reference-queries`: which terrain query stores the 0 was inferred from call order, not
  decoded; `Terrain_GetFloorKindFromScript` withheld, `Terrain_GetCellWordFromScript` credited.
* `staged-registry-ghosts`: `Ghost_ResetMovementState` credited from positions reading 0 and then
  growing along fresh paths; the zeroing may come from the calling block.
* Credited because a stub stalls a script or behavior wait (read from the code, not traced):
  `pilot-white-forest-frost-armor` (`SceneAudioEvent_FadeInChannel10` consumes the trigger),
  `reachability-vanargand-head-departure`, `pilot-lifeless-town-count`,
  `reachability-count-threshold-transition` (`SceneActorState_AdvanceToState02`),
  `pilot-dark-castle-dual-armor-break` (two action handlers), `bank0070-vanargand-drain` (the homing
  shot), `pilot-axe-3998-fight` (the Axe attack cycle; the lookahead inputs depend on its path).
* `staged-registry-mimic`: agrees with re-review 7's doubt; `Mimic_ResetPursuitDrawable` withheld.
