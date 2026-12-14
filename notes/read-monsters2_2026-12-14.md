# Lane read-monsters2, 2026-12-14

Slice: the monster families the first pass left: Crow, Mimic, Ghoul, Bee, Bat, Sword (under
`src/monsters/`), plus the scene review's requests to the monsters side. Branch
`claude/wk-read-monsters2`, pushed after each family; no PR. Document:
[docs/subsystems/monsters.md](../docs/subsystems/monsters.md).

## Hand-off

* Done:
  * The scene requests (`notes/read-scene2_2026-12-14.md`, end):
    * `RoomActor.field9E/A2/A4` are now `bodyPower`, `bodyAttributes` and `bodyWeakness`,
      measured on a Crow.
    * `attacks.*` is now `power`, `knockback`, `invincibilityFrames` and `attributes`.
    * `axe.c` is off the numbered readers. Three named body accessors remain for
      `Axe_InitColliders`; why is in `scene_actor_collision.h`.
    * Route `unknown3` already had a name: `waitTimer`, from commit 1b084e725e.
  * Crow: measured, named, documented.
  * Shared changes:
    * `SceneActorRegistry_GetTotalLinks`, formerly `SceneActorScript_GetManagerField62`.
    * `enum SceneActorWithdrawnStep`.
    * `DISPLAY_SPRITE_AFFINE`.
  * Harness: a new `covstage` command runs a recipe's staging without a port comparison.
* Next: Mimic, Ghoul, Bee, Bat, Sword, in that order.
* How I measured:
  1. Convert a portcov recipe to a harness script with `covstage` and a `probemem` line on
     the family's `X_OnUpdate`. The helpers are in `build/rm2` (`conv.py`, `ana.py`; not
     committed).
  2. Run `build/emu/harness`. Rebuild it with `make -f tools/emu/Makefile build/emu/harness`;
     the `tools/emu/harness` binary is stale.
* Gotcha: `tools/check.py` exits 0 and prints "agbcc failed" when the unit does not compile.
  Grep for a `MATCH (` line, not just for "error".

## Numbers

`tools/readability.py --list --class all src/monsters` and `tools/concessions.py --summary`.

| | Before (session start) | After Crow |
|---|---|---|
| crow.c | 11 clean / 14 minor / 15 hard | 18 / 13 / 9 |
| crow + axe + centipede (touched by the attack renames) | 102 / 80 / 69 | 111 / 78 / 62 |
| Linter | 3 errors, 5,006 warnings | 3 errors, 5,005 warnings |

Moves in those three families: hard to clean 1, hard to minor 6, minor to clean 8, none
worse. Read the census after a build: the parked-constant findings come from build
evidence, and a census taken on stale objects undercounts them. Most of Crow's remaining
hard functions are rated hard only because a constant control kind is parked in a
`SceneActorChase_SetControl` argument, plus one view-cast of the drawable.

## Measured

* Crow: `staged-registry-crows`, save 0042, `probemem` on `Crow_OnUpdate`. Full results are
  in the doc's Crow "Measured" section. Hits and defeat were not reached: the staged script
  zeroes health.

## Could not name

* `Crow.field3EE` and `field3EF`: only zeroed. The Bat, which is also 0x43C bytes, keeps
  `fadeFrame` at that offset.
* `Crow.unknown3E5` and `unknown404`.
* Cell flag 2 in `Crow_RiseBeforeDive`'s 0x42 test (0x40 is `TERRAIN_CELL_BLOCKS_MOVEMENT`).

## Needs a change outside my slice

* `Crow_Update` (like the Ghoul and Bat recoveries) reaches `Player` +0x24 through
  `struct SceneActorChasePlayer` and a raw offset. That is the player lane's struct.
* `Crow_Dive` copies the player position through a `(struct ContactPosition *)` view:
  `Player.position` is a `SceneVec`, and a field-by-field copy does not match.

## For the Fable list

* `Crow_UpdateHeight` keeps a `goto`: the goto-free form shares a different tail and does not
  match.
* `Crow_RecoverFromDisplacement` clears motion flag 0x20 through
  `SceneActorReactionMotionFlags`: the plain `&= ~0x20` loads the constant first.
* `Axe_InitColliders`' extra body colliders read through three accessors. The plain reads
  spill in a different order.
