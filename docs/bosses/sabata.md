# Sabata (the Dark Boy duel)

Tags: #bosses #sabata #actors

Sabata is fought as a boss in story 113 (scenes 4227 to 4233; the pilot tactics are in
`tools/pilot/tactics/sabata*.mjs`). Code: `src/bosses/sabata/`. Structure: `struct Sabata`
in `include/bosses/sabata/sabata.h` (0xC68 bytes) over the boss base `struct BossActor` in
`include/bosses/boss_actor.h`. Sabata riding (`SabataRider_*`) is a different actor.

## Creation (script to C)

A script `chara 0xEC71 ...` command runs `Sabata_CreateFromScript`. If the boss slot named by
keyword `t` (default 2) already holds an actor it returns that; otherwise it creates a task of
`sizeof(struct Sabata)` on task list 9 with `Sabata_Update` and `Sabata_Destroy`, and calls
`Sabata_InitFromScript`, which fails (-1) unless the slot is 2 and his graphics load.

| Key | Values | Field |
|---|---|---|
| `t` | slot (must be 2) | boss slot |
| `B` | 0 or 1 | `pauseClass`: 1 stops him on any engine pause, otherwise pause bits 0-2 only |
| `i` | 1 = a cutscene instance | `base.locked` |
| `P` | count | `playerCount` |
| `p` | position, facing | body position and direction |
| `s` | health, two thresholds, defense | `base.health`, `stageHealth[0..1]`, `defense` (story 113: 1612, 806, 403, 20) |
| `a` | five values | `projectilePower`, `spinRadius`, `hazardParameter`, `proximityVolumeParameter`, `summonParameter` |
| `e` | two script ids | `stageScripts[0..1]`, run when a stage threshold is crossed |
| `c` | script ids | defeat scripts |
| `A` | values | event arguments |

He starts in the AI's first step (`SABATA_STEP_WAIT`), standing.

## Per frame

`Sabata_Update` runs, unless paused (see `pauseClass`):

1. `Sabata_UpdateFrame`: scene commands (`Sabata_DispatchCommands`), movement, animation, the
   sprite's position with the hit shake and tremble, the hit and quick-turn timers, and the
   bearing and squared distance to each player.
2. `Sabata_RunController`: the current controller mode.
3. `Sabata_StartRequestedMove`: the request hook. It starts a requested move
   (`base.actionAnimation`). Damage is not applied here: each move calls the damage hook
   (`base.actionTryUpdate`, `Sabata_ApplyPendingDamage`) itself, and a move that cares about
   new requests calls the request hook (`base.actionReset`) again.
4. `Sabata_RunMove`: the running move's callback.
5. `Sabata_UpdatePresentation`: colliders, palette (`Sabata_UpdatePalette`), camera shake,
   charge particles, shadow and spin effect.

## Two machines

As with the other bosses on `struct BossActor`, there are two machines:

* **Moves** (`enum SabataMove`, `SabataMove_*`) are animations with motion, such as standing,
  shooting, the dash or the spin. A move is requested with `Sabata_RequestMove`, started by the
  request hook and runs until it sets `base.actionFinished`.
* **The controller** picks moves. It has three modes (`enum SabataControllerMode`), each a
  table of steps:

| Mode | Runner | Steps |
|---|---|---|
| `SABATA_MODE_AI` | `Sabata_RunAiMode` → `Sabata_SelectStep` | 15 `SabataStep_*` (`enum SabataStep`) |
| `SABATA_MODE_REACTION` | `Sabata_RunReactionMode` → `Sabata_RunReactionStep` | `SabataReaction_Bitten`, `_Knockback`, `_KnockbackRelocate`, `_Defeat` |
| `SABATA_MODE_SCRIPT` | `Sabata_RunScriptMode` → `Sabata_RunScriptStep` | `SabataScript_Stage`, `_Turn`, `_Charge`, `_EndCharge` |

A step ends in one of two ways. `Sabata_FinishStep` sets `stepDone`. `Sabata_EndStep` records
an outcome (`enum SabataStepOutcome`: `FINISHED`, `SAW_PLAYER`, `HURT`, `STIMULUS`,
`FRONTAL_CONTACT`). Either way the step is saved in `lastStep`, and the selector picks the next
one on the following frame.

## The fight (AI mode)

The fight is hide-and-seek. Sabata patrols the arena's four routes in short dashes
(`SABATA_MOVE_DASH`, 15 frames at speed 32) and looks around. He reacts to what he notices:

* **Seeing the player.** `Sabata_CanSeePlayer` is true when they share a cell, or when the
  player is within ±0x30 of his facing, no farther than 768, and the line between them is clear.
* **A stimulus.** `Sabata_FindStimulus` returns the player's light or noise at
  `stimulusPosition`.
* **Being touched from the front.** `Sabata_TakeFrontalContact`.

`Sabata_SelectStep` chooses the next step from the stage, `lastStep` and the outcome:

* **Stage 0.** "Attack" below means `SPIN_ATTACK` when the player is within 384
  (`SABATA_CLOSE_RANGE`), otherwise `SHOOT`.
  * A frontal contact leads to `RETREAT` from every searching step, and `RETREAT` ends in an
    attack. He retreats to a clear point away from the contact (`hitDirection + 128`).
  * From `WAIT`, `SEARCH` and `ALERT`, seeing the player leads straight to an attack.
  * From `PATROL`, `INVESTIGATE` and `LOOK_AROUND`, seeing the player leads to `ALERT` first:
    an emote (about 30 frames) that also arms the quick turn (`quickTurnTimer` = 600). `ALERT`
    then attacks.
  * A hurt leads to `ALERT` from `WAIT`, `PATROL` and `LOOK_AROUND`; a hurt during a spin
    leads to `RELOCATE`, and a hurt during `RELOCATE` to an attack.
  * A stimulus leads to `INVESTIGATE`, then `LOOK_AROUND`.
  * Otherwise he goes on with `PATROL` (after `WAIT`, `SEARCH`, `RELOCATE`) or `SEARCH`
    (after `SHOOT` with no outcome, a finished spin, `LOOK_AROUND`).
  * After a spin, `Sabata_CanBeStaggered` sends him to `STAGGER`, then `DAZED`, then
    `RELOCATE`. This is the opening to hit him.
* **Stage 1.** After `WAIT`, `SHOOT`, `PATROL`, `ALERT`, `LOOK_AROUND`, a finished spin or
  `DAZED` he runs `LAY_HAZARDS`: dashes through route points, leaving proximity hazards. A
  hurt during `LAY_HAZARDS` leads to an attack. `FROST` follows the hazards; a hit during
  `FROST` sets `SABATA_ATTACK_HURT_DURING_FROST` and leads to `DAZED` (measured,
  pilot-sabata-defeat).
* **Stage 2.** Stage 0's rules apply again. A random fallback picks `SUMMON` (1 in 8, then 1 in
  2 after a relocate) or `PATROL`. A stagger after a summon removes the summoned actors
  (`SceneSteeringActor_RequestRemovalAll`).

When health falls below `stageHealth[stage]`, the stage's script runs, if it has one, in script
mode (`SabataScript_Stage`). That script later calls `chara 0x4EC9`
(`Sabata_ScriptAdvanceStage`), which moves to the next stage. If the stage has no script, the
selector moves to the next stage directly: stage 1 starts with `LAY_HAZARDS`, stage 2 with
`SUMMON`. Leaving stage 1 clears the hazards (`AnimatedHazardManager_RetractAll`) and the
proximity latch.

## Damage and defeat

Hits are recorded by the collider callbacks (`SabataImpact_OnBodyHit`,
`SabataImpact_OnProximityContact`) into `lastDamage`, `lightHit` and `hitAttributes`.

**Dark Fang.** `Sabata_OnDamage` is his target-registry callback (`base.damageCallback`), which
the player's Dark Fang grab calls (`SceneActors_ApplyDamage`, from `Player_UpdateGrabMotion`):

* kind 0, a bite that leaves him alive: `SABATA_REACTION_BITTEN` and `SABATA_MOVE_BITTEN`;
  the bite drains his life while it lasts (measured: 1612 to 1032 over 164 frames);
* kind 1, a bite that kills: the defeat path;
* kind 2, the player lets go: `SABATA_REACTION_KNOCKBACK` and `SABATA_MOVE_KNOCKBACK`.

Hits taken while `BITTEN` do not count toward the three-hit knockback.

Each move calls the damage hook, `Sabata_ApplyPendingDamage`:

* **Sunlight.** It burns him for `sunLevel * 5` when he stands in light, at most once every 61
  calls (`sunDamageCooldown` = 60, counted down by the same function).
* **Light hits.** These show `lightHitPalette`.
* **Thresholds.** Damage is clamped at the current stage threshold
  (`Sabata_ClampDamageToStage`), so a single hit cannot skip a stage.
* **Knockback.** Three hits within 90 frames (`recentHitCount`, `framesSinceHit`), or crossing
  a threshold, cause a knockback: `SABATA_MOVE_KNOCKBACK` and
  `SABATA_REACTION_KNOCKBACK_RELOCATE`, which dashes him away afterwards.
* **Defeat.** At 0 health, `Sabata_ApplyPendingDamage` sets flag 2 and enters
  `SABATA_MOVE_DEFEAT` directly; on the next controller frame `Sabata_CheckDefeat` starts
  `SABATA_REACTION_DEFEAT`. `SabataMove_Defeat` removes the summoned actors, waits 15 frames
  (and for the player to leave actions 12 and 38), runs the first `c` script, plays the
  collapse, and runs the second `c` script when the sprite reports done.

## Scene commands

`Sabata_DispatchCommands` reads the scene receiver:

| Opcode | Effect |
|---|---|
| 1 | resume the fight (`SABATA_STEP_WAIT`) |
| 5 | turn to facing `(value + 5) * 32` (`SABATA_SCRIPT_TURN`) |
| 27 | start the charge (`SABATA_SCRIPT_CHARGE`: palette pulse and converging particles) |
| 28 | end the charge (`SABATA_SCRIPT_END_CHARGE`) |

## Unknowns

* `SabataMove_HitRecoil` (0817E424) is not in the move table and nothing calls it or stores its
  address: unused (BUGS D49).
* `SabataImpact_OnAttackContact` is empty.
* `unknown175`, `unknown4E1`, `unknown502`, `unknown505`, `unknown50C`, `unknown512`,
  `unknown514` and `unknownC28` are unnamed: no reader, or a reader that does not settle them.
* `Sabata_StartRequestedMove` admits move 17, one past the table (the bound is
  `> SABATA_MOVE_END_CHARGE`).
