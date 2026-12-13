# Cutscenes: the SceneMessages event tables

Tags: #scripts #scene #actors

Every scripted cutscene in the game is a data table played by one small
director, `SceneMessages` (`src/script/demo_manager.c`). The scene
script starts it, names the scripts it may call, and gets control back when
it ends; between those, the table moves the camera, the characters, the
screen and the sound. `python3 tools/assets/cutscenes.py N` prints one as a
timeline. The Studio's Browse has every cutscene under **Cutscenes**, by
place, with its timeline, speakers and portraits. A worked example, the whole
prologue: [gcl/examples/prologue.md](../gcl/examples/prologue.md).

## Change a scene

Use the [GCL workspace](../tools/gclsubset/README.md) to recover one of the
240 scenes as editable JSON. Keep all generated material under `build/`.

~~~sh
build/venv/bin/python -m tools.gclsubset scene 0 --to build/dream.json
~~~

In step 1 (zero-based), change the director wait from 120 frames to 10.
Leave the opening one-frame wait in step 0 alone. Then run

~~~sh
build/venv/bin/python -m tools.gclsubset build --scene build/dream.json --layout redirect -o build/dream.gba
~~~

In `tests/prologue.txt`, the next step now starts at frame 6872 instead of
6982. The first dialogue call reaches GCL 6540 at frame 6903 instead of
7013. Both differences were observed in mGBA. The `--scene` option is
repeatable and works alongside individual `.gcl` edits or `--from` for
an extracted tree.

Use `scene 24 --info` to see a branching scene's script bindings, trigger
positions and callbacks. In Python, call `director.describe(24)` from
`tools.gclsubset`. Its `source` object contains the editable steps. For a
single scene, `image, report = director.rebuild({24: source})` returns a
new image and changed ranges. After editing GCL, pass `rom=image` and
`script_report=report` from `project.rebuild` to reserve the GCL tail and
respect updated script bindings.

Every command names a receiver class and either a known action or its
unresolved numeric code. A fixed manager ID is implicit where possible.
Other receivers and the binding used by a director run are hexadecimal
strings. Named arguments such as `frames`, `x` and `song` are followed by
`args` for extra signed halfwords. `advance` requests a trigger. Each step
needs one trigger, signal wait or explicit stop. The compiler checks known
message shapes, receiver queue limits, script bindings when available,
and the reachability of the entry steps. It cannot ensure a receiver will
exist or finish its motion at runtime. The command labels reflect current
interpretations. Unknowns remain explicit.

The default layout overwrites fitting messages and redirects scenes that
change shape or overlap shared data. Redirect mode always builds a fresh
scene, then updates one index word. The compiler reads each edit back through
the new pointers. In-place editing of camera targets, waits and many other
parameters needs no free space.

## Starting one

```
SceneMessages_ScriptStart(scene=2, step=0, ids=[0xd04c, 0x9786, 0x4b06, 0xe962, 0xa6ce],
                          scripts=[proc_6542, proc_1675, proc_1687, proc_1753, proc_1742], onfinish=proc_6538)
```

Command 7348 (`SceneMessages_ScriptStart`, `08020DF0`) reads keyword `d` (the
table index, 0–239), `c` (the step to start at), `p` (up to 16 ids), `P` (the
scripts, same order) and `e` (the procedure to run at the end). The director
is the receiver `0x4E69`, registered when a scene starts.

## The table

`gEventBytecodePtrs` (`08E8755C`) holds 240 pointers, one per cutscene; each
points to an array of steps (null-terminated), each step to a null-terminated
array of messages. `SceneMessages_GetEventMessage(n, step, i)` returns message `i` of a step.
All 240 slots are used: 3,651 steps and 7,790 messages. The GCL compiler
finds 230 starts across 220 distinct slots. There is no observed literal
start for the other 20.

The physical order is packets from `08E615F0`, lists of message pointers
from `08E785CC`, lists of step pointers from `08E83890`, then the index.
The linker rebuilds all pointers and null terminators from scene order.
The entire span is one data unit separate from the GCL image.

The eight bytes at `08E6290C` inside scene 5, step 0, message 0 are also
`gLinkPlayerDefaultActionState`. The linker preserves this alias. Three
screen fades in scene 126 declare only eight arguments. `SceneCommands_Fade`
also reads the following halfword, which is the next director receiver ID.
A guard prevents an edit from changing that value inadvertently.

A message is `8 + 2 * nargs` bytes:

| Offset | Size | Field |
|---|---|---|
| 0 | u16 | receiver: an instance name (the NAME of `chara TYPE NAME`) or a manager's fixed name |
| 2 | u8 | receiver kind (below) |
| 3 | u8 | 1: the step ends when this message is finished |
| 4 | u16 | unknown4, nonzero in 404 messages (1, 3 or 4) |
| 6 | u8 | command (per kind) |
| 7 | u8 | nargs |
| 8 | s16[nargs] | arguments |

## The step loop

`SceneMessages_Update` (`08020B8C`) runs each frame. When the advance flag
(`+0x1E`) is set it moves to the next step and hands that step's messages to
their receivers (`SceneMessages_Enqueue`, double-buffered by
`SceneMessages_SwapBuffers`). A step with no messages ends the cutscene and
runs `onfinish`. Every receiver takes its messages in its own task and
switches on the command byte. A message with byte 3 set leaves the receiver
"pending" (`sub_08020D54`); when the receiver finishes that command it calls
`Trigger_ConsumePending(receiver, 1)`, which sets the director's advance flag
(`sub_08020D28`). The queue can hold four messages per receiver per step. Of the 3,651
steps, 2,739 have one trigger and 902 wait for a signal. The other ten call
a callback and then procedure 1665, which stops the director.

These ten stops separate alternative paths in scenes 24, 36, 47, 86, 87,
88, 109, 150, 231 and 239. Each has a second start reading the selected
director step at `r700[0x2b0]`. For example, 2892 takes a choice in scene
24. It resumes 2891 at director step 5 or 18 and the next dialogue case
is 5 or 9. The editor derives both targets from the actual assignments.
Keep the step count of branching scenes intact and preserve the meaning
of the indexed steps.

The director's own commands (kind 1, `SceneMessages_Dispatch`):

| Command | Meaning |
|---|---|
| 0 run | call the script of `ids[k]` (first argument = that id; the rest are the script's arguments), `SceneMessages_RunScript` |
| 1 wait | wait N frames (a step that waits N lasts N + 1 frames; checked against a headless run of the prologue) |
| 2 wait_signal | wait until a script calls `SceneMessages_ConsumeSignal` (command 2502) |

### Dialogue

The first script is usually the starter's own procedure, written as a
`match` on a counter (`r700[0x119]`). Starting the cutscene runs case 0. Each
"run" of it from the table runs an odd case: show a message
(`sub_08030D9C(text=...)`, command 1C64) and `message_then` itself
(`proc_1022`), so when the player dismisses the window the script runs again,
into the even case: `close_message_window`, then the signal. The step pairs
the run with "wait for the signal", so it lasts until the player presses A.
One run is one message (a message is one or more pages, up to a string with
`<END>`). `cutscenes.py` replays the counter, two cases per run, to put each
message in its step. (Until 2026-10-17 it counted one case per run and
labeled every other message "close window"; the showcase scene, built from
this description, is what showed it was wrong.)

## Receiver kinds and their commands

A kind is the class of the object that registered
(`SceneMessages_RegisterReceiver(id, kind)`, `08020CD4`). Names in `cutscenes.py`
are low confidence unless the handler is named; the rest print as
`cmdN<handler>`.

| Kind | Receiver | Registered by | Dispatcher | Commands used | Read so far |
|---|---|---|---|---|---|
| 1 | director `4E69` | SceneMessages_Initialize | SceneMessages_Dispatch | 3 | all |
| 2 | player characters (`F5EB` the player, `2B06` actor_name_of 102) | sub_0815D688 | PlayerCue_Dispatch (52 cases) | 29 | all handlers matched and named (table below) |
| 3 | registry actors | SceneActorRegistry_RegisterCategoryReceiver, Armor_Create | | 6 | |
| 4 | scene actors (Vanargand, Ratatosk...) | SceneActors_Initialize | SceneActors_DispatchCommands (67 cases, inline) | 43 | most set state 2 with a sub-state (0-8, 10-14, 18-24, 66); 2 place(x, y, z), 9 effect, 15/16 graphics variant, 25 flash; 26-65 do nothing here |
| 5 | NPCs (`place_character`) | Otenko_CreateFromScript, Kuro_Create | Otenko_DispatchCommands (68 cases) | 62 | the player's shapes: 1 stand, 3 face, 4 walk_to (speed 10), 5 run_to (speed 20), 25 pose, 26 pose_end, 64 place(x, y, z); 13-16 swap the palette; most others set state 0 with a sub-state |
| 6 | camera `FF40` | Camera_Initialize | Camera_DispatchCommands | 4 | all matched: 0 reset, 1 snap_to(x, y, z), 2 pan_to(x, y, z, frames), 3 return_to_default(frames), 4 sway(a, b, mode), 5 follow_player(frames) |
| 7 | screen `730A` | SceneCommands_TaskInit | SceneCommands_Dispatch | 8 | all matched: 0 particles_at, 1 particles_stop, 2 particles_on, 3 fade(out, speed, r, g, b, bg, obj, other, 0), 4 fade_palette, 5 blend_palette, 6 quake(frames, strength), 7 quake_stop, 8 flash, 9 done |
| 8 | audio `D3A9` | SceneAudioEvent_Register | SceneAudioEvent_DispatchPending | 9 | all (named handlers): 0 play_sound, 2 start_bgm, 4 pause_bgm, 5 fade_out_bgm, 6/9 channel 12 |
| 9 | scene panel | PileDriver_RegisterReceiver | PileDriver_DispatchCommands | | |
| 10 | group objects, staged effects, stacked actors | BatFlock_Initialize and others | | 7 | |
| 11 | coffin bike | CoffinBike_RegisterMessageReceiver | CoffinBike_DispatchCommands | 7 | impact, stagger, recoil, emitter and attachment commands |
| 12 | Sabata rider | SabataRider_RegisterMessageReceiver | SceneActor_DispatchCommands | 4 | knockback fall, timed effect start and stop, attachment |

Character instance names come from `actor_name_of` (proc 1154), a table from
a character number to a name hash; `cutscenes.py` prints `character N` for
those not identified on screen yet (1 is Otenko).

### Player commands (kind 2)

Handlers are `PlayerCue_*` (`0815AE94`–`0815C73C`); each sets a motion with
`sub_0813AFEC(p, motion, variant)` (`+0x457`/`+0x458`) and an update routine
in `+0x58C`. Directions are 0–7. Names with evidence come from screenshots of
the prologue (cutscenes 2, 3 and 5, `tests/prologue.txt`); `motionN` names
only say which motion plays (low confidence).

| Cmd | Name | Args | What it does |
|---|---|---|---|
| 0 | hide | | flag bit 0 of `+0x94`; off screen until placed again (cutscene 3) |
| 1 | place | x, y, z, dir | sets the position; dir unused |
| 2, 3, 4 | stand, face, idle | dir | motion 0 (variants 0, 0, 1) |
| 5, 6 | stand_v2, stand_v3 | dir | motion 0, variants 2 and 3 |
| 7 | walk_to | x, y, z | motion 1 to a point |
| 8, 9, 10 | motion7_front, motion7, motion7_end | | motion 7 facing 4 / 0, then variant 3 |
| 11–14 | kneel, kneel_down, kneel_gasp, get_up | dir | motion 0x15 variants 0–3 (Sabata wounded in 3, Django waking in 5); 13 plays sound 0xC6. Sent to Django (`F5EB`) in a field scene they draw him in a pale blue palette |
| 15 | move_to | | motion 6 to a point |
| 16, 19 | motion29, motion29b | dir, n | motion 0x1D, diagonal facing |
| 17, 18 | knockback, knockback_end | dir, n, b | motion 0x1E: thrown back (n and b push him further) and flat on the floor for about 70 frames, then up on his own; 18 stands him up at once, back where he was hit (showcase v3, `proofs.kneel`) |
| 20, 21, 22 | motion7_turn, motion7_v7, motion7_v3 | dir | motion 7 |
| 23–26 | aim, shoot, aim_hold, aim_end | dir / dir, n | motion 3; 24 spawns effect 0x4B 150 ahead and 230 up with sound 0xCD (guess: the gun) |
| 27 | face_side | on | direction 5 (mirrored) or 3 |
| 28, 29 | transform, motion10 | | motion 0xB / 0xA; 28 is a transformation: a burst of light and a golden form (showcase v3) |
| 30 | form_motion | | motion 0xA or 0xB by `+0x418` |
| 31 | state_motion | | motion 0xD–0xF by state |
| 32 | pose | n (4, 5: n, a, b) | `sub_0815C73C` |
| 33, 34 | run_to, run | x, y, z / dir | motion 2 (guess: running) |
| 35–38 | windblown, _v2–_v4 | side / dir | motion 0 with update `sub_0814FAE8`: the scarf blowing in the wind |
| 39, 40 | stand_diagonal, stand_diagonal_b | dir | motion 0, diagonal facing |
| 41, 42 | motion17, motion17_v2 | | motion 0x11, facing 1 |
| 43 | freeze | | random offset, `sub_082315A8`, sound 0x191/0x133: he turns pale blue and stays that way, and later motions misbehave (seen in a field scene) |
| 44 | refresh | | `sub_0813D4E0` |
| 45, 46 | flag_5a1_on/off | | `+0x5A1` |
| 47–50 | overlay_on, overlay_set, overlay_off | n | `+0xAE4`/`+0xAD6` |
| 51 | motion38_to | x, y, z | motion 0x26 to a point, in state 2 only |

After a command the dispatcher calls `sub_0814F858` and `sub_0814F874`
(3, 5–11, 14, 16–26, 28, 33 and 35–42 only the first; 29–31 the second only when
the handler returns 0; 51 neither).

## Decompiling it

`python3 tools/assets/cutscenes.py --targets` lists each kind's registration,
dispatcher and handlers with their status. The player, camera and screen
receivers are matched. The scene-actor (`SceneActors_DispatchCommands`,
1,644 bytes) and NPC (`Otenko_DispatchCommands`, 1,552) dispatchers are
NONMATCHING drafts (81% and 71%): the scene actor's graphics-variant
branches and the NPC facing math still allocate registers differently. Open:
Vanargand (`7C56`) is sent scene-actor commands 51–62, which this dispatcher
ignores, so another receiver must handle them; the only other kind-4
registration is in `sub_08197890`.

## Writing new ones

`tools/showcase/` builds a ROM with a scene and cutscene that are not in the
game: `gclasm.py` assembles script procedures (byte-identical to the
compiler's output for the forms it covers: commands with options, calls,
`switch`, `if`/`else`, assignments), `rom.py` puts procedures in unused
slots, strings on borrowed ids, a cutscene table in an event slot and extra
patrol paths in a stage's terrain, and `showcase.py` is the scene itself:
Otenko explains the decompilation while the camera, screen, sound, Django,
Vanargand and a line of ghouls (one sprite, five palettes) follow the table.
`tools/showcase/video.sh` records it with sound (mGBA's FFmpeg encoder in
`tools/emu/harness`, `record`/`stoprecord`). Things learned building it:

* A spawned enemy stands at the first point of its patrol path (`r=` option,
  the stage's HP paths); `n=(0, 0)` stops it moving.
* In the prologue's dream stage the floor layer is shown once Vanargand
  (`proc_6557`) is spawned: the boss is a background layer and its object
  sets the layers up.
* The player instance in a scene started with `scene_start(56)` is `2B06`.

## Tools

* `tools/assets/cutscenes.py`: the decoder (`N`, `N --json`, `--commands`, `--targets`).
* Studio: Browse › Cutscenes, `/api/cutscene/N`.
* `tests/prologue.txt`: a harness run of the whole prologue. Probing
  `SceneMessages_Enqueue` (`probe enq 080209D0`) logs the frame each message
  is delivered (`r1` is the message), which is how the timings above were
  checked.
