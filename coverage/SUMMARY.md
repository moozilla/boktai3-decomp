# Source port coverage

Tags: #port #coverage #tooling

- **Entered on the port:** 79.87% (9,467 / 11,853) of the function symbol inventory.
- **Entered with ROM agreement:** 73.87% (8,756 / 11,853) of the function symbol inventory.

The C progress inventory is 80.16% (9,467 / 11,810) entered and 74.14% (8,756 / 11,810) entered with agreement. The ledger includes all 11,857 unique addresses from the two inventories.

55 shim or replacement trace IDs ran. Their evidence is listed in [trace.tsv](trace.tsv).

Strict agreement requires a completed `portcov-v3` interval, equality at every input poll, a reviewed closing observation that both engines satisfy at the final poll (a movie `outcome`, a bank `expectedOutcome`, a `stageWitness` with its command-omitted control, or a targeted `*V1` observer), a battery both engines load from the same bytes, and entry of the original body on each executor before the closing observation. The ledger retains the shortest passing witness per function, measured in input polls, preferring ordinary play.

## Evidence by kind

C progress inventory. The first four rows partition the entered functions. A staged witness later reached by ordinary play moves to the first row. Linked play is its own class: it is never added to the agreed totals.

| Evidence | Unique addresses | Change vs the previous committed ledger |
|---|---:|---:|
| Strict agreement in ordinary play | 67.24% (7,941 / 11,810) | +0.00 pp |
| Additional strict agreement, staged on both engines | 6.90% (815 / 11,810) | +0.00 pp |
| Agreement in linked play only, scripted peer (beside the totals; DECISIONS row 21) | 1.36% (161 / 11,810) | +0.00 pp |
| Entered on the port only, no strict agreement | 4.66% (550 / 11,810) | +0.01 pp |
| **Entered on the port, all kinds** | 80.16% (9,467 / 11,810) | +0.01 pp |

Equality alone, the rule before reviewed outcomes were required, would credit 77.21% (9,119 / 11,810). The difference comes from strict intervals without a reviewed closing observation or with an implicit battery; see "Uncredited strict intervals".

Ordinary play by where it starts. A bank battery is built, not saved by the game: `tools/assets/saves.py write_sav` copies the game-state regions of an emulator savestate taken mid-room into a template save, stamps the script timestamp and sets the "has saved" bit (tools/portcov/README.md, "What a bank battery is"). Whether play from a built battery is ordinary play is an open ruling (docs/DONE.md).

| Ordinary evidence | Unique addresses |
|---|---:|
| Only from bank batteries (built saves) | 23.29% (2,750 / 11,810) |
| From an erased battery (power-on) | 43.95% (5,191 / 11,810) |
| From the continuous playthrough (`auto/pilot-continuous`) | 40.66% (4,802 / 11,810) |

**Shown only by stall or desync:** 44 credited functions of the C progress inventory are credited only through a pair the stub test showed by a stall or a desync (notes/stubtest/shown_by_stall.tsv; docs/DECISIONS.md row 11: counted, flagged).

## Distance to done

The C progress inventory is a fixed total of 11,810 functions. Each is in exactly one row. Done means every function agreed; 3,054 (25.86%) are not agreed yet, 2,343 of them never entered on the port. Frontier classes are from [FRONTIER.md](FRONTIER.md).

| Status | Functions | Share |
|---|---:|---:|
| Agreed in ordinary play | 7,941 | 67.24% |
| Agreed, staged on both engines only | 815 | 6.90% |
| Agreed in linked play only, scripted peer (not agreed for done; DECISIONS row 21) | 161 | 1.36% |
| Entered on the port, no agreement yet | 480 | 4.06% |
| Never called in the ROM (70 entered on the port only) | 1,188 | 10.06% |
| Not entered: needs real play | 737 | 6.24% |
| Not entered: near a save | 366 | 3.10% |
| Not entered: needs a peer or hardware | 107 | 0.91% |
| Not entered: stageable | 15 | 0.13% |
| **Total** | 11,810 | 100.00% |

| One-console reachable, agreed | Agreed / (inventory - never called - set aside) |
|---|---:|
| Set aside: needs a peer, not entered (tools/done.py) | 83.27% (8,756 / 10,515) |
| Set aside: every unagreed function of the peer class, entered or not | 84.97% (8,756 / 10,305) |

The first reading sets a peer-class function aside only until a link recipe enters it, so it falls when link recipes run although no function loses credit; the second keeps the class fixed (`frontier.needs_peer`).

| Inventory | Baseline entered | Strict entered | Baseline with agreement | Strict with agreement |
|---|---:|---:|---:|---:|
| Function symbols | 59.35% (6,756 / 11,384) | 79.87% (9,467 / 11,853) | 41.33% (4,705 / 11,384) | 73.87% (8,756 / 11,853) |
| C progress | 57.98% (6,847 / 11,810) | 80.16% (9,467 / 11,810) | 40.25% (4,753 / 11,810) | 74.14% (8,756 / 11,810) |

**Under half their blocks run:** 219 entered functions. This counts pre-optimization LLVM IR blocks across the whole port run union.

| Category | Functions | Entered | With ROM agreement |
|---|---:|---:|---:|
| Intentional assembly | 47 | 0.00% (0 / 47) | 0.00% (0 / 47) |
| Engine core | 983 | 77.82% (765 / 983) | 75.38% (741 / 983) |
| Effects and presentation | 1,634 | 76.19% (1,245 / 1,634) | 69.65% (1,138 / 1,634) |
| Field objects and hazards | 1,065 | 84.51% (900 / 1,065) | 81.03% (863 / 1,065) |
| Menus, HUD and dialogue | 2,012 | 89.91% (1,809 / 2,012) | 84.59% (1,702 / 2,012) |
| Minigames | 117 | 97.44% (114 / 117) | 94.87% (111 / 117) |
| Scene actors and NPCs | 1,793 | 82.54% (1,480 / 1,793) | 77.58% (1,391 / 1,793) |
| Link and wireless | 639 | 67.29% (430 / 639) | 37.40% (239 / 639) |
| Monsters | 1,460 | 84.38% (1,232 / 1,460) | 82.40% (1,203 / 1,460) |
| Bosses | 867 | 82.01% (711 / 867) | 78.89% (684 / 867) |
| Player | 717 | 60.53% (434 / 717) | 56.90% (408 / 717) |
| Hardware, time and save | 225 | 84.89% (191 / 225) | 82.22% (185 / 225) |
| Libraries | 298 | 52.35% (156 / 298) | 30.54% (91 / 298) |

## Coverage by recipe set

Counts are cumulative on the C progress inventory.

| Recipe set | Entered | Gain | With ROM agreement | Gain |
|---|---:|---:|---:|---:|
| Testbench | 39.73% (4,692 / 11,810) | +39.73 pp | 0.00% (0 / 11,810) | +0.00 pp |
| Also checkpoint and bank movies | 43.55% (5,143 / 11,810) | +3.82 pp | 0.00% (0 / 11,810) | +0.00 pp |
| Also archived Autopilot | 80.16% (9,467 / 11,810) | +36.61 pp | 73.82% (8,718 / 11,810) | +73.82 pp |

1099 replays. ROM evidence: 1 different, 887 match, 195 port-only, 16 unavailable.

161 replays use the ROM's recorded lag VBlanks (movie `vblanks`): `auto/axe-3998-sword-and-orbit` (393 pairs, 1078 extra frames), `auto/b26` (196 pairs, 1143 extra frames), `auto/b29` (851 pairs, 2450 extra frames), `auto/b40-dark-trance-sunlight-outcome` (42 pairs, 391 extra frames), `auto/b40-storage-equipment-outcome` (78 pairs, 489 extra frames), `auto/bank0000-modifier-exit` (147 pairs, 591 extra frames), `auto/bank0000-otenko-tutorial-return` (82 pairs, 187 extra frames), `auto/bank0001-dream-transition` (280 pairs, 497 extra frames), `auto/bank0002-first-bok-exit` (27 pairs, 240 extra frames), `auto/bank0002-otenko-lesson` (18 pairs, 207 extra frames), `auto/bank0002-prison-crate` (48 pairs, 297 extra frames), `auto/bank0002-skeleton-encounter` (59 pairs, 337 extra frames), `auto/bank0002-skeleton-finish` (79 pairs, 359 extra frames), `auto/bank0002-skylight-shade` (34 pairs, 247 extra frames), `auto/bank0004-bronze-victory` (23 pairs, 228 extra frames), `auto/bank0004-seal-release` (71 pairs, 356 extra frames), `auto/bank0007-weapon-transactions` (64 pairs, 302 extra frames), `auto/bank0029-axe-contact` (739 pairs, 1472 extra frames), `auto/bank0029-open-trinity-wall` (573 pairs, 933 extra frames), `auto/bank0039-flame-victory` (48 pairs, 263 extra frames), `auto/bank0042-cloud-finish` (82 pairs, 294 extra frames), `auto/bank0044-nidhoggr-deck` (132 pairs, 378 extra frames), `auto/bank0044-octopus-hold` (11 pairs, 207 extra frames), `auto/bank0064-ratatosk-live` (164 pairs, 372 extra frames), `auto/bank0064-ratatosk-strike` (151 pairs, 359 extra frames), `auto/bank0069-vanargand-arrival` (197 pairs, 429 extra frames), `auto/bank0071-vanargand-departure` (136 pairs, 329 extra frames), `auto/bank0071-vanargand-head` (92 pairs, 277 extra frames), `auto/bank0072-ending-transition` (136 pairs, 331 extra frames), `auto/bank0085-dream-strike` (189 pairs, 877 extra frames), `auto/bank0085-dream-timeout` (223 pairs, 919 extra frames), `auto/bank0085-results-confirm` (120 pairs, 321 extra frames), `auto/bank0086-credits-watch` (165 pairs, 357 extra frames), `auto/bike-shop-custom-rename-race` (75 pairs, 358 extra frames), `auto/bike-shop-solar-city-loop` (33 pairs, 244 extra frames), `auto/count-3247-bat-curtains` (192 pairs, 413 extra frames), `auto/credits-new-cycle` (249 pairs, 814 extra frames), `auto/hresvelgr-solar-roots` (109 pairs, 330 extra frames), `auto/lane9-clock-doll-sunday` (16 pairs, 213 extra frames), `auto/lane9-eeprom-game-clear` (69 pairs, 645 extra frames), `auto/lane9-flame-shutter` (54 pairs, 372 extra frames), `auto/lane9-link-unlock-fresh-save` (476 pairs, 1612 extra frames), `auto/lane9-link-unlock-map-open` (435 pairs, 829 extra frames), `auto/lane9-rtc-fault-absent` (3 pairs, 81 extra frames), `auto/lane9-rtc-fault-power-fail` (3 pairs, 82 extra frames), `auto/lane9-rtc-fault-twelve-hour` (3 pairs, 82 extra frames), `auto/lane9-solar-exposure-timestamp` (18 pairs, 214 extra frames), `auto/lifeless-town-skeleton-contact` (25 pairs, 254 extra frames), `auto/link-record-panel-exit` (44 pairs, 230 extra frames), `auto/nidhoggr-body-part-defeat` (164 pairs, 361 extra frames), `auto/pilot-ancient-tree-count-rematch` (148 pairs, 395 extra frames), `auto/pilot-ancient-tree-ivy-grab` (37 pairs, 274 extra frames), `auto/pilot-ancient-tree-pile-driver-escape` (31 pairs, 250 extra frames), `auto/pilot-axe-3998-fight` (386 pairs, 1070 extra frames), `auto/pilot-axe-fade-attack-cycle` (385 pairs, 1069 extra frames), `auto/pilot-bike-exchange-weather-items` (81 pairs, 298 extra frames), `auto/pilot-coffin-bike-fairy-tail-shot-sprite` (27 pairs, 212 extra frames), `auto/pilot-dark-castle-circle-return` (32 pairs, 288 extra frames), `auto/pilot-dark-castle-destruction-demo` (36 pairs, 265 extra frames), `auto/pilot-dark-castle-paradise-circle` (185 pairs, 784 extra frames), `auto/pilot-dark-castle-trinity-lift` (36 pairs, 312 extra frames), `auto/pilot-ghost-3911-fight` (36 pairs, 278 extra frames), `auto/pilot-hresvelgr-defeat` (179 pairs, 378 extra frames), `auto/pilot-hresvelgr-full-battle` (179 pairs, 378 extra frames), `auto/pilot-hresvelgr-north-gust` (114 pairs, 313 extra frames), `auto/pilot-hresvelgr-slam-loop` (73 pairs, 272 extra frames), `auto/pilot-hresvelgr-south-rim` (97 pairs, 296 extra frames), `auto/pilot-lifeless-town-coffin-trap-bounce` (61 pairs, 378 extra frames), `auto/pilot-lifeless-town-coffin-trap-fall` (59 pairs, 363 extra frames), `auto/pilot-lifeless-town-coffin-trap-fall-together` (61 pairs, 378 extra frames), `auto/pilot-lifeless-town-count` (212 pairs, 449 extra frames), `auto/pilot-lifeless-town-count-bats` (200 pairs, 428 extra frames), `auto/pilot-lifeless-town-count-bats-strike` (200 pairs, 428 extra frames), `auto/pilot-lifeless-town-iron-armor` (96 pairs, 313 extra frames), `auto/pilot-lifeless-town-redshroom-cell-gates` (88 pairs, 525 extra frames), `auto/pilot-lost-paradise-approach` (46 pairs, 278 extra frames), `auto/pilot-nidhoggr-cutscene-trinity` (139 pairs, 386 extra frames), `auto/pilot-nidhoggr-deck-defeat` (90 pairs, 298 extra frames), `auto/pilot-nidhoggr-deck-flyby` (173 pairs, 372 extra frames), `auto/pilot-nidhoggr-deck-flyby-parts` (173 pairs, 372 extra frames), `auto/pilot-nidhoggr-deck-weak-point-sparks` (50 pairs, 237 extra frames), `auto/pilot-nidhoggr-full-battle` (148 pairs, 380 extra frames), `auto/pilot-paradise-phantom-sabata-rocks` (129 pairs, 458 extra frames), `auto/pilot-password-accepted-new-game` (53 pairs, 237 extra frames), `auto/pilot-pirate-green-key-sword` (57 pairs, 533 extra frames), `auto/pilot-pirate-skeletons` (29 pairs, 371 extra frames), `auto/pilot-pirate-sword-exit` (58 pairs, 551 extra frames), `auto/pilot-ratatosk-full-battle` (78 pairs, 296 extra frames), `auto/pilot-ratatosk-trinity-cutscene` (466 pairs, 683 extra frames), `auto/pilot-sabata-defeat` (112 pairs, 318 extra frames), `auto/pilot-sabata-ice-lanes` (38 pairs, 235 extra frames), `auto/pilot-sabata-orb-volleys` (174 pairs, 371 extra frames), `auto/pilot-vanargand-defeat` (226 pairs, 423 extra frames), `auto/pilot-vanargand-head-chase` (54 pairs, 246 extra frames), `auto/pilot-vanargand-head-chase-quit` (53 pairs, 239 extra frames), `auto/pilot-vanargand-head-chase-retry` (112 pairs, 314 extra frames), `auto/pilot-vorn-3984-fight` (315 pairs, 766 extra frames), `auto/pilot-white-forest-bomber` (215 pairs, 498 extra frames), `auto/pilot-white-forest-carmilla-blend` (669 pairs, 1006 extra frames), `auto/pilot-white-forest-fireball` (316 pairs, 886 extra frames), `auto/pilot-white-forest-frost-armor` (45 pairs, 273 extra frames), `auto/pilot-white-forest-frost-lens` (285 pairs, 744 extra frames), `auto/pilot-white-forest-garigari-soda` (58 pairs, 328 extra frames), `auto/pilot-white-forest-ghoul` (44 pairs, 307 extra frames), `auto/pilot-white-forest-ice-plate` (254 pairs, 670 extra frames), `auto/pilot-white-forest-tarot-card` (54 pairs, 364 extra frames), `auto/pilot-white-forest-traveling-merchant` (49 pairs, 314 extra frames), `auto/pilot-white-forest-trinity-wall` (249 pairs, 638 extra frames), `auto/pilot-worst-ending-finale` (70 pairs, 280 extra frames), `auto/ratatosk-arena-opening-outcome` (129 pairs, 339 extra frames), `auto/ratatosk-defeat` (223 pairs, 425 extra frames), `auto/ratatosk-pile-driver` (499 pairs, 725 extra frames), `auto/reachability-carmilla-paradise-scene` (15 pairs, 203 extra frames), `auto/reachability-coffin-bike-fairy-tail` (55 pairs, 240 extra frames), `auto/reachability-coffin-bike-mine` (59 pairs, 327 extra frames), `auto/reachability-coffin-bike-sidewinder` (49 pairs, 310 extra frames), `auto/reachability-coffin-bike-spread` (51 pairs, 319 extra frames), `auto/reachability-coffin-trap-bounce` (67 pairs, 384 extra frames), `auto/reachability-count-threshold-transition` (28 pairs, 238 extra frames), `auto/reachability-dark-castle-purification-orb` (233 pairs, 461 extra frames), `auto/reachability-hresvelgr-collider-contact` (118 pairs, 336 extra frames), `auto/reachability-nidhoggr-duel-contact` (43 pairs, 241 extra frames), `auto/reachability-otenko-epilogue` (108 pairs, 298 extra frames), `auto/reachability-otenko-sensor-time` (24 pairs, 118 extra frames), `auto/reachability-ratatosk-first-threshold` (167 pairs, 375 extra frames), `auto/reachability-ratatosk-sun-orb` (177 pairs, 385 extra frames), `auto/reachability-sabata-summon-sequence` (127 pairs, 328 extra frames), `auto/reachability-solarsmith-earth-modifier` (75 pairs, 314 extra frames), `auto/reachability-solarsmith-first-status` (76 pairs, 315 extra frames), `auto/reachability-solarsmith-flame-modifier` (78 pairs, 320 extra frames), `auto/reachability-solarsmith-forge-result` (60 pairs, 285 extra frames), `auto/reachability-solarsmith-second-status` (74 pairs, 313 extra frames), `auto/reachability-solarsmith-sol-modifier` (81 pairs, 362 extra frames), `auto/reachability-trinity-piledriver` (22 pairs, 220 extra frames), `auto/reachability-vanargand-head-departure` (125 pairs, 328 extra frames), `auto/reachability-vanargand-head-sprite-trail` (42 pairs, 227 extra frames), `auto/result-minigame-transformation` (116 pairs, 309 extra frames), `auto/sabata-dream-vanargand-timeout` (88 pairs, 219 extra frames), `auto/san-miguel-forge-result` (53 pairs, 277 extra frames), `auto/soft-reset-after-game-over` (64 pairs, 425 extra frames), `auto/solar-sensor-midroom` (42 pairs, 390 extra frames), `auto/staged-armor-t11-knight` (23 pairs, 215 extra frames), `auto/staged-armor-t13-dual` (20 pairs, 212 extra frames), `auto/staged-armor-t7-flame` (19 pairs, 211 extra frames), `auto/staged-nidhoggr-cutscene-commands` (1643 pairs, 1834 extra frames), `auto/staged-npc-story-route-clock` (10 pairs, 204 extra frames), `auto/staged-registry-ghosts` (22 pairs, 300 extra frames), `auto/staged-registry-vorn` (19 pairs, 270 extra frames), `auto/t77` (4649 pairs, 14523 extra frames), `auto/t77-erased-opening` (384 pairs, 728 extra frames), `auto/t77-sealed-prison-outcome` (381 pairs, 725 extra frames), `auto/trinity-3931-bomber-wall` (290 pairs, 668 extra frames), `auto/trinity-before-count-outcome` (31 pairs, 229 extra frames), `auto/v26` (196 pairs, 1143 extra frames), `auto/v29` (851 pairs, 2450 extra frames), `auto/vanargand-6587-shaking-departure` (137 pairs, 332 extra frames), `auto/vanargand-exit-ending-arrival` (480 pairs, 714 extra frames), `auto/vanargand-head-departure` (162 pairs, 357 extra frames), `auto/vanargand-paradise-exchange-outcome` (195 pairs, 427 extra frames), `auto/white-forest-axe-defeat` (358 pairs, 1144 extra frames), `auto/white-forest-trinity-wall` (224 pairs, 605 extra frames).

567 replays use the ROM's recorded solar timer interrupts (movie `solarIrqs`, tools/portcov/solar_irqs.mjs): 7263253 syncs, 74581085 handler calls in all. 320 replays with a ROM match run on the port's own timer interrupts instead: `auto/b29s`, `auto/b35`, `auto/b36`, `auto/b37`, `auto/b38`, `auto/b40`, `auto/b40-frost-axe-outcome`, `auto/b44`, `auto/bike-race-cable-peer`, `auto/crossover-rfu-adapter`, `auto/crossover-rfu-combat`, `auto/crossover-rfu-decline`, `auto/crossover-rfu-form`, `auto/crossover-rfu-fruit`, `auto/crossover-rfu-local-defeat`, `auto/crossover-rfu-peer`, `auto/crossover-rfu-recovery`, `auto/crossover-rfu-request-error`, `auto/crossover-rfu-round`, `auto/crossover-rfu-selection`, `auto/crossover-rfu-signal-loss`, `auto/crossover-rfu-timeout`, `auto/crossover-rfu-win`, `auto/crossover-rfu-wrong-serial`, `auto/data-distribution-astro`, `auto/lane9-solar-minimum-staged`, `auto/pilot-continuous`, `auto/staged-armor-scene-commands`, `auto/staged-armor-t5-cloud`, `auto/staged-armor-t9-frost`, `auto/staged-npc-story-states`, `auto/staged-registry-crows`, `auto/staged-registry-ghoul`, `auto/staged-registry-skeleton-variants`, `auto/vanargand-coffin-bike-start-prompt`, 2 actor, 83 bank, 13 checkpoint, 2 example, 10 menu, 175 staged.

## What agreement means under a solar schedule

A replay with a schedule (movie `solarIrqs`) runs the solar interrupt handler where the ROM ran it, and no port timer-3 interrupt. Its agreement means: given the ROM's interrupt timing, the port agrees with the ROM on what the `portcov-v3` projection shows. The projection holds no solar sensor state (GPIO shadow, phase, counter, measuring flag, result); that is compared only when `tools/portcov/solar_irqs.mjs record` writes a schedule.

Not exercised by scheduled replays (the port's own timer-3 interrupt and its setup): `Solar_InitTimer` (witness: auto/pilot-hresvelgr-dark-fang-actions@1189), `Solar_ShutdownTimer` (witness: auto/pilot-hresvelgr-dark-fang-actions@1189), `Solar_Enable` (witness: auto/pilot-hresvelgr-dark-fang-actions@1189), `Solar_Disable` (witness: auto/pilot-hresvelgr-dark-fang-actions@1189). A port error in their interrupt or timer setup shows only in a replay without a schedule.

33 credited movie replays carry no schedule and run on the port's own timer interrupts: `auto/b29s`, `auto/b35`, `auto/b36`, `auto/b37`, `auto/b38`, `auto/b40`, `auto/b40-frost-axe-outcome`, `auto/b44`, `auto/bike-race-cable-peer`, `auto/crossover-rfu-adapter`, `auto/crossover-rfu-combat`, `auto/crossover-rfu-decline`, `auto/crossover-rfu-form`, `auto/crossover-rfu-local-defeat`, `auto/crossover-rfu-peer`, `auto/crossover-rfu-recovery`, `auto/crossover-rfu-request-error`, `auto/crossover-rfu-round`, `auto/crossover-rfu-selection`, `auto/crossover-rfu-signal-loss`, `auto/crossover-rfu-timeout`, `auto/crossover-rfu-wrong-serial`, `auto/data-distribution-astro`, `auto/lane9-solar-minimum-staged`, `auto/pilot-continuous`, `auto/staged-armor-scene-commands`, `auto/staged-armor-t5-cloud`, `auto/staged-armor-t9-frost`, `auto/staged-npc-story-states`, `auto/staged-registry-crows`, `auto/staged-registry-ghoul`, `auto/staged-registry-skeleton-variants`, `auto/vanargand-coffin-bike-start-prompt`. The 156 credited testbench scenarios never carry one.
63 functions are agreed only through them: `Actor_UpdateKindFiveEntryEight`, `Actor_UpdateKindFourEntryFive`, `Actor_UpdateKindFourEntryTen`, `Armor_UpdateCloseCombatDecision`, `Armor_UpdateFacingDecision`, `Armor_BehaviorScriptedAttack`, `AxeArmor_UpdateDeath`, `Bat_RestoreSavedState`, `Crow_BeginScriptedAction`, `Crow_ResetGroundState`, `DebrisMote_CreateWithOptions`, `DirectionalForce_ConfigureRandom`, `DirectionalForce_ConfigureRandomFromScript`, `DirectionalForce_SetThresholdFromScript`, `DirectionalForce_Stop`, `DirectionalForce_StopFromScript`, `EffectParticle_UpdateDriftBeforeHoming`, `EffectParticle_UpdateHoming`, `FeatherEffectPool_DestroyTask`, `FeatherEffectPool_Init`, `GameState_AddListEntryFromScript`, `GameState_SetMapRevealFlagFromScript`, `Ghoul_UpdateDyingState`, `Ghoul_UpdateHiddenRecovery`, `InventoryGrid_UpdateStatPreview`, `MenuSelection_ProcessConfirmation`, `MessageActor_OnState27ReturnToIdle`, `MessageActor_OnState2BAdvanceMessage`, `MessageActor_OnState2EWaitForCompletion`, `MessageActor_OnState2FWaitForCompletion`, `MessageActor_StartState43`, `MessageActor_StartState45`, `MessageActor_StartState4F`, `MessageActor_WaitForState44`, `MessageActor_WaitForState46`, `MessageActor_WaitForState50`, `MessageActor_WaitForState51`, `MessageActor_WaitForState5A`, `PauseMenu_ReadDirectionRepeat`, `Player_ConsumeEnergyWithModifier`, `Player_ModifyValueByMissingLife`, `Presentation_CommitListValues`, `Presentation_UpdateAllocationSelection`, `ProjectileEffect_OnColliderExpire`, `SceneActorControl_OnContact`, `SceneActors_HandleDamageReaction`, `SceneActors_UpdateShrinkingReaction`, `SceneCharacter_SelectCommandState10`, `SceneCharacter_SelectCommandState11`, `SceneCharacter_StartTimedState17`, `SceneCharacter_StartTimedState19`, `SceneCharacter_WaitForState1D`, `SceneCharacter_WaitForState22AndResume`, `SceneCharacter_WaitForState26`, `SelectionMenu_Back`, `SelectionMenu_Close`, `StoryCharacter_StartAnimation23State`, `StoryCharacter_StartAnimation25State`, `StoryCharacter_StartKind5Animation6Then7`, `StoryCharacter_UpdateAnimation24State`, `StoryCharacter_UpdateAnimation26State`, `StoryCharacter_UpdateHoverBob`, `StoryCharacter_UpdateRiseToTerrain`.

- `auto/t77-implicit-intro-control` first differs at tick 1632, port frame 1648, in story (port `-1`, expected `0`).

## Uncredited strict intervals

698 strict intervals earn credit. Others that agree at every poll earn none: 3 control: outcome already holds at the load poll 1309, 5 control: outcome already holds at the load poll 1399, 1 control: outcome already holds at the load poll 2236, 15 control: outcome also holds in the load-only control (no input after the load), 2 control: outcome also holds in the no-input control (no input at all), 2 control: outcome not met at the close (outcome:rtc-fault-v1: sunClockDate), 2 linked play awaiting its row-21 review, 156 no reviewed outcome, 1 outcome read as not about the credited play: same content as judged-fail `lane9-link-unlock-fresh-save`: On main the port does not reach the recorded poll count (32,123 of 35,691), so no strict interval; the outcome (reload after reset) also does not check the unlock., 2 weak outcome naming no function (withholds the credit only it gives).

## Reviewed judgments

1 recipes carry a reviewer's `fail` reading (tools/portcov/tests/outcome_audit_c.json) and earn no credit. A judgment (`pass`, `weak` or `fail`) names the recipe blob it read; it carries over a change only in recorded timing (`solarIrqs`, `vblanks`), checked by the tool. Any other change makes the recipe "needs re-review": it earns no credit until a reviewer records a judgment for the new blob. 2 recipes need re-review:
- `auto/crossover-rfu-fruit`: linked play: no row-21 review names a function (docs/DECISIONS.md row 21) Credit held back from 0 functions.
- `auto/crossover-rfu-win`: linked play: no row-21 review names a function (docs/DECISIONS.md row 21) Credit held back from 0 functions.
In all 0 functions lose credit until these are read again (each listed under its shortest would-be witness).

14 judgments name recipes that no longer exist (orphaned): `staged/162E` (pass), `staged/2B8C` (pass), `staged/44BC` (pass), `staged/6A37` (pass), `staged/70B6` (pass), `staged/73FE` (pass), `staged/7CA2` (pass), `staged/82B7` (pass), `staged/9053` (pass), `staged/ACE3` (pass), `staged/B426` (pass), `staged/DB8D` (pass), `staged/DFDC` (pass), `staged/FE92` (pass).


| Recipe | Evidence | Port result | Trace IDs | ROM result | Agrees through tick | Credit |
|---|---|---|---:|---|---:|---|
| `actor/01A2` | port-only | pass | 1118 | port-only | — | — |
| `actor/0314` | port-only | pass | 1097 | port-only | — | — |
| `actor/056E` | port-only | pass | 1091 | port-only | — | — |
| `actor/05A5` | port-only | pass | 1341 | port-only | — | — |
| `actor/0866` | port-only | pass | 1086 | port-only | — | — |
| `actor/0AC7` | port-only | pass | 1245 | port-only | — | — |
| `actor/0B50` | port-only | pass | 1119 | port-only | — | — |
| `actor/0BFE` | port-only | hang | 0 | unavailable | — | — |
| `actor/0E37` | port-only | pass | 1086 | port-only | — | — |
| `actor/0F87` | port-only | pass | 1107 | port-only | — | — |
| `actor/12C4` | port-only | pass | 1091 | port-only | — | — |
| `actor/1488` | port-only | pass | 1145 | port-only | — | — |
| `actor/15DE` | port-only | pass | 1086 | port-only | — | — |
| `actor/162E` | port-only | pass | 1115 | port-only | — | — |
| `actor/1744` | port-only | pass | 1201 | port-only | — | — |
| `actor/1745` | port-only | pass | 1217 | port-only | — | — |
| `actor/1909` | port-only | pass | 1092 | port-only | — | — |
| `actor/1C82` | port-only | pass | 1089 | port-only | — | — |
| `actor/1E93` | port-only | pass | 1310 | port-only | — | — |
| `actor/2388` | port-only | pass | 1113 | port-only | — | — |
| `actor/2687` | port-only | pass | 1096 | port-only | — | — |
| `actor/2734` | port-only | pass | 1086 | port-only | — | — |
| `actor/286F` | port-only | pass | 1092 | port-only | — | — |
| `actor/287D` | port-only | pass | 1133 | port-only | — | — |
| `actor/28CB` | port-only | pass | 1109 | port-only | — | — |
| `actor/2B8C` | port-only | pass | 1239 | port-only | — | — |
| `actor/2C8A` | port-only | pass | 1107 | port-only | — | — |
| `actor/2D30` | port-only | pass | 1297 | port-only | — | — |
| `actor/2FA5` | port-only | pass | 1091 | port-only | — | — |
| `actor/30AC` | port-only | pass | 1141 | port-only | — | — |
| `actor/33FF` | port-only | pass | 1149 | port-only | — | — |
| `actor/34EA` | port-only | pass | 1137 | port-only | — | — |
| `actor/377D` | port-only | pass | 1096 | port-only | — | — |
| `actor/382F` | port-only | pass | 1089 | port-only | — | — |
| `actor/3960` | port-only | pass | 1146 | port-only | — | — |
| `actor/3A31` | port-only | hang | 0 | unavailable | — | — |
| `actor/3C9F` | port-only | pass | 1243 | port-only | — | — |
| `actor/3D38` | port-only | pass | 1137 | port-only | — | — |
| `actor/3D64` | port-only | pass | 1094 | port-only | — | — |
| `actor/3D91` | port-only | pass | 1089 | port-only | — | — |
| `actor/3DB0` | port-only | pass | 1092 | port-only | — | — |
| `actor/3DF7` | port-only | pass | 1118 | port-only | — | — |
| `actor/3F74` | port-only | pass | 1114 | port-only | — | — |
| `actor/3F99` | port-only | pass | 1253 | port-only | — | — |
| `actor/4063` | port-only | pass | 1167 | port-only | — | — |
| `actor/4383` | port-only | pass | 1093 | port-only | — | — |
| `actor/44BC` | port-only | pass | 1202 | port-only | — | — |
| `actor/472E` | port-only | pass | 1086 | port-only | — | — |
| `actor/4759` | port-only | pass | 1092 | port-only | — | — |
| `actor/4963` | port-only | pass | 1090 | port-only | — | — |
| `actor/4A25` | port-only | pass | 1086 | port-only | — | — |
| `actor/4CD8` | port-only | pass | 1163 | port-only | — | — |
| `actor/4D4D` | port-only | pass | 1097 | port-only | — | — |
| `actor/4DDF` | port-only | pass | 1104 | port-only | — | — |
| `actor/4E69` | port-only | pass | 1086 | port-only | — | — |
| `actor/5153` | port-only | pass | 1159 | port-only | — | — |
| `actor/52BF` | port-only | pass | 1132 | port-only | — | — |
| `actor/55C2` | port-only | pass | 1089 | port-only | — | — |
| `actor/55E9` | port-only | pass | 1089 | port-only | — | — |
| `actor/5734` | port-only | pass | 1096 | port-only | — | — |
| `actor/5856` | port-only | pass | 1130 | port-only | — | — |
| `actor/5941` | port-only | pass | 1086 | port-only | — | — |
| `actor/5CBB` | port-only | hang | 0 | unavailable | — | — |
| `actor/6273` | port-only | pass | 1086 | port-only | — | — |
| `actor/62C5` | port-only | pass | 1096 | port-only | — | — |
| `actor/648F` | port-only | hang | 0 | unavailable | — | — |
| `actor/680E` | port-only | pass | 1231 | port-only | — | — |
| `actor/6913` | port-only | pass | 1234 | port-only | — | — |
| `actor/6A37` | port-only | pass | 1139 | port-only | — | — |
| `actor/70B6` | port-only | pass | 1176 | port-only | — | — |
| `actor/71BA` | port-only | pass | 1087 | port-only | — | — |
| `actor/723E` | port-only | pass | 1095 | port-only | — | — |
| `actor/7314` | port-only | pass | 1097 | port-only | — | — |
| `actor/73FE` | port-only | pass | 1094 | port-only | — | — |
| `actor/778B` | port-only | pass | 1093 | port-only | — | — |
| `actor/794C` | port-only | pass | 1086 | port-only | — | — |
| `actor/7BBC` | port-only | pass | 1090 | port-only | — | — |
| `actor/7C56` | port-only | pass | 1304 | port-only | — | — |
| `actor/7C62` | port-only | pass | 1092 | port-only | — | — |
| `actor/7CA2` | port-only | pass | 1150 | port-only | — | — |
| `actor/7F5E` | play | pass | 740 | match | 2296 | no reviewed outcome |
| `actor/80E2` | port-only | pass | 1132 | port-only | — | — |
| `actor/8192` | port-only | pass | 1092 | port-only | — | — |
| `actor/82B7` | port-only | pass | 1090 | port-only | — | — |
| `actor/8337` | port-only | pass | 1153 | port-only | — | — |
| `actor/84CF` | port-only | pass | 1130 | port-only | — | — |
| `actor/87E4` | port-only | pass | 1240 | port-only | — | — |
| `actor/8EA3` | port-only | pass | 1136 | port-only | — | — |
| `actor/8ECD` | port-only | pass | 1104 | port-only | — | — |
| `actor/8FCC` | port-only | pass | 1089 | port-only | — | — |
| `actor/9053` | port-only | pass | 1093 | port-only | — | — |
| `actor/9066` | port-only | pass | 1094 | port-only | — | — |
| `actor/917F` | port-only | pass | 1139 | port-only | — | — |
| `actor/9284` | port-only | pass | 1132 | port-only | — | — |
| `actor/92BE` | port-only | pass | 1091 | port-only | — | — |
| `actor/9519` | port-only | pass | 1122 | port-only | — | — |
| `actor/9531` | port-only | pass | 1090 | port-only | — | — |
| `actor/95A8` | port-only | pass | 1091 | port-only | — | — |
| `actor/95F8` | port-only | pass | 1092 | port-only | — | — |
| `actor/96CD` | port-only | hang | 0 | unavailable | — | — |
| `actor/975E` | port-only | pass | 1099 | port-only | — | — |
| `actor/98CB` | port-only | pass | 1102 | port-only | — | — |
| `actor/98EC` | port-only | pass | 1346 | port-only | — | — |
| `actor/99CA` | port-only | pass | 1095 | port-only | — | — |
| `actor/9C24` | port-only | pass | 1096 | port-only | — | — |
| `actor/9CC2` | port-only | pass | 1090 | port-only | — | — |
| `actor/9E8D` | port-only | pass | 1220 | port-only | — | — |
| `actor/A046` | port-only | pass | 1133 | port-only | — | — |
| `actor/A2DB` | port-only | pass | 1132 | port-only | — | — |
| `actor/A4FC` | port-only | pass | 1125 | port-only | — | — |
| `actor/A628` | port-only | pass | 1094 | port-only | — | — |
| `actor/A67B` | port-only | hang | 0 | unavailable | — | — |
| `actor/A8CB` | port-only | pass | 1136 | port-only | — | — |
| `actor/A8F1` | port-only | pass | 1094 | port-only | — | — |
| `actor/AB8E` | play | pass | 1090 | match | 2296 | no reviewed outcome |
| `actor/ACE3` | port-only | pass | 1090 | port-only | — | — |
| `actor/AD03` | port-only | pass | 1283 | port-only | — | — |
| `actor/AE71` | port-only | pass | 1110 | port-only | — | — |
| `actor/AEB2` | port-only | pass | 1090 | port-only | — | — |
| `actor/AF33` | port-only | pass | 1096 | port-only | — | — |
| `actor/B06E` | port-only | pass | 1123 | port-only | — | — |
| `actor/B0BC` | port-only | hang | 0 | unavailable | — | — |
| `actor/B164` | port-only | pass | 1086 | port-only | — | — |
| `actor/B3D1` | port-only | pass | 1101 | port-only | — | — |
| `actor/B426` | port-only | pass | 1203 | port-only | — | — |
| `actor/B4B4` | port-only | pass | 1086 | port-only | — | — |
| `actor/B639` | port-only | pass | 1086 | port-only | — | — |
| `actor/B87B` | port-only | pass | 1116 | port-only | — | — |
| `actor/BB34` | port-only | pass | 1135 | port-only | — | — |
| `actor/BCD2` | port-only | pass | 1090 | port-only | — | — |
| `actor/BD3D` | port-only | pass | 1129 | port-only | — | — |
| `actor/BEF5` | port-only | pass | 1242 | port-only | — | — |
| `actor/C077` | port-only | pass | 1313 | port-only | — | — |
| `actor/C0B0` | port-only | pass | 1086 | port-only | — | — |
| `actor/C281` | port-only | pass | 1212 | port-only | — | — |
| `actor/C3BC` | port-only | pass | 1222 | port-only | — | — |
| `actor/C419` | port-only | pass | 1089 | port-only | — | — |
| `actor/C438` | port-only | pass | 1090 | port-only | — | — |
| `actor/C52A` | port-only | pass | 1098 | port-only | — | — |
| `actor/C60F` | port-only | pass | 1089 | port-only | — | — |
| `actor/C946` | port-only | pass | 1097 | port-only | — | — |
| `actor/CBB0` | port-only | pass | 1118 | port-only | — | — |
| `actor/CC28` | port-only | pass | 1086 | port-only | — | — |
| `actor/CCD3` | port-only | pass | 1220 | port-only | — | — |
| `actor/CF58` | port-only | pass | 1097 | port-only | — | — |
| `actor/CFD2` | port-only | pass | 1097 | port-only | — | — |
| `actor/D017` | port-only | pass | 1216 | port-only | — | — |
| `actor/D3A9` | port-only | pass | 1086 | port-only | — | — |
| `actor/D459` | port-only | pass | 1119 | port-only | — | — |
| `actor/D53D` | port-only | pass | 1093 | port-only | — | — |
| `actor/D854` | port-only | pass | 1086 | port-only | — | — |
| `actor/D972` | port-only | pass | 1218 | port-only | — | — |
| `actor/D9D3` | port-only | pass | 1091 | port-only | — | — |
| `actor/DA0B` | port-only | pass | 1169 | port-only | — | — |
| `actor/DA0E` | port-only | pass | 1128 | port-only | — | — |
| `actor/DB8D` | port-only | pass | 1173 | port-only | — | — |
| `actor/DC21` | port-only | pass | 1097 | port-only | — | — |
| `actor/DFC6` | port-only | pass | 1086 | port-only | — | — |
| `actor/DFDC` | port-only | pass | 1292 | port-only | — | — |
| `actor/E00D` | port-only | pass | 1099 | port-only | — | — |
| `actor/E02A` | port-only | pass | 1116 | port-only | — | — |
| `actor/E02E` | port-only | pass | 1152 | port-only | — | — |
| `actor/E043` | port-only | pass | 1173 | port-only | — | — |
| `actor/E131` | port-only | pass | 1279 | port-only | — | — |
| `actor/E28B` | port-only | pass | 1086 | port-only | — | — |
| `actor/E435` | port-only | pass | 1092 | port-only | — | — |
| `actor/E7BC` | port-only | pass | 1099 | port-only | — | — |
| `actor/E881` | port-only | pass | 1205 | port-only | — | — |
| `actor/E9D3` | port-only | pass | 1113 | port-only | — | — |
| `actor/EC71` | port-only | pass | 1171 | port-only | — | — |
| `actor/EF66` | port-only | pass | 1089 | port-only | — | — |
| `actor/F04B` | port-only | pass | 1104 | port-only | — | — |
| `actor/F083` | port-only | pass | 1135 | port-only | — | — |
| `actor/F156` | port-only | pass | 1096 | port-only | — | — |
| `actor/F1F9` | port-only | pass | 1136 | port-only | — | — |
| `actor/F246` | port-only | pass | 1120 | port-only | — | — |
| `actor/F3E4` | port-only | pass | 1092 | port-only | — | — |
| `actor/F41A` | port-only | pass | 1132 | port-only | — | — |
| `actor/F426` | port-only | pass | 1157 | port-only | — | — |
| `actor/F5EB` | port-only | pass | 1088 | port-only | — | — |
| `actor/F639` | port-only | pass | 1155 | port-only | — | — |
| `actor/F6D3` | port-only | pass | 1090 | port-only | — | — |
| `actor/F836` | port-only | pass | 1351 | port-only | — | — |
| `actor/F86E` | port-only | hang | 0 | unavailable | — | — |
| `actor/F8BE` | port-only | pass | 1194 | port-only | — | — |
| `actor/FB8C` | port-only | pass | 1086 | port-only | — | — |
| `actor/FE92` | port-only | pass | 1129 | port-only | — | — |
| `actor/FEBB` | port-only | pass | 1092 | port-only | — | — |
| `actor/native:scene-particle` | port-only | pass | 1096 | port-only | — | — |
| `actor/native:scene-projectile` | port-only | pass | 1102 | port-only | — | — |
| `auto/accessory-shop-sale-and-discard` | play | pass | 1394 | match | 3237 | yes: outcome:shop-bank-consumable-v1 |
| `auto/ancient-tree-inventory-glyph-outcome` | play | pass | 1156 | match | 1750 | yes: outcome:Open the Ancient Tree inventory page |
| `auto/ancient-tree-outcome` | play | pass | 1143 | match | 1841 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/ancient-tree-trinity-arrival` | staged-on-both | pass | 1087 | match | 1436 | yes: stageWitness |
| `auto/armor-3466-straight-approach` | play | pass | 1219 | match | 2245 | yes: conformance:armor-approach |
| `auto/armor-5524-fast-locomotion` | play | pass | 1223 | match | 2292 | yes: conformance:armor-locomotion |
| `auto/armor-5524-left-approach` | play | pass | 1230 | match | 2292 | yes: conformance:armor-locomotion |
| `auto/axe-3998-sword-and-orbit` | play | pass | 2752 | match | 34039 | yes: conformance:axe-encounter |
| `auto/axe-landing-placement` | staged-on-both | pass | 1652 | match | 5295 | yes: stageWitness |
| `auto/axe-room-intro-transition` | staged-on-both | pass | 1291 | match | 1647 | yes: expectedOutcome |
| `auto/axe-room-white-forest` | staged-on-both | pass | 1153 | match | 1836 | yes: expectedOutcome |
| `auto/b26` | staged-on-both | pass | 2462 | match | 38406 | yes: expectedOutcome |
| `auto/b29` | play | pass | 2835 | match | 95704 | yes: expectedOutcome |
| `auto/b29s` | staged-on-both | pass | 2914 | match | 132486 | yes: expectedOutcome |
| `auto/b35` | staged-on-both | pass | 2904 | match | 136673 | yes: expectedOutcome |
| `auto/b36` | staged-on-both | pass | 2904 | match | 136673 | yes: expectedOutcome |
| `auto/b37` | staged-on-both | pass | 2961 | match | 135899 | yes: expectedOutcome |
| `auto/b38` | staged-on-both | pass | 2975 | match | 138932 | yes: expectedOutcome |
| `auto/b40` | staged-on-both | pass | 3233 | match | 205651 | yes: outcome:Advance from story 97 to 99 and return to scene 3938 |
| `auto/b40-dark-trance-sunlight-outcome` | staged-on-both | pass | 1336 | match | 5907 | yes: outcome:Enter Dark Trance in White Forest sunlight |
| `auto/b40-frost-axe-outcome` | staged-on-both | pass | 3374 | match | 86597 | yes: outcome:Open the White Forest route with Frost and fight the Axe |
| `auto/b40-storage-equipment-outcome` | staged-on-both | pass | 1677 | match | 9050 | yes: outcome:Browse Storage equipment, cancel sorting, and return to town |
| `auto/b44` | staged-on-both | pass | 3248 | match | 212210 | yes: outcome:Pass from White Forest scene 3949 through the sliding door to scene 3955 |
| `auto/bank0000-continue` | play | pass | 1136 | match | 1841 | yes: expectedOutcome |
| `auto/bank0000-intro-npc` | play | pass | 1335 | match | 3807 | yes: expectedOutcome |
| `auto/bank0000-modifier-exit` | play | pass | 1416 | match | 5024 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/bank0000-otenko-tutorial-return` | play | pass | 693 | match | 7360 | yes: expectedOutcome |
| `auto/bank0001-dream-transition` | play | pass | 1429 | match | 8866 | yes: expectedOutcome |
| `auto/bank0002-first-bok-exit` | play | pass | 1602 | match | 15227 | yes: expectedOutcome |
| `auto/bank0002-otenko-lesson` | play | pass | 1209 | match | 6480 | yes: expectedOutcome |
| `auto/bank0002-prison-crate` | play | pass | 1704 | match | 22902 | yes: expectedOutcome |
| `auto/bank0002-skeleton-encounter` | play | pass | 1804 | match | 35376 | yes: expectedOutcome |
| `auto/bank0002-skeleton-finish` | play | pass | 1923 | match | 37636 | yes: expectedOutcome |
| `auto/bank0002-skylight-shade` | play | pass | 1604 | match | 16520 | yes: expectedOutcome |
| `auto/bank0004-armor-contact` | play | pass | 1393 | match | 4151 | yes: expectedOutcome |
| `auto/bank0004-armor-dialog` | play | pass | 1292 | match | 2586 | yes: expectedOutcome |
| `auto/bank0004-bronze-victory` | play | pass | 1502 | match | 4945 | yes: expectedOutcome |
| `auto/bank0004-seal-release` | play | pass | 1665 | match | 14361 | yes: expectedOutcome |
| `auto/bank0007-accessory-purchase` | play | pass | 1427 | match | 3992 | yes: expectedOutcome |
| `auto/bank0007-weapon-transactions` | play | pass | 1457 | match | 5127 | yes: expectedOutcome |
| `auto/bank0010-iron-fight` | play | pass | 1353 | match | 4008 | yes: expectedOutcome |
| `auto/bank0015-continue` | play | pass | 1201 | match | 1841 | yes: expectedOutcome |
| `auto/bank0016-continue` | play | pass | 1176 | match | 1841 | yes: expectedOutcome |
| `auto/bank0022-continue` | play | pass | 1202 | match | 1841 | yes: expectedOutcome |
| `auto/bank0023-continue` | play | pass | 1230 | match | 1841 | yes: expectedOutcome |
| `auto/bank0023-hresvelgr-contact` | play | pass | 1249 | match | 2003 | yes: expectedOutcome |
| `auto/bank0024-continue` | play | pass | 1199 | match | 1841 | yes: expectedOutcome |
| `auto/bank0025-continue` | play | pass | 1191 | match | 1841 | yes: expectedOutcome |
| `auto/bank0029-axe-contact` | play | pass | 2765 | match | 41780 | yes: expectedOutcome |
| `auto/bank0029-open-trinity-wall` | play | pass | 2118 | match | 17352 | yes: expectedOutcome |
| `auto/bank0030-axe-door` | play | pass | 1400 | match | 3124 | yes: expectedOutcome |
| `auto/bank0032-continue` | play | pass | 1147 | match | 1841 | yes: expectedOutcome |
| `auto/bank0033-continue` | play | pass | 1225 | match | 1960 | yes: expectedOutcome |
| `auto/bank0034-continue` | play | pass | 1198 | match | 1841 | yes: expectedOutcome |
| `auto/bank0039-flame-victory` | play | pass | 1716 | match | 7703 | yes: expectedOutcome |
| `auto/bank0042-cloud-finish` | play | pass | 1619 | match | 6564 | yes: expectedOutcome |
| `auto/bank0042-continue` | play | pass | 1140 | match | 1841 | yes: expectedOutcome |
| `auto/bank0042-rope-transit` | play | pass | 1182 | match | 3384 | yes: expectedOutcome |
| `auto/bank0044-continue` | play | pass | 1264 | match | 1841 | yes: expectedOutcome |
| `auto/bank0044-nidhoggr-deck` | play | pass | 1756 | match | 10755 | yes: expectedOutcome |
| `auto/bank0044-octopus-hold` | play | pass | 1355 | match | 5193 | yes: expectedOutcome |
| `auto/bank0044-third-ship-passage` | play | pass | 1482 | match | 4493 | yes: expectedOutcome |
| `auto/bank0045-cannon-hit` | play | pass | 1157 | match | 1936 | yes: expectedOutcome |
| `auto/bank0045-continue` | play | pass | 1191 | match | 1841 | yes: expectedOutcome |
| `auto/bank0045-nidhoggr-challenge` | play | pass | 1165 | match | 2184 | yes: expectedOutcome |
| `auto/bank0045-nidhoggr-contact` | play | pass | 1117 | match | 1994 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/bank0045-nidhoggr-phase-two-hit` | play | pass | 1218 | match | 3558 | yes: expectedOutcome |
| `auto/bank0046-continue` | play | pass | 1315 | match | 1841 | yes: expectedOutcome |
| `auto/bank0046-duel-strike` | play | pass | 1248 | match | 2074 | yes: expectedOutcome |
| `auto/bank0046-nidhoggr-duel` | play | pass | 1222 | match | 2211 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/bank0047-continue` | play | pass | 1259 | match | 1841 | yes: expectedOutcome |
| `auto/bank0048-continue` | play | pass | 1176 | match | 1841 | yes: expectedOutcome |
| `auto/bank0051-continue` | play | pass | 1178 | match | 1841 | yes: expectedOutcome |
| `auto/bank0055-continue` | play | pass | 1140 | match | 1841 | yes: expectedOutcome |
| `auto/bank0059-continue` | play | pass | 1140 | match | 1841 | yes: expectedOutcome |
| `auto/bank0062-continue` | play | pass | 1141 | match | 1841 | yes: expectedOutcome |
| `auto/bank0064-continue` | play | pass | 1132 | match | 1841 | yes: expectedOutcome |
| `auto/bank0064-ratatosk-door` | play | pass | 1274 | match | 2488 | yes: expectedOutcome |
| `auto/bank0064-ratatosk-live` | play | pass | 1541 | match | 7068 | yes: expectedOutcome |
| `auto/bank0064-ratatosk-strike` | play | pass | 1538 | match | 5524 | yes: expectedOutcome |
| `auto/bank0065-continue` | play | pass | 1279 | match | 1841 | yes: expectedOutcome |
| `auto/bank0069-vanargand-arrival` | play | pass | 1585 | match | 12390 | yes: expectedOutcome |
| `auto/bank0070-continue` | play | pass | 1240 | match | 1841 | yes: expectedOutcome |
| `auto/bank0070-vanargand-advance` | play | pass | 1187 | match | 2009 | yes: expectedOutcome |
| `auto/bank0070-vanargand-contact` | play | pass | 1178 | match | 2267 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/bank0070-vanargand-drain` | play | pass | 1305 | match | 3154 | yes: expectedOutcome |
| `auto/bank0071-vanargand-departure` | play | pass | 1114 | match | 11115 | yes: expectedOutcome |
| `auto/bank0071-vanargand-head` | play | pass | 1033 | match | 8246 | yes: expectedOutcome |
| `auto/bank0072-ending-transition` | play | pass | 1543 | match | 6427 | yes: expectedOutcome |
| `auto/bank0074-continue` | play | pass | 1240 | match | 1841 | yes: expectedOutcome |
| `auto/bank0085-dream-strike` | play | pass | 1660 | match | 16933 | yes: expectedOutcome |
| `auto/bank0085-dream-timeout` | play | pass | 1767 | match | 18094 | yes: expectedOutcome |
| `auto/bank0085-results-confirm` | play | pass | 1327 | match | 7803 | yes: expectedOutcome |
| `auto/bank0086-credits-watch` | play | pass | 1145 | match | 8987 | yes: expectedOutcome |
| `auto/best-ending-coffin-bike-otenko` | staged-on-both | pass | 1012 | match | 2456 | yes: stageWitness |
| `auto/best-ending-otenko-departure` | play | pass | 1288 | match | 4087 | yes: outcome:best-ending-otenko-v1 |
| `auto/bestiary-2294-chain-and-wobble` | play | pass | 1272 | match | 2204 | yes: conformance:bestiary-motion |
| `auto/bike-lobby-cable-peer` | linked-scripted-peer | pass | 699 | match | 1832 | yes: outcome:bike-lobby-v1 |
| `auto/bike-race-cable-peer` | linked-scripted-peer | pass | 1241 | match | 8568 | yes: outcome:bike-race-v1 |
| `auto/bike-shop-custom-rename-race` | play | pass | 1623 | match | 5316 | yes: expectedOutcome |
| `auto/bike-shop-solar-city-loop` | play | pass | 1564 | match | 9500 | yes: expectedOutcome |
| `auto/bronze-armor-contact` | play | pass | 1401 | match | 4705 | yes: outcome:portcov-v3 |
| `auto/bronze-armor-exchange-outcome` | play | pass | 1425 | match | 3770 | yes: outcome:Enter the Bronze Armor arena and trade hits |
| `auto/bronze-armor-placement` | staged-on-both | pass | 1040 | match | 1412 | yes: stageWitness |
| `auto/cannon-battery-configuration` | staged-on-both | pass | 847 | match | 1731 | yes: stageWitness |
| `auto/catalog-collection-menu` | staged-on-both | pass | 836 | match | 1729 | yes: stageWitness |
| `auto/cloud-armor-defeat` | play | pass | 1323 | match | 4102 | yes: outcome:portcov-v3 |
| `auto/cloud-armor-placement` | staged-on-both | pass | 1047 | match | 1412 | yes: stageWitness |
| `auto/coffin-bike-coach-custom` | play | pass | 1360 | match | 2313 | control: outcome already holds at the load poll 1399 |
| `auto/collection-book-navigation` | staged-on-both | pass | 828 | match | 1458 | yes: stageWitness |
| `auto/count-3247-bat-curtains` | play | pass | 1757 | match | 8378 | yes: conformance:count-curtains |
| `auto/count-purification-completion` | staged-on-both | pass | 1193 | match | 2818 | yes: stageWitness |
| `auto/count-purification-fade` | staged-on-both | pass | 1175 | match | 2510 | yes: stageWitness |
| `auto/course-selection-panel` | staged-on-both | pass | 877 | match | 1746 | yes: stageWitness |
| `auto/credits-new-cycle` | play | pass | 1398 | match | 15153 | yes: outcome:credits-new-cycle-v1 |
| `auto/credits-outcome` | play | pass | 781 | match | 1841 | control: outcome already holds at the load poll 1309 |
| `auto/crossover-rfu-adapter` | linked-scripted-peer | pass | 829 | match | 2661 | yes: outcome:rfu-adapter-v1 |
| `auto/crossover-rfu-combat` | linked-scripted-peer | pass | 1628 | match | 4273 | yes: outcome:rfu-crossover-combat-v1 |
| `auto/crossover-rfu-decline` | linked-scripted-peer | pass | 904 | match | 2641 | yes: outcome:rfu-crossover-decline-v1 |
| `auto/crossover-rfu-form` | linked-scripted-peer | pass | 1735 | match | 6938 | yes: outcome:rfu-crossover-form-v1 |
| `auto/crossover-rfu-fruit` | linked-scripted-peer | pass | 1628 | match | 3925 | linked play awaiting its row-21 review |
| `auto/crossover-rfu-local-defeat` | linked-scripted-peer | pass | 1647 | match | 5675 | yes: outcome:rfu-crossover-local-defeat-v1 |
| `auto/crossover-rfu-peer` | linked-scripted-peer | pass | 1354 | match | 2661 | yes: outcome:rfu-crossover-v1 |
| `auto/crossover-rfu-recovery` | linked-scripted-peer | pass | 1521 | match | 3385 | yes: outcome:rfu-crossover-recovery-v1 |
| `auto/crossover-rfu-request-error` | linked-scripted-peer | pass | 1404 | match | 2763 | yes: outcome:rfu-crossover-request-error-v1 |
| `auto/crossover-rfu-round` | linked-scripted-peer | pass | 1519 | match | 3385 | yes: outcome:rfu-crossover-round-v1 |
| `auto/crossover-rfu-selection` | linked-scripted-peer | pass | 1521 | match | 3385 | yes: outcome:rfu-crossover-selection-v1 |
| `auto/crossover-rfu-signal-loss` | linked-scripted-peer | pass | 1531 | match | 3031 | yes: outcome:rfu-crossover-signal-loss-v1 |
| `auto/crossover-rfu-timeout` | linked-scripted-peer | pass | 1579 | match | 4273 | yes: outcome:rfu-crossover-timeout-v1 |
| `auto/crossover-rfu-win` | linked-scripted-peer | pass | 1520 | match | 3385 | linked play awaiting its row-21 review |
| `auto/crossover-rfu-wrong-serial` | linked-scripted-peer | pass | 890 | match | 2489 | yes: outcome:rfu-crossover-wrong-serial-v1 |
| `auto/dark-castle-armor-combat-palette` | staged-on-both | pass | 1242 | match | 1676 | yes: stageWitness |
| `auto/dark-castle-outcome` | play | pass | 1119 | match | 1841 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/dark-generator-control-panel` | staged-on-both | pass | 1181 | match | 1838 | yes: stageWitness |
| `auto/dark-loan-2391-overdue-balance` | play | pass | 1487 | match | 4596 | yes: conformance:dark-loan |
| `auto/dark-loan-borrow` | play | pass | 1276 | match | 2981 | yes: outcome:dark-loan-v1 |
| `auto/dark-loan-confirmation` | staged-on-both | pass | 794 | match | 1712 | no reviewed outcome |
| `auto/dark-loans-generator-arrival` | staged-on-both | pass | 1044 | match | 1820 | yes: stageWitness |
| `auto/dark-loans-generator-result` | staged-on-both | pass | 1152 | match | 3998 | yes: stageWitness |
| `auto/data-distribution-astro` | linked-scripted-peer | pass | 676 | match | 2352 | yes: outcome:data-distribution-v1 |
| `auto/dream-otenko-placement` | staged-on-both | pass | 1154 | match | 1484 | yes: stageWitness |
| `auto/dual-armor-charge-exchange` | play | pass | 1354 | match | 4171 | yes: outcome:portcov-v3 |
| `auto/dual-armor-placement` | staged-on-both | pass | 1041 | match | 1412 | yes: stageWitness |
| `auto/earth-armor-first-exchange` | play | pass | 1262 | match | 2344 | yes: outcome:portcov-v3 |
| `auto/earth-armor-placement` | staged-on-both | pass | 1043 | match | 1412 | yes: stageWitness |
| `auto/earth-armor-release` | staged-on-both | pass | 1208 | match | 2280 | yes: stageWitness |
| `auto/encoded-record-message-menu` | staged-on-both | pass | 841 | match | 1739 | yes: stageWitness |
| `auto/first-ship-octopus-placement` | staged-on-both | pass | 1118 | match | 1412 | yes: stageWitness |
| `auto/five-slot-spark-burst` | staged-on-both | pass | 793 | match | 1445 | no reviewed outcome |
| `auto/flame-armor-placement` | staged-on-both | pass | 1039 | match | 1412 | yes: stageWitness |
| `auto/forging-2129-timing-tutorial` | play | pass | 1287 | match | 4376 | yes: conformance:forging-tutorial |
| `auto/forging-book-navigation` | staged-on-both | pass | 772 | match | 1414 | no reviewed outcome |
| `auto/forging-book-navigation-open` | staged-on-both | pass | 760 | match | 1399 | yes: outcome:staged-menus-v1 |
| `auto/frost-armor-placement` | staged-on-both | pass | 1048 | match | 1412 | yes: stageWitness |
| `auto/hresvelgr-3588-shot-contact` | play | pass | 1250 | match | 3201 | yes: conformance:hresvelgr-shot |
| `auto/hresvelgr-ancient-tree-placement` | staged-on-both | pass | 1116 | match | 1412 | yes: stageWitness |
| `auto/hresvelgr-arena-exit` | staged-on-both | pass | 1319 | match | 1748 | yes: stageWitness |
| `auto/hresvelgr-event-input-lock` | staged-on-both | pass | 1135 | match | 1741 | yes: stageWitness |
| `auto/hresvelgr-first-exchange` | play | pass | 1238 | match | 1852 | yes: outcome:portcov-v3 |
| `auto/hresvelgr-lift-arrival` | play | pass | 1544 | match | 4510 | yes: outcome:hresvelgr-lift-arrival-v1 |
| `auto/hresvelgr-lift-opening-outcome` | play | pass | 1617 | match | 4167 | yes: outcome:Ride the Ancient Tree lift and take Hresvelgr's opening hit |
| `auto/hresvelgr-solar-roots` | play | pass | 1624 | match | 4979 | yes: outcome:hresvelgr-solar-roots-v1 |
| `auto/hresvelgr-trinity-warning` | play | pass | 1289 | match | 4208 | yes: outcome:hresvelgr-trinity-warning-v1 |
| `auto/iron-armor-placement` | staged-on-both | pass | 1023 | match | 1412 | yes: stageWitness |
| `auto/item-shop-sale-move` | play | pass | 1377 | match | 2823 | yes: outcome:solar-bank-v1 |
| `auto/kuro-2293-library-departure` | play | pass | 1258 | match | 2984 | yes: conformance:kuro-library |
| `auto/lane9-bike-local` | play | pass | 682 | match | 1735 | yes: expectedOutcome |
| `auto/lane9-clock-doll-full-moon` | play | pass | 1327 | match | 2780 | yes: expectedOutcome, outcome:clock-doll-moon-v1 |
| `auto/lane9-clock-doll-monday` | play | pass | 1239 | match | 2214 | yes: expectedOutcome, outcome:clock-doll-weekday-v1 |
| `auto/lane9-clock-doll-other-moon` | play | pass | 1325 | match | 2780 | yes: expectedOutcome, outcome:clock-doll-moon-v1 |
| `auto/lane9-clock-doll-sunday` | play | pass | 1235 | match | 3532 | yes: expectedOutcome, outcome:clock-doll-weekday-v2 |
| `auto/lane9-clock-february-common` | play | pass | 593 | match | 1370 | no reviewed outcome |
| `auto/lane9-clock-february-leap` | play | pass | 593 | match | 1370 | no reviewed outcome |
| `auto/lane9-clock-region-cancel` | play | pass | 563 | match | 1973 | no reviewed outcome |
| `auto/lane9-clock-region-confirm` | play | pass | 573 | match | 1970 | no reviewed outcome |
| `auto/lane9-clock-year-bounds` | play | pass | 593 | match | 2448 | no reviewed outcome |
| `auto/lane9-data-cancel` | play | pass | 653 | match | 2064 | yes: expectedOutcome |
| `auto/lane9-eeprom-game-clear` | play | pass | 1305 | match | 8768 | yes: expectedOutcome |
| `auto/lane9-eeprom-reload` | play | pass | 1232 | match | 3672 | yes: expectedOutcome |
| `auto/lane9-eeprom-save` | play | pass | 1216 | match | 2266 | weak outcome naming no function (withholds the credit only it gives) |
| `auto/lane9-first-boot-empty-slots` | play | pass | 673 | match | 3066 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/lane9-first-boot-settings` | play | pass | 617 | match | 1540 | yes: expectedOutcome |
| `auto/lane9-flame-shutter` | play | pass | 1916 | match | 13301 | yes: expectedOutcome |
| `auto/lane9-gun-equipment-sort` | play | pass | 1215 | match | 2123 | yes: outcome:gun-equipment-v1 |
| `auto/lane9-link-local` | play | pass | 633 | match | 2028 | yes: expectedOutcome |
| `auto/lane9-link-no-save` | play | pass | 669 | match | 3142 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/lane9-link-unlock-fresh-save` | play | pass | 2161 | match | 35690 | outcome read as not about the credited play: same content as judged-fail `lane9-link-unlock-fresh-save`: On main the port does not reach the recorded poll count (32,123 of 35,691), so no strict interval; the outcome (reload after reset) also does not check the unlock. |
| `auto/lane9-link-unlock-input` | play | pass | 597 | match | 1871 | yes: expectedOutcome, outcome:link-unlock-v1 |
| `auto/lane9-link-unlock-map-open` | play | pass | 2109 | match | 31720 | yes: expectedOutcome |
| `auto/lane9-record-book-sealed` | play | pass | 1228 | match | 3391 | yes: expectedOutcome |
| `auto/lane9-rfu-cancel` | play | pass | 807 | match | 2599 | yes: expectedOutcome |
| `auto/lane9-rfu-no-adapter` | play | pass | 780 | match | 2540 | yes: expectedOutcome |
| `auto/lane9-rtc-fault-absent` | play | pass | 464 | match | 37 | control: outcome not met at the close (outcome:rtc-fault-v1: sunClockDate) |
| `auto/lane9-rtc-fault-absent-clock-screen` | play | pass | 577 | match | 1302 | control: outcome not met at the close (outcome:rtc-fault-v1: sunClockDate) |
| `auto/lane9-rtc-fault-power-fail` | play | pass | 467 | match | 37 | control: outcome also holds in the no-input control (no input at all) |
| `auto/lane9-rtc-fault-twelve-hour` | play | pass | 467 | match | 37 | control: outcome also holds in the no-input control (no input at all) |
| `auto/lane9-rtc-fixed-date` | play | pass | 463 | match | 37 | no reviewed outcome |
| `auto/lane9-solar-calibration-timeout` | play | pass | 580 | match | 1933 | no reviewed outcome |
| `auto/lane9-solar-exposure-timestamp` | play | pass | 1129 | match | 198540 | yes: outcome:solar-exposure-v1 |
| `auto/lane9-solar-minimum-staged` | staged-on-both | pass | 2196 | match | 32905 | yes: expectedOutcome |
| `auto/lane9-stop-return` | play | pass | 1204 | match | 2130 | yes: outcome:pause-sleep-v2 |
| `auto/lifeless-town-after-armor-outcome` | play | pass | 1239 | match | 2201 | control: outcome already holds at the load poll 1399 |
| `auto/lifeless-town-floor-switches` | play | pass | 1147 | match | 2377 | yes: outcome:lifeless-town-switch-v1 |
| `auto/lifeless-town-piledriver-otenko` | staged-on-both | pass | 1102 | match | 1430 | yes: stageWitness |
| `auto/lifeless-town-piledriver-sprite` | staged-on-both | pass | 1081 | match | 1430 | yes: stageWitness |
| `auto/lifeless-town-reset-outcome` | play | pass | 1047 | match | 3373 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/lifeless-town-skeleton-contact` | play | pass | 1662 | match | 5394 | yes: outcome:portcov-v3 |
| `auto/lifeless-town-swords-outcome` | play | pass | 1182 | match | 2049 | control: outcome already holds at the load poll 1399 |
| `auto/lifeless-town-trinity-after-count` | play | pass | 1220 | match | 4018 | control: outcome already holds at the load poll 1399 |
| `auto/lifeless-town-warp-circle` | staged-on-both | pass | 1116 | match | 1414 | yes: stageWitness |
| `auto/link-connection-panel-disconnected` | staged-on-both | pass | 787 | match | 1404 | yes: stageWitness |
| `auto/link-connection-record-panel` | staged-on-both | pass | 860 | match | 1462 | yes: outcome:staged-panels-v1 |
| `auto/link-lobby-answer` | staged-on-both | pass | 887 | match | 1827 | yes: outcome:link-panels-v1 |
| `auto/link-lobby-screen` | staged-on-both | pass | 769 | match | 1403 | no reviewed outcome |
| `auto/link-record-panel-exit` | staged-on-both | pass | 879 | match | 1737 | yes: outcome:link-panels-v1 |
| `auto/link-record-panel-no-session` | staged-on-both | pass | 763 | match | 1403 | no reviewed outcome |
| `auto/link-score-panel` | staged-on-both | pass | 777 | match | 1404 | yes: stageWitness |
| `auto/link-score-panel-session` | staged-on-both | pass | 869 | match | 1650 | yes: outcome:link-panels-v1 |
| `auto/link-session-record-menu` | staged-on-both | pass | 915 | match | 1716 | yes: expectedOutcome |
| `auto/link-text-sequence` | staged-on-both | pass | 763 | match | 1403 | yes: outcome:staged-panels-v1 |
| `auto/lost-paradise-carmilla-meeting` | play | pass | 1188 | match | 4751 | yes: outcome:lost-paradise-carmilla-v1 |
| `auto/lost-paradise-move-sequence` | staged-on-both | pass | 1306 | match | 1806 | yes: stageWitness |
| `auto/lost-paradise-outcome` | play | pass | 1204 | match | 1841 | yes: outcome:Continue into Lost Paradise |
| `auto/lost-paradise-story-dialogue-outcome` | play | pass | 1286 | match | 3508 | yes: outcome:Finish the Lost Paradise story dialogue and reach story 185 |
| `auto/modifier-menu-unavailable-stat` | play | pass | 1337 | match | 3850 | yes: outcome:modifier-stat-tiles-v1 |
| `auto/monster-book-bestiary` | staged-on-both | pass | 838 | match | 1713 | yes: stageWitness |
| `auto/native-projectile-effect` | staged-on-both | pass | 918 | match | 1805 | no reviewed outcome |
| `auto/nidhoggr-4906-middle-cannon` | play | pass | 1148 | match | 1778 | yes: conformance:nidhoggr-cannon |
| `auto/nidhoggr-4915-deep-grid` | play | pass | 1153 | match | 1580 | yes: conformance:nidhoggr-duel |
| `auto/nidhoggr-4915-shallow-grid` | play | pass | 1164 | match | 1580 | yes: conformance:nidhoggr-duel |
| `auto/nidhoggr-approach-outcome` | play | pass | 1217 | match | 1863 | yes: outcome:Take damage after approaching Nidhoggr in scene 4906 |
| `auto/nidhoggr-body-part-defeat` | play | pass | 1365 | match | 10087 | yes: outcome:portcov-v3 |
| `auto/nidhoggr-contact` | play | pass | 1150 | match | 2408 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/nidhoggr-deck-exit` | staged-on-both | pass | 1220 | match | 1445 | yes: stageWitness |
| `auto/nidhoggr-duel-approach` | play | pass | 1252 | match | 1998 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/nidhoggr-duel-exchange-outcome` | play | pass | 1369 | match | 2398 | yes: outcome:Trade hits in the live Nidhoggr duel |
| `auto/nidhoggr-duel-opening-shots` | play | pass | 1239 | match | 1601 | yes: outcome:portcov-v3 |
| `auto/nidhoggr-form-two-effects` | staged-on-both | pass | 1091 | match | 1656 | no reviewed outcome |
| `auto/nidhoggr-form-two-movement-effects` | staged-on-both | pass | 1176 | match | 1902 | yes: stageWitness |
| `auto/nidhoggr-gun-selection-outcome` | play | pass | 1325 | match | 2443 | yes: outcome:Switch to the gun and fire from the Nidhoggr arena edge |
| `auto/nidhoggr-interior-arrival` | staged-on-both | pass | 1099 | match | 1426 | yes: stageWitness |
| `auto/nidhoggr-rematch-deck-exit` | staged-on-both | pass | 1246 | match | 1692 | yes: stageWitness |
| `auto/nidhoggr-ship-arrival` | staged-on-both | pass | 1045 | match | 1412 | yes: stageWitness |
| `auto/nidhoggr-solar-gun-tail-hit` | play | pass | 1210 | match | 2123 | yes: outcome:portcov-v3 |
| `auto/octopus-4855-capture-throw` | play | pass | 1228 | match | 1877 | yes: conformance:octopus-capture |
| `auto/octopus-4855-missed-grab` | play | pass | 1188 | match | 1695 | yes: conformance:octopus-capture |
| `auto/octopus-grab-release` | play | pass | 1232 | match | 2186 | yes: outcome:portcov-v3 |
| `auto/options-menu-navigation` | staged-on-both | pass | 789 | match | 1722 | no reviewed outcome |
| `auto/options-tutorial-otenko` | play | pass | 680 | match | 2546 | yes: outcome:options-tutorial-otenko-v1 |
| `auto/options-tutorial-otenko-placement` | staged-on-both | pass | 669 | match | 1800 | yes: stageWitness |
| `auto/otenko-best-ending-outcome` | play | pass | 1276 | match | 4470 | yes: outcome:Finish Otenko’s best-ending dialogue and advance to story 193 |
| `auto/password-menu-cursor-down` | staged-on-both | pass | 790 | match | 1714 | yes: outcome:staged-menus-v1 |
| `auto/password-menu-navigation` | staged-on-both | pass | 806 | match | 1713 | no reviewed outcome |
| `auto/password-menu-navigation-open` | staged-on-both | pass | 790 | match | 1714 | yes: outcome:staged-menus-v1 |
| `auto/password-rejected-new-game` | play | pass | 787 | match | 3408 | yes: expectedOutcome |
| `auto/pile-trap-4572-solar-pile` | play | pass | 1157 | match | 2118 | yes: conformance:pile-trap |
| `auto/pilot-ancient-tree-coffin` | play | pass | 1478 | match | 4318 | yes: expectedOutcome |
| `auto/pilot-ancient-tree-coffin-wander` | play | pass | 1439 | match | 3404 | yes: outcome:coffin-wander-v1 |
| `auto/pilot-ancient-tree-count-rematch` | play | pass | 1644 | match | 16255 | yes: outcome:count-action-v1 |
| `auto/pilot-ancient-tree-earth-armor` | play | pass | 1340 | match | 3980 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-ancient-tree-earth-armor-parts` | play | pass | 1340 | match | 3981 | yes: outcome:armor-parts-v1 |
| `auto/pilot-ancient-tree-ivy-grab` | play | pass | 1560 | match | 5103 | yes: outcome:ancient-tree-ivy-grab-v1 |
| `auto/pilot-ancient-tree-pile-driver-escape` | play | pass | 1519 | match | 5625 | yes: outcome:pile-escape-v1 |
| `auto/pilot-ancient-tree-pile-driver-volley` | play | pass | 1504 | match | 3739 | yes: outcome:pile-volley-v1 |
| `auto/pilot-axe-3998-fight` | play | pass | 2750 | match | 33331 | yes: outcome:portcov-v3 |
| `auto/pilot-axe-fade-attack-cycle` | play | pass | 2721 | match | 32428 | yes: outcome:registry-actor-phase-v1 |
| `auto/pilot-bike-exchange-weather-items` | play | pass | 1366 | match | 5692 | yes: outcome:weather-items-v1 |
| `auto/pilot-coffin-bike-charge-and-mine-keys` | play | pass | 1737 | match | 4538 | yes: outcome:coffin-bike-charge-mine-v1 |
| `auto/pilot-coffin-bike-fairy-tail-shot-sprite` | play | pass | 1022 | match | 6983 | yes: outcome:projectile-effect-sprite-v1 |
| `auto/pilot-continuous` | play | pass | 4886 | match | 430181 | yes: expectedOutcome |
| `auto/pilot-dark-castle-circle-return` | play | pass | 1466 | match | 4616 | yes: outcome:warp-circle-return-v1 |
| `auto/pilot-dark-castle-cloud-armor` | play | pass | 1328 | match | 2863 | yes: outcome:Cloud Armor approach and wind counters at full player life |
| `auto/pilot-dark-castle-cloud-armor-break` | play | pass | 1396 | match | 3868 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-dark-castle-destruction-demo` | play | pass | 1429 | match | 4663 | yes: outcome:terrain-modifiers-v1 |
| `auto/pilot-dark-castle-dual-armor` | play | pass | 1321 | match | 2860 | yes: outcome:Dual Armor counters preserve banked player life |
| `auto/pilot-dark-castle-dual-armor-break` | play | pass | 1373 | match | 4345 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-dark-castle-dual-armor-fade` | play | pass | 1373 | match | 4346 | yes: outcome:armor-palette-v1 |
| `auto/pilot-dark-castle-paradise-circle` | play | pass | 2005 | match | 21438 | yes: outcome:warp-circle-paradise-v1 |
| `auto/pilot-dark-castle-trinity-lift` | play | pass | 1560 | match | 6953 | yes: outcome:warp-circle-v1 |
| `auto/pilot-full-bag-chest-refused` | play | pass | 1212 | match | 2383 | yes: outcome:chest-open-refused-v1 |
| `auto/pilot-full-moon-night-patches` | play | pass | 1110 | match | 1751 | yes: outcome:moonlit-patch-v1 |
| `auto/pilot-full-moon-patch-charge` | play | pass | 1133 | match | 1822 | yes: outcome:moonlit-patch-v1 |
| `auto/pilot-ghost-3911-fight` | play | pass | 1655 | match | 6824 | yes: outcome:portcov-v3 |
| `auto/pilot-hresvelgr-boundary-pass` | play | pass | 1301 | match | 4313 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-hresvelgr-central-root` | play | pass | 1369 | match | 3218 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-hresvelgr-dark-fang` | play | pass | 1512 | match | 2571 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-hresvelgr-dark-fang-actions` | play | pass | 1209 | match | 1189 | yes: outcome:hresvelgr-action-v1 |
| `auto/pilot-hresvelgr-defeat` | play | pass | 1353 | match | 11931 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-hresvelgr-first-gust` | play | pass | 1239 | match | 2233 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-hresvelgr-full-battle` | play | pass | 1353 | match | 11931 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-hresvelgr-north-gust` | play | pass | 1319 | match | 8205 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-hresvelgr-skylight` | play | pass | 1277 | match | 3157 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-hresvelgr-slam-loop` | play | pass | 1315 | match | 5424 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-hresvelgr-south-rim` | play | pass | 1315 | match | 6932 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-item-shop-move-and-discard` | play | pass | 1381 | match | 2987 | yes: outcome:san-miguel-storage-v1 |
| `auto/pilot-item-shop-sort` | play | pass | 1372 | match | 2850 | yes: outcome:san-miguel-bag-order-v1 |
| `auto/pilot-lifeless-town-coffin-trap-bounce` | play | pass | 1802 | match | 9595 | yes: outcome:coffin-bounce-v1 |
| `auto/pilot-lifeless-town-coffin-trap-fall` | play | pass | 1790 | match | 10850 | yes: outcome:coffin-trap-fall-v1 |
| `auto/pilot-lifeless-town-coffin-trap-fall-together` | play | pass | 1801 | match | 10830 | yes: outcome:coffin-trap-fall-v1 |
| `auto/pilot-lifeless-town-count` | play | pass | 1710 | match | 8862 | yes: expectedOutcome |
| `auto/pilot-lifeless-town-count-bats` | play | pass | 1712 | match | 11378 | yes: outcome:count-bats-v1 |
| `auto/pilot-lifeless-town-count-bats-strike` | play | pass | 1700 | match | 10840 | yes: outcome:count-bats-v2 |
| `auto/pilot-lifeless-town-ghosts-in-sunlight` | play | pass | 1428 | match | 2656 | yes: outcome:sunlit-actors-v1 |
| `auto/pilot-lifeless-town-iron-armor` | play | pass | 1598 | match | 6494 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-lifeless-town-knock-key-door` | play | pass | 1186 | match | 1952 | yes: outcome:knock-sound-v1 |
| `auto/pilot-lifeless-town-redshroom-cell-gates` | play | pass | 2061 | match | 9671 | yes: outcome:cell-gates-v1 |
| `auto/pilot-lifeless-town-skylight-orbit` | play | pass | 1388 | match | 2545 | yes: outcome:orbit-background-v1 |
| `auto/pilot-lost-paradise-approach` | play | pass | 1445 | match | 4788 | yes: outcome:Lost Paradise descent reaches Vanargand at full player life |
| `auto/pilot-lost-paradise-ooze` | play | pass | 1178 | match | 2353 | yes: expectedOutcome |
| `auto/pilot-nidhoggr-cutscene-trinity` | play | pass | 1669 | match | 7547 | yes: outcome:nidhoggr-cutscene-v1 |
| `auto/pilot-nidhoggr-deck-cannons` | play | pass | 1220 | match | 1969 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-nidhoggr-deck-defeat` | play | pass | 1464 | match | 5379 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-nidhoggr-deck-flyby` | play | pass | 1453 | match | 9261 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-nidhoggr-deck-flyby-parts` | play | pass | 1453 | match | 9262 | yes: outcome:nidhoggr-deck-parts-v1 |
| `auto/pilot-nidhoggr-deck-second-phase` | play | pass | 1235 | match | 3721 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-nidhoggr-deck-weak-point-sparks` | play | pass | 1278 | match | 4735 | yes: outcome:nidhoggr-deck-sparks-v1 |
| `auto/pilot-nidhoggr-duel` | play | pass | 1413 | match | 1675 | yes: expectedOutcome |
| `auto/pilot-nidhoggr-duel-body` | play | pass | 1578 | match | 3359 | yes: outcome:nidhoggr-body-v1 |
| `auto/pilot-nidhoggr-duel-burst-bite` | play | pass | 1333 | match | 1651 | yes: outcome:nidhoggr-burst-v1 |
| `auto/pilot-nidhoggr-full-battle` | play | pass | 1685 | match | 8397 | yes: expectedOutcome |
| `auto/pilot-paradise-arrival-story-character` | play | pass | 1149 | match | 2321 | yes: outcome:scene-character-command-v1 |
| `auto/pilot-paradise-phantom-sabata-rocks` | play | pass | 1455 | match | 25225 | yes: outcome:falling-object-v1 |
| `auto/pilot-password-accepted-new-game` | play | pass | 1114 | match | 6401 | yes: outcome:password-entry-v1 |
| `auto/pilot-pause-dark-loan-borrow` | play | pass | 1179 | match | 2867 | yes: outcome:dark-loan-v1 |
| `auto/pilot-pause-items-escape` | play | pass | 1255 | match | 2674 | yes: expectedOutcome |
| `auto/pilot-pause-map-options-accessories` | play | pass | 1242 | match | 3279 | yes: outcome:accessory-slots-v1 |
| `auto/pilot-pause-swords-loan-card` | play | pass | 1320 | match | 4302 | yes: outcome:san-miguel-storage-equipment-v1 |
| `auto/pilot-pirate-flame-armor` | play | pass | 1427 | match | 2789 | yes: outcome:Flame Armor charge and burst counters at full player life |
| `auto/pilot-pirate-flame-armor-scatter` | play | pass | 1421 | match | 3024 | yes: outcome:sprite-effect-pool-v1 |
| `auto/pilot-pirate-green-key-sword` | play | pass | 2004 | match | 26312 | yes: outcome:pirate-green-key-sword-v1 |
| `auto/pilot-pirate-island-coffin` | play | pass | 1442 | match | 1838 | yes: outcome:Pirate Island coffin reaches 4579 at full player life |
| `auto/pilot-pirate-pile-driver-generators` | play | pass | 1414 | match | 2344 | yes: outcome:Pirate Island Pile Driver advances from the approach to its armed room |
| `auto/pilot-pirate-pile-driver-shadow` | play | pass | 1525 | match | 3614 | yes: outcome:Purification shadow returned at full player life |
| `auto/pilot-pirate-skeletons` | play | pass | 1691 | match | 5622 | yes: outcome:pirate-skeletons-v1 |
| `auto/pilot-pirate-sword-exit` | play | pass | 2001 | match | 24711 | yes: outcome:pirate-sword-exit-v1 |
| `auto/pilot-ratatosk-clone-counter` | play | pass | 1335 | match | 2693 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-ratatosk-dark-fang` | play | pass | 1744 | match | 4230 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-ratatosk-dark-fang-reaction` | play | pass | 1356 | match | 2661 | yes: outcome:ratatosk-reaction-v1 |
| `auto/pilot-ratatosk-first-volley` | play | pass | 1302 | match | 1788 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-ratatosk-full-battle` | play | pass | 1729 | match | 5594 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-ratatosk-orbit-counter` | play | pass | 1317 | match | 2230 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-ratatosk-orbit-struggle` | play | pass | 1301 | match | 1973 | yes: outcome:ratatosk-orbit-struggle-v1 |
| `auto/pilot-ratatosk-second-orb-transfer` | play | pass | 1367 | match | 3382 | yes: outcome:ratatosk-orb-transfer-v1 |
| `auto/pilot-ratatosk-sun-orb` | play | pass | 1362 | match | 3134 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-ratatosk-trinity-cutscene` | play | pass | 1511 | match | 8265 | yes: outcome:ratatosk-cutscene-v1 |
| `auto/pilot-sabata-dark-fang` | play | pass | 1270 | match | 1751 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-sabata-defeat` | play | pass | 1655 | match | 6812 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-sabata-ice-lanes` | play | pass | 1444 | match | 5452 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-sabata-orb-volleys` | play | pass | 1521 | match | 6684 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-sabata-return-to-sun` | play | pass | 1244 | match | 3863 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-sabata-solar-flare` | play | pass | 1329 | match | 4276 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-sabata-sunlit-lunge` | play | pass | 1226 | match | 1839 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-san-miguel-storage-discard` | play | pass | 1412 | match | 3425 | yes: outcome:san-miguel-storage-equipment-v1 |
| `auto/pilot-screamer-mimic` | play | pass | 1342 | match | 3171 | yes: outcome:portcov-v3 |
| `auto/pilot-screamer-mimic-defeat` | play | pass | 1367 | match | 3257 | yes: outcome:portcov-v3 |
| `auto/pilot-sealed-prison-bronze-armor` | play | pass | 1493 | match | 4588 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-sealed-prison-crystal-particles` | play | pass | 1224 | match | 2882 | yes: outcome:homing-effect-v1 |
| `auto/pilot-sealed-prison-solar-station` | play | pass | 1190 | match | 2294 | yes: outcome:player-station-camera-v1 |
| `auto/pilot-skeleton-3232-fight` | play | pass | 1547 | match | 3653 | yes: outcome:portcov-v3 |
| `auto/pilot-solar-stand-withdraw` | play | pass | 1218 | match | 2436 | yes: outcome:solar-stand-v1 |
| `auto/pilot-vanargand-defeat` | play | pass | 1472 | match | 20542 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-vanargand-first-break` | play | pass | 1194 | match | 1496 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-vanargand-head-chase` | play | pass | 1082 | match | 11042 | yes: expectedOutcome |
| `auto/pilot-vanargand-head-chase-quit` | play | pass | 1075 | match | 8781 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-vanargand-head-chase-retry` | play | pass | 1129 | match | 18145 | yes: expectedOutcome |
| `auto/pilot-vanargand-left-claw` | play | pass | 1219 | match | 1809 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-vanargand-mode24-panel` | play | pass | 1263 | match | 1984 | yes: outcome:vanargand-action-panel-v1 |
| `auto/pilot-vanargand-reflect` | play | pass | 1303 | match | 3301 | yes: outcome:vanargand-projectile-v1 |
| `auto/pilot-vorn-3984-fight` | play | pass | 2461 | match | 19468 | yes: outcome:portcov-v3 |
| `auto/pilot-white-forest-bomber` | play | pass | 1803 | match | 7506 | weak outcome naming no function (withholds the credit only it gives) |
| `auto/pilot-white-forest-candle-out` | play | pass | 1260 | match | 2476 | yes: outcome:light-fixture-state-v1 |
| `auto/pilot-white-forest-carmilla-blend` | play | pass | 1928 | match | 16331 | yes: outcome:obj-palette-blend-v1 |
| `auto/pilot-white-forest-fireball` | play | pass | 2533 | match | 20244 | yes: expectedOutcome |
| `auto/pilot-white-forest-frost-armor` | play | pass | 1683 | match | 5676 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-white-forest-frost-lens` | play | pass | 2449 | match | 15790 | yes: expectedOutcome |
| `auto/pilot-white-forest-garigari-soda` | play | pass | 1649 | match | 5008 | yes: outcome:consumable-bag-v1 |
| `auto/pilot-white-forest-ghoul` | play | pass | 1692 | match | 5816 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-white-forest-ice-plate` | play | pass | 2268 | match | 14117 | yes: expectedOutcome |
| `auto/pilot-white-forest-puddle-freeze-thaw` | play | pass | 1411 | match | 2696 | yes: outcome:puddle-v1 |
| `auto/pilot-white-forest-side-door` | play | pass | 1203 | match | 1518 | yes: expectedOutcome |
| `auto/pilot-white-forest-tarot-card` | play | pass | 1781 | match | 7075 | yes: outcome:consumable-bag-v1 |
| `auto/pilot-white-forest-traveling-merchant` | play | pass | 1640 | match | 5202 | yes: outcome:consumable-bag-v1 |
| `auto/pilot-white-forest-trinity-wall` | play | pass | 2186 | match | 11735 | yes: expectedOutcome |
| `auto/pilot-white-forest-vorn-dark-fang` | play | pass | 1497 | match | 2295 | yes: outcome:portcov-v3 |
| `auto/pilot-worst-ending-finale` | play | pass | 1557 | match | 6863 | yes: expectedOutcome |
| `auto/pirate-helm-skeleton` | staged-on-both | pass | 1198 | match | 1426 | yes: stageWitness |
| `auto/pirate-island-actor-sequence` | staged-on-both | pass | 1122 | match | 1718 | no reviewed outcome |
| `auto/pirate-island-cannon-departure` | staged-on-both | pass | 1060 | match | 1695 | yes: stageWitness |
| `auto/pirate-island-eastern-decks-outcome` | play | pass | 1588 | match | 4596 | yes: outcome:Cross both ropes and reach the east deck in scene 4704 |
| `auto/pirate-island-guarded-skeleton-outcome` | play | pass | 1596 | match | 4375 | yes: outcome:Trade hits with the guarded Skeleton on the Pirate Island east deck |
| `auto/pirate-island-octopus-despawn` | staged-on-both | pass | 880 | match | 1819 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/pirate-island-octopus-encounter` | staged-on-both | pass | 1248 | match | 1723 | no reviewed outcome |
| `auto/pirate-island-outcome` | play | pass | 1234 | match | 1841 | yes: outcome:Continue into Pirate Island |
| `auto/pirate-island-poison-hand-setup` | staged-on-both | pass | 1104 | match | 1403 | yes: expectedOutcome |
| `auto/pirate-island-scene-message` | staged-on-both | pass | 1076 | match | 1403 | yes: stageWitness |
| `auto/pirate-island-scheduled-effect-setup` | staged-on-both | pass | 1025 | match | 1403 | yes: outcome:staged-panels-v1 |
| `auto/pirate-island-scheduled-effect-teardown` | staged-on-both | pass | 822 | match | 1819 | no reviewed outcome |
| `auto/pirate-island-screamer-setup` | staged-on-both | pass | 998 | match | 1403 | no reviewed outcome |
| `auto/pirate-island-ship-wheel` | staged-on-both | pass | 1023 | match | 1403 | yes: stageWitness |
| `auto/pirate-island-sword` | staged-on-both | pass | 1095 | match | 1734 | yes: outcome:staged-sword-v1 |
| `auto/play-statistics-results` | staged-on-both | pass | 793 | match | 1709 | no reviewed outcome |
| `auto/ratatosk-5965-sword-contact` | play | pass | 1215 | match | 1704 | yes: conformance:ratatosk-damage |
| `auto/ratatosk-arena-movement` | staged-on-both | pass | 1184 | match | 1718 | no reviewed outcome |
| `auto/ratatosk-arena-opening-outcome` | play | pass | 1579 | match | 5348 | yes: outcome:Enter the Ratatosk battle and take its opening hit |
| `auto/ratatosk-dark-castle-exit` | staged-on-both | pass | 1278 | match | 1494 | yes: stageWitness |
| `auto/ratatosk-defeat` | play | pass | 1867 | match | 10815 | yes: outcome:portcov-v3 |
| `auto/ratatosk-dream-arrival` | staged-on-both | pass | 1107 | match | 1464 | yes: stageWitness |
| `auto/ratatosk-first-hit` | play | pass | 1236 | match | 1779 | yes: outcome:portcov-v3 |
| `auto/ratatosk-moving-exchange` | play | pass | 1313 | match | 3499 | yes: outcome:portcov-v3 |
| `auto/ratatosk-pile-driver` | play | pass | 2033 | match | 21551 | yes: outcome:ratatosk-pile-driver-v1 |
| `auto/ratatosk-rematch-stage-icon` | staged-on-both | pass | 1097 | match | 1428 | yes: stageWitness |
| `auto/reachability-accessory-shop-move` | play | pass | 1363 | match | 2399 | yes: expectedOutcome |
| `auto/reachability-accessory-shop-transactions` | play | pass | 1394 | match | 3237 | yes: outcome:solar-bank-v1 |
| `auto/reachability-bronze-armor-facing-action` | play | pass | 1447 | match | 4608 | yes: outcome:portcov-v3 |
| `auto/reachability-carmilla-paradise-scene` | play | pass | 1181 | match | 4804 | yes: expectedOutcome |
| `auto/reachability-coffin-bike-fairy-tail` | play | pass | 1060 | match | 7336 | yes: outcome:coffin-bike-fairy-tail-v1 |
| `auto/reachability-coffin-bike-mine` | play | pass | 1735 | match | 5545 | yes: expectedOutcome, outcome:coffin-bike-mine-v2 |
| `auto/reachability-coffin-bike-sidewinder` | play | pass | 1722 | match | 4930 | yes: expectedOutcome, outcome:coffin-bike-sidewinder-v1 |
| `auto/reachability-coffin-bike-spread` | play | pass | 1721 | match | 5545 | yes: expectedOutcome, outcome:coffin-bike-spread-v2 |
| `auto/reachability-coffin-trap-bounce` | play | pass | 1802 | match | 9595 | yes: expectedOutcome |
| `auto/reachability-count-threshold-transition` | play | pass | 1435 | match | 9208 | yes: expectedOutcome |
| `auto/reachability-dark-castle-purification-orb` | play | pass | 1973 | match | 12871 | yes: expectedOutcome |
| `auto/reachability-flame-armor-contact` | play | pass | 1412 | match | 2700 | yes: outcome:portcov-v3 |
| `auto/reachability-hresvelgr-collider-contact` | play | pass | 1540 | match | 6313 | yes: outcome:portcov-v3 |
| `auto/reachability-item-shop-transactions` | play | pass | 1377 | match | 2823 | yes: outcome:solar-bank-v1 |
| `auto/reachability-monster-book-chain-wobble-blink` | play | pass | 1279 | match | 3122 | yes: expectedOutcome |
| `auto/reachability-monster-book-palette` | play | pass | 1288 | match | 2687 | yes: expectedOutcome |
| `auto/reachability-nidhoggr-cannon-contact` | play | pass | 1156 | match | 1795 | yes: outcome:portcov-v3 |
| `auto/reachability-nidhoggr-duel-contact` | play | pass | 1394 | match | 4781 | yes: outcome:portcov-v3 |
| `auto/reachability-nidhoggr-phase-two` | play | pass | 1211 | match | 3773 | yes: outcome:portcov-v3 |
| `auto/reachability-octopus-capture` | play | pass | 1233 | match | 2717 | yes: outcome:portcov-v3 |
| `auto/reachability-octopus-evade` | play | pass | 1192 | match | 2404 | no reviewed outcome |
| `auto/reachability-otenko-epilogue` | play | pass | 1288 | match | 5292 | yes: expectedOutcome |
| `auto/reachability-otenko-sensor-time` | play | pass | 684 | match | 3913 | yes: expectedOutcome |
| `auto/reachability-pause-accessory-transactions` | play | pass | 1334 | match | 3244 | yes: outcome:accessory-slots-v1 |
| `auto/reachability-pause-status-night` | play | pass | 1334 | match | 3244 | yes: outcome:accessory-slots-v1 |
| `auto/reachability-player-resource-dash-bright` | play | pass | 1151 | match | 2492 | yes: expectedOutcome |
| `auto/reachability-player-resource-dash-rejected` | play | pass | 1089 | match | 1713 | no reviewed outcome |
| `auto/reachability-ratatosk-first-threshold` | play | pass | 1569 | match | 8397 | yes: outcome:portcov-v3 |
| `auto/reachability-ratatosk-sun-orb` | play | pass | 1643 | match | 10015 | yes: outcome:portcov-v3 |
| `auto/reachability-sabata-projectile-alternate` | play | pass | 1202 | match | 3648 | yes: outcome:portcov-v3 |
| `auto/reachability-sabata-summon-sequence` | play | pass | 1540 | match | 10478 | yes: outcome:portcov-v3 |
| `auto/reachability-screamer-defeat` | play | pass | 1333 | match | 3574 | yes: expectedOutcome, outcome:screamer-defeat-v2 |
| `auto/reachability-solarsmith-earth-modifier` | play | pass | 1611 | match | 8205 | yes: outcome:san-miguel-forge-v1 |
| `auto/reachability-solarsmith-first-status` | play | pass | 1611 | match | 8785 | yes: outcome:san-miguel-forge-v1 |
| `auto/reachability-solarsmith-flame-modifier` | play | pass | 1611 | match | 8221 | yes: outcome:san-miguel-forge-v1 |
| `auto/reachability-solarsmith-forge-result` | play | pass | 1471 | match | 7533 | yes: outcome:san-miguel-forge-v1 |
| `auto/reachability-solarsmith-second-status` | play | pass | 1608 | match | 8769 | yes: outcome:san-miguel-forge-v1 |
| `auto/reachability-solarsmith-sol-modifier` | play | pass | 1710 | match | 9814 | yes: outcome:san-miguel-forge-v1 |
| `auto/reachability-solarsmith-tutorial` | play | pass | 1293 | match | 5653 | yes: expectedOutcome |
| `auto/reachability-storage-sword-deposit` | play | pass | 1425 | match | 3111 | yes: outcome:san-miguel-storage-equipment-v1 |
| `auto/reachability-trinity-piledriver` | play | pass | 1347 | match | 7753 | yes: expectedOutcome |
| `auto/reachability-vanargand-dark-grab` | play | pass | 1251 | match | 2048 | yes: outcome:portcov-v3 |
| `auto/reachability-vanargand-head-departure` | play | pass | 1604 | match | 7978 | yes: expectedOutcome |
| `auto/reachability-vanargand-head-sprite-trail` | play | pass | 1031 | match | 7403 | yes: outcome:portcov-v3 |
| `auto/reachability-vanargand-part-contact` | play | pass | 1181 | match | 1790 | yes: outcome:portcov-v3 |
| `auto/reachability-vorn-hidden-recovery` | play | pass | 1367 | match | 4287 | yes: outcome:portcov-v3 |
| `auto/reachability-warp-circle-ancient-tree` | play | pass | 1205 | match | 2524 | yes: expectedOutcome |
| `auto/reachability-weapon-shop-transactions` | play | pass | 1420 | match | 3117 | yes: outcome:solar-bank-v1 |
| `auto/result-minigame-opening` | staged-on-both | pass | 825 | match | 1717 | yes: stageWitness |
| `auto/result-minigame-transformation` | staged-on-both | pass | 851 | match | 5417 | yes: stageWitness |
| `auto/sabata-dream-vanargand-timeout` | play | pass | 1509 | match | 10312 | yes: outcome:portcov-v3 |
| `auto/sabata-rider-command` | staged-on-both | pass | 1081 | match | 1403 | no reviewed outcome |
| `auto/sabata-white-forest-arena-exit` | staged-on-both | pass | 1204 | match | 1482 | yes: stageWitness |
| `auto/san-miguel-first-house-visit` | play | pass | 1330 | match | 4564 | yes: outcome:san-miguel-first-house-visit-v1 |
| `auto/san-miguel-forge-result` | play | pass | 1467 | match | 7621 | yes: outcome:san-miguel-forge-v1 |
| `auto/san-miguel-forge-tutorial` | play | pass | 1296 | match | 6133 | yes: outcome:san-miguel-forge-tutorial-v1 |
| `auto/san-miguel-kuro-conversation` | play | pass | 1263 | match | 2536 | yes: outcome:san-miguel-kuro-v1 |
| `auto/san-miguel-kuro-pile-parts` | play | pass | 1253 | match | 3628 | yes: outcome:san-miguel-kuro-return-v1 |
| `auto/san-miguel-kuro-placement` | staged-on-both | pass | 1262 | match | 2568 | yes: stageWitness |
| `auto/san-miguel-monster-book-transitions` | play | pass | 1280 | match | 3593 | yes: outcome:san-miguel-monster-book-v1 |
| `auto/san-miguel-outcome` | play | pass | 745 | match | 1841 | control: outcome already holds at the load poll 1309 |
| `auto/san-miguel-storage-equipment` | play | pass | 1378 | match | 3192 | yes: outcome:san-miguel-storage-equipment-v1 |
| `auto/san-miguel-storage-transfer` | play | pass | 1355 | match | 2829 | yes: outcome:san-miguel-storage-v1 |
| `auto/san-miguel-violet-warehouse` | staged-on-both | pass | 1378 | match | 2700 | yes: stageWitness |
| `auto/san-miguel-weapon-shop-transactions` | play | pass | 1419 | match | 4234 | yes: outcome:san-miguel-weapon-shop-v1 |
| `auto/sealed-prison-advance-story` | staged-on-both | pass | 1023 | match | 1730 | yes: stageWitness |
| `auto/sealed-prison-otenko-arrival` | staged-on-both | pass | 1095 | match | 1903 | yes: stageWitness |
| `auto/sealed-prison-outcome` | play | pass | 1051 | match | 1841 | control: outcome already holds at the load poll 1399 |
| `auto/serial-link-handshake-panel` | staged-on-both | pass | 823 | match | 1808 | no reviewed outcome |
| `auto/shop-1929-equipment-trade` | play | pass | 1403 | match | 2042 | yes: conformance:shop-equipment |
| `auto/skeleton-3232-revival` | play | pass | 1575 | match | 4274 | yes: conformance:skeleton-revival |
| `auto/smith-forge-result-menu` | staged-on-both | pass | 1423 | match | 3142 | yes: stageWitness |
| `auto/soft-reset-after-game-over` | play | pass | 1090 | match | 11207 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/solar-bank-deposit` | play | pass | 1265 | match | 2468 | yes: outcome:solar-bank-v1 |
| `auto/solar-bank-withdrawal` | play | pass | 1265 | match | 2931 | yes: outcome:solar-bank-v1 |
| `auto/solar-sensor-midroom` | staged-on-both | pass | 1336 | match | 5907 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/sound-test-menu` | staged-on-both | pass | 795 | match | 1722 | yes: stageWitness |
| `auto/sound-test-previous-play` | staged-on-both | pass | 794 | match | 1740 | yes: outcome:staged-sound-test-v1 |
| `auto/stage-result-panel` | staged-on-both | pass | 857 | match | 1745 | yes: stageWitness |
| `auto/staged-absent-object-commands` | staged-on-both | pass | 1070 | match | 1640 | yes: outcome:staged-results-v1 |
| `auto/staged-absent-object-commands-b` | staged-on-both | pass | 1059 | match | 1640 | yes: outcome:staged-results-v1 |
| `auto/staged-armor-scene-commands` | staged-on-both | pass | 1256 | match | 3190 | yes: expectedOutcome |
| `auto/staged-armor-t11-knight` | staged-on-both | pass | 1356 | match | 6184 | yes: expectedOutcome |
| `auto/staged-armor-t13-dual` | staged-on-both | pass | 1328 | match | 6184 | yes: expectedOutcome |
| `auto/staged-armor-t5-cloud` | staged-on-both | pass | 1330 | match | 6184 | yes: expectedOutcome |
| `auto/staged-armor-t7-flame` | staged-on-both | pass | 1317 | match | 6184 | yes: expectedOutcome |
| `auto/staged-armor-t9-frost` | staged-on-both | pass | 1358 | match | 6184 | yes: expectedOutcome |
| `auto/staged-bat-flock-commands` | staged-on-both | pass | 1160 | match | 2320 | yes: outcome:staged-bat-flock-v1 |
| `auto/staged-cell-and-map-markers` | staged-on-both | pass | 1041 | match | 1550 | yes: outcome:staged-map-markers-v1 |
| `auto/staged-defeat-dragon-puppy` | staged-on-both | pass | 1211 | match | 2432 | yes: outcome:staged-combat-defeats-v1 |
| `auto/staged-defeat-garmr-statue` | staged-on-both | pass | 1226 | match | 2432 | yes: outcome:staged-combat-defeats-v1 |
| `auto/staged-defeat-muspell-head` | staged-on-both | pass | 1191 | match | 2432 | yes: outcome:staged-combat-defeats-v1 |
| `auto/staged-defeat-plasma-cannon` | staged-on-both | pass | 1197 | match | 2432 | yes: outcome:staged-combat-defeats-v1 |
| `auto/staged-defeat-poison-hand` | staged-on-both | pass | 1213 | match | 2432 | yes: outcome:staged-combat-defeats-v1 |
| `auto/staged-defeat-statue` | staged-on-both | pass | 1217 | match | 2432 | yes: outcome:staged-combat-defeats-v1 |
| `auto/staged-defeat-vulcan-cannon` | staged-on-both | pass | 1212 | match | 2432 | yes: outcome:staged-combat-defeats-v1 |
| `auto/staged-effect-object-destroys` | staged-on-both | pass | 1272 | match | 2700 | yes: outcome:staged-tasks-b-v1 |
| `auto/staged-effect-schedule-remove` | staged-on-both | pass | 1153 | match | 1760 | yes: outcome:staged-panels-v1 |
| `auto/staged-field-object-destroys` | staged-on-both | pass | 1351 | match | 2638 | yes: outcome:staged-tasks-v1 |
| `auto/staged-fight-loot-deposit` | staged-on-both | pass | 1206 | match | 2518 | yes: outcome:staged-field-combat-v1 |
| `auto/staged-fight-ooze` | staged-on-both | pass | 1184 | match | 2518 | yes: outcome:staged-field-combat-v1 |
| `auto/staged-fight-screamer` | staged-on-both | pass | 1214 | match | 2518 | yes: outcome:staged-field-combat-v1 |
| `auto/staged-game-state-setters` | staged-on-both | pass | 1055 | match | 1640 | yes: outcome:staged-results-v1 |
| `auto/staged-hud-commands` | staged-on-both | pass | 1058 | match | 1660 | yes: outcome:staged-hud-v1 |
| `auto/staged-menu-destroys` | staged-on-both | pass | 1208 | match | 1940 | yes: outcome:staged-menu-destroys-v1 |
| `auto/staged-menu-script-prompt` | staged-on-both | pass | 1143 | match | 1780 | yes: outcome:staged-menu-destroys-v1 |
| `auto/staged-message-window-setters` | staged-on-both | pass | 1061 | match | 1670 | yes: outcome:staged-message-window-v1 |
| `auto/staged-name-entry-cursor` | staged-on-both | pass | 1125 | match | 2488 | yes: outcome:staged-name-entry-v1 |
| `auto/staged-nidhoggr-cutscene-commands` | staged-on-both | pass | 1170 | match | 3980 | yes: expectedOutcome |
| `auto/staged-npc-kuro-states` | staged-on-both | pass | 1124 | match | 2240 | yes: outcome:staged-scene-npc-v1 |
| `auto/staged-npc-otenko-disappearance` | staged-on-both | pass | 1108 | match | 2020 | yes: outcome:staged-scene-npc-v1 |
| `auto/staged-npc-otenko-fade` | staged-on-both | pass | 1116 | match | 2140 | yes: outcome:staged-scene-npc-v1 |
| `auto/staged-npc-otenko-projected` | staged-on-both | pass | 1036 | match | 3021 | yes: outcome:staged-scene-npc-v1 |
| `auto/staged-npc-otenko-states` | staged-on-both | pass | 1121 | match | 2180 | yes: outcome:staged-scene-npc-v1 |
| `auto/staged-npc-story-kinds` | staged-on-both | pass | 1128 | match | 2300 | yes: outcome:staged-scene-npc-v1 |
| `auto/staged-npc-story-restarts` | staged-on-both | pass | 1145 | match | 2600 | yes: outcome:staged-scene-npc-v1 |
| `auto/staged-npc-story-route` | staged-on-both | pass | 1226 | match | 3980 | yes: outcome:staged-route-npc-v1 |
| `auto/staged-npc-story-route-clock` | staged-on-both | pass | 1218 | match | 3985 | yes: outcome:staged-route-npc-v1 |
| `auto/staged-npc-story-states` | staged-on-both | pass | 1190 | match | 3080 | yes: outcome:staged-scene-npc-v1 |
| `auto/staged-numeric-overlay` | staged-on-both | pass | 1056 | match | 1640 | yes: outcome:staged-numeric-overlay-v1 |
| `auto/staged-otenko-controller` | staged-on-both | pass | 1153 | match | 2060 | yes: outcome:staged-otenko-v1 |
| `auto/staged-otenko-interaction` | staged-on-both | pass | 1063 | match | 1580 | yes: outcome:staged-otenko-v1 |
| `auto/staged-otenko-interaction-input` | staged-on-both | pass | 1151 | match | 2564 | yes: outcome:staged-otenko-v1 |
| `auto/staged-otenko-motion-phases` | staged-on-both | pass | 1140 | match | 2100 | yes: outcome:staged-otenko-v1 |
| `auto/staged-peer-panel` | staged-on-both | pass | 1096 | match | 1640 | yes: outcome:staged-peer-panel-v1 |
| `auto/staged-player-cues` | staged-on-both | pass | 1177 | match | 2360 | yes: outcome:staged-player-cue-v1 |
| `auto/staged-pooled-actor` | staged-on-both | pass | 1320 | match | 2572 | yes: outcome:staged-actor-pool-v1 |
| `auto/staged-pop-in-sprite` | staged-on-both | pass | 1065 | match | 1760 | yes: outcome:staged-pop-in-sprite-v1 |
| `auto/staged-ratatosk-scene-commands` | staged-on-both | pass | 1297 | match | 3760 | yes: expectedOutcome |
| `auto/staged-reference-queries` | staged-on-both | pass | 1059 | match | 1670 | yes: outcome:staged-results-v1 |
| `auto/staged-registry-bat` | staged-on-both | pass | 1202 | match | 2850 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-crows` | staged-on-both | pass | 1430 | match | 5146 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-ghosts` | staged-on-both | pass | 1733 | match | 7831 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-ghoul` | staged-on-both | pass | 1672 | match | 7171 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-luns` | staged-on-both | pass | 1143 | match | 2790 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-mimic` | staged-on-both | pass | 1300 | match | 3771 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-mummies` | staged-on-both | pass | 1340 | match | 2971 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-octopuses` | staged-on-both | pass | 1173 | match | 2730 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-skeleton-variants` | staged-on-both | pass | 1629 | match | 5646 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-skeletons` | staged-on-both | pass | 1490 | match | 4411 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-slimes` | staged-on-both | pass | 1166 | match | 2730 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-tentacle` | staged-on-both | pass | 1312 | match | 3231 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-vorn` | staged-on-both | pass | 1452 | match | 5316 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-revive` | staged-on-both | pass | 1254 | match | 2240 | yes: outcome:staged-revive-v1 |
| `auto/staged-save-queries` | staged-on-both | pass | 1061 | match | 1640 | yes: outcome:staged-results-v1 |
| `auto/staged-save-request` | staged-on-both | pass | 1056 | match | 1820 | yes: outcome:staged-results-v1 |
| `auto/staged-scene-queries` | staged-on-both | pass | 1061 | match | 1640 | yes: outcome:staged-results-v1 |
| `auto/staged-scene-stimulus` | staged-on-both | pass | 1059 | match | 1790 | yes: outcome:staged-scene-stimulus-v1 |
| `auto/staged-script-records` | staged-on-both | pass | 1058 | match | 1640 | yes: outcome:staged-results-v1 |
| `auto/staged-script-selector` | staged-on-both | pass | 1128 | match | 2350 | yes: outcome:staged-selector-v1 |
| `auto/staged-sound-camera-commands` | staged-on-both | pass | 1091 | match | 1830 | yes: outcome:staged-sound-camera-v1 |
| `auto/staged-story-character-bd3d` | staged-on-both | pass | 1187 | match | 2492 | yes: outcome:staged-route-npc-v1 |
| `auto/staged-vanargand-head-modes` | staged-on-both | pass | 1076 | match | 3501 | yes: expectedOutcome |
| `auto/storage-2538-equipped-guard` | play | pass | 1392 | match | 2178 | yes: conformance:storage-equipment |
| `auto/story-actor-3254-dialogue-advance` | play | pass | 1148 | match | 1589 | yes: conformance:story-actor-dialogue |
| `auto/t77` | play | pass | 5152 | match | 732877 | yes: outcome:Reach story 82 in the Hresvelgr room |
| `auto/t77-erased-intro-outcome` | play | pass | 802 | match | 1735 | yes: outcome:Start a new game and reach the opening scene |
| `auto/t77-erased-opening` | play | pass | 1683 | match | 17766 | yes: expectedOutcome |
| `auto/t77-implicit-intro-control` | play | pass | 669 | different | — | — |
| `auto/t77-sealed-prison-outcome` | play | pass | 1673 | match | 16320 | yes: outcome:Finish the opening dream and enter Sealed Prison |
| `auto/tether-ring-3107-box-edge` | play | pass | 1115 | match | 1540 | yes: conformance:tether-ring |
| `auto/tether-ring-3107-gradius-reentry` | play | pass | 1270 | match | 1859 | yes: conformance:tether-ring |
| `auto/time-result-dismiss` | staged-on-both | pass | 809 | match | 1692 | yes: outcome:staged-panels-v1 |
| `auto/time-result-panel` | staged-on-both | pass | 783 | match | 1558 | yes: outcome:staged-panels-v1 |
| `auto/title-otenko-tutorial-outcome` | play | pass | 1154 | match | 2320 | control: outcome already holds at the load poll 2236 |
| `auto/trinity-3931-bomber-wall` | play | pass | 2203 | match | 15492 | yes: conformance:trinity-wall |
| `auto/trinity-before-count-outcome` | play | pass | 1333 | match | 5180 | yes: outcome:Finish the Trinity dialogue and enter the Count approach |
| `auto/tutorial-1480-otenko-curve` | play | pass | 678 | match | 2244 | yes: conformance:tutorial-otenko |
| `auto/tutorial-otenko-controller` | staged-on-both | pass | 613 | match | 1313 | no reviewed outcome |
| `auto/v26` | staged-on-both | pass | 2462 | match | 38436 | yes: expectedOutcome |
| `auto/v29` | play | pass | 2835 | match | 95734 | yes: expectedOutcome |
| `auto/vanargand-6165-sweeping-projectile` | play | pass | 1166 | match | 2149 | yes: conformance:vanargand-sweep |
| `auto/vanargand-6587-shaking-departure` | play | pass | 1543 | match | 6594 | yes: conformance:vanargand-head |
| `auto/vanargand-arena-exit` | staged-on-both | pass | 1172 | match | 1460 | yes: stageWitness |
| `auto/vanargand-coffin-bike-start-prompt` | staged-on-both | pass | 959 | match | 6527 | yes: stageWitness |
| `auto/vanargand-dream-timed-transition` | staged-on-both | pass | 1243 | match | 2195 | yes: stageWitness |
| `auto/vanargand-exit-carmilla-dialogue` | staged-on-both | pass | 1327 | match | 3240 | yes: stageWitness |
| `auto/vanargand-exit-ending-arrival` | staged-on-both | pass | 1519 | match | 8390 | yes: stageWitness |
| `auto/vanargand-head-departure` | play | pass | 1544 | match | 7803 | yes: outcome:portcov-v3 |
| `auto/vanargand-head-ending-outcome` | play | pass | 1345 | match | 4169 | yes: outcome:Follow the Vanargand head scene into story 191 |
| `auto/vanargand-head-foreground` | staged-on-both | pass | 876 | match | 1412 | yes: stageWitness |
| `auto/vanargand-interlude-approach` | staged-on-both | pass | 1099 | match | 1431 | yes: stageWitness |
| `auto/vanargand-paradise-exchange-outcome` | play | pass | 1682 | match | 9751 | yes: outcome:Reach the native Vanargand encounter and trade hits |
| `auto/vanargand-player-defeat` | play | pass | 1193 | match | 2648 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/white-forest-axe-defeat` | play | pass | 2714 | match | 38100 | yes: outcome:portcov-v3 |
| `auto/white-forest-mummy-placement` | staged-on-both | pass | 1132 | match | 1412 | yes: stageWitness |
| `auto/white-forest-outcome` | play | pass | 1184 | match | 1841 | yes: outcome:Continue into White Forest |
| `auto/white-forest-trinity-release` | staged-on-both | pass | 1341 | match | 3000 | yes: stageWitness |
| `auto/white-forest-trinity-wall` | play | pass | 2220 | match | 14252 | yes: outcome:white-forest-trinity-wall-v1 |
| `auto/wireless-result-panel` | staged-on-both | pass | 771 | match | 1403 | yes: stageWitness |
| `auto/wireless-startup-and-exit` | staged-on-both | pass | 937 | match | 1711 | yes: expectedOutcome |
| `auto/world-map-outcome` | play | pass | 746 | match | 1841 | control: outcome already holds at the load poll 1309 |
| `bank/0000` | play | pass | 1136 | match | 1841 | no reviewed outcome |
| `bank/0001` | play | pass | 1156 | match | 1841 | no reviewed outcome |
| `bank/0002` | play | pass | 1051 | match | 1841 | no reviewed outcome |
| `bank/0003` | play | pass | 1095 | match | 1841 | no reviewed outcome |
| `bank/0004` | play | pass | 1109 | match | 1841 | no reviewed outcome |
| `bank/0005` | play | pass | 1120 | match | 1841 | no reviewed outcome |
| `bank/0006` | play | pass | 740 | match | 1841 | no reviewed outcome |
| `bank/0007` | play | pass | 745 | match | 1841 | no reviewed outcome |
| `bank/0008` | play | pass | 746 | match | 1841 | no reviewed outcome |
| `bank/0009` | play | pass | 1015 | match | 1841 | no reviewed outcome |
| `bank/0010` | play | pass | 1078 | match | 1841 | no reviewed outcome |
| `bank/0011` | play | pass | 1104 | match | 1841 | no reviewed outcome |
| `bank/0012` | play | pass | 1104 | match | 1841 | no reviewed outcome |
| `bank/0013` | play | pass | 1122 | match | 1841 | no reviewed outcome |
| `bank/0014` | play | pass | 1149 | match | 1841 | no reviewed outcome |
| `bank/0015` | play | pass | 1201 | match | 1841 | no reviewed outcome |
| `bank/0016` | play | pass | 1176 | match | 1841 | no reviewed outcome |
| `bank/0017` | play | pass | 744 | match | 1841 | no reviewed outcome |
| `bank/0018` | play | pass | 746 | match | 1841 | no reviewed outcome |
| `bank/0019` | play | pass | 1143 | match | 1841 | no reviewed outcome |
| `bank/0021` | play | pass | 1110 | match | 1841 | no reviewed outcome |
| `bank/0022` | play | pass | 1202 | match | 1841 | no reviewed outcome |
| `bank/0023` | play | pass | 1230 | match | 1841 | no reviewed outcome |
| `bank/0024` | play | pass | 1199 | match | 1841 | no reviewed outcome |
| `bank/0025` | play | pass | 1191 | match | 1841 | no reviewed outcome |
| `bank/0026` | play | pass | 1063 | match | 1841 | no reviewed outcome |
| `bank/0027` | play | pass | 744 | match | 1841 | no reviewed outcome |
| `bank/0028` | play | pass | 746 | match | 1841 | no reviewed outcome |
| `bank/0029` | play | pass | 1105 | match | 1841 | no reviewed outcome |
| `bank/0030` | play | pass | 1184 | match | 1841 | no reviewed outcome |
| `bank/0031` | play | pass | 1079 | match | 1841 | no reviewed outcome |
| `bank/0032` | play | pass | 1147 | match | 1841 | no reviewed outcome |
| `bank/0033` | play | pass | 1173 | match | 1841 | no reviewed outcome |
| `bank/0034` | play | pass | 1198 | match | 1841 | no reviewed outcome |
| `bank/0035` | play | pass | 1194 | match | 1841 | no reviewed outcome |
| `bank/0036` | play | pass | 744 | match | 1841 | no reviewed outcome |
| `bank/0037` | play | pass | 746 | match | 1841 | no reviewed outcome |
| `bank/0038` | play | pass | 1031 | match | 1841 | no reviewed outcome |
| `bank/0039` | play | pass | 1234 | match | 1841 | no reviewed outcome |
| `bank/0040` | play | pass | 1107 | match | 1841 | no reviewed outcome |
| `bank/0041` | play | pass | 1052 | match | 1841 | no reviewed outcome |
| `bank/0042` | play | pass | 1140 | match | 1841 | no reviewed outcome |
| `bank/0043` | play | pass | 1116 | match | 1841 | no reviewed outcome |
| `bank/0044` | play | pass | 1264 | match | 1841 | no reviewed outcome |
| `bank/0045` | play | pass | 1191 | match | 1841 | no reviewed outcome |
| `bank/0046` | play | pass | 1315 | match | 1841 | no reviewed outcome |
| `bank/0047` | play | pass | 1259 | match | 1841 | no reviewed outcome |
| `bank/0048` | play | pass | 1176 | match | 1841 | no reviewed outcome |
| `bank/0049` | play | pass | 744 | match | 1841 | no reviewed outcome |
| `bank/0050` | play | pass | 746 | match | 1841 | no reviewed outcome |
| `bank/0051` | play | pass | 1178 | match | 1841 | no reviewed outcome |
| `bank/0052` | play | pass | 785 | match | 1841 | no reviewed outcome |
| `bank/0053` | play | pass | 988 | match | 1841 | no reviewed outcome |
| `bank/0054` | play | pass | 1119 | match | 1841 | no reviewed outcome |
| `bank/0055` | play | pass | 1140 | match | 1841 | no reviewed outcome |
| `bank/0056` | play | pass | 1122 | match | 1841 | no reviewed outcome |
| `bank/0057` | play | pass | 988 | match | 1841 | no reviewed outcome |
| `bank/0058` | play | pass | 1111 | match | 1841 | no reviewed outcome |
| `bank/0059` | play | pass | 1140 | match | 1841 | no reviewed outcome |
| `bank/0060` | play | pass | 1111 | match | 1841 | no reviewed outcome |
| `bank/0061` | play | pass | 1138 | match | 1841 | no reviewed outcome |
| `bank/0062` | play | pass | 1141 | match | 1841 | no reviewed outcome |
| `bank/0063` | play | pass | 1072 | match | 1841 | no reviewed outcome |
| `bank/0064` | play | pass | 1132 | match | 1841 | no reviewed outcome |
| `bank/0065` | play | pass | 1279 | match | 1841 | no reviewed outcome |
| `bank/0066` | play | pass | 743 | match | 1841 | no reviewed outcome |
| `bank/0067` | play | pass | 746 | match | 1841 | no reviewed outcome |
| `bank/0068` | play | pass | 1057 | match | 1841 | no reviewed outcome |
| `bank/0069` | play | pass | 1204 | match | 1841 | no reviewed outcome |
| `bank/0070` | play | pass | 1240 | match | 1841 | no reviewed outcome |
| `bank/0071` | play | pass | 868 | match | 1841 | no reviewed outcome |
| `bank/0072` | play | pass | 891 | match | 1841 | no reviewed outcome |
| `bank/0073` | play | pass | 1019 | match | 1841 | no reviewed outcome |
| `bank/0074` | play | pass | 1240 | match | 1841 | no reviewed outcome |
| `bank/0075` | play | pass | 868 | match | 1841 | no reviewed outcome |
| `bank/0076` | play | pass | 891 | match | 1841 | no reviewed outcome |
| `bank/0077` | play | pass | 1040 | match | 1841 | no reviewed outcome |
| `bank/0078` | play | pass | 1240 | match | 1841 | no reviewed outcome |
| `bank/0082` | play | pass | 1240 | match | 1841 | no reviewed outcome |
| `bank/0083` | play | pass | 868 | match | 1841 | no reviewed outcome |
| `bank/0084` | play | pass | 891 | match | 1841 | no reviewed outcome |
| `bank/0085` | play | pass | 1079 | match | 1841 | no reviewed outcome |
| `bank/0086` | play | pass | 781 | match | 1841 | no reviewed outcome |
| `checkpoint/ancient-tree` | play | pass | 1143 | match | 1841 | no reviewed outcome |
| `checkpoint/ancient-tree-inventory-glyph` | play | pass | 1156 | match | 1750 | no reviewed outcome |
| `checkpoint/credits` | play | pass | 781 | match | 1841 | no reviewed outcome |
| `checkpoint/dark-castle` | play | pass | 1119 | match | 1841 | no reviewed outcome |
| `checkpoint/lifeless-town-after-armor` | play | pass | 1239 | match | 2201 | no reviewed outcome |
| `checkpoint/lifeless-town-reset` | play | pass | 1047 | match | 3373 | no reviewed outcome |
| `checkpoint/lifeless-town-swords` | play | pass | 1182 | match | 2049 | no reviewed outcome |
| `checkpoint/lost-paradise` | play | pass | 1204 | match | 1841 | no reviewed outcome |
| `checkpoint/pirate-island` | play | pass | 1234 | match | 1841 | no reviewed outcome |
| `checkpoint/san-miguel` | play | pass | 745 | match | 1841 | no reviewed outcome |
| `checkpoint/sealed-prison` | play | pass | 1051 | match | 1841 | no reviewed outcome |
| `checkpoint/white-forest` | play | pass | 1184 | match | 1841 | no reviewed outcome |
| `checkpoint/world-map` | play | pass | 746 | match | 1841 | no reviewed outcome |
| `example/ghoul` | port-only | pass | 1270 | port-only | — | — |
| `example/menu` | port-only | pass | 1104 | port-only | — | — |
| `example/props-and-projectiles` | port-only | pass | 1142 | port-only | — | — |
| `example/replay` | play | pass | 1054 | match | 1730 | no reviewed outcome |
| `example/script-and-c` | port-only | pass | 1123 | port-only | — | — |
| `example/solar-bank` | play | pass | 740 | match | 2296 | no reviewed outcome |
| `menu/accessory shop` | port-only | pass | 1127 | port-only | — | — |
| `menu/collection book` | port-only | pass | 1094 | port-only | — | — |
| `menu/forging book` | port-only | pass | 1114 | port-only | — | — |
| `menu/item shop` | port-only | pass | 1128 | port-only | — | — |
| `menu/link lobby` | port-only | pass | 1106 | port-only | — | — |
| `menu/link save` | port-only | pass | 1107 | port-only | — | — |
| `menu/monster book` | port-only | pass | 1104 | port-only | — | — |
| `menu/pause/accessory` | play | pass | 1141 | match | 1828 | no reviewed outcome |
| `menu/pause/config` | play | pass | 1151 | match | 1828 | no reviewed outcome |
| `menu/pause/items` | play | pass | 1099 | match | 1756 | no reviewed outcome |
| `menu/pause/map` | play | pass | 1125 | match | 1774 | no reviewed outcome |
| `menu/pause/save` | play | pass | 1132 | match | 1792 | no reviewed outcome |
| `menu/pause/sleep` | play | pass | 1134 | match | 1810 | no reviewed outcome |
| `menu/pause/solar gun` | play | pass | 1117 | match | 1792 | no reviewed outcome |
| `menu/pause/status` | play | pass | 1169 | match | 1846 | no reviewed outcome |
| `menu/pause/sword` | play | pass | 1131 | match | 1810 | no reviewed outcome |
| `menu/pause/valuables` | play | pass | 1103 | match | 1774 | no reviewed outcome |
| `menu/weapon shop` | port-only | pass | 1129 | port-only | — | — |
| `staged/01A2` | staged-on-both | pass | 1134 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/0314` | staged-on-both | pass | 1094 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/056E` | staged-on-both | pass | 1088 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/05A5` | staged-on-both | pass | 1338 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/0866` | staged-on-both | pass | 1083 | match | 2373 | no reviewed outcome |
| `staged/0AC7` | staged-on-both | pass | 1237 | match | 2373 | yes: outcome:staged-room-v1 |
| `staged/0B50` | staged-on-both | pass | 1116 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/0BFE` | port-only | hang | 0 | unavailable | — | — |
| `staged/0E37` | staged-on-both | pass | 1083 | match | 2373 | no reviewed outcome |
| `staged/0F87` | staged-on-both | pass | 1104 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/12C4` | staged-on-both | pass | 1088 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/1488` | staged-on-both | pass | 1142 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/15DE` | staged-on-both | pass | 1083 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/162E` | staged-on-both | pass | 1112 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/1744` | staged-on-both | pass | 1184 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/1745` | staged-on-both | pass | 1214 | match | 2298 | yes: outcome:staged-scene-v1 |
| `staged/1909` | staged-on-both | pass | 1089 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/1C82` | staged-on-both | pass | 1086 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/1E93` | staged-on-both | pass | 1305 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/2388` | staged-on-both | pass | 1110 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/2687` | staged-on-both | pass | 1093 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/2734` | staged-on-both | pass | 1083 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/286F` | staged-on-both | pass | 1089 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/287D` | staged-on-both | pass | 1130 | match | 2324 | yes: outcome:staged-task-v1 |
| `staged/28CB` | staged-on-both | pass | 1106 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/2B8C` | staged-on-both | pass | 1236 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/2C8A` | staged-on-both | pass | 1104 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/2D30` | staged-on-both | pass | 1294 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/2FA5` | staged-on-both | pass | 1088 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/30AC` | port-only | pass | 1138 | port-only | — | — |
| `staged/33FF` | port-only | pass | 1146 | port-only | — | — |
| `staged/34EA` | staged-on-both | pass | 1134 | match | 2370 | yes: outcome:staged-task-v1 |
| `staged/377D` | staged-on-both | pass | 1092 | match | 2373 | no reviewed outcome |
| `staged/382F` | staged-on-both | pass | 1086 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/3960` | port-only | pass | 1143 | port-only | — | — |
| `staged/3A31` | port-only | hang | 0 | unavailable | — | — |
| `staged/3C9F` | staged-on-both | pass | 1240 | match | 2345 | yes: outcome:staged-task-v1 |
| `staged/3D38` | staged-on-both | pass | 1140 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/3D64` | staged-on-both | pass | 1091 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/3D91` | staged-on-both | pass | 1086 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/3DB0` | staged-on-both | pass | 1089 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/3DF7` | staged-on-both | pass | 1115 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/3F74` | staged-on-both | pass | 1111 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/3F99` | staged-on-both | pass | 1235 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/4063` | staged-on-both | pass | 1164 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/4383` | staged-on-both | pass | 1090 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/44BC` | staged-on-both | pass | 1199 | match | 2345 | yes: outcome:staged-task-v1 |
| `staged/472E` | staged-on-both | pass | 1083 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/4759` | staged-on-both | pass | 1089 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/4963` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/4A25` | staged-on-both | pass | 1083 | match | 2373 | no reviewed outcome |
| `staged/4CD8` | staged-on-both | pass | 1159 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/4D4D` | staged-on-both | pass | 1094 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/4DDF` | staged-on-both | pass | 1101 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/4E69` | staged-on-both | pass | 1083 | match | 2373 | no reviewed outcome |
| `staged/5153` | staged-on-both | pass | 1168 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/52BF` | staged-on-both | pass | 1129 | match | 2314 | yes: outcome:staged-task-v1 |
| `staged/55C2` | staged-on-both | pass | 1086 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/55E9` | staged-on-both | pass | 1086 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/5734` | staged-on-both | pass | 1093 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/5856` | staged-on-both | pass | 1127 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/5941` | staged-on-both | pass | 1083 | match | 2373 | no reviewed outcome |
| `staged/5CBB` | port-only | hang | 0 | unavailable | — | — |
| `staged/6273` | staged-on-both | pass | 1083 | match | 2373 | no reviewed outcome |
| `staged/62C5` | staged-on-both | pass | 1093 | match | 2373 | no reviewed outcome |
| `staged/648F` | port-only | hang | 0 | unavailable | — | — |
| `staged/680E` | staged-on-both | pass | 1203 | match | 2373 | yes: outcome:staged-room-v1 |
| `staged/6913` | staged-on-both | pass | 1182 | match | 2373 | yes: outcome:staged-room-v1 |
| `staged/6A37` | staged-on-both | pass | 1136 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/70B6` | staged-on-both | pass | 1173 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/71BA` | staged-on-both | pass | 1084 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/723E` | staged-on-both | pass | 1092 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/7314` | staged-on-both | pass | 1094 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/73FE` | staged-on-both | pass | 1091 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/778B` | staged-on-both | pass | 1090 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/794C` | staged-on-both | pass | 1083 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/7BBC` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/7C56` | staged-on-both | pass | 1301 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/7C62` | staged-on-both | pass | 1089 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/7CA2` | staged-on-both | pass | 1147 | match | 2314 | yes: outcome:staged-task-v1 |
| `staged/80E2` | staged-on-both | pass | 1095 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/8192` | staged-on-both | pass | 1089 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/82B7` | staged-on-both | pass | 1087 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/8337` | staged-on-both | pass | 1150 | match | 2373 | no reviewed outcome |
| `staged/84CF` | staged-on-both | pass | 1127 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/87E4` | staged-on-both | pass | 1237 | match | 2345 | yes: outcome:staged-room-v1 |
| `staged/8EA3` | staged-on-both | pass | 1133 | match | 2373 | yes: outcome:staged-room-v1 |
| `staged/8ECD` | staged-on-both | pass | 1101 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/8FCC` | staged-on-both | pass | 1086 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/9053` | staged-on-both | pass | 1090 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/9066` | staged-on-both | pass | 1091 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/917F` | staged-on-both | pass | 1136 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/9284` | staged-on-both | pass | 1129 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/92BE` | staged-on-both | pass | 1088 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/9519` | staged-on-both | pass | 1119 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/9531` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/95A8` | staged-on-both | pass | 1088 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/95F8` | staged-on-both | pass | 1089 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/96CD` | port-only | hang | 0 | unavailable | — | — |
| `staged/975E` | staged-on-both | pass | 1096 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/98CB` | staged-on-both | pass | 1099 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/98EC` | staged-on-both | pass | 1343 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/99CA` | staged-on-both | pass | 1092 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/9C24` | staged-on-both | pass | 1093 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/9CC2` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/9E8D` | staged-on-both | pass | 1217 | match | 2345 | yes: outcome:staged-room-v1 |
| `staged/A046` | staged-on-both | pass | 1130 | match | 2289 | yes: outcome:staged-task-v1 |
| `staged/A2DB` | staged-on-both | pass | 1129 | match | 2314 | yes: outcome:staged-task-v1 |
| `staged/A4FC` | staged-on-both | pass | 1116 | match | 2373 | no reviewed outcome |
| `staged/A628` | staged-on-both | pass | 1091 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/A67B` | port-only | hang | 0 | unavailable | — | — |
| `staged/A8CB` | staged-on-both | pass | 1133 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/A8F1` | staged-on-both | pass | 1091 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/ACE3` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/AD03` | staged-on-both | pass | 1280 | match | 2345 | yes: outcome:staged-room-v1 |
| `staged/AE71` | staged-on-both | pass | 1107 | match | 2317 | no reviewed outcome |
| `staged/AEB2` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/AF33` | staged-on-both | pass | 1095 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/B06E` | staged-on-both | pass | 1120 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/B0BC` | port-only | hang | 0 | unavailable | — | — |
| `staged/B164` | staged-on-both | pass | 1083 | match | 2373 | no reviewed outcome |
| `staged/B3D1` | staged-on-both | pass | 1098 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/B426` | staged-on-both | pass | 1200 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/B4B4` | staged-on-both | pass | 1083 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/B639` | staged-on-both | pass | 1083 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/B87B` | staged-on-both | pass | 1113 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/BB34` | staged-on-both | pass | 1132 | match | 2373 | yes: outcome:staged-room-v1 |
| `staged/BCD2` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/BD3D` | staged-on-both | pass | 1126 | match | 2373 | yes: outcome:staged-room-v1 |
| `staged/BEF5` | staged-on-both | pass | 1186 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/C077` | staged-on-both | pass | 1310 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/C0B0` | staged-on-both | pass | 1083 | match | 2373 | no reviewed outcome |
| `staged/C281` | staged-on-both | pass | 1209 | match | 2289 | yes: outcome:staged-task-v1 |
| `staged/C3BC` | staged-on-both | pass | 1213 | match | 2345 | yes: outcome:staged-room-v1 |
| `staged/C419` | staged-on-both | pass | 1086 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/C438` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/C52A` | staged-on-both | pass | 1095 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/C60F` | staged-on-both | pass | 1086 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/C946` | staged-on-both | pass | 1094 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/CBB0` | staged-on-both | pass | 1115 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/CC28` | staged-on-both | pass | 1083 | match | 2373 | no reviewed outcome |
| `staged/CCD3` | staged-on-both | pass | 1163 | match | 2373 | yes: outcome:staged-room-v1 |
| `staged/CF58` | staged-on-both | pass | 1094 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/CFD2` | staged-on-both | pass | 1094 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/D017` | staged-on-both | pass | 1213 | match | 2345 | yes: outcome:staged-task-v1 |
| `staged/D3A9` | staged-on-both | pass | 1083 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/D459` | staged-on-both | pass | 1090 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/D53D` | staged-on-both | pass | 1090 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/D854` | staged-on-both | pass | 1083 | match | 2373 | no reviewed outcome |
| `staged/D972` | staged-on-both | pass | 1215 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/D9D3` | staged-on-both | pass | 1088 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/DA0B` | staged-on-both | pass | 1166 | match | 2329 | yes: outcome:staged-task-v1 |
| `staged/DA0E` | staged-on-both | pass | 1125 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/DB8D` | staged-on-both | pass | 1170 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/DC21` | staged-on-both | pass | 1094 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/DFC6` | staged-on-both | pass | 1083 | match | 2373 | no reviewed outcome |
| `staged/DFDC` | staged-on-both | pass | 1246 | match | 2373 | yes: outcome:staged-room-v1 |
| `staged/E00D` | staged-on-both | pass | 1096 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/E02A` | staged-on-both | pass | 1093 | match | 2373 | no reviewed outcome |
| `staged/E02E` | staged-on-both | pass | 1149 | match | 2342 | yes: outcome:staged-task-v1 |
| `staged/E043` | staged-on-both | pass | 1164 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/E131` | staged-on-both | pass | 1276 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/E28B` | staged-on-both | pass | 1083 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/E435` | staged-on-both | pass | 1089 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/E7BC` | staged-on-both | pass | 1096 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/E881` | staged-on-both | pass | 1202 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/E9D3` | staged-on-both | pass | 1110 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/EC71` | staged-on-both | pass | 1168 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/EF66` | staged-on-both | pass | 1086 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F04B` | staged-on-both | pass | 1101 | match | 2373 | no reviewed outcome |
| `staged/F083` | staged-on-both | pass | 1141 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F156` | staged-on-both | pass | 1093 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F1F9` | staged-on-both | pass | 1148 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F246` | staged-on-both | pass | 1117 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/F3E4` | staged-on-both | pass | 1089 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F41A` | staged-on-both | pass | 1095 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F426` | staged-on-both | pass | 1152 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F5EB` | staged-on-both | pass | 1085 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F639` | staged-on-both | pass | 1152 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F6D3` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F836` | staged-on-both | pass | 1348 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/F86E` | port-only | hang | 0 | unavailable | — | — |
| `staged/F8BE` | staged-on-both | pass | 1191 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/FB8C` | staged-on-both | pass | 1083 | match | 2373 | no reviewed outcome |
| `staged/FE92` | staged-on-both | pass | 1140 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/FEBB` | staged-on-both | pass | 1089 | match | 2373 | yes: outcome:staged-task-v1 |
