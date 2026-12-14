# Nidhoggr (the dragon and the duel)

Tags: #bosses #nidhoggr #actors

The code in `src/bosses/nidhoggr/` covers two actors.

## The two actors

* **The dragon, `struct Nidhoggr`** (`include/bosses/nidhoggr/nidhoggr_animation.h`, 0x72FC
  bytes).
  * It is a task with its own scene receiver, not a `struct BossActor`. Its body is 26 animated
    segments (`rows`), each with an attack and a body collider, and nine breakable parts (`hp[9]`,
    `partSequence[9]`).
  * Created by `chara 0xB06E` (`Nidhoggr_Create`), or by `chara 0x24E1` for the cutscene copy
    (`Nidhoggr_CreateCutscene`). Both are on task list 8.
  * The pilot meets him in story 143 to 145 (scenes 4859 to 4915).
* **The duel actor, `struct NidhoggrDuel`** (`include/bosses/nidhoggr/nidhoggr_duel.h`, 0x924
  bytes).
  * It is a `struct BossActor` in boss slot 3, created by `chara 0x917F`
    (`NidhoggrDuel_CreateFromScript`).
  * It used to be called `GridAttackActor`, after its grid attack.
  * Its helpers are the orbiting orbs (`NidhoggrDuelOrb_*`, `duel_orbs.c`), the minion swarm
    (`NidhoggrDuelMinionPool_*`, `duel_minions.c`) and the burst (`NidhoggrDuelBurst_*`,
    `duel_bursts.c`).
  * Its defeat unlocks bestiary entry 80.

## The dragon

`Nidhoggr_ReadOptions` reads the script keywords:

| Key | Default | Field |
|---|---|---|
| `l` | 4000 | `life` and `maxLife` |
| `g` | 100 | `maxHp`, the hp of each part |
| `Y` | 1000 | `optionY`, which scales the two body groups' hp (`groupHp`) |
| `A` | 40 | `attackPower`, the suspended object's collider power |
| `D`, `E`, `S` | 20, 100, 0 | `optionD`, `optionE`, `optionS` (not settled) |
| `e` | 0 | `script`, called when a cutscene departs |
| `c` or `f` | | the camera target (`targetSource*`, `targetMode`) |

`mode` (`enum NidhoggrBehavior`) selects a behavior from the 19-entry
`gNidhoggrBehaviorCallbacks`, and `state` is the step within it. Only `Nidhoggr_SetBehavior`
writes `mode` (and clears `state`). `Nidhoggr_UpdateState` runs the behavior, then
`Nidhoggr_UpdatePartSequences`.

| # | `NIDHOGGR_BEHAVIOR_` | Function | Notes |
|---|---|---|---|
| 0 | `WAITING` | `Nidhoggr_InitWaitingPose` | until a scene message starts him (`Nidhoggr_CheckActivationTriggers` sets 1) |
| 1 | `ENTRANCE` | `Nidhoggr_UpdateEntrance` | |
| 2 | `FIRST_PARTS` | `Nidhoggr_UpdateFirstPartPhase` | five parts (hp slots 0-3 and 8) |
| 3 | `SECOND_PHASE_TRANSITION` | `Nidhoggr_UpdateSecondPhaseTransition` | |
| 4 | `SECOND_PARTS` | `Nidhoggr_UpdateSecondPartPhase` | all nine parts, refilled |
| 5 | `SLOW_RETURN` | `Nidhoggr_UpdateSlowReturn` | |
| 6 | `TIMED_ATTACK` | `Nidhoggr_UpdateTimedAttackSequence` | the two body groups (`groupHp`) |
| 7 | `RETREAT` | `Nidhoggr_UpdateRetreat` | never selected (BUGS D45) |
| 8, 9 | `EFFECT_ATTACK_8`, `_9` | `Nidhoggr_UpdateEffectAttack` | never selected |
| 10 | `EFFECT_ATTACK` | `Nidhoggr_UpdateEffectAttack` | from `TIMED_ATTACK`; ends in `FAST_RETURN` |
| 11 | `FAST_RETURN` | `Nidhoggr_UpdateFastReturn` | back to `TIMED_ATTACK` |
| 12 | `LEFTWARD_RETREAT` | `Nidhoggr_UpdateLeftwardRetreat` | when life reaches 0 outside `TIMED_ATTACK`, and after it |
| 13-16, 18 | `OFFSCREEN`, `DESCENDING_EXIT`, `RIGHTWARD_PASS`, `LEFTWARD_EXIT`, `ARRIVAL` | | the cutscene copy's moves, picked by scene message |
| 17 | `DEPARTURE` | `Nidhoggr_UpdateDepartureTransition` | the end; the task is destroyed |

Measured (pilot-nidhoggr-full-battle, save 0045, `l` = 6609, `g` = 291): 0, 1, 2 (five
parts), 3, 4 (nine parts), 5, 6 (the groups take life from 2535 to 73), 12, 17. Each destroyed
part takes its 291 off `life`.

**Part sequences.** `partSequence[i]` is part i's attack cycle, run by
`Nidhoggr_UpdatePartSequences`: 0 idle; `Nidhoggr_ActivateRandomPart(s2)` sets 1 (reveal), and
the steps go through fire and hold (2-7) to hide (8, 9) and back to 0, each waiting for the
part's row animation. Destroying a part (hp 0) resets its sequence to 0. The row group depends
on `mode` (first or second part phase).

**Damage.** `Nidhoggr_ReceivePartContact` and `Nidhoggr_ApplyPartDamage` (the Dark Fang grab
callback, BUGS D47) map the hit row to a part, take the damage off the part's `hp` and off
`life`, and publish `life` to `gGameState->unk618` (the boss gauge). At `life` 0, outside
`TIMED_ATTACK`, he switches to `LEFTWARD_RETREAT`.

The parts fire effects from a shared pool (`struct NidhoggrEffectPool`, `effect_pool.c`, the
`Nidhoggr_Create*Effect` and `*Burst` units): seeking, falling, flyby and sweep projectiles.
Destroying a part hides it with an explosion (`Nidhoggr_HidePartWithExplosion`).

## The duel

### Creation

| Key | Default | Field |
|---|---|---|
| `t` | 3 | boss slot |
| `i` | 0 | `base.locked` (a cutscene instance) |
| `P` | 1 | `targetCount`, the players |
| `p` | | position and facing |
| `s` | 20, 60, 300, 2 | `defense`, `staggerThreshold`, `gridAttackDelay`, `swarmLimit` |
| `a` | 50, 50, 60, -, 40, 120, 60, 30 | attack power, kind and parameter, `projectileDamage`, `targetAttackParameter`, `attackRecovery`, `lowHealthAttackRecovery` |
| `D` | 0 | body variant |
| `c` | | event scripts |
| `A` | | event arguments |
| `S` | 0 | `contactReward` |
| `C` | 1 | 1 gives him a projected display (a height for the rise) |
| `T` | 0 | `linkedActorId`, an actor he sends commands 1 (value 3) and 92 to |

### Per frame

`NidhoggrDuel_Update` runs these in order:

1. `NidhoggrDuel_UpdateFrame`: scene commands, movement, animation, and the sprite position with
   the shake and the tremble.
2. `NidhoggrDuel_RunController`.
3. `NidhoggrDuel_RunMove` (skipped while player status 4 is set). Each move calls the damage
   hook (`base.actionTryUpdate` = `NidhoggrDuel_ApplyPendingDamage`) and then the request hook
   (`base.actionReset` = `NidhoggrDuel_StartRequestedMove`) itself.
4. `NidhoggrDuel_UpdatePresentation`: the swarm check, colliders, the hit flash and the palette
   fades.
5. The linked actor's state request (`linkedActorId`) on a 300-frame cycle (`phaseTimer`).

### Moves and the controller

There are 17 moves (`enum NidhoggrDuelMove`, `NidhoggrDuelMove_*`). The animation sequences
are 2 stand, 3 rise, 4 to 7 the four attack swings, 8 hurt, 9 emerge, 10 defeat and 11
submerge. `NidhoggrDuel_PickAttackAnimation` deals the four swings without repeats.

The controller has three modes:

* **AI.** The steps are `WAIT`, `GRID_ATTACK`, `ORB_ATTACK` and `BOMB`. `NidhoggrDuelStep_Wait`
  stands for `actionDuration` frames, then `NidhoggrDuel_SelectStep` picks the next step:
  * after a stagger (`counterAttack`): the orb attack;
  * while the burst is on, which happens when more than `swarmLimit` minions are alive: the bomb;
  * when `swarmCalmFrames` has reached `gridAttackDelay`: the minions die and the grid attack
    follows;
  * otherwise: the bomb.

  After an attack he waits 60 frames, or `attackRecovery` after the bomb (shortened at half
  health).
* **Reaction.** The steps are `BITTEN`, `RELEASED`, `STAGGER` and `DEFEAT`.
  `NidhoggrDuel_OnDamage` is his target-registry callback, called by the player's Dark Fang
  grab: kind 0 (a bite that leaves him alive) starts `BITTEN`, which drains his life while
  held (measured 1198 to 1039); kind 2 (the player lets go) starts `RELEASED` (its animation, 20 frames measured, then
  a 30-frame wait); kind 1 (a killing bite) the defeat. He does not move while bitten.
  `NidhoggrDuel_ApplyPendingDamage` subtracts health, shows the damage, gives 15 frames of hit
  invulnerability and adds to `staggerDamage`. Reaching `staggerThreshold` (194 in the
  story's script; measured with the Sol Saber's 127 a hit, so the second hit) staggers him:
  the minions die, and `NidhoggrDuelReaction_Stagger` sets `counterAttack`, so the next attack
  is the orb attack and the wait before it is 30 frames. A light hit shows `lightHitPalette`.
  At 0 health he is defeated: `NidhoggrDuelMove_Defeat` runs the first `c` script, unlocks
  bestiary entry 80 when the animation ends and runs the second (`movePhase` 0 to 1).
* **Script.** There are nine steps (`enum NidhoggrDuelScriptStep`), started by scene commands:

| Command | Step | Move |
|---|---|---|
| 0 | `HIDE` | `HIDDEN` |
| 1 | `TURN` | `STAND`, facing `(value + 5) * 32` |
| 10 | `EMERGE` | `EMERGE`, then `STAND` |
| 11 | `SUBMERGE` | `SUBMERGED` |
| 29 | `STAND` | `SCRIPT_STAND_2` |
| 30 | `FEINT` | `FEINT`, then `STAND` |
| 31 | `RISE` | `RISE` |
| 32 | `RISE_FAST` | `RISE_FAST`, then `STAND` |
| 18 | `VANISH` | `VANISH`, then `HIDE` |

Other commands:

* 9 configures a 180-frame effect.
* 17 sets `messageParameter`.
* 2 places him at a position.

### Attacks

* **Grid attack.** He swings and raises contacts on a grid pattern
  (`NidhoggrDuel_SpawnGridPattern`, `NidhoggrDuel_GetGridPosition`) on frame 8 of each swing.
* **Orb attack.** He rises (the projected display's height grows by 4 a frame for 32 frames),
  then the orbiting orbs expand (`NidhoggrDuelOrb_BeginExpansion`).
* **Bomb.** On frame 8 of a swing he drops a bouncing bomb (`BouncingBomb_Spawn`) from 1024
  above a point near the player.

## Unknowns

* For the dragon, `optionD`, `optionE` and `optionS`, the meaning of the per-part `flags`, and
  `timer2`.
* For the duel:
  * `defense` (script `s`, default 20) is a provisional name: it is the damage collider's body property and the fourth argument of `SceneActors_SetHealthLimits`, neither settled.
  * `unknown17D`, `unknown186`, `unknown196`, `unknown1A9`, `unknown1BE` and `unknown920` are
    still unnamed.
  * `NidhoggrDuel_StartRequestedMove` admits moves up to 18, one past the table.
