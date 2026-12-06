# Reviewed outcomes for the bank smoke and checkpoint movies

Tags: #port #coverage

The ledger generates `bank/NNNN` (83) and `checkpoint/NAME` (13) recipes from
`port/tests/verify-movies.json` and `tools/portcov/bank.json`. They all match the ROM
under strict `portcov-v3` but earn no credit, because the generated movies carry no
reviewed closing observation ([ledger integrity](ledger-integrity_2026-12-06.md)). The
generated movie is shared by every bank checkpoint, so a per-checkpoint outcome cannot go
into it without changing `rebuild.py`. Ledger code is unchanged. The outcomes are archived
`auto/` recipes with the same movie and battery instead.

## What the movies do

* **smoke** (all 83 `bank/` and 9 `checkpoint/` cases): boot, A/Start/A/A through the title
  and file select (Continue), wait 300 frames, then Right 2, B 2, Start 2 (pause menu), R 2
  (next page), B 2 (close), 1,842 polls. At poll 1 the title screen is up (scene 1430, story 1).
  The battery's room appears at poll 1309; the player record appears at poll 1399 (1822 for
  0009 and 0038). Poll 1688 is the last poll before the first post-load input.
* **lifeless-town-swords / -after-armor / -reset, inventory-glyph**: the same load followed
  by equipment selection, a soft reset and reload, or opening the inventory page.

## Checkpoint cases: already credited through twins

All 13 `checkpoint/` movies have an archived twin with the same `keyRuns`, `tickKeyRuns`,
battery, clock and solar value, which is already credited with a named-check `outcome`
(for example `auto/white-forest-outcome` "Continue into White Forest";
`auto/lifeless-town-reset-outcome` "Soft reset and continue back to the same Lifeless Town
state", `auto/ancient-tree-inventory-glyph-outcome` "Open the Ancient Tree inventory page",
with HUD page and cursor checks). The nine smoke twins also cover `bank/0002`, `0007`,
`0019`, `0028`, `0030`, `0039`, `0054`, `0069` and `0086`. The generated IDs for these will
keep showing "no reviewed outcome" in `SUMMARY.md`, but their functions are credited
through the twins. No new recipe was added for them.

## The other 74 bank checkpoints: `auto/bankNNNN-continue`

Each recipe has the smoke movie, the bank battery (pinned digest), the default clock
`2025-11-13T12:00:00Z` and solar 232, and an `expectedOutcome` read from the strict
projection stream:

1. poll 1: scene 1430 (title screen; the battery's state is not loaded yet),
2. poll 1688: scene, story, life, and where the player exists, player life, position and
   presence 7: the save has loaded into its room,
3. poll 1841 (closing): the same fields.

The outcome the replay causes is the Continue path: title screen to the battery's room
with its story value and life. It is not a state that holds at the first poll. In 30 recipes
the d-pad input after the load also moves the player, and the closing position differs from
the poll-1688 position. In 24 the player exists at poll 1688 but the closing position is the
same. Why the 2-frame Right press has no effect there was not investigated. In 2 (0009,
0038) the player record appears only at poll 1822. In 18 the room is a map or event scene
without a player record (world map, San Miguel town map, Dark Castle first visit, ending
parts 2 and 3). For the 44 without movement, the outcome is the load only. The table lists
the effect per recipe.

None was left uncredited. None of the replays idles from a state that held at the first poll.
Every one reaches its room only through the Continue input.

## Measured

Ledger single-recipe path, this branch (`claude/wk-outcomes-a`), port built at its head:

```sh
nice -n 15 build/venv/bin/python tools/portcov/rebuild.py -j2 --entry-only --only '^auto/bank[0-9]+-continue$'
```

74 recipes, 0 cached, 122.5 s replay. 74 / 74: port `pass`, ROM `match` through poll 1841,
reviewed source `expectedOutcome` on both engines (the ledger checks each engine's own
projection stream). The partial `SUMMARY.md` shows `yes: expectedOutcome` on all 74. The
partial report credits 2,625 symbol functions with ROM agreement across these 74 recipes.
For comparison, `--only '^bank/0000$'` on the same build: pass, ROM match, 0 with agreement.

**Functions that regain credit: 17** (all C progress, all ordinary play). The strict
`rom.entries` of the 74 runs, minus every address with `rom_agreement_kind` play or staged in
the committed `coverage/ledger.tsv` (6,855). The same computation on the ledger lane's
`bank/` runs gives 16; the difference is `Hresvelgr_UpdateProjectilePool`, which this build's
`bank0023` run enters. By recipe: `bank0033-continue` (White Forest, after Sabata) 14,
`bank0068-continue` (Paradise, first visit) 2, `bank0023-continue` 1. By category: Scene actors
and NPCs 9, Field objects and hazards 5, Engine core 1, Effects and presentation 1, Bosses 1.

`SabataPosition_TestPath`, `Sabata_FindNearbyAttackPosition`, `ActorAttachment_PlayEffect`,
`Sabata_TakeReachedTarget`, `Sabata_ResetAttackSequence`, `Sabata_UpdateSequencePalette`,
`Sabata_BeginCombatPhase`, `ActorEffect_StepTurn`, `SabataState_UpdateRandomAnimation`,
`Sabata_UpdateTimedAttackChoice`, `Sabata_UpdateLungeApproach`, `Sabata_UpdateTimedAnimation`,
`Hresvelgr_UpdateProjectilePool`, `StoryCharacter_StartAnimStep`, `MessageActor_WaitForState5D`,
`ProjectileTask_GetOrCreate`, `Path_PickRandomPoint`.

The gain is small because other credited recipes already cover almost everything the smoke
movies enter. Of the 992 functions lost to the reviewed-outcome rule, nearly all come from the
`auto/` movies (79 ordinary, 86 staged) and the 14 testbench recipes, not from these.

Cost to the ledger: 74 extra replays of 1,858 frames each, about 2 minutes at `-j2` cold here.
If `rebuild.py` later reads a per-checkpoint outcome from `bank.json`, these recipes can fold
back into the generated `bank/` IDs and be deleted.

## Per recipe

| Recipe | Checkpoint | Closing state (scene, story, life) | Input effect after load | Port | ROM | Reviewed |
|---|---|---|---|---|---|---|
| `auto/bank0000-continue` | 0000 Intro - Beginning | 2201, 64, 160 | moved [1280, 256, 1024] -> [1296, 256, 1008] | pass | match through 1841 | expectedOutcome |
| `auto/bank0001-continue` | 0001 Intro - After Vanargand | 6554, 1, 990 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0003-continue` | 0003 Sealed Prison - After Trap | 2744, 14, 79 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0004-continue` | 0004 Sealed Prison - Before Bronze Armor | 2799, 23, 98 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0005-continue` | 0005 Sealed Prison - After Bronze Armor | 2803, 24, 100 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0006-continue` | 0006 World Map - After Sealed Prison | 2537, 30, 100 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0008-continue` | 0008 World Map - Before Lifeless Town | 2569, 31, 120 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0009-continue` | 0009 Lifeless Town - First Visit | 2961, 32, 120 | player appears after poll 1688 at [1615, 512, 850] | pass | match through 1841 | expectedOutcome |
| `auto/bank0010-continue` | 0010 Lifeless Town - Before Iron Armor | 3091, 43, 140 | moved [1152, 256, 2182] -> [1168, 256, 2166] | pass | match through 1841 | expectedOutcome |
| `auto/bank0011-continue` | 0011 Lifeless Town - After Iron Armor | 3095, 45, 160 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0012-continue` | 0012 Lifeless Town - Trinity Puzzle | 3154, 49, 149 | moved [2438, 256, 1920] -> [2138, 256, 1920] | pass | match through 1841 | expectedOutcome |
| `auto/bank0013-continue` | 0013 Lifeless Town - Before Count | 3238, 53, 149 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0014-continue` | 0014 Lifeless Town - After Count | 3254, 55, 158 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0015-continue` | 0015 Lifeless Town - Coffin Checkpoint | 3107, 58, 145 | moved [896, 256, 634] -> [912, 256, 618] | pass | match through 1841 | expectedOutcome |
| `auto/bank0016-continue` | 0016 Lifeless Town - Before Piledriver | 6201, 58, 79 | moved [1920, 512, 634] -> [1936, 512, 618] | pass | match through 1841 | expectedOutcome |
| `auto/bank0017-continue` | 0017 San Miguel - After Lifeless Town | 2553, 64, 49 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0018-continue` | 0018 World Map - Before Ancient Tree | 2569, 64, 160 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0021-continue` | 0021 Ancient Tree - After Earth Armor | 3466, 75, 200 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0022-continue` | 0022 Ancient Tree - Before Hresvelgr | 3569, 80, 220 | moved [2944, 256, 3974] -> [2960, 256, 3958] | pass | match through 1841 | expectedOutcome |
| `auto/bank0023-continue` | 0023 Ancient Tree - After Hresvelgr | 3588, 82, 145 | moved [2816, 512, 2816] -> [2832, 512, 2800] | pass | match through 1841 | expectedOutcome |
| `auto/bank0024-continue` | 0024 Ancient Tree - Coffin Checkpoint | 3472, 84, 220 | moved [2432, 256, 3206] -> [2448, 256, 3190] | pass | match through 1841 | expectedOutcome |
| `auto/bank0025-continue` | 0025 Ancient Tree - Before Piledriver | 6211, 84, 220 | moved [1920, 512, 634] -> [1936, 512, 618] | pass | match through 1841 | expectedOutcome |
| `auto/bank0026-continue` | 0026 Ancient Tree - Before Count | 6211, 86, 200 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0027-continue` | 0027 San Miguel - After Ancient Tree | 2553, 93, 220 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0029-continue` | 0029 White Forest - First Visit | 3865, 95, 220 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0031-continue` | 0031 White Forest - After Frost Armor | 4017, 103, 240 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0032-continue` | 0032 White Forest - Before Sabata | 4217, 110, 231 | moved [1152, 512, 2694] -> [1168, 512, 2678] | pass | match through 1841 | expectedOutcome |
| `auto/bank0033-continue` | 0033 White Forest - After Sabata | 4233, 113, 280 | moved [2432, 256, 3456] -> [2448, 256, 3440] | pass | match through 1841 | expectedOutcome |
| `auto/bank0034-continue` | 0034 White Forest - Coffin Checkpoint | 4025, 114, 280 | moved [634, 256, 1408] -> [650, 256, 1392] | pass | match through 1841 | expectedOutcome |
| `auto/bank0035-continue` | 0035 White Forest - Before Piledriver | 6239, 114, 265 | moved [1920, 512, 634] -> [1936, 512, 618] | pass | match through 1841 | expectedOutcome |
| `auto/bank0036-continue` | 0036 San Miguel - After White Forest | 2553, 117, 265 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0037-continue` | 0037 World Map - Before Pirate Island | 2569, 117, 280 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0038-continue` | 0038 Pirate Island - First Visit | 4359, 118, 280 | player appears after poll 1688 at [1152, 256, 3984] | pass | match through 1841 | expectedOutcome |
| `auto/bank0040-continue` | 0040 Pirate Island - After Flame Armor | 4579, 128, 280 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0041-continue` | 0041 Pirate Island - Before Second Ship | 4671, 130, 280 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0042-continue` | 0042 Pirate Island - Before Cloud Armor | 4729, 131, 280 | moved [2950, 512, 1408] -> [2966, 512, 1392] | pass | match through 1841 | expectedOutcome |
| `auto/bank0043-continue` | 0043 Pirate Island - After Cloud Armor | 4787, 132, 280 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0044-continue` | 0044 Pirate Island - Before Nidhoggr | 4855, 139, 320 | moved [3462, 512, 2944] -> [3478, 512, 2928] | pass | match through 1841 | expectedOutcome |
| `auto/bank0045-continue` | 0045 Pirate Island - Nidhoggr Form 2 | 4906, 143, 320 | moved [4352, 256, 2816] -> [4368, 256, 2800] | pass | match through 1841 | expectedOutcome |
| `auto/bank0046-continue` | 0046 Pirate Island - After Nidhoggr | 4915, 144, 305 | moved [2944, 256, 3507] -> [2960, 256, 3491] | pass | match through 1841 | expectedOutcome |
| `auto/bank0047-continue` | 0047 Pirate Island - Coffin Checkpoint | 4587, 146, 340 | moved [1920, 256, 890] -> [1936, 256, 874] | pass | match through 1841 | expectedOutcome |
| `auto/bank0048-continue` | 0048 Pirate Island - Before Piledriver | 6248, 146, 340 | moved [1920, 512, 634] -> [1936, 512, 618] | pass | match through 1841 | expectedOutcome |
| `auto/bank0049-continue` | 0049 San Miguel - After Pirate Island | 2553, 149, 340 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0050-continue` | 0050 World Map - Before Magic Cannon | 2569, 149, 220 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0051-continue` | 0051 Pirate Island - Magic Cannon | 4868, 149, 240 | moved [2688, 768, 634] -> [2704, 768, 618] | pass | match through 1841 | expectedOutcome |
| `auto/bank0052-continue` | 0052 Dark Castle - First Visit | 5056, 151, 240 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0053-continue` | 0053 Dark Castle - Before Earth Armor | 5082, 155, 262 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0055-continue` | 0055 Dark Castle - Before Frost Armor | 5354, 158, 262 | moved [2688, 512, 4230] -> [2704, 512, 4214] | pass | match through 1841 | expectedOutcome |
| `auto/bank0056-continue` | 0056 Dark Castle - After Frost Armor | 5368, 161, 174 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0057-continue` | 0057 Dark Castle - Before Flame Armor | 5498, 162, 338 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0058-continue` | 0058 Dark Castle - After Flame Armor | 5392, 163, 338 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0059-continue` | 0059 Dark Castle - Before Cloud Armor | 5378, 164, 410 | moved [2688, 512, 4230] -> [2704, 512, 4214] | pass | match through 1841 | expectedOutcome |
| `auto/bank0060-continue` | 0060 Dark Castle - After Cloud Armor | 5524, 165, 380 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0061-continue` | 0061 Dark Castle - Before Cutscene | 5994, 167, 351 | moved [3200, 378, 1414] -> [3216, 388, 1404] | pass | match through 1841 | expectedOutcome |
| `auto/bank0062-continue` | 0062 Dark Castle - Before Dual Armor | 5931, 168, 351 | moved [3200, 378, 2694] -> [3216, 388, 2684] | pass | match through 1841 | expectedOutcome |
| `auto/bank0063-continue` | 0063 Dark Castle - After Dual Armor | 5846, 169, 333 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0064-continue` | 0064 Dark Castle - Before Ratatosk | 5948, 169, 410 | moved [640, 256, 4230] -> [656, 256, 4214] | pass | match through 1841 | expectedOutcome |
| `auto/bank0065-continue` | 0065 Dark Castle - After Ratatosk | 5965, 170, 372 | moved [2048, 512, 2816] -> [2064, 512, 2800] | pass | match through 1841 | expectedOutcome |
| `auto/bank0066-continue` | 0066 San Miguel - After Dark Castle | 2553, 175, 440 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0067-continue` | 0067 World Map - Before Paradise | 2569, 175, 440 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0068-continue` | 0068 Paradise - First Visit | 6079, 175, 440 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0070-continue` | 0070 Worst Ending - Part 1 | 6165, 187, 460 | moved [1280, 256, 1280] -> [1296, 256, 1264] | pass | match through 1841 | expectedOutcome |
| `auto/bank0071-continue` | 0071 Worst Ending - Part 2 | 6322, 189, 460 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0072-continue` | 0072 Worst Ending - Part 3 | 6323, 189, 460 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0073-continue` | 0073 Worst Ending - Part 4 | 6612, 192, 460 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0074-continue` | 0074 Bad Ending - Part 1 | 6165, 187, 460 | moved [1280, 256, 1280] -> [1296, 256, 1264] | pass | match through 1841 | expectedOutcome |
| `auto/bank0075-continue` | 0075 Bad Ending - Part 2 | 6322, 189, 460 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0076-continue` | 0076 Bad Ending - Part 3 | 6323, 189, 460 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0077-continue` | 0077 Bad Ending - Part 4 | 6612, 192, 460 | player present, did not move | pass | match through 1841 | expectedOutcome |
| `auto/bank0078-continue` | 0078 Good Ending - Part 1 | 6165, 187, 264 | moved [1280, 256, 1280] -> [1296, 256, 1264] | pass | match through 1841 | expectedOutcome |
| `auto/bank0082-continue` | 0082 Best Ending - Part 1 | 6165, 187, 460 | moved [1280, 256, 1280] -> [1296, 256, 1264] | pass | match through 1841 | expectedOutcome |
| `auto/bank0083-continue` | 0083 Best Ending - Part 2 | 6322, 189, 460 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0084-continue` | 0084 Best Ending - Part 3 | 6323, 189, 460 | no player (map or event scene) | pass | match through 1841 | expectedOutcome |
| `auto/bank0085-continue` | 0085 Best Ending - Part 4 | 6612, 192, 460 | player present, did not move | pass | match through 1841 | expectedOutcome |
