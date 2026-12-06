# Staged-on-both recipes for the coverage frontier, 2026-12-06

Tags: #port #coverage #scripts #ubfix

Lane: `coverage/FRONTIER.md` class "stageable" (306 functions at `dac7302fb6`), reached by
running synthesized GCL blocks on both engines (`runblock` / harness `covblock`, see
[staged actor scenarios](staged-actor-scenarios_2026-12-06.md)) from a bank save, with a
reviewed closing outcome that the stage causes. Branch `claude/wk-stage2` (merges
`claude/wk-ledger2` for `runblock` movie commands and the enforced outcome controls).

## Method

| Piece | What it does |
|---|---|
| [stage_recipe.py](../tools/portcov/stage_recipe.py) | Builds a movie recipe from a spec: the bank Continue sequence, idle polls until the player is in the saved room (probed), one `runblock` command per step, optional input, and a scene-observer `outcome` with a sample at the first stage poll, optional samples after each block, and the close. Writes `tools/portcov/recipes/staged-NAME.json`. |
| [stage_specs.py](../tools/portcov/stage_specs.py) | The specs. Blocks are built with `tools/showcase/gclasm.py`: `store(n, cmd)` puts `0x100 + result` of a registry command in `r700[0x3e0 + 4n]:t9`; `changed(n, gs[..], cmd)` stores the game-state bits a setter changed; `bitmask` ORs one query per bit. |
| [stage_probe.mjs](../tools/portcov/stage_probe.mjs) | Port-only probe with the ledger's own `monitor` (same staging): per-poll scene/story/presence/actors and the observer fields. Not evidence; it only fills in the expected samples. |
| [scene_observers.mjs](../tools/portcov/scene_observers.mjs) | New layouts: `staged-results-v1` (eight script-local words), `staged-player-cue-v1` (gPlayers[0] facing, cue completion, cue parameter, script status), `staged-otenko-v1` (gScriptedActorController mode/phase, previous mode, facing, resource, curve target), `staged-hud-v1` (gFieldHud saved page, secondary input, page, panel index), `staged-message-window-v1` (gMessageWindow bounds, page delay, palette). |
| [stage_gain.py](../tools/portcov/stage_gain.py) | Lists what a `rebuild.py --only` partial ledger newly credits against `coverage/ledger.tsv`. |

Every recipe here starts from bank 0063 (Dark Castle after Dual Armor, scene 5846, story 169):
no room enemy, scene actor or boss is present, so nothing but the stage acts during the
interval (a first try at 0033 also credited seven Sabata functions from the boss idling in
the room; moved). Blocks run 120 polls after the player appears.

Verification, per recipe: `nice -n 10 build/venv/bin/python tools/portcov/rebuild.py -j3
--entry-only --only '^auto/staged-'`. The ledger replays the recipe on the port and on mGBA
(strict `portcov-v3` through the closing poll), checks every observer sample on both engines,
and runs the enforced controls (ledger lane): the closing predicate is false at poll 0, true at
the close, and false in the stage-omitted control (B2). All results below are from that run;
`SUMMARY.md` (partial) lists each as `yes: outcome:staged-...`.

## Results (measured)

12 recipes, all ROM match, all credited (`yes: outcome:staged-...` with the enforced controls).
Against `coverage/ledger.tsv` at `dac7302fb6`: **150 functions newly credited (all in the C
progress inventory), 136 of them unentered before**; 105 of the 136 are in the frontier class
"stageable", the rest in "needs real
play" and "near a save" (callees of the staged commands). `build/venv/bin/python
tools/portcov/stage_gain.py` prints the per-function list.

| Recipe | Frontier groups | Staged and observed | New credit (unentered before) |
|---|---|---|---:|
| `staged-player-cues` | 18 ScriptActor cue keys, 650B, 89C6, E9E2, 4A8D, DD0E, 70C6, C3A7 | 18 cues every 40 polls, each checked 1 and 20 polls later (facing from `-d`, parameter from `-e`, completion flag); slot, field and life/energy commands; status queries | 44 (40) |
| `staged-otenko-controller` | B50D, 69CD, 225B, 3E17, AB9C, 48B3, 3D17, D0CE, 7F67, 7F44, 5276, D169, A3B3 | creates the scripted Otenko controller, then 12 mode/phase commands, each checked 1 and 15 polls later | 28 (28) |
| `staged-otenko-interaction` | A3AA | an interaction child in front of the player: controller mode 1 phase 1, the child updating each frame | 4 (4) |
| `staged-absent-object-commands` | F0CC, 8153, 90B4, FD86, 435E, 86F3, DB6C, 0E76 | not-found answers of named-object commands (terrain modifiers, triggers, shadow registry, puzzle blocks) | 20 (15) |
| `staged-save-queries` | 83E7, EBF1, 2572, ED2E, 3E93, 3C48, F11C | equipment, forge book, consumable count, save header | 10 (9) |
| `staged-scene-queries` | 3062, 7A75, E019, 6790, DFAB, 3215, C46E, B6CE | absent answers of scene object queries | 9 (9) |
| `staged-absent-object-commands-b` | 612E, 5A36, 1F65, 2C04, 4235 | sliding doors, interaction prompt, wind cannon slot, weather | 9 (5) |
| `staged-reference-queries` | 78EE, A7CE, 1722, A39F, 4B41, 81C4, EAAC, F11C | commands writing through a variable reference; play frames 30 polls apart; held equipment IDs as a 32-query bitmask | 7 (7) |
| `staged-message-window-setters` | 930F, 7974, 8F41, FEA2, 75AF, 9B3E | bounds (1,2,20,4), page delay 8, palette, argument, choices, string on the field message window, each checked a poll later | 7 (7) |
| `staged-hud-commands` | DF85, EFD1, 99F8, CCD9 | saved page, panel index 2, secondary input 0, restore, each checked a poll later | 6 (6) |
| `staged-game-state-setters` | DA19, 194A, B0CE, 7CE7, 0BFD | world-map flag bit 30, forge weapon/item discovery bits, area flag clear, read back as changed bits | 5 (5) |
| `staged-save-request` | AE4E, 3C48 | save request flag 0 before, 1 after | 1 (1) |

## Port versus ROM differences found

All five are values a script sees when it keeps the result of a command whose C function
does not return one. The projection never saw them; the observer words did.

1. **Functions that fall off their end** (undefined behavior; the ROM returns a leftover r0,
   the port 0). Fixed in the port under `#ifdef UBFIX` with an explicit `return 0`; the
   matching build is unchanged (`tools/check.py` MATCH for each unit):
   * `MessageWindow_SetBounds` (`src/ui/dialogue/message_window/message_window.c`): ROM
     result 0x08030F91 through `MessageWindow_SetBoundsFromScript` (930F).
   * `TextState_SetString` (`src/ui/dialogue/text_interpreter/TextState_SetString.c`): ROM
     0x020034AC through `MessageWindow_SetArgumentFromScript` (FEA2).
   * `TriggerManager_DestroyAllOfType` and `Trigger_MoveDropsByItem`
     (`src/objects/items/item_container.c`): ROM 0x0200F594 through 90B4 and FD86.
   The port's value (0) still differs from the ROM's address; the recipes therefore call
   these commands without storing their results. Whether a shipped script reads them was not
   checked (`tools/assets/gcx.py dis` and a search for `= { command 930F` etc. would answer it).
2. **Void registry routines** (`Script_ConsumeOptionalKeywordValue` A7CE,
   `PileDriver_WriteScriptStatus` 1722): `Script_InvokeRegistryCommand` (08225590) stores r0
   as the command result; for a void routine the ROM leaves 0x082255A7, the port 0. Not a C
   bug in the routine; a port ABI difference for any script that keeps a void command's
   result. Not fixed.
3. **A positional operand read past the end of the argument list**: TutorialOtenko fade
   commands (7F67, 7F44) read `g->resource = Script_GetValue()`; without an operand the
   script PC is null and the ROM decodes the BIOS open bus at 00000000 (resource 32), the port
   (4 GiB memory, BIOS window withdrawn on `claude/wk-ledger2`) keeps the previous operand
   (the key hash 0x7F67). Same class as the null-pointer reads in the staged actor note. The
   recipe passes the resource (0xBB34), as the shipped scripts do.

4. **Soft reset from a script traps the port**: a block running `Engine_SoftResetFromScript`
   (138E) ends the port run with a wasm `unreachable` inside `System_ShutdownAndSoftReset`
   (probe, bank 0063, poll 1519). Not run on the ROM; not traced. No recipe.

## Groups not staged yet, and why

| Group (functions) | State |
|---|---|
| E534 bat flock (22) | Creator is never called by shipped scripts (no E534 literal in the GCX body). Commands reach the flock only as kind-10 scene messages (`SceneMessages_RegisterReceiver(queue, id, 10)`), types 0, 1, 2, 11; staging needs a synthesized message script or a `SceneMessages_Send` path from GCL. Observable through a new observer on the task (no fixed pointer). |
| 2D87 pooled actor controller (22), 7F87 actor pool (6) | `Actor_CreateControllerFromScript` allocates through `ActorPool_AllocObject`; the actors are not in any projection family and have no fixed pointer (pool head behind `gActorPoolManager`, two dereferences). Needs an observer field that follows a pointer chain, or a query command. |
| A3AA Otenko interaction child, the rest (5) | Staged (`staged-otenko-interaction`); A presses in front of the child (with each of the four directions first) did not pass `TutorialOtenko_TryInteraction`, so the release and sound-delay handlers stay unentered. The player in bank 0063's room does not move on input at all (position unchanged after presses), so input recipes need another save. |
| C673 password decode (8) | `Password_DecodeWordList` decodes 7,754 strings from text `-d` with glyph table `-c`; arguments not identified. |
| 8D5C script selector (4) | Debug selector: `-s` list of (value, procedure); A calls the procedure. Needs a harmless procedure ID and an observable effect. |
| Actor creators with Destroy/OnDamage left (F41A, 80E2, 01A2, 9066, 55C2, DB8D, 7C62, 4759, 62EB, 166E ...) | Need the actor staged plus play that destroys or hits it, in a room where the player moves. A Roaming Object (F41A) created with `chara` in bank 0063 enters its creator, init and update functions but is in no projection family, so it needs an observer too. `stage_recipe.py` supports `expect: 'actors'` (an `expectedOutcome` of the projection's actor list) for actors the projection lists. |
| Void commands on absent objects (LightFixture, MovingPlatform, SceneActorRegistry/Script, FloorTrap, Tile, CoffinBike, VanargandHead, DisplayTrack, ...) | Entering them in an empty room observes nothing; they need the room that has the object (e.g. the save where their procedures run). |
| Sound (4ED4, 3EA2, 4CBB, 3ED0, E6CA), camera (C15E, 619C, 75B7), palette (686E, 6487), solar flags (4B57, 4B39) | Effects on m4a players, the camera and IWRAM flags; need observer fields for them (`gActiveCamera` is in IWRAM). |

## Next

1. A3AA with a probed player position and input; the actor-destroy groups with staged
   creation plus pilot input; observers for the camera and sound groups.
2. A chained-pointer observer field (or a query command per pool) for 2D87/7F87 and E534.
