# Raw-battery re-takes of the edited pilot recipes (wk-battery), 2026-12-06

Tags: #port #coverage #pilot

Lane: [near-a-save](near-a-save_2026-12-06.md) found that 46 of the 66 committed `pilot-*`
recipes replay from an edited bank battery (`solarBaseline` in the recipe's `save`), so the
ledger files everything only they reach as staged on both engines. This lane re-takes them
from the unchanged bank battery (`rawBattery: true`) so the same play counts as ordinary.
Branch `claude/wk-battery`.

## What the edit is

The same four bytes in all 46 recipes, nothing else (checked byte by byte against
`build/saves/NNNN.sav` and each recipe's pinned digest): battery offset 0 to 3, the session
header's `solarBaseline` word, from `FF FF FF FE` (never calibrated) to `00 00 00 E6` (230,
the game default that `Settings_LoadOrInitializeDefaults` writes). No life, energy, item,
weapon, position or flag byte is changed. The old pilot (`prepareBattery`) wrote 230 so the
boot skipped the sensor calibration screen.

On the raw battery the game shows `SolarCalibration_Update` at boot; the pilot's menu step
confirms it with A, and `Solar_CaptureBaseline` stores `measurement - 2`. The pilot's fixed
sensor reading is 232 (`lux` in `tools/autopilot/lib/rom.mjs`), so the calibrated baseline is
230, the same value the edit wrote. After Continue the game state is the same as with the
edit; what differs is the boot prefix (one more menu, so different frame counts from power-on
to Continue).

So no recipe needs an item, weapon or another bank save: every one can be re-taken on its own
raw bank battery, and only timing can differ.

## Inventory: staged-only functions resting on the edited recipes

From the committed `coverage/ledger.tsv` (main at c49e65ba74): rows whose agreement kind is
`staged-on-both` and whose `port_recipes` include an edited pilot recipe. 75 functions in all.
Every edited recipe replays with a ROM match through its closing poll and is credited
(`coverage/SUMMARY.md`), so each of these is agreed in that recipe. "Only" counts functions
no other edited recipe enters.

| Recipe | Bank | Staged-only functions it enters | Only it |
|---|---:|---:|---:|
| `pilot-hresvelgr-defeat` | 0023 | 39 | 0 |
| `pilot-hresvelgr-full-battle` | 0023 | 39 (same set) | 0 |
| `pilot-hresvelgr-north-gust` | 0023 | 33 (subset) | 0 |
| `pilot-hresvelgr-slam-loop` | 0023 | 30 (subset) | 0 |
| `pilot-hresvelgr-south-rim` | 0023 | 30 (subset) | 0 |
| `pilot-hresvelgr-boundary-pass` | 0023 | 17 (subset) | 0 |
| `pilot-hresvelgr-skylight` | 0023 | 2 (subset) | 0 |
| `pilot-sabata-defeat` | 0033 | 12 | 11 |
| `pilot-ancient-tree-coffin` | 0024 | 6 | 6 |
| `pilot-pirate-pile-driver-shadow` | 0048 | 6 | 6 |
| `pilot-nidhoggr-full-battle` | 0045 | 6 | 2 |
| `pilot-nidhoggr-duel` | 0046 | 4 (subset of full battle) | 0 |
| `pilot-white-forest-frost-armor` | 0030 | 2 | 2 |
| `pilot-pirate-island-coffin` | 0047 | 2 | 2 |
| `pilot-lifeless-town-count` | 0013 | 1 | 1 |
| `pilot-white-forest-fireball` | 0029 | 1 | 0 |
| `pilot-white-forest-frost-lens` | 0029 | 1 (same) | 0 |
| `pilot-sabata-orb-volleys` | 0033 | 1 (subset of defeat) | 0 |
| the other 28 | | 0 | 0 |

The 28 with no staged-only function: `ratatosk-*` (5), `sabata-ice-lanes`,
`-return-to-sun`, `-solar-flare`, `-sunlit-lunge`, `nidhoggr-deck-cannons`, `-deck-defeat`,
`-deck-second-phase`, `hresvelgr-central-root`, `-first-gust`, `dark-castle-cloud-armor`,
`-dual-armor`, `lifeless-town-iron-armor`, `lost-paradise-approach`, `pirate-flame-armor`,
`pirate-pile-driver-generators`, `sealed-prison-bronze-armor`, `vanargand-first-break`,
`-left-claw`, `white-forest-bomber`, `-ghoul`, `-ice-plate`, `-side-door`, `-trinity-wall`.
Everything they enter with agreement is already agreed by ordinary play elsewhere, so a raw
re-take of them moves no function.

Nine recipes cover all 75: `hresvelgr-defeat` (its play is the whole chain first-gust,
skylight, boundary-pass, slam-loop, south-rim, north-gust, defeat), `sabata-defeat` (chain
sunlit-lunge to ice-lanes, then the last phase), `ancient-tree-coffin`,
`pirate-pile-driver-shadow`, `nidhoggr-full-battle` (deck and duel), `white-forest-frost-armor`,
`pirate-island-coffin`, `lifeless-town-count`, `white-forest-fireball`.

The functions:

* Hresvelgr chain (39): `ActorAction_FinishRecoveryAnimation`, `ActorAction_PlayDescentSequence`,
  `Actor_SetHeadingVelocity`, `EffectEntry_Release`, `ExplosionEffect_CreateConfigured`,
  `HresvelgrEffectPool_AllocateEntry`, `HresvelgrEffectPool_CreateEntry`,
  `HresvelgrEffectPool_FindIdleActiveEntry`, `HresvelgrEffectPool_UpdateEntry`,
  `HresvelgrMotion_CreateConfigured`, `HresvelgrMotion_SetEnabled`,
  `HresvelgrMotion_UpdatePosition`, `Hresvelgr_EmitImpactExplosions`,
  `Hresvelgr_FindFreeProjectileSlot`, `Hresvelgr_GetHomingShotTargetAngle`,
  `Hresvelgr_HasCellOverride`, `Hresvelgr_InitializeProjectile`, `Hresvelgr_PlayAscentSequence`,
  `Hresvelgr_PlayDelayedReposition`, `Hresvelgr_ReleaseProjectile`,
  `Hresvelgr_RepelNearbyTetherActor`, `Hresvelgr_SetFallingAttackState`,
  `Hresvelgr_SpawnProjectile`, `Hresvelgr_UpdateActionTwentySevenRequest`,
  `Hresvelgr_UpdateAlternatingOrbit`, `Hresvelgr_UpdateAttackCycle`,
  `Hresvelgr_UpdateBoundaryBarrage`, `Hresvelgr_UpdateFallingProjectile`,
  `Hresvelgr_UpdateGroundSlam`, `Hresvelgr_UpdateHazardVisit`, `Hresvelgr_UpdateMotionEntry`,
  `Hresvelgr_UpdateOscillatingMotionBurst`, `Hresvelgr_UpdateProjectileImpact`,
  `Hresvelgr_UpdateRepeatedCharge`, `Hresvelgr_UpdateTurningCharge`,
  `OffsetActor_PlayBoundarySequence`, `OffsetActor_PlayTargetSequence`,
  `OffsetActor_UpdateRepeatedAnimation`, `SolarRoot_FindNearestActiveEntry`.
* `sabata-defeat` (12): `ArmorIndicator_DestroySprite`, `BurstSpark_DestroyPool`,
  `SabataFrost_Destroy`, `SabataState_HoldAnimation13`, `Sabata_TestPlayerInAttackArea`,
  `Sabata_UpdateRemovalSequence`, `SceneActor_DestroyComponents`,
  `SceneActors_RemoveConvergingParticles`, `SceneSteeringActor_DestroyPool`,
  `SceneSteeringActor_RequestRemovalAll`, `SparkExplosion_DestroyPool`,
  `SpriteComponent_Destroy`.
* `ancient-tree-coffin` (6): `MovingPlatform_MoveAttachedTether`,
  `MovingPlatform_UpdateTetherFollowFlags`, `TetherActor_AddStatusFlags`,
  `TetherActor_RemoveStatusFlags`, `TetherActor_SetPosition`, `TetherActor_UpdateWanderingState`.
* `pirate-pile-driver-shadow` (6): `ConvergingEffects_EmitNearParticle`, `NidhoggrEffect_Create`,
  `NidhoggrEffect_UpdateTask`, `Nidhoggr_CreateOwnedSeekingEffect`,
  `Nidhoggr_UpdateOwnedSeekingEffect`, `PileDriver_TickHandlePosition`.
* `nidhoggr-full-battle` (6): `NidhoggrDuel_UpdateAnimationElevenState`,
  `NidhoggrDuel_UpdateDeathState`, `NidhoggrDuel_UpdatePassiveAction`,
  `NidhoggrDuel_UpdateStateTwelveAction`, `SceneCharacter_SelectCommandState12`,
  `SceneCharacter_UpdateSlowingBlink`.
* `white-forest-frost-armor` (2): `SceneAudioEvent_FadeInChannel10`, `Sound_FadeInChannel10`.
* `pirate-island-coffin` (2): `FloatingEffect_Bob`, `FloatingEffect_ShrinkAway`.
* `lifeless-town-count` (1): `SceneActors_FindPlayerInBox`.
* `white-forest-fireball` / `-frost-lens` (1): `Vorn_UpdateStaggerRecovery`.

## Takes

(in progress)

## Hand-off

(in progress)
