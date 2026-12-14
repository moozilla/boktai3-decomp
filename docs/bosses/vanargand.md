# Vanargand (`src/bosses/vanargand/`)

Tags: #bosses #vanargand #actors #scene-actors

How the Vanargand fight works, read from the matched C and checked in the emulator (bank 0070,
scene 6165; "Measured" below). Every claim names the function it comes from. The script side
(how scene 6165 reaches the boss, and what each keyword does) is in
[gcl/examples/vanargand](../../gcl/examples/vanargand.md); this page starts where the script hands
over to C. The shared boss machinery (the first 0x174 bytes of every boss, its controller and
its moves) is `struct BossActor` in `include/bosses/boss_actor.h`; read its comment first.

## Objects and creation

| Object | Made by | What it is |
| --- | --- | --- |
| Body, `struct VanargandPairAttack` (0xF48 bytes, `include/bosses/vanargand/vanargand_pair_attack.h`) | `Vanargand_Create` (registry key 7C56) | A task, `Task_Create(9, 0xF48)`, kept in `gSceneComposite` so only one exists, and boss slot 5 (keyword `t`). It opens with `struct BossActor base` (0x000-0x174: scene body, health, controller, move); its own members start at 0x174 (`backdrop`, `head`, `arc`, `part`, colliders, palettes, script parameters). |
| Arms, `struct VanargandAttackPair` (`paired_scene_actor.h`) | `Vanargand_CreatePartController` from `Vanargand_Init` | A second task holding two `struct PairedSceneHalf` (the two arms, "halves" in the code). Each has its own health, state machine and colliders (`PairedSceneActor_*`, `VanargandCombat_*`, `vanargand_parts.c`). |
| Breakable part, `struct VanargandDamagePart` (`part`) | `Vanargand_InitPart`, only when script keyword `m` (`variant`) is nonzero (the default is 1) | Takes hits of its own (`Vanargand_ApplyPartDamage`); breaking it starts the hit leap. |
| Projectiles | `VanargandProjectilePool_Create(projectileAttack, 10)`; `vanargand_projectiles.c`, `SpriteTrail_*` | The volley's shots; their attack is the fifth `a` value. |
| Head, `struct DepartureActor` (0x630 bytes, `scene_departure_display.h`) | `VanargandHead_Create` (registry key 5856) | A separate actor used in the chase scenes, not in the arena fight. It is also a boss (`VanargandHead_InitFromScript` registers slot 7) and opens with the same `struct BossActor base`. `VanargandHead_*`, `ActorDisplay_*`. |

`Vanargand_Create` returns `gSceneComposite` or the actor already in slot `t` if there is one;
otherwise it makes the task and calls `Vanargand_Init`, which reads the script keywords
([gcl/names/option.csv](../../gcl/names/option.csv), key 7C56):

| Key | Values | Member |
| --- | --- | --- |
| `a` | six values | `bodyAttack`, `strikeAttack`, `pincerAttack`, `drainDamage`, `projectileAttack`, `contactForce` (defaults 1, 2, 4, 8, 16, 32) |
| `L` | three values | body health, then the two arms' health limits (`PairedSceneActor_SetResetValues`) |
| `s` | second value | extra health (`SceneActors_SetHealthLimits`) |
| `S` | three values | `partThresholds`: damage that breaks the part, by `healthLevel` (default 200 each) |
| `V` | three values | `phaseThresholds`: accumulated damage that ends each stage (default 200 each) |
| `W` | second and third values | the part's `targetDefense`, the arms' effect parameter |
| `p` | position | body position (default 640, 768, 640) |
| `m` | 0 or 1 | `variant`: 0 has no part, and the grab and the stagger's dash become a side strike or a reposition |
| `E` | number | `experienceReward`, given at defeat |
| `D` | 0-3 | the start (below) |
| `e` | three script ids | `phaseScripts`, one per stage |
| `c` | two script ids | the first and second event scripts (defeat) |

In the bank 0070 fight: health 8004, attacks 24, 76, 203, 44, 62, 32, part thresholds 598, 398,
199, phase thresholds 2024, 2116, 2392.

`Vanargand_Init` then loads the palettes, sets up the backdrop (`SceneBackdrop_Initialize`), the
head sprite (`Vanargand_InitAnimatedAttachment`), the arc of sprites (`Vanargand_InitSpriteGroup`)
and the colliders (`PositionedEffect_Init*Collider`), installs the two hooks
(`BossActor_SetDamageHook(Vanargand_ApplyPendingDamage)`,
`BossActor_SetRequestHook(Vanargand_StartRequestedMove)`) and starts from keyword `D`:

| `D` | Controller | Move | Arms |
| --- | --- | --- | --- |
| 0 | fight, idle | idle | shown |
| 1 | scripted, pose A | pose A, lowered | hidden |
| 2 | scripted, idle | idle, raised | shown |
| 3 | scripted, pose C | pose C, lowered, palette bank 0x82 | hidden |

## Each frame

`Vanargand_Update` (skipped while the engine is paused) runs, in order:

1. `Vanargand_UpdateAnimationAndTargets`: the arms' scene commands, the part, the body and head
   animation, the backdrop and sprite arc; distance and bearing to the player
   (`base.playerDistances`, `base.playerBearings`); `proximityTimer` counts the frames the player
   stays within 512 units.
2. `Vanargand_RunAction`: the controller (below).
3. `Vanargand_StartRequestedMove`: if the controller asked for a move (`base.actionAnimation`,
   1-32), install its handler from `sVanargandMoveHandlers` (`Vanargand_EnterMove`).
4. `Vanargand_RunMove`: clears `base.actionFinished`, then (unless the player slot is paused)
   calls the shared `SceneActors_RunStateCallback` (`src/scene/actor/scene_actors.c`), which
   clears `base.actionFlags` and runs the move's handler (`base.actionCallback`).
5. `Vanargand_UpdatePresentation`: backdrop, charge sprite, fades and screen shake.

`base.actionFlags` (enum `VanargandFlags`) is a per-frame request word: a move sets the bits it
wants every frame; presentation and the next frame's controller act on them.

## Two machines

As in every boss (`struct BossActor`):

* **The controller** (`base.actionMode`, `base.actionPhase`, `base.actionTimer`;
  `Vanargand_StartAction`, `Vanargand_EnterActionPhase`) decides what to do next.
  `Vanargand_RunAction` calls one of `VanargandAction_RunFight`, `RunReaction`, `RunScripted`
  (table `sVanargandActionModes`, enum `VanargandActionMode`), which call the step from
  `sVanargandFightPhases`, `sVanargandReactionPhases` or `sVanargandScriptPhases`. A step
  requests a move on its first frame (`Vanargand_ConsumeActionEntry`, `Vanargand_RequestMove`),
  waits for `base.actionFinished`, then picks the next step.
* **The move** (`base.actionState`, enum `VanargandMove`) plays one action. Its handler runs
  every frame with its own step `base.reactionPhase` and step timer `base.reactionTimer`, and
  sets `base.actionFinished` when done. Most handlers first call the damage hook
  (`base.actionTryUpdate`, `Vanargand_ApplyPendingDamage`) and stop for the frame if it
  returns nonzero (a hit reaction took over).

The arms run a machine of their own per half (`state`, `requestedState`, `actionCounters`;
`vanargand_parts.c`); the body drives them with `PairedSceneActor_ApplyToSelectedHalves(pair,
mask, state)`.

### The fight (mode 0)

Every frame in fight mode, `VanargandAction_RunFight` first calls
`VanargandAction_CheckInterrupts`, which tests, in order:

1. `VANARGAND_FLAG_DEFEATED` -> reaction 6 (defeat);
2. `VANARGAND_FLAG_PART_LEAP` -> reaction 3 (hit leap);
3. `VANARGAND_FLAG_STAGGER` -> reaction 1 if no arm is alive, else reaction 0;
4. an arm asks for the beam (`VanargandPair_AnyHalfRequestsBeam`) -> fight step 2;
5. no arm alive, not `lowered`, and the step is not descend, rise or regrow -> fight step 11.

Otherwise it runs the fight step (enum `VanargandFightPhase`):

| Step | Handler | Move |
| --- | --- | --- |
| 0 | `VanargandAction_IdleWait` | 1 idle; after 128 frames picks the first attack |
| 1 | `VanargandAction_RegrowHalves` | 2 `Vanargand_RegrowHalf`: the arms come back, one at a time |
| 2 | `VanargandAction_ChargeBeam` | 3 `Vanargand_UpdateChargeBeam` (450 frames, `VANARGAND_FLAG_SHOW_CHARGE`) |
| 3 | `VanargandAction_Volley` | 4 `Vanargand_UpdateVolley`: sweeping projectiles |
| 4 | `VanargandAction_SideStrike` | 5 `Vanargand_UpdateSideStrike` |
| 5 | `VanargandAction_AlternateSlam` | 6 `Vanargand_UpdateAlternateSlam` |
| 6 | `VanargandAction_Combo` | 16 rise (when lowered), 7 `Vanargand_UpdateDoubleImpact`, 8 `Vanargand_UpdateStrikeFlurry`, rise, and again |
| 7 | `VanargandAction_Pincer` | 10 `Vanargand_UpdatePincer` |
| 8 | `VanargandAction_RepeatedPincer` | 11 `Vanargand_UpdateRepeatedPincer` |
| 9 | `VanargandAction_Shockwave` | 12 `Vanargand_UpdateShockwave` |
| 10 | `VanargandAction_Grab` | 9 `Vanargand_UpdateGrabAndCarry` (side strike when `variant` is 0); a catch goes to step 16 |
| 11 | `VanargandAction_Descend` | 13 `Vanargand_UpdateDescend`: to the arena center (1024, 256, 1024) at ground height; sets `lowered` |
| 12 | `VanargandAction_ReturnThenVolley` | 14 `Vanargand_UpdateReturnMid` (to 768, 512, 768), then a volley |
| 13 | `VanargandAction_Reposition` | descend or rise to move elsewhere (13, 16) |
| 14 | `VanargandAction_Rise` | 16 `Vanargand_UpdateRise`: up to (640, 768, 640); clears `lowered` |
| 15 | `VanargandAction_LongHold` | 15 `Vanargand_UpdateLongHold`: 300 frames still, animation paused, no damage taken |
| 16 | `VanargandAction_Drain` | 17 `Vanargand_UpdateDrain` (see "Damage") |
| 17 | `VanargandAction_Release` | 18 `Vanargand_UpdateReleasePlayer` |
| 18 | `VanargandAction_Dash` | 19 `Vanargand_UpdateDash`: a run along the ground (side strike when `variant` is 0) |

### Choosing an attack

When a fight step ends (idle wait, grab, descend and most others), it calls
`VanargandAttack_UpdateRow` and then `VanargandAttack_Start`:

* **The row.** `healthLevel` is `3 - healthRatio / 43` (`base.healthRatio` is health out of
  128): 1 above two thirds, 2 above one third, 3 below. `VanargandAttack_UpdateRow` overrides
  the row: a change of `healthLevel` jumps to row 9 (the beam), `proximityTimer` of 128 frames
  jumps to row 10 (grab, then volley), and a lowered body with no arms goes to row 11 (long
  hold). Otherwise `VanargandAttack_PickFromRow` takes the next nonzero entry of
  `sVanargandAttackRows[attackRow]` (13 rows of three `enum VanargandAttack`, commented in
  `VanargandAttack_UpdateRow.c`); when a row is used up, `VanargandAttack_AdvanceRow` asks
  `VanargandAttack_NextRowHigh` (level 1) or `NextRowLow` (levels 2, 3), which choose from the
  number of arms alive (`ScenePair_CountPositiveCounters`) and `healthRatio`.
* **The step.** `VanargandAttack_Start` turns the attack (`attackChoice`) into a fight step: a
  strike is a side strike, an alternate slam (both arms, level 2) or the combo (both arms, level
  3); a volley returns to mid height first when raised; a pincer repeats at level 2 and 3; a
  grab becomes the dash when no arm is left.

To change the attack order, edit `sVanargandAttackRows` and the row rules in
`VanargandAttack_NextRowHigh`/`Low`.

### Reactions (mode 1)

| Step | Handler | Move | Cause |
| --- | --- | --- | --- |
| 0 | `VanargandAction_Stagger` | 20 hit leap, then after 120 frames the dash (`variant` 0: reposition) | `VANARGAND_FLAG_STAGGER` seen with an arm alive (`Vanargand_ApplyPendingDamage` never sets it then) |
| 1 | `VanargandAction_StaggerExposed` | 22 `Vanargand_UpdateStaggerLeap`, then the stage event (if `phaseScripts[stage]` is set and the part never broke) or reaction 2 | the accumulated damage reached `phaseThresholds[stage]` with no arm alive |
| 2 | `VanargandAction_Recover` | 23 `Vanargand_UpdateRecover`, then fight step 1 (regrow) | after a stagger |
| 3 | `VanargandAction_PartLeap` | 20 `Vanargand_UpdateHitLeap`, then fight step 11 (descend) | the part broke (`VANARGAND_FLAG_PART_LEAP`) |
| 4 | `VanargandAction_Bitten` | 24 `Vanargand_UpdateBitten`: held still, invulnerable to other hits | a Dark Fang bite (`Vanargand_OnDamage` kind 0) |
| 5 | `VanargandAction_Knockback` | 25 `Vanargand_UpdateKnockback`: thrown back, then fight step 13 | Dark Fang lets go (`Vanargand_OnDamage` kind 2) |
| 6 | `VanargandAction_Defeat` | 21 `Vanargand_UpdateDefeat` | health 0 |

`Vanargand_OnDamage` is the body's `base.damageCallback`. The shared `SceneActors_ApplyDamage`
calls it when the player's Dark Fang acts on the body (`Player_UpdateGrabMotion`,
`PlayerGrab_Hit`): kind 0 is a bite that leaves the body alive (health is already reduced; the
number is shown), kind 1 a bite that kills (health 0, reaction 6; it installs move 20 at once and the defeat
step then asks for move 21), kind 2 the release. Ordinary
hits do not come through it; they go through the colliders and the damage hook (below).

### Scripted (mode 2)

Driven by scene commands through the message receiver (`base.messages`). Steps 0-10
(enum `VanargandScriptPhase`): `VanargandScript_Idle`, `PoseA`, `PoseB`, `Regrow`, `Rise`,
`Descend`, `Roar`, `Beam`, `RunStageEvent` (runs `phaseScripts[stage]` and advances `stage`),
`PoseC`, `PartReveal`. A step acknowledges its command (`Trigger_ConsumePending`) when its move
finishes. The poses hold moves 26-29 (`Vanargand_HoldScriptPoseA/B/C`,
`Vanargand_HoldScriptRoar`); move 30 (`Vanargand_WaitForPlayerFree`) waits until the player is
no longer held; move 31 (`Vanargand_UpdatePartReveal`) shows the part.

## Damage and defeat

* **Body.** The damage hook `Vanargand_ApplyPendingDamage` runs at the top of most moves. It
  subtracts what the contact collider collected (unless `VANARGAND_FLAG_INVULNERABLE`), shows
  the number, flashes the palette and adds the damage to `accumulatedDamage`. At 0 health it
  sets `VANARGAND_FLAG_DEFEATED`. When `accumulatedDamage` reaches `phaseThresholds[min(stage,
  2)]` and no arm is alive, it sets `VANARGAND_FLAG_STAGGER`; with an arm alive the total is
  held one below the threshold, so the arms must be broken first.
* **Arms.** Each half has its own health (`PairedSceneActor_ApplyHalfDamage`, the `L` limits);
  a dead half drops out of `ScenePair_CountPositiveCounters`, which steers the attack choice and
  the descend interrupt. `VanargandAction_RegrowHalves` brings them back.
* **Part.** `Vanargand_ApplyPartDamage` doubles each hit and adds it to the part's total; at
  `partThresholds[min(level, 2)]` the part breaks (`breaks + 1`). The doubled damage also comes
  off the body's health (`Vanargand_ApplyPendingDamage`), and a break enters move 20 at once
  and sets `VANARGAND_FLAG_PART_LEAP`: the body leaps back to (640, 768, 640), invulnerable,
  with afterimages (`Vanargand_UpdateHitLeap`), then descends. In the measured fight every big
  loss of body health came from a part break (688 each).
* **Grab and drain.** `Vanargand_UpdateGrabAndCarry` sends one arm toward the player
  (`PairedSceneActor_ApplyToActiveHalf(pair, 13)`). The arm sets half action flag 0x10 when the
  player is within reach (`VanargandCombat_UpdatePlayerApproach`,
  `VanargandPair_FindGrabbingHalf`); the body then carries the player up and sets
  `VANARGAND_FLAG_PLAYER_CAUGHT`, and `VanargandAction_Grab` goes to the drain. In
  `Vanargand_UpdateDrain`, once per finished animation loop (at most five), the player takes
  `drainDamage` (`Player_BeginPositionRequest`, which applies the player's own damage rules and
  returns what was taken: 44 requested became 56 in the measured fight; not traced further) and
  the body gains that amount (`SceneActors_SetHealth(health + amount)`, capped at its maximum). A missed grab goes on to the next attack.
* **Defeat.** `VanargandAction_Defeat` asks for move 21 and gives `experienceReward`
  (`Player_AddExperience`). `Vanargand_UpdateDefeat` runs the first event script with the part's
  break count as its argument, rises along a motion track while the arms play their last cues,
  then plays animation 0xF for 256 frames, unlocks bestiary entries 0x42, 0x43 and 0x52, runs the
  second event script and finishes.
* **Stages.** `stage` (0-3) counts the phase scripts run so far
  (`VanargandScript_RunStageEvent`); it picks the phase threshold and the arena colors
  (`Vanargand_SetStageColors`, `Vanargand_UpdatePaletteTransition`).

## Where to change things

| To change | Look at |
| --- | --- |
| attack damage, drain, projectiles | script keyword `a` (`bodyAttack` ... `contactForce`), read in `Vanargand_Init` |
| attack order | `sVanargandAttackRows`, `VanargandAttack_NextRowHigh`/`Low`, `VanargandAttack_Start` |
| dash wind-up and speed | `Vanargand_UpdateDash`: step 0 waits for 11 animation loops (`base.animationCompletions > 10`); step 1 starts the run with `MotionTrack_Initialize(..., 0, 3)`, track mode 3 (`ORBIT_MOTION_EIGHTH` in `MotionTrack_Update`: an eighth of the remaining distance per frame), aimed at the player within 1024 units of (640, 640) |
| how long the boss waits | `VanargandAction_IdleWait` (128 frames), `Vanargand_UpdateLongHold` |
| stage and part toughness | script keywords `V` and `S` |

## Presentation

`Vanargand_UpdatePresentation` moves the backdrop (`backdrop`, a scrolling background layer
that bobs with `bobFrequency` and `bobShift` unless `VANARGAND_FLAG_BOB_STOPPED`), shows the
charge sprite (`head.chargeSprite`, `VANARGAND_FLAG_SHOW_CHARGE`), fades the backdrop in and out
(`Vanargand_StartBackdropFade`, `FadeInBackdrop`, `FadeOutBackdrop`) and shakes the screen.

## Measured

Bank 0070, recipes `pilot-vanargand-defeat` (the whole fight, 20,543 polls) and
`bank0070-vanargand-drain` turned into harness scripts, with the body and both arms dumped
every tick (`tickdump`):

* Every fight step requested the move the table above names; attack choices, rows and steps
  agreed with `VanargandAttack_Start` (strike -> side strike at level 1, alternate slam at 2,
  combo at 3; pincer repeated at 2 and 3; grab -> dash with no arms; volley -> return to mid
  height first when raised).
* Descend: y 768 -> 256 and to (1024, 1024), `lowered` 0 -> 1; rise: to (640, 768, 640),
  `lowered` 1 -> 0; dash: about 600 units in 110 frames; knockback: about 340 units.
* Part breaks: `breaks` +1 and body health -688 each time, then the hit leap and a descend.
* Dark Fang: a bite held the body 164 frames (move 24), the release threw it (move 25).
* Drain: five pulses of 56; player life 336 -> 56, body health 6431 -> 6711. Half flag 0x10 and
  `VANARGAND_FLAG_PLAYER_CAUGHT` were set only in the grab that caught the player.
* Not seen in these runs: a stagger (the accumulated damage stayed below 2024), the shockwave,
  the stage events.

## Unknowns

* Moves not checked in the emulator: shockwave, stagger leap, recover, the scripted poses.
* `VanargandFlags` bits 0x20 and 0x80 (set in `vanargand_parts.c`; 0x80 is read by the arms).
* `contactForce` (the sixth `a` value), `unknown592`, `unknown5BE`, the head sprite's
  `unknown134`, the charge sprite's `unknown78` and `unknown88`.
* Private views still in the slice: `PendingCommand` (`VanargandHead_DispatchPendingCommands`),
  `VanargandCameraActor`/`ColliderActor` (`Vanargand_UpdateCameraOffset`,
  `Camera_UpdatePlayerBlendOffset`), `VanargandHeadPlayer`/`VanargandHeadScroll`
  (`VanargandHead_Update`), `HalfOrder`/`VanargandHalfChoices` (`vanargand_actions.c`).
