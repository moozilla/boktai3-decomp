# The Count (Lifeless Town vampire boss)

Tags: #bosses #count #actors

The Count is fought in the Lifeless Town (story 53 to 55, scene 3247) and again before the
end (story 86 to 92, scene 6231: a first half the player must lose, then the rematch). Code:
`src/bosses/count/`. Structures: `struct Count` in `include/bosses/count/count.h` over the boss
base `struct BossActor` in `include/bosses/boss_actor.h`. His bats are `CountBats_*` and his
bat swarm is `ContactActorPool_*` / `ContactActor_*` (same directory).

## Creation (script to C)

A script `chara 0xD972 ...` command runs `Count_Create`. It does nothing if boss slot 0
already holds a Count (`SceneActors_GetBySlot(0)`). Otherwise it creates a task of
`sizeof(struct Count)` (0xA10 bytes) on task list 8 and calls `Count_InitFromScript`. The
script keywords it reads:

| Key | Values | Field |
|---|---|---|
| `-i` | 1 = start locked | `base.locked` |
| `-B` | fight kind 0-3 | `fightKind`: picks the attack pattern and some rules below |
| `-p` | position | body position |
| `-s` | health and three more values | `base.health`, `maxHealth`, ... |
| `-a` | 12 values | `attackWidth0` ... `flashSourceB`: attack collider sizes, grab drain, resources |
| `-c` | 3 script ids | first and second event scripts, `guardBreakScript` |
| `-r` | home point | `motion` center |
| `-M` `-T` `-H` | flags | `formFlags` bits 0, 1, 2 (`COUNT_FORM_GUARDED`, `_T`, `_H`) |
| `-C` | 3 values | flash timing (`queuedFlashFrames`, ...) |
| `-f` | 2 values | `travelShotPower`, `travelShotCost` |
| `-S` | hundredths | `contactStatHundredths` |

`Count_InitFromScript` registers him in boss slot 0, sets up the two colliders
(`Count_InitAttackCollider`, `Count_InitHitCollider`), the shadow, palettes, camera
(`CameraTracking_SetRange`), the damage hook (`Count_ApplyPendingDamage`) and the move
request hook (`Count_StartRequestedMove`), and enters the AI (`COUNT_AI_WAIT`) or, for a
scripted placement, a script step.

The Lifeless Town fight runs pattern kind 0 (`tools/pilot/segments/lifeless-town-count-bats.mjs`);
the placement for scene 6231 (procedure 6227) uses `-B 1`; procedure 1656 uses `-B 3`
(`tools/assets/gcx.py chara` lists them all).

## Per frame

`Count_Update` -> `Count_UpdateFrame`: scene commands (`Count_DispatchCommands`), the
controller (`Count_UpdateController`), the current move (`Count_RunMove`), the hover
(`Count_UpdateHover`) and the presentation (`Count_UpdatePresentation`: palette blend,
hit flash restore, ambient particles, shadow).

## Two machines

**The controller** chooses what to do. `base.actionMode` picks a mode
(`enum CountControllerMode`), `base.actionPhase` a step in that mode's table:

| Mode | Table | Steps |
|---|---|---|
| `COUNT_MODE_AI` | `sCountAiSteps` | `CountAi_*`: wait, glide, draw back, dash, recoil slide, charge slide, grab, light and heavy swing, bat shot, impact hazard, vanish into swarm, hidden, reappear, flash, route shot, travel shot |
| `COUNT_MODE_REACTION` | `sCountReactionSteps` | `CountReaction_*`: shrink, knockback, sway, defeat |
| `COUNT_MODE_SCRIPT` | `sCountScriptSteps` | `CountScript_*`: play one move for a scene command, then consume it |

In the AI mode `Count_TryStartReaction` runs first and switches to a reaction after a hit.

**The move** is what his body does this frame. A step asks for a move by writing
`base.actionAnimation` (`SceneActorState_SetAnimation`, or `Count_RequestFloatingMove` /
`Count_RequestGroundMove`, which rise or land first when needed). The request hook
`Count_StartRequestedMove` installs the move's update from `sCountMoveHandlers`
(`enum CountMove`, `CountMove_*`, 39 moves). The update sets `base.actionFinished` when it
ends, which the step reads.

## The fight (AI mode)

1. `CountAi_Wait`: face the player for `recoveryTimer` frames (90 after most attacks, 30
   after swings and the knockback; 0 when engine flag 0x1000 is set), then take the next
   pattern step (`Count_StepPatternForFight`) and pick a glide target
   (`Count_PickGlideTarget`).
2. `CountAi_Glide`: rise if standing, glide there (`CountMove_Glide`), then
   `Count_SelectAttack`.
3. `Count_SelectAttack`: a pending flash request goes first (`COUNT_AI_FLASH`). Otherwise the
   pattern step picks the attack:

| Step | Attack |
|---|---|
| 0 | bat shot (`CountAi_BatShot`, `CountBats`) |
| 1 | impact hazard |
| 2 | draw back (`CountMove_DrawBack`: he faces the player and slides backward for 64 frames), then a dash; at health ratio 63 or less (and fight kind not 3) the dash can grab |
| 3 | vanish into the bat swarm |
| 4 | at health ratio 63 or less the flash, else the swarm |
| 5 | route shot |
| 6 | travel shot |

The patterns (`sCountPatternKind0` to `3`, by fight kind) are read 8 steps at a time:
`Count_StepPattern` indexes `row * 8 + column` and wraps the column at 8.

* **Dash and grab.** `CountAi_Dash` charges for up to 160 frames (`CountMove_Dash`). With
  `grabEnabled` it scans a box ahead (`Count_FindPlayerInBox`); a player inside is seized
  (`CountAi_BeginGrab`, `CountMove_Grab`): the Count drains health every animation loop
  (`grabHealthAmount`). If the player shakes free (`trackedPlayerEscaped`) he follows with
  the heavy swing, else the light one. Without a grab the dash ends in a charge slide.
* **Swarm.** `CountAi_VanishIntoSwarm` vanishes (`CountMove_Vanish`), records his health
  (`healthAtContactPool`) and starts the pool: sixteen bats (`ContactActorPool_Start`).
  He stays hidden (`CountAi_Hidden`) while they fly. A bat that bites the player adds to
  `queuedHeal` (`Count_QueueHeal`); striking a bat adds to `queuedDamage`
  (`Count_QueueDamage`), and enough of that ends the swarm
  (`Count_RequestContactPoolClear`). He reappears at a position
  (`Count_ReappearAt`, `CountAi_Reappear`).
* **Flash.** `CountAi_Flash` plays the flash windup (`CountMove_FlashWindup`): a bat layer
  covers the screen (`BackgroundFlash_*`) and drains the player wherever he stands until the
  windup ends or the Count is staggered. Form flag H picks the alternating flash.

## Damage and defeat

Hits arrive through the hit collider (`Count_OnHit`, `Count_OnDamage`) as `pendingDamage`;
`Count_ApplyPendingDamage` (the damage hook) applies them each frame:

* **Sunlight burns.** When `Count_GetSunlight` is nonzero (a solar effect, or an area effect
  covering him), he takes sun level x 5, at most once every 60 frames (`sunBurnCooldown`).
* **Guard break.** In the guarded form (`COUNT_FORM_GUARDED`) with every barrier gone
  (`barrierCount` 0, lowered by `Count_DecrementBarrierCount` from the breakable barriers)
  and the sun out, one hit takes him to half health (`guardBreakHit`). The sway that
  follows (`CountMove_HitSway`) clears the guarded form and runs `guardBreakScript`.
* **Stagger.** During the flash windup each damaging hit counts (`hitCount`); at
  `hitThreshold` he staggers (`CountMove_HitSway`), which ends the flash. In fight kind 3
  the stagger instead follows bit 3 of the hit collider's cost flags.
* **Contact damage.** In fight kind 1 (the first half in 6231) his touch does no damage
  unless the player is in the Sol Trance (`Count_OnDamage`).
* **Defeat.** At 0 health he enters `CountMove_Defeat`, which plays the defeat in reaction
  phases and runs the first event script.

## Scene commands

`Count_DispatchCommands` reads the scene's queued commands (`struct CountCommand`) and maps
command ids to script steps: for example the rematch's command 21 to `COUNT_SCRIPT_SPECIAL_POSE`,
command 10 to `COUNT_SCRIPT_ANCHORED` and command 18 to `COUNT_SCRIPT_BLINK`
(`tools/pilot/segments/ancient-tree-count-rematch.mjs`). `Count_TriggerBackgroundFlash`,
`Count_QueueDefaultCommand` and `Count_TryQueueCommand` are script and link entry points.

## Unknowns

* `patternRow` is read by `Count_StepPattern` but no writer was found, so only the first 8
  entries of each pattern table appear to be used.
* `COUNT_FORM_T` (script `-T`) has no reader found.
* Base fields `unkA1`, `unknown18`, and Count fields `unknown382`, `unknown386`: no meaning yet.
* The poses (`CountMove_RestPose`, `_ReleasePose`, `_SpecialPose`, `_Anchored`,
  `_Unmirrored`, `_Blink`) are only reached from scene commands; their names describe the
  code, not the cutscene moment.
* Original-game bugs found here are in `docs/BUGS.md` (I2: the grab box heights).
