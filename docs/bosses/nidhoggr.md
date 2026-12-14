# Nidhoggr (the dragon and the duel)

Tags: #bosses #nidhoggr #actors

The code in `src/bosses/nidhoggr/` covers two actors.

## The two actors

* **The dragon, `struct Nidhoggr`** (`include/bosses/nidhoggr/nidhoggr_animation.h`, 0x72FC
  bytes).
  * It is a task with its own scene receiver, not a `struct BossActor`. Its body is 26 animated
    segments (`rows`), each with an attack and a body collider, and nine breakable parts (`hp[9]`,
    `dead[9]`).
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

`mode` selects a behavior from `gNidhoggrBehaviorCallbacks`, and `state` is the step within
it. The behaviors, in table order:

1. waiting pose
2. entrance
3. first part phase
4. transition to the second phase
5. second part phase
6. slow return
7. timed attack sequence
8. retreat
9. three effect attacks
10. fast return
11. leftward retreat
12. offscreen pose
13. descending exit
14. rightward pass
15. leftward exit
16. departure
17. arrival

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
3. `NidhoggrDuel_StartRequestedMove`, which also runs `NidhoggrDuel_ApplyPendingDamage`.
4. `NidhoggrDuel_RunMove` (skipped while player status 4 is set).
5. `NidhoggrDuel_UpdatePresentation`: the swarm check, colliders, the hit flash and the palette
   fades.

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
* **Reaction.** The steps are `FLINCH`, `KNOCKBACK`, `STAGGER` and `DEFEAT`. The damage hook
  `NidhoggrDuel_OnDamage` handles kind 0 as a flinch, 2 as a knockback and 1 as a defeat.
  `NidhoggrDuel_ApplyPendingDamage` subtracts health, shows the damage and adds to
  `staggerDamage`. Reaching `staggerThreshold` staggers him, and all minions die. A light hit
  shows `lightHitPalette`. At 0 health he is defeated.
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
