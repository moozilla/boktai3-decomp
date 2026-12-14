# Vanargand (`src/bosses/vanargand/`)

Tags: #bosses #vanargand #actors #scene-actors

How the Vanargand fight works, read from the matched C. Every claim names the function it
comes from. The script side (how scene 6165 reaches the boss, and what each keyword does) is
in [gcl/examples/vanargand](../../gcl/examples/vanargand.md); this page starts where the
script hands over to C.

## Objects and creation

| Object | Made by | What it is |
| --- | --- | --- |
| Body, `struct VanargandPairAttack` (0xF48 bytes) | `Vanargand_Create` (registry key 7C56) | A task, `Task_Create(9, 0xF48)`, kept in `gSceneComposite` so only one exists, and scene actor slot 5 (keyword `t`). Owns the state machines, health, colliders, backdrop and sprites. |
| Halves, `struct VanargandAttackPair` | `Vanargand_CreatePartController` from `Vanargand_Init` | A second task holding two `PairedSceneHalf` records (the two arms). Each has its own health, state and colliders (`PairedSceneActor_*`). |
| Breakable part, `struct VanargandDamagePart` (`part`) | `Vanargand_InitPart` when the script variant `m` is set | Takes hits of its own (`Vanargand_ApplyPartDamage`); breaking it starts the leap reaction. |
| Projectiles | `vanargand_projectiles.c`, `SpriteTrail_*` | A pool of eight slots; the fifth `a` script parameter is their attack. |
| Head, `struct DepartureActor` (0x630 bytes) | `VanargandHead_Create` (registry key 5856) | A separate chase actor (scene actor slot 7), used outside the arena fight. `VanargandHead_*`, `ActorDisplay_*`. |

`Vanargand_Create` returns `gSceneComposite` or the actor in slot `t` if one exists, otherwise it makes the
task and calls `Vanargand_Init`. `Vanargand_Init` reads the script keywords
([gcl/names/option.csv](../../gcl/names/option.csv), key 7C56): `L` health limits (body, then
the halves, swapped by `PairedSceneActor_SetResetValues`), `a` attack values (`bodyAttack`,
`strikeAttack`, `pincerAttack` and more), `S` part thresholds, `V` phase thresholds, `e` phase
scripts, `c` defeat scripts, `E` experience reward. It loads the palettes, sets up the backdrop
(`SceneBackdrop_Initialize`), the head animation (`Vanargand_InitAnimatedAttachment`), the
arc sprites (`Vanargand_InitSpriteGroup`), the colliders (`PositionedEffect_Init*Collider`),
and then picks the start from keyword `D`:

| `D` | Action | State | Halves |
| --- | --- | --- | --- |
| 0 | fight, idle | idle | shown |
| 1 | scripted, pose A | pose A, lowered | hidden |
| 2 | scripted, idle | idle, raised | shown |
| 3 | scripted, pose C | pose C, lowered, palette bank 0x82 | hidden |

## Each frame

`Vanargand_Update` (skipped while the engine is paused) runs, in order:
`Vanargand_UpdateAnimationAndTargets`, `Vanargand_RunAction` (the action layer),
`Vanargand_EnterRequestedState` and `Vanargand_RunState` (the state layer), then
`Vanargand_UpdatePresentation`. `Vanargand_ApplyPendingDamage` is installed by `Vanargand_Init`
as the scene actor's damage callback and runs from the framework.
`flags` (enum `VanargandFlags`) is a per-frame request word: the state sets the bits it wants,
and presentation acts on them.

## Two state machines

The body runs two layers, like the other scene-actor bosses.

* **Action layer** (`actionMode`, `actionPhase`; `Vanargand_StartAction`,
  `Vanargand_EnterActionPhase`): decides what to do next. `Vanargand_RunAction` calls one of
  `VanargandAction_RunFight`, `RunReaction`, `RunScripted` (table `sVanargandActionModes`),
  which call the phase handler from `sVanargandFightPhases`, `sVanargandReactionPhases` or
  `sVanargandScriptPhases`.
* **State layer** (`state`, `phase`, `timer`; `Vanargand_RequestState`,
  `Vanargand_EnterState`): plays one move. A phase handler requests a state;
  `Vanargand_EnterRequestedState` installs its handler from `sVanargandStateHandlers`, and
  `Vanargand_RunState` runs it until it sets `finished`.

### Fight phases (mode 0)

Before every fight phase `VanargandAction_CheckInterrupts` checks, in this order: defeated
(reaction 6), part leap (reaction 3), stagger (reaction 1 with no halves left, else 0), a half
asking for the beam (`VanargandPair_AnyHalfRequestsBeam`, fight 2), and no halves left while
raised (fight 11, descend).

| Phase | Handler | Does |
| --- | --- | --- |
| 0 | `VanargandAction_IdleWait` | waits, then picks the next attack (below) |
| 1 | `VanargandAction_RegrowHalves` | state 2 (`Vanargand_RegrowHalf`): the arms come back |
| 2 | `VanargandAction_ChargeBeam` | state 3 (`Vanargand_UpdateChargeSequence`) |
| 3 | `VanargandAction_Volley` | state 4 (`Vanargand_UpdateSweepingProjectileAttack`) |
| 4 | `VanargandAction_SideStrike` | state 5 (`Vanargand_UpdateSideStrike`) |
| 5 | `VanargandAction_AlternateSlam` | state 6 (`Vanargand_UpdateAlternatingPairAttack`) |
| 6 | `VanargandAction_Combo` | states 7 and 8 (`Vanargand_UpdateDoubleImpact`, `UpdateStrikeFlurry`), then rise |
| 7 | `VanargandAction_Pincer` | state 10 (`Vanargand_UpdatePincer`) |
| 8 | `VanargandAction_RepeatedPincer` | state 11 (`Vanargand_UpdateRepeatedPincer`) |
| 9 | `VanargandAction_Shockwave` | state 12 (`Vanargand_UpdateShockwave`) |
| 10 | `VanargandAction_Grab` | state 9 (`Vanargand_UpdateGrabAndCarry`); on a catch fight phase 16 (drain), else a side strike |
| 11 | `VanargandAction_Descend` | state 13 (`Vanargand_UpdateDescendTrack`); sets `lowered` |
| 12 | `VanargandAction_ReturnThenVolley` | state 14 (`Vanargand_UpdateMotionReturn`), then volley |
| 13 | `VanargandAction_Reposition` | descends and rises again elsewhere (states 13 and 16) |
| 14 | `VanargandAction_Rise` | state 16 (`Vanargand_UpdateRise`); clears `lowered` |
| 15 | `VanargandAction_LongHold` | state 15 (`Vanargand_UpdateLongHold`) |
| 16 | `VanargandAction_Drain` | state 17 (`Vanargand_UpdatePlayerDrain`): the held player loses life |
| 17 | `VanargandAction_Release` | state 18 (`Vanargand_UpdateCaptureRelease`) |
| 18 | `VanargandAction_Dash` | state 19 (`Vanargand_UpdateTargetDash`) |

### Choosing an attack

`VanargandAttack_UpdateRow` runs when a fight phase ends. The health level is
`3 - healthRatio / 43` (`healthRatio` is health scaled to 0-128). The attacks come from
`sVanargandAttackRows`, 13 rows of three, taken left to right by
`VanargandAttack_PickFromRow` (a 0 is skipped). When a row is used up,
`VanargandAttack_NextRowHigh` or `NextRowLow` pick the next row from health and the number of
arms alive (`ScenePair_CountPositiveCounters`). Overrides: a change of health level jumps to
row 9 (the beam), the player staying close for 128 frames (`proximityTimer`) jumps to row 10
(grab, then volley), and a lowered body with no arms after a descend goes to row 11.
`VanargandAttack_Start` turns the choice (`enum VanargandAttack`) into a phase: a strike is a
side strike, an alternate slam (both arms, level 2) or the combo (both arms, level 3); a volley
returns to the middle first if the body is raised; a pincer repeats above level 1; a grab
becomes a dash when no arm is left.

### Reactions (mode 1)

| Phase | Handler | State | Cause |
| --- | --- | --- | --- |
| 0 | `VanargandAction_Stagger` | 22 `Vanargand_UpdateStaggerLeap` | accumulated damage passed the stage threshold, arms alive |
| 1 | `VanargandAction_StaggerExposed` | 22, then the phase script | the same with no arms; runs `phaseScripts[stage]` |
| 2 | `VanargandAction_Recover` | 23 `Vanargand_UpdateRecover` | after a stagger |
| 3 | `VanargandAction_PartLeap` | 20 `Vanargand_UpdateHitLeap` | the part broke (`VANARGAND_FLAG_PART_LEAP`) |
| 4 | `VanargandAction_Flinch` | 24 `Vanargand_UpdateFlinch` | `Vanargand_OnDamage` kind 0 |
| 5 | `VanargandAction_Knockback` | 25 `Vanargand_UpdateKnockback` | `Vanargand_OnDamage` kind 2 |
| 6 | `VanargandAction_Defeat` | 21 `Vanargand_RunDefeatSequence` | health 0; awards `experienceReward` |

### Scripted (mode 2)

Driven by event scripts through the scene message receiver (`receiver`). Phases 0-10:
`VanargandScript_Idle`, `PoseA`, `PoseB`, `Regrow`, `Rise`, `Descend`, `Roar`, `Beam`,
`RunStageEvent` (runs the phase script and advances `stage`), `PoseC`, `PartReveal`. The poses
hold states 26-29 (`Vanargand_HoldScriptPoseA/B/C`, `Vanargand_HoldScriptRoar`); state 30
(`Vanargand_WaitForPlayerFree`) waits until the player is no longer held; state 31
(`Vanargand_UpdatePartReveal`) shows the part.

## Damage and defeat

* **Body.** `Vanargand_ApplyPendingDamage` subtracts the damage collected by the contact
  collider, shows the number, flashes the palette for 15 frames and adds the damage to
  `accumulatedDamage`. At 0 health it sets `VANARGAND_FLAG_DEFEATED`. When the accumulated
  damage reaches `phaseThresholds[stage]` and no arm is alive, it sets
  `VANARGAND_FLAG_STAGGER`; with arms alive the total is held just under the threshold, so the
  arms must be broken first.
* **Arms.** Each half has its own health (`PairedSceneActor_ApplyHalfDamage`); a dead half
  drops out of `ScenePair_CountPositiveCounters`, which steers attack choice and the descend
  interrupt. `VanargandAction_RegrowHalves` brings them back.
* **Part.** `Vanargand_ApplyPartDamage` doubles the hit, adds it to the part's total and,
  at `partThresholds[min(level, 2)]`, breaks the part (flag 4, `breaks + 1`). Part damage also
  comes off the body's health; a broken part starts the hit leap (state 20).
* **Defeat.** `Vanargand_RunDefeatSequence` runs the first defeat script with the part's break
  count as argument, lowers the body along a motion track, and in its last phase unlocks three
  bestiary entries (0x42, 0x43, 0x52) and runs the second defeat script.
* **Stages.** `stage` (0-3) counts the phase scripts run so far; it picks the phase threshold
  and the arena colors (`Vanargand_SetStageColors`, `Vanargand_UpdatePaletteTransition`).

## Presentation

`Vanargand_UpdatePresentation` moves the backdrop (`backdrop`, a scrolling background layer
that bobs with `bobFrequency` and `bobShift` unless `VANARGAND_FLAG_BOB_STOPPED`), shows the
charge sprite (`chargeSprite`, `VANARGAND_FLAG_SHOW_CHARGE`), fades the backdrop in and out
(`Vanargand_StartBackdropFade`, `FadeInBackdrop`, `FadeOutBackdrop`) and shakes the screen.
`Vanargand_UpdateAnimationAndTargets` steps the head animation and measures distance and
bearing to the player (`targetDistances`, `targetBearings`).

## Unknowns

* `unused18` (0x18-0x47): a store watch over the prologue fight saw only the task clear.
* `unknownBC`, `unknownCD`, `unknownE2`, `unknown115`, `unknown157`, `unknown164`, `unknown2C0`:
  no reader understood yet.
* Flag bits 0x20 and 0x80 (set in `vanargand_parts.c`, 0x80 read by the halves).
* `modeCallback`, and most of the part's internals beyond damage and breaks.
* Half action flag 0x10, read as "grabbing" (`VanargandPair_FindGrabbingHalf`, low confidence).
