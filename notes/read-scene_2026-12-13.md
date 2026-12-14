# Lane read-scene, 2026-12-13

Slice: `src/scene/` and the headers only it uses. Branch `claude/wk-read-scene`, eleven
commits, pushed; no PR. Document: [docs/subsystems/scene.md](../docs/subsystems/scene.md).

## Hand-off

* Done: the shared structures first (the control-state views, `struct Bat`, the registry's
  drawable views, named constants), then names in collision, terrain, nav mesh, path, the
  registry manager and the default state-machine tables.
* The next session continues the placeholder names in ROM order:
  `scene_actor_base_commands.c`, `actor_utilities.c`, `pooled_actor_helpers.c`,
  `actor_particles.c`, then lifecycle and stimulus.
* Structural items still open:
  * `SceneActorPaletteTileView` (6 raw offsets);
  * `SceneActorChasePlayer`, a padded view of `struct Player` (5 findings);
  * `SceneActorCollision_ReadBodyField3C` / `34`, which have numbered names and raw offsets;
  * `Terrain_AreCellsConnected` (four gotos, `flags868`).
* The parked-constant count (165) is almost all inherited from one helper; see "For the
  Fable list".

## Numbers

Measured with `tools/readability.py --json`, the full run with lint. The `--no-lint` numbers
go stale after source edits (see below).

| | Before (origin/main 79c58aaec8) | After (9788c9a695) |
|---|---|---|
| Tree | 6,831 clean / 3,093 minor / 1,886 hard | 6,868 / 3,095 / 1,847 |
| `src/scene/` | 538 / 201 / 236 | 575 / 203 / 197 |
| `concessions.py --summary` | 3 errors, 5,016 warnings | 3 errors, 5,014 warnings |

* Moves in the slice:

  | From | To | Functions |
  |---|---|---|
  | hard | minor | 20 |
  | hard | clean | 19 |
  | minor | clean | 18 |

* Scene reasons, before and after:

  | Reason | Before | After |
  |---|---|---|
  | placeholder-name | 112 | 79 |
  | placeholder-field | 86 | 77 |
  | partial-type | 73 | 51 |
  | parked-constant | 165 | 165 |

* Checks: `make -j4` ends with `build/boktai3.gba: OK`. Every changed header was checked
  with `tools/header_dependents.py --check`; the largest, `scene_actor_registry.h`, has 617
  dependents and all of them match. `tools/portcov/judged.py --check` passes.

## Needs a change outside my slice (read this)

* **Edited outside the slice, needed for the build to match:**
  * `src/monsters/bat.c` (the monsters lane):
    * five member renames: `flags3D4`→`flags`, `parameter3DA`→`attackInterval`,
      `parameter3DC`→`maxElapsed`, `field3DE`→`roostGround`, `field3EA`→`previousGround`;
    * call sites of the 44 `Bat_*` renames;
    * no reformatting.
  * `include/monsters/bat.h`: rewritten as the single `struct Bat` layout (0x43C bytes, with
    a size check).
  * Shared headers changed (all dependents match, including the bosses and monsters units):
    * `scene_actor_registry.h`
    * `scene_actor_visibility.h`
    * `scene_actor_drawable_flags.h`
    * `scene_actor_status.h`
    * `scene_actor_reaction.h`
    * `scene_actor_control_phase.h`
    * `scene_actor_control_motion.h`
    * `nav_mesh.h`
    * the new `scene/motion/motion_subject.h`
* **For the monsters lane:**
  * Comments and declarations that still use the old `SceneActorControl_*` Bat names, in
    `bee.c`, `slime.c`, `lun.c` and `mummy_entry.c`. My scope rename touched them; I reverted
    those edits because those files belong to that lane.
  * `bee.c` still reads `SceneActorControlState.flags3D4`. Bee has its own `Bee.flags`;
    switching to it would retire the last user of that view.
  * The monster units still use `SceneActorRegistrySequenceDrawable` / `TileDrawable`. They
    could use the real drawable types as scene now does.
* **Should move:** the `Bat_*` units in `src/scene/actor/control/` (and `bat_flight.c`)
  belong with `src/monsters/bat.c`.
* **Cross-lane renames:**
  * `ContactCollider.unknown3C` is the attack power, read by `Collision_CalculateDamageResponse`.
    Renaming it touches bosses, monsters, link, objects and player.
  * `struct Player` at 0x24 embeds the 0x14-byte block that scene calls
    `SceneActorChaseTarget` (its position is at 0x30). The player lane should embed it, and
    `SceneActorChaseTarget` and `SceneActorMotionSubject` (the same layout) should become
    one type.

## Could not name

* `Bat.unknown3DB`, `unknown3ED` and `unknown404[0x18]` have no reader in the Bat's code.
  `clearedPosition` is only ever zeroed.
* `BAT_FLAG_GROUNDED` (1) is read by `Bat_UpdateHoverHeight`, but I found no writer
  (low confidence).
* `ContactCollider.unknown8` and `unknown47`.
* The script-marker pool `SceneActorControl_*` at 0x08066F90..0x08067C0C: what it is in play.
* The `gGameState->flags868` bits:
  * bit 1 is read as "the room is open to the sun", from `SceneActorRegistry_UpdateActors`
    and `AreaEffect_ScaleGainAtPosition`;
  * bit 2 gates the spawn-pair record;
  * none of this is measured.

## For the Fable list

* **`SceneActorChase_SetControl`'s `u32 mask = ~1`.** This is real steering: the ROM loads
  the mask before the flags word. Every plain `&= ~1` spelling mismatches. A bitfield gets
  the order right but narrows the access to a byte. The census charges a parked constant to
  every caller of the inline, so this one line accounts for most of scene's 165.
* **The census counts a cast from `void *` as a view-cast.** For example,
  `((struct Bat *)actor->base.context)->flags` is the one spelling of `Bat_OnAttackHit` that
  matches; a local variable or a helper both mismatch.
* **The Bat functions read `RoomActor.context` twice.** `Bat_CirclePlayer` and
  `Bat_UpdateScriptedReturn` do it, and so does the ROM. A second local (`entering`) keeps
  the reload visible; removing it mismatches.
* **Tooling.** `readability.py --no-lint` reuses cached linter data, so its numbers are
  wrong once sources change. Use the full run.
* **Tooling.** BSD `sed` on macOS ignores `\b`, so a rename that uses it silently does
  nothing. One commit message here described a rename that had not happened; the next
  commit applied it. Use perl or Python for word-boundary renames.
