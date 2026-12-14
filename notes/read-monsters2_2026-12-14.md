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
  * Mimic: measured, named, documented. Its flags, actions, controls and animation slots
    live in `include/monsters/mimic_states.h`, because the five Mimic actions at the end of
    `dog.c` cannot include `mimic.h`.
  * Ghoul: measured, named, documented. `bat_restore.c` was Ghoul code (only the Ghoul
    installs its functions). It is now `ghoul_reactions.c`, with its `Bat_*` functions and
    `Bat_LookupAnimationEntry` / `Bat_TickDelayedScript` renamed to `Ghoul_*`.
  * Bat: `bat.c` (only `Bat_Init` and `Bat_Create`) finished: keyword letters, named locals and
    categories, and `enum BatAction`. Measured with `staged-registry-bat`. The section points
    to scene.md, where the class is read end to end.
  * Bee: measured (staged spawn), named (`enum BeeBehavior`, `BeeControlKind`, `BeeFlags`; eight
    renames), documented.
  * Sword: the Sword task code moved out of `src/monsters/ivy/`. It sat there by placement
    only; the unit rules allow the move.
    * The tail of `ivy.c` (080F1C08..080F2700) is now its own unit,
      `src/monsters/sword/sword_task.c`, and its two `.rodata` arrays moved with it in
      `symbols/c_rodata.csv`.
    * The 17 other files moved with `git mv`. `child_group.c` and `ivy_child.c` became
      `sword_child_group.c` and `sword_child.c`.
    * `phase_object.h` went to `include/monsters/sword/`. The layout records
      (`source_dirs.csv`, `source_files.csv`, `header_dirs.csv`) were updated, and
      `reorg.py --apply` rewrote the old paths in four older notes. `--check` now reports 0
      paths, so `test_reorg` passes.
    * 69 functions in 080F1C08..080F757C were renamed to `Sword_*`.
    * `enum SwordTaskMode` was added.
    * Measured on Pirate Island, then documented.
  * The Ghoul enums moved from `ghoul.h` to a new `ghoul_states.h`. `ghoul_disc.h`, which
    includes `ghoul.h`, reaches about 10 units outside the Ghoul, so the census was suggesting
    Ghoul controls in Vorn and Dog.
  * Shared changes:
    * `SceneActorRegistry_GetTotalLinks`, formerly `SceneActorScript_GetManagerField62`.
    * `enum SceneActorWithdrawnStep`.
    * `DISPLAY_SPRITE_AFFINE`.
  * Harness: a new `covstage` command runs a recipe's staging without a port comparison.
* Next: fold `struct PhaseObject` into `struct SwordTask`. It is the same 0xDA4 bytes, but the
  per-entry substructures differ, and about 25 units would need rewriting. After that, the
  fixed task monsters.
* How I measured:
  1. Convert a portcov recipe to a harness script with `covstage` and a `probemem` line on
     the family's `X_OnUpdate`. The helpers are in `build/rm2` (`conv.py`, `ana.py`; not
     committed).
  2. Run `build/emu/harness`. Rebuild it with `make -f tools/emu/Makefile build/emu/harness`;
     the `tools/emu/harness` binary is stale.
* The Ghoul commit (8854934ec7) missed three tools that look functions up by name. This
  commit fixes them: `demake/pack.py` (`Ghoul_GetUp`) and
  `tools/portcov/cutscene_steps.py` (`Ghoul_UpdateDefeat`) failed. The third was
  `tools/pilot/tactics/ghoul.md`.
* Gotcha: `tools/check.py` exits 0 and prints "agbcc failed" when the unit does not compile.
  Grep for a `MATCH (` line, not just for "error".

## Numbers

`tools/readability.py --list --class all src/monsters` and `tools/concessions.py --summary`.

| | Before (session start) | Now |
|---|---|---|
| crow.c | 11 clean / 14 minor / 15 hard | 18 / 13 / 9 |
| crow + axe + centipede (touched by the attack renames) | 102 / 80 / 69 | 111 / 78 / 62 |
| mimic.c | 16 / 8 / 12 | 20 / 5 / 11 |
| dog.c (with the five Mimic actions) | 25 / 15 / 33 | 24 / 18 / 31 |
| bat.c | 0 / 1 / 1 | 1 / 0 / 1 (Bat_Init: steering warnings and the raw palette offsets; the typed drawable headers clash with bat.c's local prototypes) |
| ghoul (ghoul.c, ghoul_states.c, ghoul_reactions.c formerly bat_restore.c) | 19 / 14 / 20 | 20 / 13 / 20 |
| bee.c | 20 / 13 / 12 | 21 / 12 / 12 |
| ivy + sword (the move) | 33 / 83 / 27 | 33 / 83 / 27 |
| **all of src/monsters** | **659 / 487 / 430** | **674 / 483 / 419** |
| Linter | 3 errors, 5,006 warnings | 3 errors, 5,005 warnings |

The final census covers all of `src/monsters`, by address, after `make`. It shows these moves:

| Move | Functions |
|---|---|
| hard to clean | 2 |
| hard to minor | 9 |
| minor to clean | 14 |
| clean to minor | 1: `Dog_UpdateGetUp`, a false positive (see the Fable list) |

Moves in those three families: hard to clean 1, hard to minor 6, minor to clean 8, none
worse. Read the census after a build: the parked-constant findings come from build
evidence, and a census taken on stale objects undercounts them. Most of Crow's remaining
hard functions are rated hard only because a constant control kind is parked in a
`SceneActorChase_SetControl` argument, plus one view-cast of the drawable.

## Measured

* Bee: no room script places one, so `build/rm2/bee_stage.py` spawns it with `chara E131`
  through `covblock` in bank room 0063, then probes `Bee_Update`. It measured the
  wander / wind-up / dive / recoil / hover / flee cycle. Hits, the defeat and the anchor route
  were not reached.
* Sword: `pirate-island-sword` (save 0041), `probemem` on `Sword_UpdateTask`. It measured
  modes 0, 4 and 5 and the five `update` steps. Modes 1, 2, 3 and 7, damage and the defeat are
  from the code only.

* Ghoul: `pilot-white-forest-ghoul` (save 0029), `probemem` on `Ghoul_Update`: the walk,
  the alert, the gate pursuit, disc throws and the defeat. The downed, rise and revival
  sequences were not reached.

* Mimic: `pilot-screamer-mimic` (wake and leaps) and `staged-registry-mimic` (defeat), save
  0042, `probemem` on `Mimic_OnUpdate`. The give-up and the return home were not reached.

* Crow: `staged-registry-crows`, save 0042, `probemem` on `Crow_OnUpdate`. Full results are
  in the doc's Crow "Measured" section. Hits and defeat were not reached: the staged script
  zeroes health.

## Could not name

* The Sword task's `field*` members and the `PhaseObject` / `SwordTask` name disagreements.
  These belong to the fold.
* Bee route flags 1 and 4. `Bee_UpdateMovementStop` (the hit stagger) and
  `Bee_ReturnToPlayerWhenStopped` (action 0) were not seen.

* `Mimic.timer` (only zeroed) and `unknown65F`; who enters Mimic action 8.
* Status bit 0x10, which the Mimic and the Spider read as "landed", is not named in `RoomActor`.

* `Crow.field3EE` and `field3EF`: only zeroed. The Bat, which is also 0x43C bytes, keeps
  `fadeFrame` at that offset.
* `Crow.unknown3E5` and `unknown404`.
* Cell flag 2 in `Crow_RiseBeforeDive`'s 0x42 test (0x40 is `TERRAIN_CELL_BLOCKS_MOVEMENT`).

## Needs a change outside my slice

* `SceneActorChase_ResetMotionControl` (`include/scene/actor/scene_actor_control_begin.h`)
  parks `~1` in a local, and the census charges that literal-local to every caller of
  `SceneActorChase_SetControl`. One fix in the shared header would move several functions
  in every family from hard to minor.
* `Crow_Update` (like the Ghoul and Bat recoveries) reaches `Player` +0x24 through
  `struct SceneActorChasePlayer` and a raw offset. That is the player lane's struct.
* `Crow_Dive` copies the player position through a `(struct ContactPosition *)` view:
  `Player.position` is a `SceneVec`, and a field-by-field copy does not match.

## For the Fable list

* A new enum used in an argument position (`SceneActorTerrain_EnterState`'s state, a control
  kind) makes the census suggest it for every literal in that position in other units, so
  their ratings get worse.
  * I fixed the real cases: Mummy and Bee now use `SCENE_ACTOR_STATE_ACTIVE`.
  * I moved the Ghoul enums into a header only the Ghoul units include.

* The Ghoul's hard functions are hard for view-casts of `group.route`
  (`ChaseRouteProbe *`), the `pad`/`field5C6` placeholders in `SceneActorChaseGroup` (shared),
  and parked constants. New zero-valued enums (`GHOUL_BEHAVIOR_AIMED_DISC`,
  `GHOUL_CONTROL_STAND`) draw "magic-number 0" suggestions for every 0 in those roles,
  including those that are not Ghoul actions (state 3's behavior 0).

* The Mimic's parked constants (`Mimic_IsReturningHome`, `Mimic_PlayLeap`, `Mimic_PlayDrop`,
  `Mimic_ReturnAfterHit`, `Mimic_GiveUpWhenGateExpires`, `Mimic_IsTargetGone`,
  `Mimic_RouteToTarget`): each plain form was tried alone and none matches (the ROM loads the
  constant first).
* `tools/readability.py` "magic-number" counts every enum anywhere in a unit's include
  closure, wherever it is included. Including `mimic_states.h` just above the Mimic part of
  `dog.c` marks `Dog_UpdateGetUp`'s `ClearBits(&motionFlags, 1)` as
  `MIMIC_FLAG_RETURN_HOME` (clean to minor). The fix is position-aware includes in the facts.

* `Crow_UpdateHeight` keeps a `goto`: the goto-free form shares a different tail and does not
  match.
* `Crow_RecoverFromDisplacement` clears motion flag 0x20 through
  `SceneActorReactionMotionFlags`: the plain `&= ~0x20` loads the constant first.
* `Axe_InitColliders`' extra body colliders read through three accessors. The plain reads
  spill in a different order.
