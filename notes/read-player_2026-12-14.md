# read-player, 2026-12-14

## Hand-off

Branch `claude/wk-read-player` (from origin/main c7db374ab3, batch 163). One agent, no PR.
Done: the structural work the brief put first (one `struct Player`: the scene body embedded at
0x24, the surface track at 0x284, `PlayerSceneBody` deleted, `SceneVec` folded into
`ContactPosition`), the Player offset fields with readers, the state and trance members, eight
function renames, all measured where the name is a claim, and `docs/subsystems/player.md`.
Not done: the ROM-order pass over numbered callees (94) and placeholder names (76) in
`src/player/`; the monsters' `SceneActorChasePlayer` view. Next step for a successor: start that
pass at the top of `python3 tools/readability.py --list src/player`, using the measurement setup
below (it takes minutes).

## Census and linter

| | clean | minor | hard |
|---|---|---|---|
| before (origin/main c7db, `readability.py src/player`) | 427 | 268 | 79 |
| after (this branch) | 475 | 232 | 67 |

`concessions.py --summary`: 3 errors, 5,006 warnings before (origin/main c7db, measured in an
export of that tree) and after; `src/player include/player`: 0 errors, 194 warnings before and
after. No warning moved. agbcc warnings over the whole tree (my `errs.py`, every C file compiled
with line markers): 1,141 before, 1,074 after; no new warning (the fall is incompatible-pointer
warnings that the one vector type and the embedded body removed).

## What changed and why it is true

1. **`struct Player` opens with `struct SceneActorBody body` at 0x24** (rv-read-scene2's
   finding). `positionalEffectGroup` = `body.id`, `movementRequestBlocked` = `body.mode` (it is
   the player index: `gPlayers[body.mode] = p`, collider masks `1 << body.mode`; objects pass 7),
   `facingAngle` = `body.direction`, `position`, `velocityX/Z` = `body.motion.x/z`,
   `followTarget` = `body.movementProbe`, `visualState` = `body.sprite`, `activeAnimation` =
   `body.keyframeDisplay`. Every unit in the tree matches (`make`). Width notes: collider ids are
   u16 in `Collider_Init` (two local prototypes said s32; now `u16 id`, as engine.h has it); the
   two calls of `Projectile_SetEntryDirection` from the gun code sign-extend the direction, so
   their prototypes take `s8 direction` (the callee's own body casts `(s8)direction`; its
   definition in `src/effects` still says `u8`: outside my slice).
2. **`struct SceneVec` folded into `struct ContactPosition`.** Same four s16; the player's
   position had one name and every body's another, so the fold could not compile without
   either 84 casts or one type. 667 lines in 266 files; `make` OK. `SceneVec_Copy` stays (it is a
   helper name, not a type).
3. **`struct SurfaceTrack surface` at 0x284** (moved to its own header
   `include/scene/terrain/surface_track.h` so player.h does not pull in engine.h):
   `movementContactFlags` = `blocked`, `storedTerrainCell` = `previousCell`,
   `recoveryTerrainCell` = `cell`, `velocityScaleAxis` = `shape`, `movementStatus` = `flags`.
4. **`PlayerSceneBody` deleted**; scene and link code take `&gPlayers[n]->body` (the chase
   target is still the `SceneActorChaseTarget` prefix view, with one cast per site).
5. **Effects 0x744..0x7FC**: each graphics pointer belongs to the effect after it (the old
   `PlayerTimedEffect.pairedGraphics` was the directional pair's, `PlayerPairedEffectTail.
   orbitGraphics` the orbiting effect's). Now `timedEffect`, `directionalPair[2]` (the init loop
   walks the two sprites), `directionalPairRequested` (set per frame by `Player_UpdateObjectPush`),
   `orbitingEffect`.
6. **`controlFlags`** (was `resetValue41A`) with `enum PlayerControlFlag` from its one consumer,
   `Player_ApplyControlPresentation`; every literal argument of `Player_Add/GetControlFlags`
   uses it. Flag 8's collider bit 4 is not understood ("SUSPEND_COLLIDER" says what the code does).
7. **`modeChangePending` / `pendingActionMode`** (were `actionLatch464/465`). Measured: poking
   both to 1 made `actionMode` 1 two frames later and cleared the request.
8. **`shadowEnabled`** (was `resetState740`), `Player_EnableShadow` / `Player_DisableShadow`
   (were `Player_SetScriptToggle` / `_ClearScriptToggle`): the consumer enables or disables the
   actor shadow; Ratatosk's shadow puppeteer is the caller. Code reading (medium), not measured.
9. **`state`, `statePhase`, `stateFrame`, `Player_SetState`** (were `tetherMode`, `tetherPhase`,
   `tetherFrame`, `Player_SetTetherMode`; 171 files). Measured state numbers in the doc.
10. **Trance gauge**: `tranceCharge` / `tranceCells` / `tranceTime` (were `statHundredths`,
    `statWhole`, `statusValue`), `tranceUnlimited`, `Player_AddTranceCharge`,
    `Player_DrainTranceCharge`, `Player_DrainTranceTime`; `enum PlayerActionMode` 0-2. Measured.
11. **`Player_BeginDefeat`** (was `Player_EnterKindFour`), **`Player_ApplyFrameDamage`** (was
    `PlayerContact_ApplyTerrainDamage`), **`Player_EnterState`** (was `ActorSequence_Begin`) with
    `stateEntered` (was `unk45C`). Defeat and the Judgment revival measured.
12. **`enum PlayerKind`** (1 controlled, 2 scripted, 4 defeated; all three measured) in 34
    files; **`Player_BeginScriptedControl`** (was `Player_EnterKindTwo`, 53 callers) and its
    `scripted*` members (were `kindTwo*`). The port-coverage recipes and observer follow the
    `state`/`statePhase` and `scripted*` renames (`judged.py --check` passes).

## Measurements (all with `tools/emu/harness`, scripts in my build dir, not committed)

* Boot: ShinBok2 with the first 19 lines of `tests/save_menus_field.txt`; bank saves with
  `wait 1130, tap START, wait 120, tap A, wait 200, tap A, wait 1200` (0012 also needs about 25
  A taps for a dialogue). `save ingame` there, then `loadstate` per experiment.
* `probemem pu 815F0D0 r0+OFF:SIZE ...` on `Player_Update` reads the player each frame.
* States: B swing 3 (phases 0-5, 19 frames), A tap 7, L with full gauge 0x0A then actionMode 1
  (screenshots: Black Django), hold A in that mode 0x0C, walking 1, standing 0.
* `tranceTime` 4000, falling 3 a frame; `tranceCharge` 1000 -> 0 and `tranceCells` 10 -> 0 on
  the transformation's phase-4 frame.
* Walking: x +8 a frame on a diagonal (speed 12).
* `kind` 2 in bank 0009's entrance cutscene (no movement), 1 in the field.
* Defeat: bank 0012, life 1 + 5 pending -> kind 4, state 0x1F, GAME OVER; ShinBok2 the same ->
  Judgment tarot used, life refilled.
* Caution: my first reading of the trance (poking `pendingActionMode` 1 and 2) showed sprites I
  could not identify; only the L-button run is used as evidence.

## Mechanical renames outside the slice (forced by the struct change)

src/npc (the reviewer's lane): `kuro/Kuro_UpdateTargetFacing.c`,
`manager/SceneActorManager_Init.c`, `manager/SceneActorManager_Update.c`,
`manager/scene_actor_animation.c`, `otenko/Otenko_CommandFromScript.c`,
`story_character/SceneCharacter_DispatchCutsceneCommands.c`,
`story_character/SceneCharacter_IsTargetNearAndFacing.c` (player member renames and SceneVec ->
ContactPosition only). Also bosses, monsters, objects, effects, ui, scene, link, minigames:
`player->position` -> `player->body.position` and the type rename (see the first commit's file
list), and `PileDriverInteractionPlayer.tetherMode` -> `state`.

## Final checks

`make -j4`: build/boktai3.gba OK at every commit. `tools/test_all.py` passes, after a fix:
the Studio experiments named `gPlayers[0]->position`, now `->body.position` (tools/studio/experiments,
tools/recorder/README.md, tests/tools/test_studio_experiments.py). `portcov/judged.py --check` passes.

## Could not name

* `movementMode46B` (0x46B): passed to the cue effect calls in `player_cue_actions.c` and compared
  with 5 in `Player_UpdateCameraOffset`; its values were not observed.
* `actionPhase488` / `actionActive489`: a terrain-recovery path (set by
  `Player_BeginTerrainFacingAction` and `Player_ClampAlternateTerrainPosition`, cleared by the
  recoil updates); the cells involved are those with the status-13 terrain flag. Not reproduced.
* `movementModifierKind` 1/2/3 and `movementModifierActive`: kind 1 damages (10 every
  `60 / active` frames), kind 2 slows walking to 8; which terrain sets them was not found.
* `scriptStatus[1]`: shows the orbiting effect; not seen set.
* Action modes 3-6.

## Needs a change outside my slice

* `struct SceneActorChasePlayer` (19 monster files, `include/scene/motion/scene_actor_chase_types.h`)
  is still a padded view of `struct Player`; now that `Player.body` exists the monster code can
  read `gPlayers[n]->body` and `((struct SurfaceTrack *)gPlayers[n]->body.movementProbe)->cell`.
  Typing `SceneActorBody.movementProbe` as `struct SurfaceTrack *` would remove that cast.
* `SceneActorChaseTarget` is the first 0x14 bytes of `SceneActorBody` (`playerIndex` = `mode`);
  folding it changes the tracking target's type in scene and monster code.
* `PileDriverInteractionPlayer` (`include/objects/pile_driver/pile_driver_interaction.h`) is
  another padded Player view.
* `Projectile_SetEntryDirection`'s definition (`src/effects/projectiles/projectile/
  projectile_config.c`) takes `u8` and casts to `s8`; `s8 direction` would match its callers.
* `SceneActorBody.mode` is the player index for players and 7 for objects; a scene-lane name.

## For the Fable list

* Folding `SceneVec` into `ContactPosition` touched 266 files in every lane. It is the honest
  consequence of the embed (one vector type), but it will conflict with any open branch that
  edits a line naming `struct SceneVec`; the fix in a conflict is the same substitution.
* `PlayerControlFlag` names come from one consumer function; bit 8's collider flag 4 has no
  documented meaning, so `SUSPEND_COLLIDER` names the mechanism, not the purpose.
