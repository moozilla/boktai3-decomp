# namereview: independent review of the 805 batch-63 ROM table names

## Hand-off

Branch `claude/wk-namereview` (pushed, no PR). Scope: the 805 `gUnk_08...` tables named in
PR 1175 by names-a (first 402 by address, `Prefix_Thing`) and names-b (last 403, `gPrefixThing`).

* **Reviewed:** 101 tables (every 8th by address, entries 0, 8, ..., 800). Rates below.
* **Convention unified:** 386 names-a names renamed `Prefix_Thing` -> `gPrefixThing` (scripted,
  whole-word, `src include tools docs symbols`; `docs/history` and `notes/` untouched).
  Library names (librfu, fdlibm, EEPROM, newlib `_impure_ptr`) keep their original spelling.
* **Corrected (misleading):** 19 names: the 15 `*SparkVelocity` vectors are
  `SparkParticle_Spawn`'s per-axis spread (`*SparkSpread`, docs/SPARK_PARTICLE.md);
  `gArmorOrbitColliderOffsets` -> `gArmorOrbitColliderRadii`; `gVanargandSingleHalfChoices` ->
  `gVanargandSingleHalfMasks`; `gPlayerLinkKindHandlers` / `gPlayerHalfChargeLinkKindHandlers`
  are indexed by movement mode -> `gPlayerLink{Full,Half}ChargeMovementHandlers`.
* **Improved (vague):** 8 names: Hresvelgr behavior sequences A-D -> healthy / wounded cycles and
  their contact responses (sized arrays); `gTitleDisplaySongs` -> `gTitleSeasonalSongs`;
  `gLinkSessionSlotValuesA/B` -> `gLinkSessionBaseStats` / `gLinkSessionBoostedStats`;
  `gWirelessConnectGameIds` -> `gWirelessAcceptedSerialNos` (librfu LMAN accepted serial list).
* **Typed:** 76 tables got a real element type:
  31 armor animation request tables (`struct ArmorAnimationRequest` moved from `armor_motion.c`
  into `scene_combat_actor.h`, with one extern per table there instead of per-file `u32[]`);
  25 collider / offset / spread vectors (`u8[]`/`s32[]` -> `struct ContactPosition`, passed by
  address); 11 monster callback tables (`u8[]` -> `void *[]`, which removed five
  incompatible-pointer warnings and five `(void **)` casts); 5 extra script command tables
  (`const u8[]` -> `SceneActorCommandHandler const[]`); the interrupt handler template (13 function
  pointers); the wireless serial list (`u16`); Hresvelgr behavior arrays sized.
* **Verified:** every touched unit with `tools/check.py` (all MATCH; data addresses come from
  `symbols/data.csv`, nothing moved). agbcc diagnostics compared before/after for the retyped units:
  no new warning. clang-format: no touched file got worse than `main`.
  End of run: `make disasm`, `subsystems.py --regroup`, `make -j4` -> `build/boktai3.gba: OK`.
* **Not done:** the walk through the unsampled tables was not completed name by name. I scanned all
  805 names and notes and fixed the categories above; the vague names listed under "Left for a
  successor" remain. Callback tables still declared `u32[]` for `Callback_InvokeActor` are untouched
  (names-b's note: retype once that dispatcher has a typed prototype).

**Next step for a successor:** the vague list below, then retype the `u32[]` callback tables.

## Convention: `gPrefixThing`

The repo uses one convention for global data, and it is `g` + CamelCase:

* ROM data named before batch 63: all 17 non-library ROM data symbols in `build/boktai3.elf` are
  `gName` (`gSongTable`, `gScriptText`, `gEventBytecodePtrs`, `gBouncingObjectStateCallbacks`,
  `gLunRouteProgressRates`, the pokeemerald m4a tables `gFreqTable`, `gCgb3Vol`, ...), as are the
  13 named rows already in `symbols/data.csv`.
* RAM data: 498 of 499 names in `symbols/ram.csv` are `gName`.
* CLAUDE.md's `Prefix_Action` rule is for functions ("Name functions `Prefix_Action`"); neither it
  nor `docs/REPORT_SUBSYSTEMS.md` gives a different rule for data. names-a carried the function
  rule over to data; names-b followed the data precedent. The data name keeps the object prefix
  inside the CamelCase (`HresvelgrMotion_Counts` -> `gHresvelgrMotionCounts`), so the grouping is
  not lost.

A smaller inconsistency remains in suffixes: callback tables end in `Handlers` (180), `Callbacks`
(34) or `Updates` (10). names-a used `StateCallbacks`, names-b `StateHandlers`; both predate the
batch in hand-named tables, so they were left alone.

## Review of the sample

Each sampled table was judged from the functions that read it (`src/`), against its notes in
`symbols/data.csv`.

| | names-a (51) | names-b (50) | all (101) |
|---|---|---|---|
| correct and specific | 41 (80%) | 38 (76%) | 79 (78%) |
| correct but vague | 8 (16%) | 10 (20%) | 18 (18%) |
| misleading or wrong | 2 (4%) | 2 (4%) | 4 (4%) |
| inconsistent with the unit's prefix or siblings | 0 | 1 | 1 |

Better than "20 minutes per 400 tables" suggests: most tables have one reader whose
function name already says what the table is for, and both workers named from it. The weak
spots are systematic rather than random:

* **Misleading, sampled:** `MuspellHead_HitSparkVelocity`, `Screamer_HitSparkVelocity` (the vector
  is the spark spread, not a velocity: the reader stores it in a local field called `velocity`,
  which is where the name came from; the whole family of 15 was wrong), `gArmorOrbitColliderOffsets`
  (radii), `gPlayerHalfChargeLinkKindHandlers` (indexed by movement mode; the sibling
  `gPlayerLinkKindHandlers` had the same error).
* **Vague, sampled:** names that encode an index or an offset instead of a meaning:
  `Nidhoggr_Part1ColliderOffset`, `Nidhoggr_FirstRangesPart1Bounds`,
  `SceneEffect_RecoilOffset4Mirrored`, `gSceneActorStepTableKind2`, `gActorVariantValuesKind1`,
  `gHresvelgrBehaviorSequenceB`, `gOctopusCallbacks294`, `gSceneActorCallbacks290`; names that echo
  the reading function (`ActorController_LayeredMidNoSoundAnimations`,
  `ActorController_PaletteTransitionAnimations`); and a few that stop at the container
  (`gTetherActorKindLimits`, `gMummyEffectPatternArguments`, `gPaletteTransitionChainEntries`,
  `gSceneActorControlTravelProfiles`, `gWeaponCueRecords` declared as two different structs in
  different units, `Wireless_ConnectGameIds`, `Vanargand_SingleHalfChoices`, `Nidhoggr_TailRowOffsets`).
* **Inconsistent:** `gPairedSceneHalfStateCallbacks` in a Vanargand unit uses its struct's name as
  the prefix; defensible, left.
* **Types:** names-a declared most small tables as `u8[]`/`u32[]` whatever their layout (its notes
  describe the layouts correctly), and three sampled tables had a wrong element type
  (`Wireless_ConnectGameIds` u8 for a u16 list, the armor animation requests as `u32[]`, the armor
  collider vectors as `u8[]`). names-b more often kept or set a struct or function-pointer type.

## Left for a successor (vague, not fixed)

`gNidhoggrPart0/Part1Collider*`, `gNidhoggr{First,Second}RangesPart{0,1}*` (named by collider
index; part 0 has the body bounds {96,128,96}, part 1 the attack bounds {48,128,48}),
`gNidhoggrTailRowOffsets` (rows 18-19, "tail" unproven), `gSceneEffectRecoilOffset1-4[Mirrored]`,
`gSceneActorStepTableKind0-3`, `gActorVariantValuesKind0-3`, the `gSceneActorCallbacks27C..2A0`
and `g*Callbacks294` tables (named after unnamed actor fields), `gStateSpriteColliderSizeA-C`,
`gTilemapPanel*A/B`, `gForgingBookEntriesA/B`, `gGameStartSaveInfoMisc`,
`gHresvelgrUpdateTableInit`, `gWeaponCueRecords` (one table, two struct views).
`gNidhoggrZeroVector` stays `u8[]` (its reader keeps it in a byte pointer local).

## Final checks

Run at the end of the branch (all under `nice -n 19`):

* `make disasm`: exit 0 (gen/ labels regenerated with the new names).
* `python3 tools/subsystems.py --regroup`: ran; no tracked file changed.
* `make -j4`: exit 0, `build/boktai3.gba: OK`.
