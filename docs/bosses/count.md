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
| `-i` | 1 = a cutscene Count | `base.locked`: he starts in the script mode with the move `-D` picks (0 face the player, 1 the same in eight directions, 2 absent), his moves keep `savedFacing` instead of turning to the player, and the shared code's `SceneActors_FindAvailable` skips him |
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

1. `CountAi_Wait`: face the player for `recoveryTimer` frames (90 after most attacks, 150
   after the impact hazard, 30 after swings, the charge slide and the knockback; measured 90 and 150; 0 when engine flag 0x1000 is set), then take the next
   pattern step (`Count_StepPatternForFight`) and pick a glide target
   (`Count_PickGlideTarget`).
2. `CountAi_Glide`: rise if standing, glide there (`CountMove_Glide`), then
   `Count_SelectAttack`.
3. `Count_SelectAttack`: a pending flash request goes first (`COUNT_AI_FLASH`). Otherwise the
   pattern step picks the attack. "Health ratio" is `base.healthRatio`, health * 128 / maxHealth,
   computed by the shared boss code (`SceneActors_SetHealthLimits`, `SceneActors_SetHealth`,
   `SceneActors_UpdateTargetMetrics`); 63 or less means below half health (64 is exactly half):

| Step | Attack |
|---|---|
| 0 | bat shot (`CountAi_BatShot`, `CountBats`) |
| 1 | impact hazard |
| 2 | draw back (`CountMove_DrawBack`: he faces the player and slides backward for 64 frames), then a dash; at health ratio 63 or less (and fight kind not 3) the dash can grab |
| 3 | vanish into the bat swarm |
| 4 | at health ratio 63 or less the flash, else the swarm |
| 5 | route shot |
| 6 | travel shot |

The patterns (`sCountPatternKind0` to `3`, by fight kind) hold four rows of eight steps.
`Count_StepPattern` indexes `patternRow * 8 + patternColumn` and wraps the column at 8, but
nothing ever writes `patternRow`, so only row 0 plays (an original-game bug, `docs/BUGS.md` L58).
In the Lifeless Town fight (kind 0) the Count therefore repeats, for the whole fight: bat shot,
bat shot, draw back and dash, draw back and dash, impact hazard, bat shot, impact hazard, then the
swarm (the flash below half health). Measured: 48 steps over 15,000 frames, always row 0.

* **Dash and grab.** `CountAi_Dash` charges for up to 160 frames (`CountMove_Dash`). With
  `grabEnabled` it scans a box ahead (`Count_FindPlayerInBox`); a player inside is seized
  (`CountAi_BeginGrab`, `CountMove_Grab`): on frame 3 of every animation loop the Count takes
  `grabHealthAmount` from the player (`Player_BeginPositionRequest`) and adds what he took to his
  own health. The player gets free by turning: once the player's facing cue is more than 15 away
  from where it was when seized, `trackedPlayerEscaped` is set. The grab ends at the end of a loop
  once he escaped, after 120 frames, or when player status bit 4 is set; then `CountAi_Grab` follows with the heavy swing if the
  player escaped, else the light one. Without a grab the dash ends in a charge slide.
* **Dash speed.** `CountMove_Dash` moves him 40 units a frame along his facing
  (`SceneActor_SetChargeOffset(..., 40)`) and ends after 160 frames; `CountAi_Dash` ends it early
  when the ground 400 units ahead is out of reach (`Count_IsGroundAheadOutOfRange`). The draw-back
  before it (`CountMove_DrawBack`) and the charge slide after it (`CountMove_ChargeSlide`) set
  their own speeds the same way.
* **Swarm.** `CountAi_VanishIntoSwarm` vanishes (`CountMove_Vanish`), records his health
  (`healthAtContactPool`) and starts the pool: sixteen bats (`ContactActorPool_Start`).
  He stays hidden (`CountAi_Hidden`) while they fly. A bat that bites the player adds to
  `queuedHeal` (`Count_QueueHeal`); striking a bat adds to `queuedDamage`
  (`Count_QueueDamage`), and enough of that ends the swarm
  (`Count_RequestContactPoolClear`). He reappears at a position
  (`Count_ReappearAt`, `CountAi_Reappear`).
* **Flash.** `CountAi_Flash` plays the flash windup (`CountMove_FlashWindup`): from frame 10 a bat
  layer covers the screen (`BackgroundFlash_*`, `src/effects/screen/background_flash/`), whose
  update hits the player wherever he stands (`BackgroundFlash_EmitEffect`: a contact from the
  effect sources `flashSourceA`/`B`, script `a`) until the windup ends after
  `flashWindupFrames` or the Count is staggered (during the windup every damaging hit counts
  toward `hitThreshold`). Form flag H picks the alternating flash.

## Damage and defeat

Damage reaches him two ways:

* **Ordinary hits** (the player's weapon on `hitCollider`) go to `Count_OnHit`, which stores the
  cost in `pendingDamage`. `Count_ApplyPendingDamage` (the damage hook, which the running move
  calls every frame through `base.actionTryUpdate`) subtracts it, flashes the palette and shakes
  him. An ordinary hit does not interrupt what he is doing: in the measured Lifeless Town fight
  his health fell in nine steps from 503 to 0 and he never left the AI mode until the defeat.
* **Target-registry damage** (`SceneActors_ApplyDamage`, the shared code that the registry calls
  for `base.damageCollider`) calls `Count_OnDamage` with kind 0 for a hit he survives, 1 for a
  lethal one and 2 for a hit without damage. Kind 0 starts the shrink reaction
  (`CountReaction_Shrink`, `CountMove_HitShrink`), which has no exit in the Count's code: neither
  sets `actionFinished` or changes the step, and the move sets action flag 0x40, which turns his
  registry damage target off (`SceneActors_UpdateEffects`). From the code only. Kind 2 starts the knockback, kind 1 the defeat.

`Count_TryStartReaction`, at the head of every AI-mode frame, moves the controller to the
reaction mode: to `COUNT_REACTION_DEFEAT` when action flag 2 is set (or health is 0 while he is
vulnerable), to `COUNT_REACTION_SWAY` when flag 1 is set. `Count_ApplyPendingDamage` sets those
flags:

* **Sunlight burns.** When `Count_GetSunlight` is nonzero (a solar effect, or an area effect
  covering him), he takes sun level x 5, at most once every 60 frames (`sunBurnCooldown`).
* **Guard break.** In the guarded form (`COUNT_FORM_GUARDED`), on the first frame with every
  barrier gone (`barrierCount` 0, lowered by `Count_DecrementBarrierCount` from the breakable
  barriers) and the sun out (`gGameState->sunLevel` above 0), he drops to half health
  (`guardBreakHit`); no hit is needed. The sway that follows (`CountMove_HitSway`) clears the
  guarded form and runs `guardBreakScript`.
* **Stagger.** During the flash windup each damaging hit counts (`hitCount`); at
  `hitThreshold` he staggers (`CountMove_HitSway`), which ends the flash. In fight kind 3
  the stagger instead follows bit 3 of the hit collider's cost flags.
* **The fight he cannot lose.** In fight kind 1 (the first half in 6231) the player's hits cost
  him nothing unless `gPlayers[0]->actionMode` is 2 (`Count_OnHit`; `Count_OnDamage` undoes
  registry damage the same way). What player mode 2 is was not checked (the Sol Trance is a
  guess).
* **Defeat.** At 0 health `Count_ApplyPendingDamage` sets flag 2 and installs `CountMove_Defeat`
  (measured: 717 frames in Lifeless Town). In order: it runs the first event script; lands
  (`floating` 0) and plays the defeat animation (with sparks in the guarded form); starts a
  palette fade, finishes his route shots (`RouteSpritePool_RequestFinishAll`) and stops the
  background flash. While he stands on blocked or low ground he slides home (`retreatFrames`).
  After five loops of that animation reaction phases 2 to 5 play animations 0x21 to 0x24 (a
  radial burst at 0x22); when the last ends he unlocks bestiary entry 0x4D and runs the second
  event script, and the scene's scripts take over. In fight kind 1 he turns to face opposite the last hit's angle and
  waits 240 frames before the last phase instead.

## Scene commands

`Count_DispatchCommands` reads the scene's queued commands (`struct CountCommand`) and maps
command ids to script steps: for example the rematch's command 21 to `COUNT_SCRIPT_SPECIAL_POSE`,
command 10 to `COUNT_SCRIPT_ANCHORED` and command 18 to `COUNT_SCRIPT_BLINK`
(`tools/pilot/segments/ancient-tree-count-rematch.mjs`). Scripts also drive the background
flash directly: `Count_TriggerBackgroundFlash` starts, alternates (keyword `h`) or stops (`s`)
it at once, while `Count_ScriptRequestFlash` (script command D968, same keywords) and
`Count_TryRequestFlash` (a wireless-game item) only set `flashRequest`, which
`Count_SelectAttack` serves before the next attack.

## Measured

A replay of the pilot's Lifeless Town movie (bank 0013) up to the arena, then the player idle
with life frozen, with probes on `Count_UpdateController` and `Count_StepPattern`: every step
requested the move the tables say (wait -> face player; glide -> rise, glide; bat shot -> bat
shot; draw back -> dash -> charge slide; vanish -> hidden for about 660 frames -> reappear).
`COUNT_MOVE_RISE_OR_LAND` toggled `floating` and raised him 81 units or lowered him 66; the
glide covered about 1,000 units in 67 frames; the dash went about 40 units a frame; each draw-back
moved him about 190 units opposite to the dash that followed.

## Unknowns

* `COUNT_FORM_T` (script `-T`) has no reader found.
* Base field `unknown18` (and `stepFlags`, which the Count only clears; only Hresvelgr sets bits), and Count field `unknown386`: no meaning yet. `windupTremble` (0x382) makes the flash windup shake him, but nothing sets it.
* The poses (`CountMove_RestPose`, `_ReleasePose`, `_SpecialPose`, `_Anchored`,
  `_Unmirrored`, `_Blink`) are only reached from scene commands; their names describe the
  code, not the cutscene moment.
* Original-game bugs found here are in `docs/BUGS.md` (I2: the grab box heights).
