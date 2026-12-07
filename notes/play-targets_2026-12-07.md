# Play targets: what the game must do to run each live function (wk-targets, 2026-12-07)

`tools/portcov/targets.py` (test: `tools/portcov/test_targets.py`) turns reach.py's two live
classes into a work list. For each of the 1,343 functions without ROM agreement that reach.py
classes `code-reachable` (589) or `data-selected` (754), it finds the nearest function with
agreement in ordinary play above it in the call graph and names the gate between them where the
data allows. Static only; no ledger rebuild or replay was run.

    build/venv/bin/python tools/portcov/targets.py [--tsv OUT.tsv] [--story 73]

TSV columns: address, function, class, gate kind, gate value, nearest agreed caller, depth (edges
from that caller), bucket, category. The run below used the ledger as of `origin/main` 20a33a24cb
and the continuous chain (`tools/pilot/continuous/chain.json`, 88 scenes visited, story 73).

## How a gate is named (first rule that applies)

1. **cutscene**: a receiver dispatcher's command handler (`cutscenes.handlers()`: player,
   scene actor, NPC, camera, screen, audio, panel) sits on the chain. The value names the
   receiver kind and command, the cutscenes of `gEventBytecodePtrs` that send it, and the scenes
   whose scripts start those cutscenes (`cutscenes.scan()` starters, `actors.proc_scenes()`).
   A command number that a script `command DDD0` packet sends (`dead_code.option_values`) counts
   as sent, since the packet's receiver kind is not decoded.
2. **enemy kind / boss kind / script actor**: a script registry callback (`chara`/`command` key,
   `data/actor_registry.csv`) is on the chain, or holds the data word of a data-selected function,
   or (inference, marked `same unit`) is in the same unit as the function. Scenes come from
   `actors.actors()`. A key whose spawning procedures are all cutscene procedures is a cutscene.
3. **menu or panel**: the function is in "Menus, HUD and dialogue"; the value is its unit.
4. **library input / clock or save state**: a libgcc/libc or time/save path below an agreed caller
   (an argument range the run has not produced).
5. **branch in agreed caller**: code-reachable, the agreed caller calls it (or stores its address);
   the condition in the caller is not decoded.
6. **table row**: data-selected; the data word's gen/data.s table and row, and the function that
   loads the table's address (agreed, or the nearest agreed caller above that loader). The player
   motion sequence tables (`dead_code.SEQUENCE_TABLES`, Player +0x457) are labeled.

A scene's story value is the earliest `advance_story` value a script of that scene sets
(`story.beats()`); for a scene that sets none, the earliest value set in its area
(`story.places()`, marked `(area)`). A gate's story is the earliest over its scenes.

## Summary (story 73)

| bucket | functions | what it means |
|---|---:|---|
| branch or state of agreed code, condition not decoded | 647 | the system already runs in the playthrough; a state, branch, table row or argument value has not come up. No scene can be named |
| run was in a gate scene, not taken | 267 | the enemy/actor kind is placed in a scene the continuous run has been in; a behavior of it did not happen (enemy attack, state, interaction) |
| beyond story 73 | 205 | every gate scene first sets a story value above 73: playing on reaches them |
| unknown | 158 | no scene and no agreed caller (mostly data tables whose loaders have no agreed caller) |
| gate scenes without story value | 50 | placed only in scenes (and areas) that set no story value: optional rooms, the tutorial, boss rush or other side content are candidates |
| no scene places it | 16 | a registry key on the chain no script spawns, or a cutscene command no cutscene or packet sends: dead-code-lane candidates, not proofs |

| gate kind | functions | code-reachable | data-selected |
|---|---:|---:|---:|
| table row | 412 | 0 | 412 |
| branch in agreed caller | 241 | 241 | 0 |
| enemy kind | 240 | 98 | 142 |
| script actor | 222 | 88 | 134 |
| menu or panel | 70 | 60 | 10 |
| boss kind | 69 | 13 | 56 |
| cutscene | 46 | 46 | 0 |
| library input | 38 | 38 | 0 |
| clock or save state | 3 | 3 | 0 |
| unknown | 2 | 2 | 0 |

| bucket | table row | branch | enemy | script actor | menu | boss | cutscene | library | clock |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| branch or state of agreed code | 277 | 241 | | 1 | 60 | | 27 | 38 | 3 |
| run was in a gate scene, not taken | | | 121 | 124 | | 22 | | | |
| beyond story 73 | | | 119 | 62 | | 19 | 5 | | |
| unknown | 135 | | | 11 | 10 | | | | |
| gate scenes without story value | | | | 23 | | 27 | | | |
| no scene places it | | | | 1 | | 1 | 14 | | |

(The 2 `unknown`-kind functions are the IWRAM overlay roots AnimSprite_RenderCameraRelativeListArm
and AnimSprite_RenderOverlayListArm.)

### Beyond story 73, in the order the playthrough meets them

| story | functions | gates |
|---:|---:|---|
| 74 | 6 | key 1DBE RepeatedEffect_AddFromScript (4), key 8459 DirectionalForce_ConfigureRandomFromScript (2) |
| 75 | 2 | key 0AC7 Centipede_Create (2) |
| 78 | 13 | key E131 Bee_Create (11), key F1F9 LootDeposit_CreateFromScript (2) |
| 88 | 2 | player commands 6 and 28 (PlayerCue_StandVariant3, PlayerCue_Motion11) |
| 95 (area) | 30 | key 2D30 Axe_Create (25), IceBoulder (3), SparkExplosion (1), MuspellHead (1) |
| 96 | 8 | key F836 Dog_Create (8) |
| 104 | 1 | screen command 5 (SceneCommands_BlendPalette) |
| 119 (area) | 69 | key DB8D Sword_Create (50), WindCannon (7), WindCannonManager (7), ... |
| 121 | 4 | key 3F99 Octopus_Create (4) |
| 122-137 | 14 | Camera_ResetFromScript, MovingPlatformActor, DisplayTrack, SceneMessageSprite (7), WoodenCrate, ... |
| 143 | 10 | key B06E Nidhoggr_Create (10) |
| 144 | 21 | key 917F NidhoggrDuel_Create (21) |
| 150-175 | 9 | ShipWheel, TerrainModifiers_DestroyFromScript, player command 51, Otenko behavior 4, SabataRider (3) |
| 192 | 16 | key 5856 VanargandHead_Create (16) |

The story runs to 193; 103 of the 165 values with a setter are above 73.

### Gate scenes without story value (side-content candidates)

Hresvelgr_Create (18), TutorialOtenko_BeginAnimationPhaseOne (11), Sabata_CreateFromScript (8),
SolarRoot_AddFromScript (5), SceneEffectQueue_Create (4), and four keys with one function each.

### No scene places it (dead-code-lane candidates)

Player cutscene commands 9, 16, 21, 33, 37, 38, 41, 42, 43, 44 (13 functions; the senders of 41 and 42
are already reviewed by `dead_code._player_cue_motion17`), audio command 7
(SceneAudioEvent_FadeInChannel12), key 4FD1 SceneActorRegistry_HaltPlacementFlaggedActors, key
9DFE SceneNpc_SetSpecialModeFromScript. Each still needs the dead_code.py standard (every sender
reviewed) before it is a proof.

### Largest single gates in the reached bucket

Armor (20), Skeleton (17), Vanargand (13), TetherActor path (12), Ghoul (12), Ivy (12), Golem (11),
AreaEffect (10), WarpCircle (10), Mummy (10), Ratatosk (9), Ghost (8): enemy behaviors the run did
not provoke in scenes it has already been in. The player motion sequence rows (gUnk_08610B70 rows
9, 17, 18, 34: 57 functions) and the PlayerCue/Player_BeginDirectionalCue branches (26) are the
biggest player-side states.

## What the tool cannot see

* **The condition inside an agreed caller.** 647 functions sit one to seven edges below code the
  run executes (520 at depth 1). The tool names the caller and the table row, not the branch
  condition or the value that selects the row (which motion, which modifier source, which panel
  state). Decoding those needs per-caller work (field_accesses in dead_code.py is the start).
* **Items and weapons.** No rule maps a function to an item or sword kind, nor to where the data
  says it is obtained (stages.py reads floor items and chests, but nothing joins an item id to
  the code it selects). Weapon-hit status code (Player_OnWeaponHitApply*) falls under branch.
* **New Game+ and difficulty.** No symbol or script variable in the repository is named for
  either, so the rule (`NEW_GAME_PLUS` names on the chain) finds none. Functions gated that way
  are in the other buckets today.
* **Optional versus main path.** "Gate scenes without story value" and "beyond story 73" both
  rest on `advance_story` setters; a scene off the main route in an area that sets story values
  inherits the area's value. The `(area)` values (95, 119, ...) are weaker than `(scene)` ones.
  The bucket "gate scenes by story 73, run not in them" is empty in this run: every story-reached
  gate kind has at least one scene the run has been in.
* **Same-unit inference.** A function in an enemy or actor unit is given that unit's registry key
  even when the chain does not pass through the callback (marked `same unit`). Units with two
  keys get the earliest placed one.
* **Script packets.** A `command DDD0` packet's receiver kind is not decoded, so its command
  numbers count as sent to every receiver: a command only a packet sends lands in the reached
  bucket, not in "no scene places it".
* **Link code** is excluded (reach.py's link class), and the 963 statically unreachable and 81
  proven functions are not targets.
