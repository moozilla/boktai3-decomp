# NPCs: the scene actor, story characters, Kuro and Otenko

Tags: #npc #actors #scene #scripts #animation #subsystems

Code: `src/npc/` (431 functions). Read from the matched C on 2026-12-13/14. **Measured** means
checked against the game: the cutscene scripts (`tools/assets/cutscenes.py`, who speaks
before and after each command), the GCL place procs (`build/gcl/src`), or a render of the
sprite animation (`tools/assets/sprites.py anims HASH OUT.png N...`). **Played** means seen in
the emulator by the review (`notes/review/rv-read-npc_2026-12-14.md`): a probe on
`SceneCharacter_UpdateDisplay` logged each character's kind, command state, motion handler,
flags and position while a bank save or port-coverage recipe ran. Everything else is a
reading of the code and says (low) where it is a guess.

## What lives where

| Directory | What it is | Entry points |
|---|---|---|
| `npc/manager/` (0802D5B4–080308B0) | the scene actor manager (a task with a linked list of `struct SceneActor` and the message packet queue) and the shared actor code: allocation, drawable, shadow, motion primitives, talk cues | `SceneActorManager_Create` (registry 286F), `Actor_Allocate`, `Actor_InitMotion`, `Actor_InitDrawable`, `Actor_LinkToManager`, `Actor_PlayAnimationEntry` |
| `npc/story_character/` (081C66F8–081CE6DC) | **scene characters**: every townsperson, shop clerk and story character a script places (Trinity, Phantom Sabata, Carmilla, Zazie, ...) | `SceneCharacter_PlaceFromScript` (registry 8EA3), `SceneCharacter_CommandFromScript` (F9D7) |
| `npc/kuro/` (081D1720–081D2D28) | Kuro the cat in towns and cutscenes | `Kuro_CreateTagZeroFromScript`, `Kuro_CreateTagOneFromScript`, `Kuro_Create` |
| `npc/otenko/` (081CE9DC–081D16D8) | Master Otenko as a scene NPC | `Otenko_CreateFromScript` (BB34), `Otenko_CommandFromScript` (8918), `Otenko_StopFromScript` (6CBE) |
| `npc/sabata_rider/` (0811FAB8–08121338) | a small separate actor family (manager, motion, collision, script) | `SabataRider_*`, `SceneActor_DispatchCommands` |
| `npc/actor_sequence.c` (081C069C–081C0B94) | scripted actor sequences (background scroll, screen transitions) | `SceneActorSequence_*` |

All four NPC families use one object, `struct SceneActor` (0x384 bytes,
`include/npc/manager/scene_actor_lifecycle.h`). The bytes at 0x20..0x3F are a per-family
work area, `union SceneActorWork`: `effects` (Phantom Sabata and Carmilla), `trinity`
(Trinity's `dropHeight` at 0x22 and sun `orb` at 0x24), `kuro` (Kuro's moves). The same
bytes mean different things per family (0x24 is Trinity's orb pointer, Phantom Sabata's
`orbId`, Kuro's `phase`); every reader first checks the kind or belongs to that family's
motion table, so two meanings never meet on one actor.

## Scene characters

### Creation (SceneCharacter_PlaceFromScript)

A town or cutscene script calls proc `place_character` (8796), `place_character_on_floor`
(1677) or `place_character_default`, which call registry routine 8EA3:

| Keyword | Meaning |
|---|---|
| `-n` | instance name (proc `actor_name_of`, 1154, maps a character id to it) |
| `-k` | **kind** (`enum SceneCharacterKind`, default 9); stored in `SceneActor.kind` |
| `-p x y z`, `-d` | position and facing angle (0-255) |
| `-C a b` | Phantom Sabata only: fade mode and the sound bank (default 0x34) |
| `-i` | starting behavior, below |

`SceneCharacter_GetModelId`, `_GetPaletteIndex` and `_GetResourceVariant` index tables by
`kind - SCENE_CHARACTER_FIRST_KIND` (kind 4 is entry 0). `SceneCharacter_SetBodyHeight` puts
the display point above the position: 240 for children (19, 20, 21), 200 lying (28 bound
Trinity, 43), 528 floating (9 Carmilla; 29 Phantom Sabata while floating), else 400.

| `-i` | Start (command state, motion) | Notes |
|---|---|---|
| 0 | 1, `Actor_OnIdleUpdate` | stand |
| 1 | 0, `Actor_OnHiddenIdleUpdate` | hidden, no shadow |
| 2 | path-node state, or 6 configured animation | follows its route if it has one |
| 4 | 6, `Actor_OnConfiguredAnimationUpdate` | |
| 5 | 0x12, `SceneCharacter_IdleTalkable` | talkable idle |
| 6 | 0x62, `SceneCharacter_IdleFaceTarget` for Phantom Sabata, else 6 | |
| 7 | 0x61, `SceneCharacter_IdleTalkablePose` for Phantom Sabata, else 0x12 | |
| 8 | Zazie: 0x2A `Zazie_Doze`; Trinity: 0x4E `Trinity_LieFallen` | played: Zazie asleep on an inn bar stool (a Z every 64 frames, talkable without a cue); Trinity lying on the floor after the Count |

`StoryCharacter_CreateFromScript` (key BD3D, model E02E only) is a second creator that no
shipped script calls (measured: BD3D appears only as a `set_stage_palette` argument).

### Kinds (enum SceneCharacterKind), measured

Identities come from the speakers of the talk proc each place proc reaches, cutscene
speech, and sprite renders. **Played** in San Miguel (bank saves 0017 and 0066, each building
entered from the town map): the kind byte of every character on screen, checked against the
speaker name when talked to (Lady, Marcello, Violet, Coffin Shopkeeper, Coach) or against who
stands there (the shop clerks, Smith at the smithy, Ennio in the clock tower, Zazie asleep in
the inn, the coffin bike in the garage). Where they stand: item shop 4, accessory shop 7,
weapon shop 6, smithy 15, clock tower 25, inn 5/16/26, home 19/22, garage 24/43, library 8.

| Kind | Character | Sprite | Placed by |
|---|---|---|---|
| 4 | item-shop clerk | DFDE | item_shop (1985) |
| 5 | Zazie ("Girl in Knee Socks") | DFEE | 2365 |
| 6 | sword-shop clerk | 1778 | sword_shop (1918) |
| 7 | accessory-shop clerk | E01E | accessory_shop (2042) |
| 8 | Lady ("Mysterious Woman") | E02E | lady_records (2269) |
| 9 | Carmilla ("Phantom Girl") | E2DE | 6140, 6175 |
| 10 | Carmilla in the memory with Sabata (cutscene 45) | E2DE | |
| 11, 12, 13 | old man, old woman, older girl | E2EE | 3002, 3120 |
| 15, 16, 18 | Smith, Marcello, young man | DFCE | 2108, ... |
| 19, 20 | Violet, girl with braids | DFFE | 2488, 3058 |
| 22, 24 | Coffin Shopkeeper, Coach ("Sunglasses Man") | E03E | 2488, 2178 |
| 25, 26 | Ennio, Luis | E04E | 2376, ... |
| 27 | Trinity ("Boy in Blue Poncho" before her name is given) | 35E3 | 8 procs |
| 28 | Trinity tied up | 35E3 variant 1 | 3592, 4339, 4914 |
| 29 | Phantom Sabata (Django's sprite) | DE23 | 1731, 6172, 6587 |
| 30-42 | unnamed townsfolk | DFCE | |
| 43 | the coffin bike parked in the San Miguel garage (played; drawn lying, height 200) | 2499 | |
| 14, 17, 21, 23 | never placed (`SCENE_CHARACTER_UNPLACED_*`, named by sprite) | | |

### Two state machines

Each character runs a **command** machine (`state`, `stage`, `commandEntered`) and a
**motion** machine (`motion`, `motionCallback`, `animationEntered`, `animationPhase`,
`finished`). The callbacks a placed character gets:

| Slot | Function | Job |
|---|---|---|
| `query` | `SceneCharacter_OnStateChange` | called by `Actor_TickCallbacks`: if `requestedMotion` is 1..0x60, install motion `gSceneCharacterStateEntries[requestedMotion]` |
| `callbacks[0]` | `SceneCharacter_OnFrameUpdate` | move and animate (`Actor_UpdateMovementAnimationAndEffects`), read cutscene messages (`SceneCharacter_DispatchCutsceneCommands`), clear `requestedMotion` |
| `callbacks[1]` | `SceneCharacter_OnCommandUpdate` | run command state `gSceneCharacterCommandStates[state]` (100 entries) |
| `callbacks[2]` | `Actor_TickCallbacks` | clear `flags` and `finished`, count `stateFrame`, call `query`, run `motionCallback(ctx, actor, frame)` |
| `callbacks[3]` | `SceneCharacter_UpdateDisplay` | draw |
| `destroy` | `SceneCharacter_OnDestroy` | |

The chain for one cutscene step: a kind-5 cutscene message (or a script packet, proc 1679)
carries a **command byte** C → `SceneCharacter_DispatchCutsceneCommands` enters command state
S (some commands pick S by kind) → the command handler sets `requestedMotion` to motion M on
entry → `SceneCharacter_OnStateChange` installs M → M sets `finished` → the handler consumes
the message (`Trigger_ConsumePending`) and the cutscene goes on. Command handlers are named
after the motion they request: `Trinity_CommandStandUp` requests `Trinity_StandUp`.
`include/npc/story_character/state_actor.h` has the handler shapes: WAIT (request, consume
when finished), GO (request and consume at once), RESTART (back to state 1 when finished),
REPEAT (`Trinity_CommandFallAndLand`: motion 60, then 61).

### Command bytes (measured from the cutscene scripts)

| Command | State | Motion | Who | Seen in |
|---|---|---|---|---|
| 0 | 0 idle | | everyone | Trinity 21 uses |
| 1 | 1 stand (Phantom Sabata: 93 `PhantomSabata_CommandStandFront`) | | | |
| 3 | 3 turn | | Otenko 277, Trinity 106 | "face" |
| 4, 5 | 16 `SceneCharacter_CommandMoveToPosition` | 14 `Actor_UpdateRunToPosition` | Trinity 108 | "walk_to" |
| 26 | by kind | Carmilla `Carmilla_StartGesture` (20), item clerk 27, Zazie 35, Trinity `Trinity_Crouch` (65), bound Trinity 76, Phantom Sabata `PhantomSabata_FacingGesture` (83) | | |
| 27 | by kind | Trinity `Trinity_TurnToLook` (51), Carmilla `Carmilla_GestureOnce` (21), Phantom Sabata `PhantomSabata_HoldFrontPose` (84), clerk 28, Zazie 36 | | cs8 "Wait a sec... Solar Boy?" |
| 28 | 54 | `Trinity_HoldLook` (52) | Trinity | |
| 30 | by kind | `Carmilla_GestureSequence` (22), clerk 31 | | cs47 |
| 65, 66, 67 | 20, 21, 22 | blinks 17, 18, 19 (continuous, slowing, accelerating) | Carmilla, Phantom Sabata, Otenko | |
| 70 | 55 | `Trinity_TalkGesture` (53) | Trinity 19 uses | while she talks |
| 71 | 56 | `Trinity_RaiseWhip` (54): anim 19 once, then she holds the whip up | | cs26 "I'm gonna defeat you!"; cs107 after the crack (played) |
| 72 | 57 | `Trinity_RunToTarget` (55): runs at the target | | cs54, cs107 "Stop, Trinity!" (played) |
| 73 | 58 | `Trinity_CrackWhip` (56) | | |
| 74 | 59 / 82 | `Trinity_FallOnBackside` (57) / `TrinityBound_DropToGround` (78) | | |
| 75 | 60 | `Trinity_KnockedDown` (58) | 17 uses | cs26 after the Count's blow |
| 76 | 61 | `Trinity_RecoverFromFall` (59) | | |
| 77, 78, 79 | 62, 63, 64 | `Trinity_FallFromSky` (60), then 61 or 62 | | "Woaaah!" |
| 80 | 65 | `Trinity_LandFromFall` (61) | | cs8, before "OUCH!" |
| 81 | 66 | `Trinity_ComeTo` (62) | 15 uses | cs28 "I-I'm alive!?" |
| 82 | 67 | `Trinity_StandUp` (63) | 20 uses | after "OUCH!" |
| 83 | 68 / 81 | `Trinity_CrouchBriefly` (64) / `TrinityBound_RunSequence` (77) | | cs43 |
| 84 | 70 | `Trinity_Wave` (66) | 21 uses | as she leaves ("Later!") |
| 85-88 | 71-74 | `Trinity_HoldChart`, `_RaiseChart`, `_ShowChart`, `_LowerChart` (67-70) | | cs81, the sea adventure |
| 89 | 75 | `Trinity_RaiseSunOrb` (71) | | cs107 |
| 90 | 76 | `Trinity_DriftUp` (72) | | cs107 |
| 91 | 77 | `Trinity_AscendInLight` (73), then hidden | | cs107 ending |
| 92 | 79 | `TrinityBound_StartStruggle` (75) | | |
| 93-99 | 83-91 | Phantom Sabata: `_HoverBob`, `_LandOnTerrain` (cs142), `_SwingScarf`, `_Disperse` (cs141), `_PulsePalette` (cs134), `_PulsePaletteAlternate` (cs126), `_MoveToTarget` (cs129) | | |
| 101 | 92 | `PhantomSabata_DissolveIntoOrb` (88) | | |
| 102 | 19 | `SceneCharacter_FaceSceneTarget` (16) | | |
| 103 | 93 | `PhantomSabata_StandFront` (89) | 13 uses, first step of a scene | |
| 105, 106, 107 | 94, 95, 96 | `PhantomSabata_TurnAside` (cs48), `_SwingScarfDelayed` (cs145), `_Spin` (cs129) | | |
| 108 | 99 | `SceneCharacter_StartWalkAnimation` (95) | | |

Commands 29, 31-40, 49-55 and 59-62 reach the clerk, Zazie, Violet and Smith motions
(`Actor_UpdateKindFourEntryFour`, ...); no cutscene uses them, so they are unnamed (shop
scripts send packets through `MessageWindow` choices, proc 12007).

### Animation entries

`Actor_PlayAnimationEntry(actor, entry, ...)` indexes the character's table
`sSceneActorAnimations<sprite>[_variant]` (`src/npc/manager/scene_actor_lifecycle.c`):
`{kind, stride, animation}` where `animation` is the animation's position in the sprite
package. Entries 0-3 are idle and walk in every table. Trinity (35E3), measured from renders:

| Entry | Anim | What it shows | Motion |
|---|---|---|---|
| 4, 5 | 7, 8 | turn the head, hold the look | `Trinity_TurnToLook`, `_HoldLook` |
| 6-8 | 11-13 | arm gesture loop | `Trinity_TalkGesture` |
| 9 | 17 | run cycle | `Trinity_RunToTarget` |
| 10-12 | 19-21 | raise and crack the whip | `Trinity_RaiseWhip`, `_CrackWhip` |
| 13-15 | 25-27 | fall onto her backside, sitting | `Trinity_FallOnBackside`, `_KnockedDown`, `_RecoverFromFall`, `_LieFallen` |
| 16, 17 | 31, 32 | arms flailing in the air | `Trinity_FallFromSky`, `_LandFromFall`, `_DriftUp`, `_AscendInLight` |
| 18-20 | 35-37 | crouched, rising | `Trinity_ComeTo`, `_StandUp` |
| 21 | 41 | crouch | `Trinity_Crouch`, `_CrouchBriefly` |
| 22 | 43 | long gesture with a sound | `Trinity_Wave` (low) |
| 23-26 | 54-57 | a large chart held at her side, lifted, overhead, lowered | the chart motions (the object reads as a sea chart, low) |

Phantom Sabata (DE23 variant 2): entries 4/5 = anims 472/471 (scarf held, scarf swung),
7 = 454 (side-on), 10 = 449 (front and back alternating: a spin), 11 = 456 (front), 13 = 323.

### Per-frame flags (enum SceneActorFlag)

`Actor_TickCallbacks` clears `flags` each frame; motions set them again.

| Flag | Effect | Reader | Played |
|---|---|---|---|
| 0x100 HIDDEN | drawable and shadow hidden this frame (the blinks) | `scene_actor_animation.c` | set by hidden idle, Carmilla's blink, `Trinity_AscendInLight` as she fades out |
| 0x400 FREE_HEIGHT | height not snapped to the terrain (floating, falling) | `Actor_UpdateMovementAnimationAndEffects` | set while `Trinity_KnockedDown` throws her up (y 256 to 556) and `Trinity_DriftUp` lifts her |
| 0x800 TALKABLE | the nearest scripted actor with it shows a cue; A runs its script | `scene_actor_animation.c` talk loop | set only near the character; a bubble appears and A opens its dialogue (Coach, Marcello, Lady, Violet) |
| 0x1000 SOLID | bodies within 100 units are pushed out | `Actor_EmitTowardNearbyActors` | set by every idle townsperson; walking at the Lady stops 102 units from her |
| 0x2000 NO_TALK_CUE | talkable without the cue | talk loop | set by `Zazie_Doze` (with TALKABLE) |

`SceneCharacter_IdleTalkable` (motion 15) sets SOLID every frame, and TALKABLE when
`SceneCharacter_IsTargetNearAndFacing` holds and the `query` callback does not refuse. Every
caller passes `checkAngle` 0, so only the distance box counts (`interactionRange` in x and z,
255 in y); the facing test in that function is never used.

## Numbers a modder can change

| Number | Where | Effect |
|---|---|---|
| 240 / 200 / 400 / 528 | `SceneCharacter_SetBodyHeight` (`SCENE_CHARACTER_HEIGHT_*`) | display height: child, lying, default, floating. Phantom Sabata's floating height is also written directly by `SceneCharacter_PlaceFromScript` and `_CommandFromScript` (`-i 6`/`7`) and by command 103 in `SceneCharacter_DispatchCutsceneCommands`, all with the same constants |
| 0x34 | `SceneCharacter_PlaceFromScript` | Phantom Sabata's default sound bank (`-C`) |
| 0x400, 0x1000 | `StoryCharacter_CreateFromScriptEntry` | interrupt and proximity ranges of the unused BD3D character |
| 8 per frame | `SceneCharacter_IdleFaceTarget` | turn speed toward the target |
| 16 frames | `SceneCharacter_UpdateContinuousBlink` | blink period |
| 0x40 over 120 frames, sound 0x577 | `Trinity_AscendInLight` | how far and how long she rises, the brightening |
| 0x34, 0x174, 0x16F | `SCENE_CHARACTER_PULSE_*` | the palette banks Phantom Sabata's pulses blend between |
| 0x60 | `SceneCharacter_OnStateChange` | highest motion number a command may request |

## Unknowns

* The clerk, Zazie, Violet and Smith motions (motions 23-50) and the commands that reach
  them: no cutscene uses them; their renders are too small to read a gesture.
* Bound Trinity's anims 44-48 (motions 75-78) are named from the code's shape only: no bank
  save or recipe reached cutscenes 34, 36 or 89, where bound Trinity appears.
* The chart motions (cutscene 81, started by proc 4311) were not played either; the object is
  a reading of a render. `Trinity_Wave` was played (Nidhoggr and White Forest scenes): a
  one-arm gesture to the side, not clearly a wave. `Trinity_CrouchBriefly` is a short dip.
* Kind 26 (Luis) was only seen, not talked to: the man in the black hat in the inn.
* Kuro, Otenko and the Sabata rider were not re-read in this pass; Kuro's private views were
  folded into `struct KuroMoveWork` (`animationGroup` 0 or 1 from its two creators).
