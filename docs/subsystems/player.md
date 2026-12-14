# The player: Django's actor, movement, attacks, damage and the trance gauge

Tags: #player #actors #structs #trance #subsystems

Code: `src/player/` (774 functions) and the player functions in `src/link/player/` (the
link lane's copy of the same actor: walking, slashing, contact, terrain damage). The struct is
`struct Player` in `include/player/player.h`. Written on 2026-12-14 from the matched C; what was
**measured** in the emulator says so and names the save. Everything else is a reading of the code
and is marked (code) or (low).

How the measurements were taken: `tools/emu/harness` with `tests/saves/ShinBok2.sav` (a late
game save; the player stands on a staircase in a dungeon), booted with the first 19 lines of
`tests/save_menus_field.txt`, a savestate taken there, then `probemem` on `Player_Update`
(0x0815F0D0, `r0` is the player) reading the members named below each frame. The player struct
was at 0x0200B224 in that state (`gPlayers` is at 0x02000580). Bank save 0009 (Lifeless Town,
first visit) was used for the scripted player.

## The object

`struct Player` is one 0xCAC-byte task object per player; `gPlayers[4]` holds them and
`gPlayers[0]` is the local player. It is built in this order (`Player_InitializeFromScript`):

| Step | Function | What it sets |
|---|---|---|
| 1 | `Player_InitSlotFromScript` | `slot`, `kind` |
| 2 | `Player_InitActionMode` | `actionMode` = `gGameState->form` |
| 3 | `Player_InitBodyFromScript` | the scene body at 0x24 (`SceneBody_Init`), its surface track, the keyframe display (`&animation`) |
| 4 | `Player_InitContactCollider` | the body collider at 0x230 (size 50 x 127 x 50, id = `body.id`) |
| 5 | `Player_InitEquipment`, `Player_InitVitalsAndCollisionFromScript` | stats, life and energy, body collider category |
| 6 | `Player_InitEffects` | the timed, directional-pair and orbiting effects |
| 7 | | `gPlayers[body.mode] = player; gPlayerCount++` |

The opening of the struct is the same as every scene actor's:

| Offset | Member | Meaning |
|---|---|---|
| 0x00 | `task` | the engine task (update callback `Player_Update`) |
| 0x18 | `slot` | player slot, compared with the local link player |
| 0x1C | `kind` (`enum PlayerKind`) | 1 = controlled by the pad; 4 = defeated (`Player_BeginDefeat`, measured); 2 = scripted, entered through `Player_BeginScriptedControl` (measured: kind 2 in bank 0009's entrance cutscene, where holding a direction did not move him; kind 1 in ShinBok2's field) |
| 0x20 | `statusFlags` | busy bits |
| 0x24 | `body` | `struct SceneActorBody` (`include/scene/actor/scene_actor_components.h`): `body.id` tags the collider and stimuli; `body.mode` is the player index (`gPlayers[body.mode] == player`; objects use 7); `body.direction` the facing as a byte angle; `body.position` (at 0x30 = 0x24 + 0xC; a `struct ContactPosition`, four `s16`: x, y, z, pad, `include/scene/collision/contact_position.h`; y is height, measured rising on stairs; this is the player's world position, the same type as every other position in the game); `body.motion` the velocity of this frame; `body.movementProbe` points at `surface` |
| 0x284 | `surface` | `struct SurfaceTrack`: the cell under the player and the one before (`previousCell`, `cell`), `shape` (1 or 2 for slopes, below) |

The member list of the rest is in the header; the parts a reader needs are below.

## One frame (`Player_Update`)

1. `PlayerCue_Dispatch` runs a pending script cue; `Player_ResetStatus` clears the per-frame
   `controlFlags` (below).
2. For `kind` 1: input history, sword wear (`Player_ApplySwordWear`), terrain damage
   and damage (`Player_ApplyFrameDamage`; when it reports a defeat, `Player_BeginDefeat`), the hit blink. For `kind` 2: life cannot drop below 1 and
   `pendingDamage` is thrown away, so a scripted player cannot be hurt.
3. `Player_ApplyLatchedActionMode`: a requested mode change (`modeChangePending`,
   `pendingActionMode`) is applied (measured: poking 1 and 1 made `actionMode` 1 two frames later
   and cleared the request).
4. `updateCallback` runs (the movement/state code; `Player_UpdateActionModeMovement` normally,
   `Player_UpdateLinkModeMovement` in link play).
5. `Player_RefreshVitalsAndCollision` clamps life and energy and refreshes the body collider.
6. Slot 0 copies its state into the save (`Player_SaveStateSnapshot`).

## Action modes (`actionMode`, `enum PlayerActionMode`)

| Mode | Meaning | Evidence |
|---|---|---|
| 0 `PLAYER_MODE_NORMAL` | Django | the start value in every save tried |
| 1 `PLAYER_MODE_DARK_TRANCE` | Black Django | **measured**: holding L with a full gauge (ShinBok2) entered state 0x0A, then mode 1; screenshots show the winged red-and-black form |
| 2 `PLAYER_MODE_SOL_TRANCE` | Sol Django, the Sol Trance | **measured** (review): with the L action set to the Sol Trance (`actionRequest.kind` 1, poked in ShinBok2) L entered state 0x0B, then mode 2; screenshots show the golden, flame-haired form; `tranceTime` 4000 falling by 4 a frame. The Count only takes damage in mode 2 (`docs/bosses/count.md`) |
| 3, 4, 5 | never installed in single player | states 0x0D and 0x0E (`Player_UpdateSpiralRelease`, `Player_UpdateSpiralAfterglow`) request 3 and 4, but `Player_ApplyLatchedActionMode` installs 1 for any request above 2 (**measured**: requests 3, 4, 5 each gave mode 1); only link play installs 4 (`Player_InitActionCallback`: drawn with the secondary drawable). Objects and cues still test them: 3 and 4 pass passage barriers, 3 does not press floor switches, 4 doubles damage taken (`Player_ApplyContact`), 5 shows the dark portrait on the save screen. Left as numbers |
| 6 `PLAYER_MODE_SABATA` | Sabata | **measured**: bank save 0001 (the intro after Vanargand) has `actionMode` 6 and the player is Sabata (screenshot: "黒衣の少年", Sabata's portrait); the dialogue tag PLAYER resolves to the SABATA speaker in this form (`TextState_GetPlayerSpeakerLabel`); also bank saves 0077 and 0085 (ending, part 4). L dashes (state 2) instead of a trance (`Player_SelectActionSequence`); fixed equipment in the pause menu (`alternateEquipment`), its own gun shot (`PlayerCue_Shoot`: glyph 0x51, sound 0x203), `Player_UpdateInteractionMovement` as the update |

The mode comes from the scene script's `k` value or `gGameState->form` at creation
(`Player_InitActionMode`; a scripted 1 or 2 sets `tranceUnlimited`). It is changed through the
latch (`modeChangePending`, `pendingActionMode`), which the trance states, the script cues and
`Player_BeginTerrainFacingAction` set; link-play code (`Player_InitActionCallback`) writes
`actionMode` 4 directly. `Player_ApplyLatchedActionMode` installs mode 0, 1 or 2 with its palette
resource (0x2A, 0x16F, 0x39) and turns any other value into 1.

**The L button** (`Player_SelectActionSequence`, `Player_SelectRequestedActionMode`): Sabata
dashes; otherwise the L action chosen in the pause menu, `actionRequest.kind` (set from `Player_GetSelectedAbility` by `Player_InitActionRequest`, changed by `Player_SetActionRequest`), decides: 0 dash
(state 2), 1 Sol Trance (state 0x0B), 2 Dark Trance (state 0x0A), 3 place a pile trap (state
0x13). The trance states run `Player_UpdateFormChangeCue` (0x0A: mode 1) and
`Player_UpdateAlternateFormCue` (0x0B: mode 2); the same states, entered in a trance, end it
(mode 0). When `tranceTime` runs out, `Player_SelectActionSequence` enters them to end the trance.

## The trance gauge (TRC)

| Member | Meaning (measured in ShinBok2 unless noted) |
|---|---|
| `tranceCharge` (0x42C) | 0..1000; 1000 in the save. Saved as `gGameState->tranceCharge` |
| `tranceCells` (0x42E) | 0..10 gauge cells shown outside a trance (10 in the save) |
| `tranceTime` (0x430) | set to 4000 when the trance starts; falls by 3 a frame in the Dark Trance as measured (4 without action flag 0x8000, and 4 measured in the Sol Trance); the HUD draws `tranceTime / 400` cells (`Hud_DrawPlayerGauge`) |
| `tranceUnlimited` (0x45D) | 1 keeps `tranceTime` at 4000 and the gauge full (code) |

* **Entering**: holding L with a full gauge enters state 0x0A (phases 1, 2, 4 over about 60
  frames) and the mode changes on the phase-4 frame; both `tranceCharge` and `tranceCells` drop
  to 0 then (measured, frames 1851-1883).
* **Draining**: `Player_SelectActionSequence` calls `Player_DrainTranceTime(p, 4)` each frame,
  or 3 when action flag 0x8000 (Dark) or 0x10000 (Sol) is set (code); ShinBok2 drained 3 a frame,
  so a full trance lasts about 1333 frames there (measured 0xF37 -> 0xE83 in 60 frames); the Sol Trance
  drained 4 a frame in the same save (measured by the review), about 1000 frames.
* **Charging**: being hit adds `cost * 50 / maxLife` (`PlayerContact_ApplyStatReward`,
  `PlayerStats_AddContactHundredths` -> `Player_AddTranceCharge`), doubled with action flag
  0x2000 and halved with 0x4000, capped at 1000, only outside a trance (code, not measured).
  `Player_DrainTranceCharge` lowers it the same way.

## States (`state`, `statePhase`, `stateFrame`)

`Player_SetState(p, state, phase)` sets the state and its phase and clears `stateFrame`. The
state numbers measured in ShinBok2's field (Django, mode 0 unless noted):

| State | Entered by | Phases seen |
|---|---|---|
| 0 | standing | 0 |
| 1 | holding a direction (`Player_BeginWalk`) | 0 |
| 3 | B: a sword swing | 0..5 in 19 frames; holding B stays in phase 1 until B is released |
| 7 | tapping A | 1..4 (18 frames) |
| 0x0A | L with a full trance gauge and the Dark Trance selected: the transformation (`Player_UpdateFormChangeCue`) | 1, 2, 4 |
| 0x0B | L with the Sol Trance selected (`Player_UpdateAlternateFormCue`; measured by the review) | 1, 2, 4 |
| 0x0C | an attack in the Dark Trance: B enters it at phase 0, A at phase 3 (`Player_SelectActionSequence`; re-measured by the review: B ran phases 0..5, A phases 3..4) | 0..5 |
| 0x1F | defeat: `Player_BeginDefeat` sets `kind` 4; GAME OVER follows | 1, 2, 3 (measured in bank 0012) |

States set by name in the code (not measured): 2 (`Player_UpdateDashMode`, `Player_UpdateStumble`),
4 (`Player_UpdateTerrainSidestep`), 0x0E (`PlayerCue_UpdateSpiralPose`), 0x12
(`Player_UpdateSolarBombCharge`), 0x16 (`PlayerCue_UpdateTerrainSlide`, `Player_UpdateTetherRecoil`),
0x17 (`PlayerCue_UpdateFacingPose`), 0x1D (terrain slide), 0x20 (`Player_UpdateFlinch`), 0x21 and
0x22 (`Player_ApplyTerrainDamage`, `Player_UpdateDefeatSequence`: falling and defeat), 0x26 (no
hit blink while in it, `Player_Update`). Damage taken in state 2 is doubled (`Player_ApplyContact`).

## Movement

* `Player_SetDirectionalVelocity(p, speed)` turns `facing` (0..7) into `body.motion` x and z
  (`speed * sin/cos`, Q12). On a slope cell (`surface.shape` 1: along z, 2: along x) the
  component going down the slope (negative) is scaled by 40/64 and the other by 52/64.
* Walking speed is `Player_GetWalkSpeed`: 12 units a frame (a terrain cell is 256), 8 when
  `movementModifierKind` 2 is active, minus `movementSpeedReduction`, at least 2. **Measured**:
  walking diagonally (screen right) moved `x` 8 a frame (12 at 45 degrees).
* Other speeds: 6 in the spin attack (`Player_UpdateSelectedSpinAttack`), 9 for the wavering
  walk (`Player_UpdateWaveringMovement`), 0x20 for the short dashes (`Player_UpdateBriefAction`,
  `Player_UpdateStatBAction`), `dashSpeed` for the resource dash (`Player_UpdateResourceDash`).
* The body then moves against the terrain in `Obj_StepPosition` (scene code), which uses
  `body.movementProbe`; `PLAYER_CONTROL_IGNORE_TERRAIN` sets it to NULL so the player passes
  through terrain (`Player_ApplyControlPresentation`).

## Presentation flags (`controlFlags`, `enum PlayerControlFlag`)

Cleared every frame by `Player_ResetStatus`, set by the running state with
`Player_AddControlFlags`, applied by `Player_ApplyControlPresentation` (code):

| Flag | Effect |
|---|---|
| `PLAYER_CONTROL_HIDE_SPRITE` 0x1 | body animation hidden |
| `PLAYER_CONTROL_BLINK` 0x2 | the sprite skips odd palette phases (flicker) |
| `PLAYER_CONTROL_HIDE_SHADOW` 0x4 | no shadow; the shadow is also off while `shadowEnabled` is 0 (`Player_DisableShadow` sets it to 0, `Player_EnableShadow` to 1; their only callers are in the Ratatosk boss, `src/bosses/ratatosk/Ratatosk_UpdateShadowPuppeteer.c` and `Ratatosk_MoveRaiseRingFlash.c`, which turn the shadow off while its player clones are out; measured: poking `shadowEnabled` 0 removed the shadow under the player, 1 brought it back) |
| `PLAYER_CONTROL_SUSPEND_COLLIDER` 0x8 | the body collider gets flag 4 and is not moved |
| `PLAYER_CONTROL_IGNORE_TERRAIN` 0x10 | no terrain probe |
| `PLAYER_CONTROL_SHOW_SECONDARY` 0x40 | the secondary drawable is shown |
| `PLAYER_CONTROL_SHOW_ACTION_DISPLAY` 0x100 | the action display sprite is shown |

## Attacks

* Attack power: `Player_CalculateTotalAttackPower` = `Player_CalculateBaseAttackPower`
  (equipment `bonus[2]` + `derivedStats[2]` + the caller's bonus, through
  `Player_CalculateActionStat`) + each of the three `statModifierCallbacks`, + `life * 20 /
  maxLife` with the `EQUIPMENT_LIFE_POWER` flag (code).
* The attack collider and its motion live in `statModifierContext` (wind-up, swing, hold
  frames; `Player_UpdateAttackColliderMotion`).
* Charged attacks use `PLAYER_ANIM_CHARGE_*` and `SOUND_PLAYER_CHARGE_*` (player.h); the gun
  functions (`src/player/gun/`) spawn projectiles at `statModifierContext.attachedEntry`.

## Damage taken

`Player_ApplyContact` (link/player) receives a hit: the cost comes from the collider pair
(`Collision_CalculateElementalResponse`), is doubled in scene mode 5, state 2 or action mode 4,
and is added to `pendingDamage`; reaction flags queue status effects (bit 4: status 1, bit 8:
status 2) and timers (0x8000: 1800 frames, 0x100000: 900 frames). Hits that go through
`PlayerContact_ApplyResponse` keep only the largest cost of the frame in `pendingDamage`.
`Player_ApplyFrameDamage` (once a frame, from `Player_Update`) adds terrain damage and the
life-power drain (1 every 15 frames with `EQUIPMENT_LIFE_POWER`), applies `pendingDamage` to
`life` (`Player_ApplyPendingDamage`) and clears it; scripted players (kind 2) discard it.

**Defeat** (measured): with `life` 1 and 5 pending, bank save 0012 (no Judgment tarot) went to
`kind` 4, state 0x1F phases 1, 2, 3, and the GAME OVER screen within 70 frames. ShinBok2, which
holds the Judgment tarot (`CONSUMABLE_TAROT_JUDGMENT`), showed the 5-point hit, then the item and
a full life bar: `Player_ApplyFrameDamage` uses the tarot up and starts
`HealthRestoreEffect_Create` instead of reporting a defeat. Other defeats: a fall into a cell
with `TERRAIN_CELL_BLOCKS_MOVEMENT` (state 0x21, or 0x22 with world flag 0x4000) and
`gGameState->playerParticleRate` above 4999 (state 0x23) (code).

## Where a modder changes a number

| What | Where |
|---|---|
| walking speed (12), slowed speed (8), minimum (2) | `Player_GetWalkSpeed` |
| slope scaling (40 and 52 of 64) | `Player_SetDirectionalVelocity` (also `Player_AdvanceScriptDestination` for scripted walks) |
| trance length (4000) and drain (3 or 4 a frame) | `Player_SelectActionSequence` |
| trance gain from damage (50) and its cap (1000) | `PlayerContact_ApplyStatReward`, `Player_AddTranceCharge` |
| body collider size (50 x 127 x 50) | `Player_InitContactCollider` |
| life-power bonus (20) | `Player_CalculateTotalAttackPower` |
| status timers (1800, 900 frames) | `Player_ApplyContact` |
| life-power drain interval (15 frames) | `Player_ApplyFrameDamage` |
| terrain damage (10 every `60 / movementModifierActive` frames on modifier kind 1) | `Player_AccumulateTerrainDamage` (`include/player/terrain_damage.h`) |

## Unknowns

* What modes 3, 4 and 5 were meant to be (above); most state numbers are not measured.
* `movementModifierKind` (0x5B9), `movementMode46B`, `actionPhase488`/`actionActive489` (a
  terrain recovery path: `Player_BeginTerrainFacingAction`, `Player_ClampAlternateTerrainPosition`),
  `scriptStatus[1]` (shows the orbiting effect) are read, not understood.
* Monster code still reads the player through `struct SceneActorChasePlayer`
  (`include/scene/motion/scene_actor_chase_types.h`), a padded view of this struct's first 0x44
  bytes; `objects/pile_driver` has another (`PileDriverInteractionPlayer`).
