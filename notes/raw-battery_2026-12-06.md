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

### What the edit really changed (measured)

The comment in `tools/pilot/pilot.mjs` said the raw battery's boot screens set the baseline.
They do not. Probed on bank 0023 (`build/battery/probe-boot.mjs`, not committed):

| Battery | Boot menus before the title | `solarBaseline` in the field |
|---|---|---:|
| raw bank (`FF FF FF FE`) | logo notices, title, Continue (field at frame 1,014) | -2 |
| edited (`00 00 00 E6`) | sensor calibration, date, region, then the same (field at frame 1,760) | 230 |

The raw header is a valid, checksummed one whose baseline is -2 (the player never calibrated),
so the boot shows no setup screens and keeps -2. The edited header fails its check
(`Save_ReadHeader` returns 0, the bytes changed without the checksum), so the boot runs the
first-boot setup: calibration (which stores `measurement - 2` = 230 with the fixed sensor
reading 232), date and region. `gRandomIndex` is 156 at the first field frame either way.

With baseline -2, `Solar_GetIntensity` returns 0 for every sensor reading (`now > limit`):
**on the raw battery there is no sunlight at all**. The earlier raw takes (Dark Fang, armor
breaks, Vanargand) never needed it; every take here that lures a boss through sunlight,
fires the Gun Del Sol at charge or uses Solar Trance does. A first raw take of
`hresvelgr-defeat` passed the first gust and failed the skylight; `sabata-defeat` failed the
sunlit lunge (20 damage).

The ordinary fix is what a player with a sensor does: calibrate from the title screen.
Title entry 1 is Options (`src/ui/title/options.c`); its first entry, Solar Sensor Settings,
opens `SolarCalibration_Update`; A captures the reading and writes the header
(`Save_WriteHeader`); B returns to the title, then Continue. The baseline is then 230, the
same value the edit wrote, by play. `Pilot.calibrateSensor()` does this, and a segment with
`calibrateSensor: true` (with `rawBattery: true`) has `continueSave` run it first (additive:
`openPilot({ calibrateSensor })`, passed by `run.mjs`). Measured: field at frame 1,263,
baseline 230.

So no recipe needs an item, weapon, position or another bank save: every one can be
re-taken on its own raw bank battery with a title-screen calibration.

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
