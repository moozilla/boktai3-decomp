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

Every take below is the committed segment, unchanged, run with `rawBattery: true,
calibrateSensor: true` (a two-line wrapper; the play is the same generator, so the take is a
fresh play of it, not a replay of the old pad stream). Each kept take passed its segment
objective, `tools/pilot/standards.mjs` and the pilot's own ROM replay, and its recipe
replaces the edited one under the same ID (each covers every staged-only function its old
recipe entered). Reviewed outcomes keep the old recipe's fields and shape, re-measured on the
new take (`tools/pilot/retake/rerecipe.py`, below).

| Recipe | Bank | Polls | Damage per room (measured segment) | Connected | Attack-area frames | Healing | Moves |
|---|---:|---:|---|---|---:|---:|---:|
| `hresvelgr-defeat` | 0023 | 11,932 | 3588: 0 | no attacks (sunlight kills) | 0 | 0 | 39 |
| `sabata-defeat` | 0033 | 6,813 | 4233: 0, 4227: 0 | 6/6 | 0 | 0 | 12 |
| `ancient-tree-coffin` | 0024 | 4,319 | 3472: 0, 3634: 0, 3478: 16, 3641: 0 | no attacks | 3 | 0 | 6 |
| `pirate-pile-driver-shadow` | 0048 | 3,615 | 6195: 0 | 1/1 | 0 | 0 | 6 |
| `nidhoggr-full-battle` | 0045 | 8,398 | 4906: 0, 4915: 0, 4859: 0 | 41/41 | 0 | 0 | 6 |
| `white-forest-frost-armor` | 0030 | 5,677 | 4006: 0, 4010: 0, 4017: 0 | 10/10 | 0 | 0 | 2 |
| `pirate-island-coffin` | 0047 | 1,839 | 4587: 0, 4579: 0 | 7/7 | 0 | 0 | 2 |
| `lifeless-town-count` | 0013 | 8,863 | 3238: 0, 3243: 0, 3247: 0, 3254: 0 | 15/15 | 0 | 0 | 1 |
| `white-forest-fireball` | 0029 | 20,245 | 3984: 0, 3979: 0, 3972: 0, 3967: 0, 3960: 0, 3938: 11, 3949: 0, 3955: 0 | 1/1 | 18 | 0 | 1 |

Damage accepted, all of it the same as in the committed edited takes (the closing life of
every re-take equals the old recipe's):

* `ancient-tree-coffin`: 16 life in 3478, 2 every 40 frames while Django drags the coffin
  to CD23 (eight ticks from poll 3953). Django cannot attack or dodge while dragging; the
  segment stops if life falls below 194. Old take: 220 to 204, the same.
* `white-forest-fireball`: 11 in the measured return window (3938, the lava crossing), and
  76 more in the unmeasured approach from bank 0029 (3923: 20, 3905: 16, 3938: 11,
  3979: 11, 3984: 18 in the Frost Lens guardian fight), 220 to 133 in all, exactly the
  committed take's. The one staged-only function it carries, `Vorn_UpdateStaggerRecovery`,
  is entered in the guardian fight. Not re-played with a damage-free tactic here (one
  function; noted under hand-off).

Verification (`rebuild.py -j3 --entry-only --only` of the nine): every one `pass, ROM match`
through its closing poll, credited as `play` (hresvelgr-defeat and sabata-defeat and
frost-armor `expectedOutcome, outcome:portcov-v3`; coffin, Nidhoggr, Count and fireball
`expectedOutcome`; the two Pirate takes their named `outcome` checks), controls pass (`a`
and `B1` where the recipe has an `expectedOutcome` or actor outcome; `a` for the two named
checks). 3,869 symbol functions entered, 3,869 with ROM agreement. `tools/pilot/newly_agreed.py`
against the committed ledger: **75 newly agreed in ordinary play, all 75 moved from staged**
(the whole inventory above).

### How the reviewed outcomes were re-measured

`recipe.mjs` needs reviews that the old segments do not mark (their outcomes were added to
the recipes by hand). `tools/pilot/retake/states.mjs` replays a kept movie on the port with the
recorded pads and sensor changes and records, per input poll, scene, story, life, position
and the enemies; `tools/pilot/retake/rerecipe.py` writes the recipe with the old outcome's fields
at a middle poll (the segment's first measured frame, moved forward to a poll whose
surrounding five rows agree) and the closing poll. Measured offset: the projection at poll T
equals that replay's row for T-2 (the coffin closing review failed at 1,880 vs the
projection's 1,872 with the row-for-T value; the Pirate coffin's middle check the same way).
The fireball take ends on the frame that enters 3960, so its recipe appends 40 neutral polled
frames (`tools/pilot/retake/pad.py`), as the committed recipe did, and closes in 3960 with the
player present at (1508, 256, 996).

### The other 37 recipes

The same procedure (segment unchanged, `rawBattery: true, calibrateSensor: true`, kept take,
`rerecipe.py`, same ID) re-took the remaining 37 edited recipes, so none of the 46 replays
from an edited battery any more:

* Hresvelgr: `full-battle`, `north-gust`, `south-rim`, `slam-loop`, `boundary-pass`,
  `skylight`, `first-gust`, `central-root`.
* Sabata: `orb-volleys`, `ice-lanes`, `solar-flare`, `return-to-sun`, `sunlit-lunge`.
* Nidhoggr: `duel`, `deck-defeat`, `deck-second-phase`, `deck-cannons`.
* Ratatosk: `full-battle`, `sun-orb`, `clone-counter`, `orbit-counter`, `first-volley`.
* Armor breaks and rooms: `dark-castle-cloud-armor`, `-dual-armor`,
  `lifeless-town-iron-armor`, `lost-paradise-approach`, `pirate-flame-armor`,
  `pirate-pile-driver-generators`, `sealed-prison-bronze-armor`, `vanargand-first-break`,
  `-left-claw`.
* White Forest: `bomber`, `ice-plate`, `side-door`, `trinity-wall`, `ghoul`, `frost-lens`.

Damage accepted (each equal to the committed edited take's; closing life unchanged):
`sabata-orb-volleys` 20 (closing life 260, the volley the segment walks through);
`white-forest-bomber` 20 in 3923 and `white-forest-frost-lens` 18 in 3984, both on the
approach from bank 0029 that the fireball take shares. No healing was accepted anywhere: the
`lifeless-town-iron-armor` rise from 140 to 160 is Dark Fang's drain on hit, not a heal.
Hand corrections: `white-forest-side-door`'s middle review moved to tick 1332 (scene 4192,
the first stable poll after the door); `white-forest-ghoul` keeps the old closing
`roomActor` hp -32 (the defeated Ghoul is gone from the states replay, rebuild.py still
reads its slot); `white-forest-frost-lens` keeps the old closing `actors` list. `rerecipe.py`
supports both (`roomActor` samples and copied `actors` lists).

Every recipe verified with `rebuild.py --only`: `pass, ROM match` at every poll, credited
`play`, controls pass.

### lane9-rfu-cancel

Step 4 (does `pilot-continuous` enter staged-only functions with agreement that the ledger
still files as staged?): no. In the committed ledger it enters none. The only staged rows
entered by a credited ordinary recipe were five `Wireless*_Destroy` functions in
`lane9-rfu-cancel`, first run on the port at tick 2570, one tick after its closing poll 2569,
so the ledger rightly did not credit them. The recipe now ends with 30 more neutral polls and
closes at 2599 with the same reviewed state; they are now play. No ledger precedence or
regeneration bug was found.

### Result

Final ledger rebuild (`nice`, cached, `--compare` against main): C-progress functions in
ordinary play 7,629 to 7,709, staged on both 1,221 to 1,141, none 2,960 unchanged. **80
functions moved from staged to ordinary (75 from the battery re-takes, 5 from
lane9-rfu-cancel); none lost agreement.** No port-vs-ROM difference was found in any take.

## Hand-off

Done: all 46 edited-battery recipes are re-taken on their raw bank batteries (same IDs, the
edited versions are in git history), `coverage/*` regenerated and committed. No recipe was
kept in its edited form.

Open:

* Mechanism to keep: `calibrateSensor: true` is what a player does at the title screen;
  any future segment that needs sunlight on a bank battery should set it (with
  `rawBattery: true`) instead of editing the battery.
* `white-forest-fireball` / `-frost-lens` / `-bomber` still take 18 to 20 damage per
  approach room from bank 0029, as before. A damage-free approach is a segment change, not a
  battery one.
* `rerecipe.py` exists because the old segments carry no `p.review` marks. Adding reviews to
  those segments would let `recipe.mjs` write the outcomes directly.
* The remaining staged functions (1,141) rest on staged recipes other than these 46.
