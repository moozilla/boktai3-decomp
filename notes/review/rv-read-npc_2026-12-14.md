# Review rv-read-npc, 2026-12-14

Tags: #review #npc #actors #readability

Branch `claude/wk-rv-read-npc`, from `origin/claude/wk-read-npc` (the worker's branch), with
origin/main merged twice (batches 160-161, then 162: `nodeId` -> `pointWait` kept, the
worker's `speed`/`speedSquared` kept). Worker note: [notes/read-npc_2026-12-14.md](../read-npc_2026-12-14.md)
(renamed from its placeholder name). Document: [docs/subsystems/npc.md](../../docs/subsystems/npc.md).

## Method

* Emulator: `tools/emu/harness` with a probe on `SceneCharacter_UpdateDisplay` (callbacks[3],
  r1 = the actor) reading kind, command state, motion, `flags`, position and `motionCallback`
  (offsets from `tools/struct_views.py`); the player's position from `SceneActorManager.target`
  (`0200B254` in San Miguel interiors). San Miguel: bank saves 0017 and 0066 continued, every
  building entered from the town map (the map is a free cursor: from the start UP UP, then
  accessory L2, item L5, home R4, smithy R7, weapon shop R11, bank U3 L7 U3, clock tower
  U3 L9 U2, inn U3 R7 U3, garage U3 L9 D3, library U3 R11 U3, 8-frame holds 50 frames apart);
  walking up to characters and pressing A to read the speaker. Cutscenes: port-coverage recipes
  converted to harness scripts (`holdt` on `Input_UpdatePadStates`), the probe logging every
  change of (state, motion). Scripts are in `build/rv/` of the review worktree (not committed).
* Linter: `tools/concessions.py --no-compiler src/npc` on an export of the worker's base
  (6c60af8a87) and on this branch; census: `tools/readability.py --list --class all src/npc`
  on both.

## Verdicts

| Item | Verdict | One line |
|---|---|---|
| `struct SceneActor` (one layout, 0x384, size check) | KEEP | offsets agree with readers the note did not cite (Kuro's private `sub20` view: duration 0x2E, start 0x30-0x34, flag 0x36, all match `KuroMoveWork`; `StateActor`'s receiver at 0x168) |
| `union SceneActorWork` | KEEP AND FIX | truthful, not a device: Phantom Sabata's `effects` (particle pool at 0x20, orb 0x24, hover tag 0x26) are read only after a kind-29/9 test; Trinity's `dropHeight` 0x22 and `orb` 0x24 only in Trinity motions; Kuro's only in `src/npc/kuro`. Fixed two false comments (Zazie never hovers; Kuro's 0x36 is set by cutscene commands 37-41, not "states 21 and 26") |
| `enum SceneCharacterKind` | KEEP AND FIX | 13 kinds played in San Miguel; kind 43 is the garage's coffin bike, not an unnamed "sequence figure" (renamed `SCENE_CHARACTER_COFFIN_BIKE`) |
| `enum SceneActorFlag` | KEEP | all five measured (below) |
| motion and command names | KEEP AND FIX | 14 played in their cutscenes; `Trinity_DrawWhip` -> `Trinity_RaiseWhip`, `Zazie_IdleTalkableAttached` -> `Zazie_Doze` (with their command handlers) |
| `sprites.py anims` | KEEP | works (35E3 anims 19-21, 31 rendered); added `tests/tools/test_sprites_anims.py` |
| census and linter | KEEP | story_character 23 -> 124 clean is real (below); linter unchanged |
| `docs/subsystems/npc.md` | KEEP AND FIX | document test 5.5/8 -> 8/8 |
| regroup | FIXED | runs clean on the merged tree; one category rule added |

## Kinds measured (San Miguel)

| Kind | Where | How |
|---|---|---|
| 4 item-shop clerk | item shop | the girl behind the counter |
| 5 Zazie | inn, on a bar stool | pink-haired girl, asleep ("Z" over her head); state 0x2A |
| 6 sword-shop clerk | weapon shop (ブキヤ) | the man behind the counter |
| 7 accessory-shop clerk | accessory shop | the blond man behind the counter |
| 8 Lady | library | talked: speaker "Lady" |
| 15 Smith | smithy (カジヤ) | the bald bearded man at the anvil |
| 16 Marcello | inn | talked: speaker "Marcello" |
| 19 Violet | home | talked: speaker "Sumire" (Violet) |
| 22 Coffin Shopkeeper | home | talked: speaker "Coffin Shopkeeper" |
| 24 Coach | garage | talked: speaker "Coach" |
| 25 Ennio | clock tower | the old man in white |
| 26 Luis | inn | seen only: the man in the black hat (not reached to talk) |
| 43 coffin bike | garage | the coffin-shaped bike with the sun emblem; drawn lying (height 200) |

The four "unplaced" kinds (14, 17, 21, 23) appeared in no building of either save; the claim
that no script places them stands on the worker's script search, which I did not repeat.
Kinds 9/10 (Carmilla, and Carmilla beside her memory self) played in
`pilot-white-forest-carmilla-blend`; 27 in six recipes.

## Flags measured

* SOLID 0x1000: on every idle townsperson; walking straight at the Lady stops the player at
  z distance 0x66 (102; the push radius is 100).
* TALKABLE 0x800: appears only when the player is within the box; a bubble appears over the
  head and A opens the dialogue (Coach, Marcello, Lady, Violet). `IsTargetNearAndFacing` is
  always called with `checkAngle` 0: proximity only (doc corrected).
* NO_TALK_CUE 0x2000: set with TALKABLE by `Zazie_Doze` (not reached in play; code reading).
* HIDDEN 0x100: hidden idle, Carmilla's accelerating blink, `Trinity_AscendInLight`.
* FREE_HEIGHT 0x400: `Trinity_KnockedDown` (y 256 -> 556 -> 256), `Trinity_DriftUp`
  (275 -> 572), `Trinity_AscendInLight` (572 -> 635).

## Motions measured

| Name | Scene played | Verdict |
|---|---|---|
| Trinity_ComeTo, _StandUp | cs107 (Ratatosk), Nidhoggr, White Forest wall | TRUE |
| Trinity_KnockedDown | cs107 when Ratatosk strikes her; White Forest | TRUE (thrown up, then down) |
| Trinity_RunToTarget | cs107 "Stop, Trinity!" (z B80 -> CE4, at Ratatosk) | TRUE |
| Trinity_CrackWhip | cs107, White Forest | TRUE (a whip line hits the target) |
| Trinity_DrawWhip | cs107 right after the crack, held while Ratatosk says "Why you...!" | RENAME `Trinity_RaiseWhip` (anim 19: she raises the handle; also cs26) |
| Trinity_RaiseSunOrb, _DriftUp, _AscendInLight | cs107 ending | TRUE (y rises; blinks out; hidden) |
| Trinity_LieFallen | Lifeless Town after the Count | TRUE (lying the whole scene) |
| Trinity_TalkGesture | White Forest wall, while she talks | TRUE |
| Trinity_Wave | Nidhoggr, White Forest | NEUTRAL, stays low: a one-arm gesture to the side |
| Trinity_CrouchBriefly, _Crouch | White Forest wall | stays low: a short dip |
| Carmilla_StartGesture, SceneCharacter_UpdateAcceleratingBlink | White Forest | ran as named |
| Zazie_IdleTalkableAttached | San Miguel inn | RENAME `Zazie_Doze`: she sleeps; the attachment is the Z |

Not reached: bound Trinity (cutscenes 34, 36, 89; recipe `white-forest-trinity-release` needs
a `callproc`, which the plain harness only runs in portcov mode) and the chart motions
(cutscene 81, proc 4311). They stay low with "Unmeasured" in `symbols/functions.csv`; measured
names went to `medium` with the scene in the note.

## Nothing hidden

* Linter (`--no-compiler`, src/npc): 1 error, 158 warnings before and after, the same set by
  kind (literal-param 70, literal-local 62, store-helper 18, const-local 4,
  single-use-predicate 4); the differences are the same warnings with enum names. With the
  compiler checks this branch also has no dead-code/proved-zero warnings. (The worker's 173
  counted differently; the before/after equality holds.)
* Census: src/npc 130/165/136 -> 229/143/59 clean/minor/hard; story_character 23/94/79 ->
  124/67/5 (confirmed). Of the 101 story_character functions that moved to clean I read ten
  (HoldLook, RecoverFromFall, CrackWhip, RaiseChart, TalkGesture, StartWalkAnimation and four
  command handlers): the gain is real: numbered names (`StoryCharacter_UpdateAnimation15State`,
  `MessageActor_WaitForState54`), `u32 a`/`r` and raw kind numbers became the motion's name,
  `context`/`entry` and `SCENE_CHARACTER_*`. Two pieces of steering the census missed were in
  "clean" functions and are fixed: `Trinity_TalkGesture` reset `stateFrame = state` (a known 0)
  and `Trinity_FallFromSky` set flags as `0x80 << 1` / `0x80 << 3`; both now plain and still
  match. `Trinity_CrouchBriefly`'s `u32 zero` is needed for the match and stays (visible,
  const-local). The 26-case kind switches with one live case are the compiled jump tables.
* Also fixed: Phantom Sabata's floating height (0x210, 528) and the default 400 were written
  as literals in a local named `speed` in `SceneCharacter_PlaceFromScript`,
  `_CommandFromScript` and `_DispatchCutsceneCommands`; now `height` and
  `SCENE_CHARACTER_HEIGHT_*` (the first document test caught the modder trap).

## Regroup

The worker's failure (groups outside npc with no category rule) no longer occurs on the
merged tree: batches 160-162 named those regions. One unit was still unclassified, "Frame"
(0822E5F4-0822ED64, `Frame_*` and `Lens_*`, the gun frame and lens inventories split off
"Game state"); added a `system` rule bounded to that address range. `tests/tools/test_progress.py`
passes.

## Document test (eight questions, haiku)

1. Zazie with `-i 8`: what she does, talkable, cue? (asleep, Z every 64 frames; talkable; no cue)
2. Who decides motion 15's talkability, which flags? (`SceneCharacter_IsTargetNearAndFacing`
   and `query`; SOLID always, TALKABLE when near)
3. How close before being pushed, which function? (100 units, `Actor_EmitTowardNearbyActors`)
4. Command 72 for Trinity? (state 57, motion 55 `Trinity_RunToTarget`, runs to the target)
5. Trinity's orb offset and its meaning for Phantom Sabata? (0x24; `orbId`, tag at 0x26)
6. Where to change Phantom Sabata's floating height? (`SCENE_CHARACTER_HEIGHT_FLOATING`, 528)
7. Kind 43? (the coffin bike in the San Miguel garage)
8. Command 71's motion and cutscenes? (raises the whip, anim 19; cs26 and cs107)

Before (worker's doc and tree): 5.5/8. Q1 could not tell what she does; Q7 cannot tell;
Q8 "draws the whip", cs26 only; Q6 right but found the 0x210 literals a modder would miss.
After (fresh agent, this branch): 8/8.

## What remains unreadable

* `message_actor_08612344.c` still types the scene-character command handlers as
  `struct StateActor` (the boss actor view) because the `STATE_COMMAND_*` macros in
  `state_actor.h` name `StateActor` members; folding needs SceneActor versions of the macros
  (or member names shared by both) and touches Kuro, Otenko and `src/ui/results/time_result.c`.
* Private views remain in Kuro (`Kuro_DispatchCutsceneCommands`'s `TaggedSceneNpc`/`sub20`,
  `_UpdateTargetFacing`, `_PlayTaggedAnimation`, `_BlendPalette`), Otenko and
  `SceneActor_DispatchCommands`; their offsets agree with `SceneActor`.
* Motions 23-50 (clerks, Zazie, Violet, Smith) keep numbered names: the San Miguel probes saw
  the townsfolk only in idle states 6/10 (motions 2 and 9), never in those motions.
