# Readability lane read-helpers, 2026-12-13

Tags: #readability #phase3 #helpers

## Hand-off

* **Done.** Shared fixes 3 and 4 of `notes/readability-census_2026-12-13.md` where the real
  structure or the honest form could be found: the control-switch routine is one definition
  instead of six copies, the player cue stepper lost a parameter that only carried the constant 1,
  terrain cell lookups return `struct TerrainCell *`, the room actor's keyframe drawable has a type.
  Branch `claude/wk-read-helpers`, rebased onto main at 696f381973 (after the read-actorbase
  merge; the control helpers use its `controlEntered`/`controlFrame` names).
* **Checked.** Every unit that reaches a changed helper with `tools/check.py` before the rebase
  (124 control, 160 cue sequence, 115 terrain, 34 drawable-flag units), then `nice -n 10 make -j4`
  on the rebased branch: `build/boktai3.gba: OK`. `python3 tools/test_all.py` passed.
* **Not done.** The padded `SceneGraphicsActor` (bosses/count) and `SceneActorChasePlayer` views
  are unchanged: both overlay a shared struct (`StateActor`, `Player`) whose own layout disagrees
  with the view, outside this slice. What I found is below so the next lane can start there.
  `DisplaySequence_StepSprite` is unchanged: its parked constants are needed (below).
* **Next step.** `SceneGraphicsActor` -> `StateActor` reconciliation (table below), then
  `ContactSwarmSprite` -> `DisplaySequenceSprite` (same 0x2C layout), which lets the three sprite
  steppers become one.

## Numbers

Census (`tools/readability.py`), main at 696f381973 vs this branch rebased on it:

| | clean | minor | hard |
|---|---:|---:|---:|
| ROM functions before | 6,409 | 3,359 | 2,042 |
| after | 6,428 | 3,362 | 2,020 |

40 ROM functions moved: 18 minor->clean, 21 hard->minor, 1 hard->clean, none worse. The
raw-offset reason fell from 514 functions to 443; parked-constant is unchanged at 1,395 (the
steering is still there, now counted once per routine instead of once per copy). Measured first
on the pre-rebase base (cfc30d0ea0): 35 functions moved the same way, raw-offset 514 -> 443.

Linter (`tools/concessions.py --summary`): 3 errors, 4,991 warnings on main; 3 errors, 4,989
warnings on the branch (literal-local 1,469 -> 1,468, literal-param 2,846 -> 2,845). The 3
errors (grouping-loop) are on main already.

Two helper-level moves count against the branch and are honest: `PlayerCue_AdvanceCommand`
went minor -> hard because its first flip bit is now a visible `bit = 1` instead of a parameter
every caller fed 1; `MonsterInit_SetControl` went clean -> minor because it used to pass `~1`
through `MonsterInit_MaskControlFlags` (which the census does not count) and now inherits the
visible mask; `SceneActorTerrain_GetCell`/`_Width` went clean -> minor because the census
now sees the `(struct TerrainGrid *)gTerrainMap->cells` cast that `u8 *` arithmetic had hidden.

## Per helper

| Helper (callers) | Before | After | Callers checked | What remains and why |
|---|---|---|---|---|
| `SceneActorChase_SetControl` (457 uses) and its copies `Chase_SetCtl` (75), `SceneActorTerrain_InstallControl` (85), `SceneActorControl_Begin` (11), `MonsterInit_SetControl` (29), `SceneActorChase_SetTypedControl` (34) | six bodies, each with the parked `u32 mask = ~1` (one through `MonsterInit_MaskControlFlags(actor, ~1)`); two dead copies | one definition in `scene_actor_control_begin.h` (install + drop the queued control), the old names forward to it, dead copies removed | 124 units, all match | The parked mask. `pendingControlFlags &= ~1` (and `= ~1 & ...`, `~1u`, a bare local without the pointer) matches **none** of the 122 units: the ROM loads the mask between the address and the load in every copy. The two-step nesting (install, then reset) is load-bearing: as one flat body, 10 units (skeleton, golem, mummy, dog, ghoul families, `SceneActorReaction_UpdateRouteReturn`) change stack slots. `SetTypedControl` (typed pointer) is needed by bat_restore, golem_2, skeleton_main for the same reason. Callers still use five names; renaming them to one is mechanical and was left to avoid conflicts with the members lane. |
| `PlayerCue_StepSequenceEnded` (88) | went through `..._WithFirstFlipMask(owner, state, 1)` into `PlayerCue_AdvanceCommand(..., firstFlipMask)`; callers passed 1 or a variable equal to it (`display->kind`, `screamer->f1D6`, `entered`, `ended`, `phase`, `enabledBit`) | parameter gone; `bit = 1` is visible in the body; 12 call sites drop the argument; command read as `state->commands + DisplaySequence_GetIndex(state)` instead of a byte offset through `(u32)` | 79 units match | The two flip tests keep `bit` and `first` locals: the ROM keeps the bit in one register for both ANDs and copies it before `first &= flags` (it is a variable in the original, not a literal). `DisplaySequence_MaskCommand(cmd, 15)` stays: `*command & 15` breaks all 160 units. `state->commands + state->index` instead of `GetIndex` fails 2 (PoisonHand_Update, floor_traps: stack slots). |
| `PlayerCue_StepSequence` (113) | byte-offset command | `state->commands + state->index` | 91 units match | Same flip locals. As a call to `PlayerCue_StepSequenceEnded` (dropping the result) it fails 3 units (vanargand_parts, BouncingBomb_TickActive, Player_InitializeFromScript: stack slots from the unused `ended`), so it stays its own body. |
| `DisplaySequence_StepSprite` (51) | union read, `bit`, `first` | unchanged | 24 units, every variant fails all 24 | Plain `(flags & 1) != ...` loads the constant twice; `u8 flags = state->flags; u32 bit` with or without `first` lands the AND in the wrong register. The union read is part of the match. |
| `SceneActorTerrain_GetHeight` (36) | `((const u8 *)position)[4]`, `[0]`, cell as `u8 *` | `*(const u8 *)&position->z` (the slope offset is the coordinate's low byte), cell as `struct TerrainCell` | 115 units | `(u8)position->z` matches 76 of 79 (3 change stack slots). |
| `SceneActorTerrain_GetCell` (100 sites) | `u8 *`: `override + 4`, `cells + (cell * 4 + 12)`; callers read `*p & 15`, `((u16 *)p)[1]`, `*(u16 *)(p + 2)` | returns `struct TerrainCell *` (`&override->cell`, `&grid->cells[cell]`); callers read `->shapeAndHeight`, `->flags` | same 115 | `gTerrainMap->cells` is still `u8 *` in `struct EngineMap`, so the grid is reached by a cast. Typing that member as `struct TerrainGrid *` is the next fix (engine_map.h, outside this slice). `terrain_cell_override.h` had a second `TerrainCellOverride` (same layout, other names); it now includes the one in terrain_collision.h. |
| `ActorStatus_SetDrawableFlags` (24), `ActorStatus_ClearDrawableFlags` (23) | `(u8 *)actor->base.drawable + 0x20` as an `AnimSprite` | `struct SceneActorTileDrawable { AnimSpriteResource resource; AnimSprite sprite; }` (the 0x80-byte kind-1 drawable, as Bat_Init allocates it and `Anim_Step(drawable + 0x20, drawable)` uses it) | 34 units | The cast from `void *drawable` stays: the drawable is a tagged union on `drawableKind`. `&tile->sprite` must be taken as a pointer first (writing `tile->sprite.flags` folds to +0x28 and loses the add). `SceneActorRegistryTileDrawable` is a padded view of the same block (27 uses, other files). |
| `SceneGraphicsActor` view (bosses/count, 56) | padded | unchanged | - | See below. |
| `SceneActorChasePlayer` view (23) | padded | unchanged | - | See below. |

## Inline function or macro?

* **Control switch**: an inline function in the original. ~700 identical inlined copies, and
  the mask-first order is what a function whose clear step receives `~1` as a value produces; a
  macro writing `(a)->flags &= ~1` would load first. The nesting the ROM keeps (two steps) also
  says function calls, not text substitution.
* **Sequence steppers**: inline functions. The flip bit lives in a register shared by both ANDs,
  which is how an inlined parameter or local behaves, not a literal in a macro.
* **Terrain cell and height**: inline functions (or a real routine inlined): the override lookup
  is a real call, the rest is one shape in every copy.
* **Drawable flags**: plain code or a small inline; the sprite pointer is formed once, as a
  local or argument would be.

## SceneGraphicsActor: what it overlays

`SceneGraphicsActor` is `StateActor` (include/npc/story_character/state_actor.h) up to 0x344
plus the Count tail `SceneActorGraphics`. The fix is `struct CountActor { struct StateActor
base; struct SceneActorGraphics graphics; }` with StateActor gaining what the view knows. The
two disagree in places that need evidence first:

| Offset | SceneGraphicsActor | StateActor |
|---|---|---|
| 0x48 | `struct SceneActorBody body` | `bodyId, bodyFlags, bodyMode, bodyDirection, target, motion, angle, position` |
| 0xBC, 0xC0 | `hitStatRewardFlags`, `hitReactionFlags` | `unkBC[8]` |
| 0xC8, 0xCC | `playerDistances[]`, `playerBearings[]` (indexed per player) | `unkC8`, `requestedAngle` (9 uses) |
| 0x110 | `playerPositions[4]` | `playerPositions[1]`, then `savedFacing` (18 uses) at 0x114 and `receiver2` (66) at 0x118 |
| 0x174 | `u8 playerCount` | `u32 unk174` |
| 0x178, 0x1CC | `ContactCollider bodyCollider, overlayCollider` | `bodyDrawable[0x54]`, `StateActorOverlay overlayDrawable[1]` |
| 0x220, 0x240 | `AnimSpriteResource`, `AnimSprite animation` | `worldPosition` at 0x260 (= `animation.position`) |

The 0x110 conflict is the hard one: `SceneGraphicsActor`'s comment says setup stores each
player and then its position one slot later, so entries overlap.

## SceneActorChasePlayer: what it overlays

It is `struct Player` (player/player.h) viewed at 0x20..0x44: `flags` = `statusFlags`, `target`
(a `SceneActorChaseTarget` at 0x24 whose `playerIndex` at 0x2C is Player's
`movementRequestBlocked`, "also indexes player slot on teardown") and `cell` = `followTarget`
(0x40, "reset to the player's own contact object", read as a probe whose +6 is a polygon
index, like `ChaseRouteProbe.polygon`). The fix is to embed the target in `struct Player`
(`positionalEffectGroup`, `movementRequestBlocked`, `unk2D` and `position` become its members),
which renames `player->position` across the player code: a player-lane change.

## Needs a change outside my slice

* `struct EngineMap.cells` (objects/warp_circle/engine_map.h) as `struct TerrainGrid *`; then
  `SceneActorChaseTerrainGrid`, `ShadowTerrainGrid` and `SceneCell` can merge into
  `TerrainGrid`/`TerrainCell`. `Player_UpdateObjectPush.c` defines its own `struct TerrainCell`
  with other members.
* `ContactSwarmSprite` is a padded `DisplaySequenceSprite` (both 0x2C: flags, priority at 7,
  frame at 0x10, position at 0x1C); 266 uses in 206 files.
* Callers of the old control-switch names can be renamed to `SceneActorChase_SetControl`.
* The remaining `drawable + 0x20` sites (SceneActorBehavior_TickDrawableBlink, lun, bat, ivy,
  spider, centipede, axe, golem, octopus, ...) can use `struct SceneActorTileDrawable`.

## For the Fable list

* The control switch's mask: every copy in the ROM loads `~1` before the word it clears. In C
  that is a value the function received or computed first. The census counts the visible local
  as a parked constant in about 700 inlined copies, which is true; there is no form without it.
  Is a single documented helper with one visible parked constant an acceptable end state?
* Several helpers only match through pseudo numbering (stack slots move when a nested inline is
  flattened or a typed pointer becomes `void *`). That forces wrapper levels (`SetTypedControl`,
  `PlayerCue_StepSequence` as its own body) that a reader would not expect.
