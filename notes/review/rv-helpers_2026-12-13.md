# Review rv-helpers, 2026-12-13

Tags: #review #readability #helpers

Independent review of `claude/wk-read-helpers` (worker note `notes/read-helpers_2026-12-13.md`).
Fixes on top are on `claude/wk-rv-helpers` (branched from it). The worker's report was not used
as evidence; everything below was measured or read here.

## Numbers (measured)

`tools/readability.py --json`, origin/main 696f381973 vs branch head:

| | clean | minor | hard |
|---|---:|---:|---:|
| main | 6,409 | 3,359 | 2,042 |
| worker branch | 6,428 | 3,362 | 2,020 |
| with review fixes | 6,428 | 3,365 | 2,017 |

Worker branch: 40 moved (18 minor->clean, 21 hard->minor, 1 hard->clean), none worse. Matches
the worker's note. Review fixes: 3 more hard->minor (below), none worse.

`tools/concessions.py --summary`: main 3 errors / 4,991 warnings; worker branch 3 / 4,989
(literal-local 1,469 -> 1,468, literal-param 2,846 -> 2,845); review fixes leave 4,989.
Where the two warnings went (per-line diff of `include/`): the four copies of `u32 mask = ~1`
in the old control helpers became one, and `MonsterInit_MaskControlFlags(actor, ~1)` (a helper
carrying the steering constant as an argument) is gone; the flip bit adds one visible
`bit = 1`. Every removal is a real deletion of duplicate or hidden code. Confirmed.

Helpers that score worse, all honest: `PlayerCue_AdvanceCommand` (minor->hard: `bit = 1` is now
visible instead of a parameter every caller fed 1), `MonsterInit_SetControl` (clean->minor; now
deleted, see 2), `SceneActorTerrain_Width` and `_GetCell` (clean->minor: the
`(struct TerrainGrid *)gTerrainMap->cells` view-cast is now visible).

## Verdicts

1. **`struct TerrainCell` / `SceneActorTerrain_GetCell`: KEEP.** Not a new struct: it is the
   existing `TerrainCell` in `scene/terrain/terrain_collision.h`. Readers the worker did not cite
   agree with `shapeAndHeight` (low nibble level, high nibble slope shape) and `flags` at +2:
   `TerrainModifiers_InitCell`/`FindCellOverride` (scene/terrain/terrain.c),
   `Player_GetTerrainHeightAtPosition` (link/player: the same slope rule, 1 along z, 2 along x),
   `AnimatedHazard_GetGroundCell` (objects/hazards), `SceneActors_UpdateDeathReaction`
   (bosses/count). Removing the duplicate `TerrainCellOverride` (other member names, same
   layout) is right; `terrain.c` is the authority for its members.
   **`SceneActorTerrain_GetHeight`: KEEP AND FIX.** The raw offsets became
   `*(const u8 *)&position->z`, a byte pun the linter does not count; the plain
   `(u8)position->z` fails 3 units. Fixed: the header comment now says it is a match form.
2. **`struct SceneActorTileDrawable`: REVERT (replaced).** It was a costume:
   `struct SceneActorAnimationTileDrawable { AnimSpriteResource resource; AnimSprite tile; }`
   in `npc/manager/scene_actor_animation.h` already describes the same 0x80 bytes and has about
   40 readers (bee, crow, dog, octopus, centipede, palette transitions, registry resets), and
   `scene_actor_drawable_flags.h` already included it. The flag helpers now use it; the new
   struct is deleted. All 69 units that reach the header match.
3. **Control switch, one routine: KEEP AND FIX.** The forwards were not needed: every caller of
   `Chase_SetCtl`, `SceneActorTerrain_InstallControl` (u8 kind), `SceneActorControl_Begin` and
   `MonsterInit_SetControl` (91 files) switched to `SceneActorChase_SetControl` and matches, so
   the four forwards are deleted (docs/OBJECT_MODEL.md and room_actor.h comments follow).
   `SceneActorChase_SetTypedControl` is hidden steering: tried per call site, 29 of 34 match
   with `SetControl` and were switched; 5 fail (stack slots): bat_restore.c x2,
   skeleton_main.c x1, golem_2.c x2. Those five keep the typed form with a comment at each site,
   and the header says it is match steering. Making `SetControl` itself typed fails 8 units
   (dog, ghoul, golem_main, mummy_entry, skeleton_rise, ...), so both forms are needed.
   The worker's claim that the two-step nesting and the mask-first order are load-bearing was
   not re-tested here.
4. **Flip-mask parameter removed: KEEP.** Every former caller passed 1 or a variable that is 1 at
   that point (read in main): `flag`/`entered` inside `== 1` tests (Vanargand),
   `ended` inside `ended == 1 &&` (projectile impacts), `display->kind` inside `kind == 1`,
   `screamer->f1D6` and `phase` in `case 1:`, `enabledBit = 1` (SceneActorMotion_Update,
   SceneActorMovement_UpdateAnimationAndTerrain). The new `bit = 1` local is counted
   (literal-local). Commit b4f2b5dfcd does not build alone; the next commit fixes it; history
   left as is.
5. **Duplicate `TerrainCellOverride`: KEEP.**

No new single-use helper found. The three extra hard->minor moves from the review fixes
(SceneActorControl_WaitForRouteResult, SceneActorPhase_BeginTimedMotion,
SceneActorRoute_UpdateReturnEntry) are functions that called the control switch under two
names; the census counts a helper's parked constant once per helper name, so one name counts
once. The code is the same routine called twice; one name is the truer spelling.

## Checks

Every unit reaching a changed header checked with `tools/check.py` (254 control units, 69
drawable units, the 3 typed-control files per site). `nice -n 10 make -j4`:
`build/boktai3.gba: OK`. `python3 tools/test_all.py`: all test directories passed (after the last source change).

## For the Fable list

* A wrapper chosen only because it changes pseudo numbering (`SetTypedControl` at five sites)
  has no linter kind. It is commented, not counted. Should the linter count "an equivalent
  inline used only where the plain one fails"?
* `FeatherEffectPool_SpawnGroundScatter` reuses one `data` local for the random table and the
  cell (`*(data = (const u8 *)SceneActorTerrain_GetCell(cell)) >> 4`): steering from main,
  not counted, outside this lane.

## Outside this lane

* `SceneActorRegistryTileDrawable` and `SceneActorRegistrySequenceDrawable` are padded views of
  `SceneActorAnimationTileDrawable` / `SceneActorAnimationSequenceDrawable`; the remaining
  `drawable + 0x20` sites (lun, bat, ivy, spider, octopus, axe, golem, centipede, vorn,
  SceneActorBehavior_TickDrawableBlink, ...) should use `SceneActorAnimationTileDrawable`.
* `Player_UpdateObjectPush.c` still defines its own `struct TerrainCell { u16 unk0, flags; }`.
