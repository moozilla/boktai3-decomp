# Coverage frontier by expected gain, fifth staged pass, 2026-12-06

Tags: #port #coverage #scripts

Continues [the fourth pass](staged-frontier-4_2026-12-06.md) on branch `claude/wk-stage6`
(`origin/main` plus `claude/wk-stage5`). Verification as before: `nice -n 15
build/venv/bin/python tools/portcov/rebuild.py -j2 --entry-only --only 'REGEX'` (port pass,
strict `portcov-v3` ROM match through the close, the enforced controls, credit), new credit
counted with `stage_gain.py` against the committed `coverage/ledger.tsv` (`aa689f1fb3`).

## What selects a scene NPC's state

The hand-off's guess (the scene-character command F9D7) was wrong. Scene NPCs are kind-5
receivers of the scene message system (`src/script/demo_manager.c`): each registers its name
(`-n`) with `SceneMessages_RegisterReceiver(receiver, name, 5)`, and every frame its dispatcher
reads the queued messages' command byte and sets a **command state** (Otenko
`Otenko_DispatchCommands`, Kuro `Kuro_DispatchCutsceneCommands`, other story characters
`SceneNpc_DispatchCutsceneCommands`). The command state's handler (Otenko table `086124D4`,
Kuro `086125F0`, others `08612344`; generic states 0-15 shared) writes `nextState`, and the
animation-state hook (Otenko `Otenko_OnStateChange`, table `08612568`; Kuro
`Kuro_EnterRequestedState`, `0861265C`; others `SceneCharacter_OnStateChange`, `086121C4`)
installs the animation callback. The frontier's "table 086121C4" for the Otenko functions is
the neighboring table `08612568`.

Messages come from two places: cutscene tables (`tools/assets/cutscenes.py`; a new view by
receiver and command is `build/stage6`-only scratch, not committed) and the script command
**DDD0 `Packet_QueueFromScript`** (`-n name -k kind -f 0 -a command -p args`), which shipped
procedures use for single commands (1843-1845 to Otenko 9CFE, the Kuro procedure to 51E2).
DDD0 is the staging route: `stage_specs.npc_message` / `npc_spec`.

Shipped kind-5 commands per receiver (cutscenes plus DDD0): Otenko 9CFE gets 0, 3, 4, 8, 9, 11,
12, 14, 18, 19, 20 (cutscenes 141 and 143), 21 (cutscene 107, Ratatosk), 25, 36, 64, 66; Kuro
51E2 gets 0, 3, 4, 40; the projected Otenko 0xBB34 (procedure 6316, best ending) 15, 16, 24, 25.
So most of the unentered states are reachable only by staging.

New observer **`staged-scene-npc-v1`**: the NPC behind `gSceneNpc` (02000274, the last BB34) and
the scene actor manager's newest actor (`gSceneActorListManager` 02000480 `->head`): message
name, variant, command state, animation state, done flag, animation callback; two result words.

## Recipes (measured)

| Recipe | Start | Staged | Ledger | New credit (all unentered before) |
|---|---|---|---|---:|
| `staged-npc-otenko-states` | bank 0000 (scene 2201, Otenko 9CFE following) | DDD0 to 9CFE every 90 polls: 10, 17, 22, 23, 21, 65, 67; animation states 0x11 TransitionFade, 0x14 DashSlide, 0x19, 0x1A TurnInPlace, 0x18 RisingToTerrain, 0x1C BlinkWithCallback, 0x1E BlinkOut | match, credited | 22 |
| `staged-npc-otenko-disappearance` | bank 0000 | 20: ParticleDisappearance through its particle cloud to hidden idle (animation 1) at poll 1919 | match, credited | 4 |
| `staged-npc-otenko-fade` | bank 0000 | 10 left 250 polls (the fade's effect finishes and is destroyed, hidden idle), then 6 and 7 (generic command states 4 and 5) | match, credited | 6 beyond the states recipe (15 alone) |
| `staged-npc-otenko-projected` | bank 0084, prefix `vanargand-head-ending-outcome`@2600 (projected Otenko 0xBB34 live from 2459) | 1, 0, 1 to 0xBB34: command state 0x23 (State32) -> ProjectedIdle, back through 0x22 | match, credited | 2 |
| `staged-npc-kuro-states` | bank 0000, Kuro created with D774 next to the player | 37, 39, 42 (jump to a lower target), 43 (arc move), 44, 45, 36 (walk) | match, credited | 14 |
| `staged-otenko-motion-phases` | bank 0063 | scripted Otenko controller: 5B01 with -s 1-4 (phases 1, 2, 3, 5), then 7F44 left to finish (phase 13) | match, credited | 5 |
| `staged-npc-story-states` | bank 0000, a story character (8EA3, kind 9) placed next to the player | 24 commands, one per 60 polls, each mapped by `SceneNpc_DispatchCutsceneCommands` to one command state whose handler or animation no recipe entered (6, 7, 29, 32, 33, 35, 38, 50, 51, 59, 61, 65, 85-91, 93-95, 102, 105) | match, credited | 50 |
| `staged-npc-story-kinds` | bank 0000, story characters of kinds 28, 29, 5, 15, 27 placed in turn | the kind-dependent commands: 26, 83, 74 (kind 28), 27 (29), 31 (5), 40 (15), 74 (27) | match, credited | 14 |
| `staged-npc-story-restarts` | the same, then F9D7 (`SceneCharacter_CommandFromScript`) on each | -i 5 (kind 28, SimpleStep), 6 (29, UpdateTargetTurn), 8 (5 and 27), 4 (15) | match, credited | 5 beyond story-kinds |

**One combined run of the first eight** (`--only '^auto/staged-(npc-|otenko-motion-phases$)'`
before story-restarts existed): every recipe port pass, ROM match through the close, credited
(`yes: outcome:...`); **112 functions newly credited, all in C progress and all unentered
before** (46 in the frontier class "near a save", 66 in "needs real play"). The same run with
`staged-npc-story-restarts` added (nine recipes, eight from the replay cache): all nine match and
are credited, **117 newly credited, all unentered before** (restarts adds
`StoryCharacter_UpdateTargetTurn`, `StoryCharacter_SimpleStep`, `MessageActor_WaitForState5E`,
`MessageActor_StartState0F`, `SceneCharacter_CommandFromScript`). By group: 28 Otenko scene-NPC functions of the frontier's BB34
group plus `PlayerParticleCloud_Destroy`/`RequestStop`; 14 Kuro (D774); 5 Tutorial Otenko
(8AAB); the rest are the shared story-character tables (units "Scripted message actor 08612344",
"State actor kind 086121C4" and the generic scene-character states:
`SceneCharacter_UpdateAlternateOneShotActionState`, `UpdateStopState`,
`Actor_OnDescendingFadeUpdate`, `Actor_OnRisingFadeUpdate`, `DisplayAnimation_SetPalette`,
`SunOrb_CreatePlayerTargeted`). Attributed per recipe in that run: story-states 45,
otenko-fade 15, kuro 14, story-kinds 14, otenko-states 13, motion phases 5, disappearance 4,
projected 2.

Left in the three groups (13 of 59), with the reason:

* No message selects the state: Otenko command state 0x16
  (`Otenko_UpdateAnimation3AtCurrentPosition`); Kuro command states 17 and 26
  (`Kuro_SetTargetToCurrentPosition`, `Kuro_UpdateMode26` and its animation
  `Kuro_UpdateState17AnimationB`); Kuro animation 9 (`Kuro_UpdateTargetFacing`, generic route
  states only).
* Tutorial Otenko motion phases 16 and 25-31 (`OnAnimationNoOp`, `UpdateFinishingAnimation`,
  `UpdateRotatingGrowth/Shrink`, `sub_081E99EC`, `UpdateInactiveAnimation`): no code sets mode 2
  with those phases. `TutorialOtenkoPalette_UpdateFade` needs a fade begun outside mode 2 (only
  `sub_081E99EC`, phase 29, does that). `TutorialOtenko_OnControllerIdle` is the children's empty
  idle callback.

## Findings

* **Kuro jump to a level target divides by zero (port differs from ROM, poll 1787).**
  `Kuro_UpdateJumpToTarget` sets `duration = Sqrt(-200 * (target.y - start.y)) / 10` (rounded);
  a target at the start height gives 0, and phase 1 then computes `Div(ticks * dx, 0)`. The ROM's
  BIOS `Div` by zero and the port's differ: Kuro at x/z 1377/1025 on the ROM, 1375/1023 on the
  port (start 1376/1024). No shipped script sends command 42 (the only producer of this state),
  so this is a synthesized-argument fault; the recipe jumps to a lower target (y 192).
* **The projected Otenko outside its scene reads a NULL camera (port differs, poll 1521).**
  `Otenko_EnterProjectedIdle` adds `gSceneCamera->x`; `gSceneCamera` is the scrolling tilemap
  panel (`src/ui/save/scene_tilemap.c`) that only the best ending's Coffin Bike scene creates.
  Created in bank 0000 the ROM reads BIOS bytes (x 25922) and the port 0 (x 1344): the NULL-read
  class of the earlier passes. The shipped creation (procedure 6316) always has the panel; the
  recipe stages in that scene instead.
* **Mummy death** (not reached): `Mummy_UpdateDying` is the chase group's `routePhaseCallback`,
  installed by `SceneActorRoute_UpdateTimedPhase` (behavior 19 of the approach table `08605C5C`)
  or by 7659. The timed phase is **not entered by any recipe**; route point attributes give
  behaviors 0-2 (`SceneActorRoute_AdvanceActorPoint`), and no C sets behavior 19 with a literal
  (`SceneActorTerrain_EnterState(..., 19)` does not occur; the remaining setters pass a variable:
  `SceneActorReaction_DispatchPendingCommands`, `SceneActorReaction_RestoreAfterTurns`). Killing
  a Mummy with the sword goes through `Mummy_UpdateDefeat` (already agreed by play), not
  Dying/Death. Next: find which saved behavior or command value 19 reaches the timed phase.

## Open, and the next group

1. The remaining not-attempted items of the fourth pass: the port-only link panels and Mimic
   contacts, the Roaming Object Dark Fang (`PlayerGrab_Hit`), the Otenko release branch (partner
   flag 16), the script selector flags.
2. What is left of the story-character tables: the generic path states 7-9 and 11-15 of
   `08612344` (`SceneCharacter_UpdatePath*`, `UpdatePhase*`, `UpdateTetherReactionState`) and
   the generic animations 7-8, 10-13 (`Actor_OnConfiguredAnimationUpdate`, `OnPathFollowUpdate`,
   `OnTimedIdleUpdate`, `UpdateNavigationWalk/Step`, `SceneActorAnimation_UpdateRouteWalk`):
   they follow a terrain route (`-i 2` placement with a route id, `SceneCharacter_GetPathNodeState`)
   rather than a message; `-i 4` placement enters `Actor_OnConfiguredAnimationUpdate` directly.
   `build/stage6/npcmap.py`-style mapping (message -> command state -> animation, with ledger
   status) is quick to redo from `SceneNpc_DispatchCutsceneCommands.c` and the two tables.
3. Boss states near a save (Armor 51, Vanargand 41, Ratatosk 40, Nidhoggr 35): more pilot play.
