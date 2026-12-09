# audit7-0: verdicts on never-judged credited recipes (slice 0 mod 3)

Tags: #port #coverage #audit

## Hand-off

* Done: all 197 recipes of the slice are judged (index 0 mod 3 in the sorted list of credited
  stems that have no entry in `outcome_judged.json` or `outcome_audit_c.json`): 145 `auto/` and
  52 `staged/`. Verdicts are in `notes/audit7/audit7-0.json` (verdict, notShown, reason, blob).
  Branch `claude/wk-audit7-0`, no PR.
* Not done: nothing in the slice. No replays were run (all decisions came from reading the
  recipes, the observers, the stage specs and the C).
* Next step for a successor: fold `audit7-0.json` into the judged register (I was told not to
  edit it), then rebuild the ledger. Two tooling gaps decide how much of this takes effect (below).

## Counts

| | Recipes |
|---|---:|
| Judged | 197 |
| pass | 161 |
| weak | 35 |
| fail | 1 |
| Recipes that alone credit functions | 54 (315 sole functions) |
| ... of which withhold at least one (pass + notShown) | 48 |
| Sole functions withheld | 156 of 315 |

The 54 recipes with sole credits were read in depth: each sole function against the samples
(would a do-nothing stub or a wrong return change a sampled value?). The 143 that credit nothing
alone got a shorter check: does the closing outcome show a real change caused by play or by the
stage, and not by poking state.

## Withheld functions (pass + notShown)

Withholding uses `pass` with `notShown`, as rereview7 did, because `weak` keeps credit.

* `auto/b40-dark-trance-sunlight-outcome`: Player_AccumulateAction, Player_EmitPeriodicEffect,
  SceneActor_SpawnModeParticles (counter and particles; not sampled).
* `auto/bank0000-otenko-tutorial-return`: both TutorialOtenko animation functions.
* `auto/bank0007-accessory-purchase`: all 4 consumable shop functions (no balance, bag or
  accessory sample despite the name).
* `auto/bank0044-nidhoggr-deck`: Nidhoggr_DestroyCutscene.
* `auto/bike-shop-solar-city-loop`: Modifier_ScaleKindFourStat.
* `auto/dual-armor-charge-exchange`: the three VulcanCannon functions.
* `auto/lane9-data-cancel`: MessagePanel_HideTextWindow, MessagePanel_OnDestroy.
* `auto/lane9-solar-minimum-staged`: all 3.
* `auto/link-record-panel-exit`: LinkRecordPanel_Destroy, LinkRecordPanel_RemoveWidgets.
* `auto/link-session-record-menu`: both (the destroy callback and its sprite removal).
* `auto/lost-paradise-move-sequence`: WarpCircle_RequestRetraction.
* `auto/nidhoggr-duel-exchange-outcome`: all 5 (impact fragments and sprite pool frames).
* `auto/pilot-ancient-tree-coffin`: all 6 tether and platform functions.
* `auto/pilot-bike-exchange-weather-items`: SceneHud_LaunchActionIcon.
* `auto/pilot-pause-dark-loan-borrow`: MenuSequence_BeginAnimation6, MenuSequence_SlideAnimationLeft.
* `auto/pilot-pause-swords-loan-card`: 7 of 20.
* `auto/pilot-ratatosk-dark-fang`: 4 reaction and state functions.
* `auto/pilot-sabata-dark-fang`: 3.
* `auto/pilot-san-miguel-storage-discard`: 8 of 11.
* `auto/pilot-vanargand-defeat`: the two Nudge functions, SceneryMotion_UpdateAbsoluteSines.
* `auto/pilot-vanargand-head-chase-quit`: GameOver_UpdateExitDelay.
* `auto/pirate-island-eastern-decks-outcome`: all 13 (skeleton attacks and projectile pools).
* `auto/ratatosk-pile-driver`: all 7 (link effect and burst emitter helpers).
* `auto/reachability-solarsmith-first-status`, `-second-status`: the status roll.
* `auto/reachability-storage-sword-deposit`: all 3.
* `auto/result-minigame-transformation`: TransformMarker_ClearVector.
* `auto/sound-test-menu`: all 3.
* `auto/staged-absent-object-commands`: the 4 trigger functions (results not stored).
* `auto/staged-armor-t11-knight`: Armor_OnPartStateSound.
* `auto/staged-effect-schedule-remove`: SceneEffectSchedule_Destroy, AnimatedBodyPool_Destroy.
* `auto/staged-message-window-setters`: SetArgumentFromScript, SetChoicesFromScript, SetStringFromPc.
* `auto/staged-npc-kuro-states`: BlendPalette, OscillatePaletteBlend, UpdateArcMove, UpdateWalkToTarget.
* `auto/staged-npc-otenko-projected`: Otenko_UpdateProjectedIdle.
* `auto/staged-npc-story-restarts`: 4 (they act on characters the observer does not follow).
* `auto/staged-npc-story-states`: 16 of 45 (animation handlers whose done flag is never sampled
  at 1, plus SunOrb_CreatePlayerTargeted).
* `auto/staged-registry-bat`: SceneActorControl_ConsumeLiftFlag.
* `auto/staged-registry-ghoul`: Ghoul_ResetRouteState.
* `auto/staged-registry-vorn`: the two RepeatedEffect ticks, SceneActor_ResetContextAnimation.
* `auto/staged-script-records`: Inventory_SetEntryFromScript (returns 0, as a stub would).
* `auto/vanargand-head-ending-outcome`: Otenko_PlayAttachmentEffect.
* `auto/wireless-result-panel`: WirelessGame_BeginResults.
* `staged/162E` (3), `staged/2B8C` (all 7), `staged/7CA2` (all 3), `staged/82B7` (1),
  `staged/B426` (4), `staged/DFDC` (2).

Recipes with sole credits where everything was credited: `pilot-white-forest-traveling-merchant`,
`time-result-dismiss`, `staged-cell-and-map-markers`, `staged-hud-commands`,
`staged-pop-in-sprite`, `staged-save-request`.

## Weak and fail

* 34 `staged/` existence outcomes are `weak`: the task or room actor is absent at 1689 and present
  at 1690, then nothing sampled changes, so only creation is shown. None of them credits a
  function alone, so the verdict changes nothing in the ledger today.
* `auto/staged-fight-ooze` is `weak`: the ooze spawns and every later sample is identical.
* `auto/staged-otenko-interaction` is `fail`: its three samples are identical. The input variant
  `staged-otenko-interaction-input` is the one that can show something.

## Doubtful cases

* `dual-armor-charge-exchange`: the cannons may contribute to the player damage sampled, but the
  damage cannot be attributed to them over the armor's own attacks; withheld.
* `pirate-island-eastern-decks-outcome`: player damage is sampled, but which skeleton attack or
  projectile caused it is not; all 13 withheld. A replay with a stubbed attack would decide it.
* `pilot-ancient-tree-coffin`: the tether and platform functions move things nobody samples.
* `lane9-solar-minimum-staged`: the NPC functions run, but their states are not in a sample.
* `pilot-vanargand-defeat`: samples are thin between the start and the defeat; the boss AI is
  credited by the boss fight precedent, the screen nudges are not.
* `staged/DFDC`: the Vorn facing attack is credited on position and HP changes under input.
* `staged-npc-story-states`: the two restart handlers (0x22, 0x27) are credited by inference
  (the character is back at state 1 after the first two commands).
* `bank0071-vanargand-departure`: the boss record appears and disappears in a cutscene; no
  control shows that input causes it. Judged `pass` (it credits nothing alone).
* RNG: some withheld helpers consume random numbers (particles, status rolls). A stub could
  shift a later random draw and change a sampled value indirectly. I did not count that as
  shown; the standard asks for the function's effect, not its side effect on the RNG.
* Disagreement with rereview7 on `pilot-bike-exchange-weather-items`: rereview7 found it holds and
  did not act on the HUD icon functions. I withhold SceneHud_LaunchActionIcon (visual only) and
  credit the rest.

## Tooling gaps

* `rebuild.py` (around line 1435) applies judgments only to recipes with a `recipe` path, so the
  `staged/` verdicts here are records only. Withholding for `staged/162E`, `2B8C`, `7CA2`,
  `82B7`, `B426` and `DFDC` takes effect only once the rebuild reads staged judgments.
* `weak` keeps credit (`rebuild.judgment_state`), as rereview7 noted. That is why withholding is
  written as `pass` + `notShown`.
