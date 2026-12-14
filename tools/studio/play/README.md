# Play and edit in Studio

Start [Studio](../serve.py) from the project root and open
[Live → Play and edit](http://localhost:8642/play). Use **Prepare the game**
on first visit if prompted. It builds the [source port](../../../port/README.md),
its type index and local checkpoint pictures. The game executes the project's
C in WebAssembly on your computer.

```sh
build/venv/bin/python tools/studio/serve.py
```

The picker uses the included test checkpoint and any local battery saves in
`build/saves/`. To add a personal bank, run
`build/venv/bin/python tools/assets/saves.py bank --bank PATH --make` and
`node tools/studio/play/checkpoints.mjs`. Pictures come from playing the opening
inputs in each save. Search for a scene number, place, save name or running
function. For example, a search for `Vanargand_Update` goes straight to saves
where that actor is present. Some arrivals are cutscenes.

## Contents

New here? [The quick start](../README.md) has the five-minute version. An agent needs no browser tab: its first tool call opens and pairs one ([Direct an agent](#direct-an-agent)).

* **Start and connect:** [Direct an agent](#direct-an-agent) · [Share an editable scene with your agent](#share-an-editable-scene-with-your-agent) · [Take over from a movie](#take-over-from-a-movie) · [Take over](#take-over)
* **Point, retry and reproduce:** [Point at what you mean](#point-at-what-you-mean) · [Replay what you just played](#replay-what-you-just-played) · [Replaying a one-poll mistake](#replaying-a-one-poll-mistake) · [Reproduce and test](#reproduce-and-test)
* **Rooms and placements:** [Try another room without losing your place](#try-another-room-without-losing-your-place) · [Send someone to an entrance](#send-someone-to-an-entrance) · [Find a playable entrance](#find-a-playable-entrance) · [Check the port in many rooms](#check-the-port-in-many-rooms) · [Change a room while playing](#change-a-room-while-playing) · [Find out what changing an item would affect](#find-out-what-changing-an-item-would-affect) · [Direct the same change from an agent](#direct-the-same-change-from-an-agent) · [Edit the action that put a sprite on screen](#edit-the-action-that-put-a-sprite-on-screen) · [Make a drag permanent](#make-a-drag-permanent) · [Change the prize in a chest](#change-the-prize-in-a-chest)
* **From the game to C:** [Follow a change back to C](#follow-a-change-back-to-c) · [Change the C while the game runs](#change-the-c-while-the-game-runs) · [Replay a single procedure](#replay-a-single-procedure)
* **Text, story and cutscenes:** [Rewrite the line on the screen](#rewrite-the-line-on-the-screen) · [Direct a story from an agent](#direct-a-story-from-an-agent) · [Turn a paused screen into a scene](#turn-a-paused-screen-into-a-scene) · [Change an actor's path in a cutscene](#change-an-actors-path-in-a-cutscene) · [Score a scene](#score-a-scene)
* **Gear and the Coffin Bike:** [Race a course without changing the parked game](#race-a-course-without-changing-the-parked-game) · [Give the starting sword a different upgrade](#give-the-starting-sword-a-different-upgrade) · [Try equipment together](#try-equipment-together)
* **Patches and mods:** [Keep working on a patch](#keep-working-on-a-patch) · [Check the patch on the cartridge game](#check-the-patch-on-the-cartridge-game) · [Try a live JavaScript mod](#try-a-live-javascript-mod)

## Share an editable scene with your agent

Put a version 1 project with a title in `build/studio/projects/`.
Use a short name such as `relay.json` with letters, digits, hyphens or
underscores. The shelf reads files up to 1 MiB, with no links or
subdirectories. Refresh the tab to find it in **Local projects** below
the game. `/play?local=relay` opens it directly. You can also use
**Open project** for an individual file elsewhere.

In a recording, add `"chapters":[{"name":"At the gate","at":1600}]`.
Each mark counts calls to the input routine from the recording's start.
Use increasing numbers after arrival. **Jump here** plays the intervening
inputs quickly, then pauses. Earlier chapters restart the project with
applied edits. Restarting discards saved frames after confirmation. After manual play or a script edit the route can diverge. Use
**Retry** for a fresh run.

Try [The Missing Letter](../../showcase/letter/README.md). Pair the tab,
call `studio_library`, give its key to `studio_open_project` and pass a
chapter's `at` to `studio_demonstrate` as `until`. The agent now sees
the same moment as the player without passing an entire project through
chat. `studio_direct` can change a move and replay it in place.

## Take over from a movie

A movie uses two clocks. mGBA draws 262144/4389 pictures per second.
The game can spend several pictures loading a room without reading the
buttons. Studio counts **input reads**. While filming, a probe logs the
frame counter at every call to the game's input routine. Scrubbing a
movie looks up the last read in that picture, including any repeats.

Choose a local project recorded from power-on. With the project and its
checkpoint installed, a recording-capable mGBA harness and `ffprobe`
available, run

```sh
build/venv/bin/python -m tools.studio.play.movie letter-north --start 1258 --tail 156
```

This runs the linked cartridge on a temporary copy of the battery.
The optional start and tail are input counts. By default filming starts
at the project's ready point and ends at the last button. The MP4 and
index live together in `build/studio/movies/`. Regenerate them after
changing the project, cartridge tooling or checkpoint. The shelf checks
the project and original save before offering **Watch movie**.

Open [the recording](http://localhost:8642/play?local=letter-north&watch=1),
pause it and choose **Take control**. While you watch a freshly opened
recording, the Wasm port prepares temporary checkpoints. It restores one
and plays the final inputs to the picture you paused on. Press an arrow
key to play, or pair an agent. Closing the film instead brings back the
opening. These checkpoints use a separate 32 MiB page budget. At capacity
the port replays more inputs. No save states are written to disk.

When you open **Watch movie** over an existing project, use **Play from
here** in a new tab. The original tab keeps your edits. Lead-in footage
before the project is ready and the
optional tail are view-only. The movie cannot carry a live JavaScript
change, a spoken instruction or an unsaved edit into another tab. For
comparisons use **Check in mGBA**. That independently runs the current
input log on the cartridge. An encoded video is lossy.

A link like [the chase](http://localhost:8642/play?local=letter-north&at=1520&edit=motion)
opens a project at a specific input. Drag the red dot on the game and
apply the change. With MCP, use `studio_library` to check for a movie and
`studio_open_project({"key":"letter-north","seconds":121.65})` to take
the handlebars during the race. The returned movie fields give the
zero-based picture index and the cumulative input count. For a project
without a movie use `at` instead of `seconds`. A new arrival can take
a few seconds to replay. Request `studio_view` before changing an actor.

## Direct an agent

Configure an MCP stdio server with the repository as working directory, the
command `build/venv/bin/python` and the single argument
`tools/studio/play/mcp_server.py` ([example](../mcp.example.json)). A client
that runs shell commands can use the same tool directly without installing an
MCP server.

No tab is needed. With nothing paired, the agent's first call starts Studio
if nothing answers on `STUDIO_PORT` (default 8642), opens Play and edit in
headless Chrome ([agent_session.py](agent_session.py)) and pairs that tab
itself. `studio_session` does the same on purpose: `start` with an optional
`save`, `status`, `stop`, and `show`, which replays the current take (save,
inputs and script edits) in a visible window that stays paired, for a person
to watch and take the keys. Live RAM edits and kept frames stay behind.
Start with `visible: true` to have the window from the beginning. If the port
isn't built yet, `start` with `prepare: true` runs **Prepare the game**.

To share your own tab instead, open **Connect agent** in the game and pair
it. The agent then drives your tab. A pairing survives a reload of its tab,
a project or bike test ride that reopens Play in the same tab, and a restart
of Studio. Closing the tab or **Disconnect** ends it. Set
`STUDIO_AUTOSTART=0` to make the tools wait for your tab.

```sh
build/venv/bin/python tools/studio/play/mcp_server.py start 0070.sav
build/venv/bin/python tools/studio/play/mcp_server.py call '{"action":"view","image":false}'
build/venv/bin/python tools/studio/play/mcp_server.py call '{"action":"mark","name":"Before the dodge"}'
build/venv/bin/python tools/studio/play/mcp_server.py call '{"action":"step","steps":[{"keys":"left","frames":14},{"keys":"up","frames":9},{"frames":6}]}'
```

A useful first request is *Try moving that character out of the doorway,
show me what happens when I walk through, then give me control at the
original starting point with the change in place.*

1. `studio_view` returns the screen, the scene and visible actors. Use `all`
   for the complete scheduler list. An actor's `ref` names a live instance,
   including the allocation, task id, update function and session generation.
2. `studio_inspect` filters integer fields by name. Use `studio_move` for a
   displacement in screen pixels. It maps to the isometric floor at the
   actor's current height. Use `studio_edit` for a batch of field assignments.
   Include `expect` to reject a stale read. A preview returns the changes
   without applying them. A write pauses at the frame boundary and keeps an
   undo point. Allow a couple of frames for sprites to draw the result.
3. `studio_play` steps a sequence, adjusts sunlight, pauses or resumes the
   game. Omit keys for a wait. The person at the keyboard can interrupt.
4. `studio_history` saves a named frame, lists alternatives or restores one.
   Get new actor references after a restore. The current timeline also
   records a sample every 12 frames for about half a minute, subject to an
   80 MiB page budget. Restoring discards the later timeline. The last six
   automatic undo points and up to twelve named frames stay available.
5. `studio_checkpoints` searches the save bank. `studio_open` loads a
   checkpoint by filename. Ask first if the user has any kept frames,
   since loading another checkpoint clears them.

The CLI takes the same arguments as the tool plus the action name. For the
complete input schemas see [mcp_server.py](mcp_server.py). The page also
offers `window.studioGame.command({action:'view'})` to browser tests.

### Point at what you mean

In a connected tab choose **Point it out**. The game pauses. Click to number
a character or a spot. For a move, drag from the character to the new spot.
The faint copy shows where you pointed. Nothing has moved yet. With
overlapping sprites the smaller box wins. To name a different character
select it in **Actors** and use **Mark selected**. Keep up to eight marks.
**Undo mark** removes the last one. Escape, play, edits, restores and
disconnecting clear the overlay.

Say something like *Start me at the end of arrow 1. Make sure 2 doesn't hit
me while the room loads. If it does, move me just outside its reach and
show me the difference before exporting.* **Copy request** gives you the
numbers, positions and command to paste into chat. The agent must be
configured separately. Studio doesn't send chat or share a pairing secret.

A paired agent sees a mark count in `studio_view`. Call `studio_direction`
for the annotated image and numbered directions. The image is enlarged
fourfold for readability. Coordinates are in the original 240 × 160 picture.
An actor mark includes the live reference and its script origin when known.
A floor mark has no actor. If a move can be projected, `atSameHeight`
uses that actor's current height. The game hasn't tested the floor yet.

* For a quick try, preview a single arrow's `changes` with `studio_edit`.
  Keep the old-value checks. Apply it and advance two frames to redraw.
  The edit lives only in this game.
* To change a player start, pass `entrancePreview`, when present, to
  `studio_place_player`. Check the proposed source and other rooms that
  call it. Apply only if that's the requested scope. Check `spawn` **and**
  the player after the arrival. Walls, scripts or an enemy may already
  have moved them. Test the input with `studio_compare`.
* On a changed frame read the game again. Never reuse a reference after
  restoring. The annotated picture stays separate from the game's own
  pixels and from cartridge comparison.

Shell clients can omit the enlarged picture.

```sh
build/venv/bin/python tools/studio/play/mcp_server.py call '{"action":"direction","image":false}'
```

### Replay what you just played

Try an encounter yourself. Choose **Replay my inputs** below the saved
frames. The game pauses and shows the last change in buttons before your
life fell. For example, the difference between being hit and getting away
may be when you released Right.

* **Play from here** pauses just before that change. Use the keyboard to
  take over. **Earlier** or **Later** shortens or extends the preceding
  hold by one input read, then plays to the end. The earlier game stays
  paused. Choose **Return** to go back.
* **Save playable file** writes a Studio project. It needs the same local
  checkpoint and any local translation it uses. It contains no save image.
  Open it to change the timing, retake control or turn the attempt into an
  example someone else can play.
* When paired, **Copy for agent** identifies this play and the selected
  change. Try *I let go too early. Try releasing one read later, tell me
  whether I get hit and let me play from just before I moved.*

The recording starts at power-on. Counts include the Continue sequence.
After `at` reads, the next input is number `at + 1`. One input read means
one call to `Input_UpdatePadStates`. Some loading frames read no buttons.
The list includes sensor changes, including a change while holding still.

A paired agent can do the same thing without constructing a recording.

```js
const take = await studio_take({});
// Choose the relevant change from take.boundaries after inspecting take.events.
const release = take.boundaries.at(-1);
const attempt = await studio_try_take({ id: take.id, at: release.at, offset: 1 });
const check = await studio_compare({});
```

Each request above is a separate tool call. `studio_take` pauses and
returns up to 32 recent boundaries, 32 scene or life changes and the
last sampled scene and life. A change at input 1739 means the game
already had that value when it read the buttons. Use `first` to page
through earlier boundaries. With `project: true` the response includes
an editable project with the **actual** controls, sunlight and current
applied edits, even after you interrupted a different recording.

Use `until` on `studio_try_take` to stop early. Use the counts of the
adjusted take. Omit `at` and `offset` together to play the unmodified
inputs. A previous take's id will fail if play has changed. The retry
cannot replace a trial. In a trial you can still export the play, or
use `studio_retime` on a project recording. Leave the parked original
alone until the player wants it back. Before returning with `discard`,
check whether the player wants to keep the trial.

This uses Studio's existing three-minute input log (10,800 reads, up to
4,096 holds). Rewind or use a new checkpoint for longer runs. A temporary
room setup without a project cannot be reconstructed from an ordinary
save. Live RAM writes, the JavaScript program and the time at which you
applied a patch are not recorded. The replay installs the applied
project from the beginning. Check playback for missed inputs and compare
the result with mGBA. A changed scene can react very differently to the
same presses.

[Example with a measured hit and dodge](../../../notes/studio_direction_2026-12-12.md)

## Try another room without losing your place

Suppose you are paused in a boss fight and want to see whether a script
change also affects a patrol elsewhere. Choose **Room**, open the room
list and search for `4006`. Choose an entrance and the save whose story,
equipment and encounter history you want. **Try room** keeps the first game
paused in its own worker. A second game runs Continue with your applied
scripts on a temporary copy of the selected checkpoint. The copy changes
the scene and entrance, sets the normal door latch and recomputes the two
sets of battery checksums. No file in the save bank changes.

Some starts come from a continuation. The story takes you to Sabata’s
farewell in 2824 and Trinity’s account in 6212 through entrance 52.
These are cutscenes. For a return to Dark Castle without a player,
see 5279, entrance 59. The picker distinguishes these from doors with
a physical player placement.

Two more scripts are events. Try 1001 for a Dark Loan penalty.
Its trial runs the usual room setup in 4217 at entrance 7 and supplies
an overdue loan. The game attempts repayment. Try 6360 for the bike
prize. Its trial sets rank S and marks the prize for this save’s last
course unclaimed. Both show the proposed fields. Toggle **Adjust trial
copy** off to use the existing values, which may skip the event. For a
paired agent, call `studio_stage` with `{"scene":6360}`. For a scene
with a continuation, use `{"scene":6212,"entrance":52}`. Use
`studio_return` to resume the original game.

In **Room**, choose **Find rooms that refer to this script** on a
shared call. **On map** follows ordinary construction calls. Select
the other room to open the same placement in its own setting. A
**Reference** may go through a stored callback, branch or expression.
Select a result to inspect the script chain. The path by itself cannot
prove execution. A paired agent can try `studio_rooms` with
`{"uses":6161}` to see both Vanargand layouts, then
`{"uses":1001,"search":"4217"}` for the indirect loan check.
Installed script edits are included when calculating these paths.

Some entrances require story progress, a mission or a flag. Studio shows
the values it would change under the entrance picker. Uncheck **Adjust
trial copy** to try the unmodified values. The assistant can pass
`assist: false` to `studio_stage`. Read `trial.changes` for applied values,
`trial.suggested` for skipped changes and `trial.unresolved` for conditions
that need the running game. The prerequisites come from the original
script. A mod can change those rules. Local variables, native commands
and unsupported expressions stay untouched. The room survey records
every adjustment. Add `--raw` to put a second run without them in the
`unassisted` directory. See the [Dark Castle test](../../../notes/room-5717_2026-12-12.md).

A trial can enter a cutscene or send you to a different room. Try another
entrance or a save with different progress. You can move between trial
rooms with the installed scripts. Only the original game stays parked.
**Return** resumes its exact frame. **Take scripts back** installs the
changed GCL procedures there for their next call. One saved frame undoes
the whole group. Actor edits, trial progress and JavaScript state stay
in their own game. **Check in mGBA** regenerates the trial battery and
checks its digest before starting the cartridge game.

For the same workflow over MCP, call `studio_rooms` and `studio_room`,
then `studio_stage` with a scene number and optionally an entrance and
checkpoint filename. Check `arrived`, `scene` and `trial` before playing.
Call `studio_return` with `keepScripts: true` to keep your edits. If a
trial has manual bookmarks or a live mod, get consent before using
`discard: true` to leave them behind. Opening a normal checkpoint or
restarting clears both sessions.

### Send someone to an entrance

**Link ↗** beside **Try room** opens the selected starting point in a fresh
tab. Copy the link address to pass it to an agent. Examples include
[the arena](/play?room=6165&entrance=47) and
[the loan event](/play?room=1001&entrance=event). The link previews the
original room. It uses the test save if available, without passing a
save name, live edits or progress in the URL. Review the suggested changes
and choose **Try room** to start. Pick another save first if desired.

The entries in the `entrances` array from `studio_rooms` and `studio_room`
include this relative link. Resolve it against the active Studio server.
Pairing is specific to a tab. To share edits, use a project instead.

### Find a playable entrance

The room list comes from the scene prologues and the door graph. The
optional survey adds pictures and movement tests. It takes a few minutes
locally. Reruns reuse completed trials for the same game build and save.

~~~sh
build/venv/bin/python tools/studio/play/survey.py --scenes 4006 2698
build/venv/bin/python tools/studio/play/survey.py --each
~~~

Reload the page after the survey. **Can move** (or `movement: true` with `studio_rooms`) means a directional press changed the player's
X or Z in that room relative to waiting for the same 15 frames. Both
branches start from the same snapshot. **Player** includes
cutscenes and other starts where that short test found no difference.
**Scene loaded** means the scene number matched but there was no player
position at that frame. The picker uses the bundled test save's results.
A different story, encounter history or active patch can change them.
The survey records no playthrough credit.

Some scene scripts need a caller. For example, 1777 expects the number of
a procedure to run after the menu closes. Continue has no such argument.
Studio starts 2202 instead. It calls 1777 with procedure 2207. The picker
shows the actual route for all three cases (1775, 1777 and 1797). In a
trial response, `invoked` is the frame of the script call, `arrived` means
the saved scene matches the request, and `scene` is where play starts.
A menu can already have returned by then.

### Check the port in many rooms

Build the [mGBA harness](../../emu) first. These trials use the unedited
game. Press **Compare** in Play to check a specific edit.

```sh
build/venv/bin/python tools/studio/play/survey.py --bank --rom --jobs 2
build/venv/bin/python tools/studio/play/survey.py --each --rom --jobs 2
```

`--bank` continues each local save as is. `--each` stages every documented
entrance, including those the chosen save may not unlock. Without either,
the survey tries one entrance per scene. It tests movement against idle,
restores the arrival and walks, taps B twice and presses A over 78 frames.
`--rom` sends the resulting keypad reads to mGBA. It compares the input,
room, player coordinates and stats, HUD callbacks and page, previous input
and random index at each poll, then all 38,400 pixels of the last frame.
It exits with an error on a difference or an unfinished trial. Matching
this sample cannot establish that every action or field in that room works.

Evidence lives under `build/studio/play/rooms/`, keyed by build, survey
code and battery. Use `--force` to repeat completed trials, for example
after updating mGBA. Each row stores the inputs and the first differing
poll and pixel, if any. The companion picture shows the arrival. The
compressed list records the first frame of each C function in each of
two intervals, loading the room and playing after arrival.

### Follow a change back to C

In **Actors**, choose a field and follow it while the game plays. Use
**Trace** to look up a function, find a save or room where it runs, and
replay a specific call. The **Play** link in the code browser starts the
same search. The survey above populates the list. You can also record
one checkpoint without running the whole survey.

For example, in checkpoint 0070 the player takes damage when approaching
Vanargand. Here is how to find out who set the amount.

1. Use `studio_view` and `studio_inspect` to find the player and the life
   field. Give `studio_follow` its `ref`, `field` and this input sequence.

   ```json
   [{"keys":"up","frames":15},{"keys":"b","frames":3},{"frames":15},
    {"keys":"b","frames":3},{"frames":15},{"keys":"a","frames":3},{"frames":24}]
   ```

2. Read `witness.transitions`. In the unedited game, frame 1749 takes life
   from 460 to 384 inside `PlayerContact_ApplyTerrainDamage`. Use
   `studio_history` to restore `undo.id`. Pass that transition's path of
   `{name,nth}` pairs to `studio_watch` with `at: 1749` and the same steps.
   The function calls `DamageNumberDisplay_Show` and clears a second
   field at offset 0x442.
3. Rewind, refresh the actor reference and follow the second field.
   `PlayerContact_ApplyResponse` queues 76 on frame 1748. This is why
   watching only the function that updates life misses the contact.
4. To start with a function instead, use `studio_examples` with a name or
   address. Give `studio_example` a result's `name`, `key` and `phase`.
   Pass `inside` to replay a child. Each `nth` counts same-name calls
   under that parent, starting at one. Use `studio_return` to resume.

The observer samples at C calls and returns. It stops on a difference
that lasts until the end of an input frame. A store that reverses within
one call may go unseen. The reported path narrows the interval. It does
not identify a Thumb instruction. Inspect `dropped` for ring overflow.
The memory comparison includes effects of nested calls. The field list
uses known C types, leaving untyped bytes separate. An example's mGBA
result covers the *recorded* actions with the original scripts. Run
**Compare** again to check your own inputs or edits.

### Change the C while the game runs

Open the **C** tab, type a function name and choose **Open**. Edit the text and
choose **Apply in this game**: Studio compiles that one unit, relinks the port
and swaps the new code into this game at the end of the current frame, then
returns to the frame you were on. RAM, VRAM, kept frames and the rewind history
stay. The status line gives the time from edit to running and whether the unit
still matches the ROM. **Undo C edit** swaps the previous code back at the
current frame; restoring a kept frame also restores the code it ran with.
**Export patch** writes the edits as a diff under `build/studio/play/c-exports/`.
`src/` never changes.

The agent tools are `studio_c`, `studio_apply_c`, `studio_revert_c` and
`studio_export_c` ([the C loop](../README.md#the-c-loop)). How it works:

* [`port/build_game.py`](../../../port/build_game.py) saves its whole-program
  view (who defines what, call signatures, code addresses) beside the build.
  [`port/hot_build.py`](../../../port/hot_build.py) runs stages 1 to 3 of the
  build for just the edited units against it and relinks every cached object
  with `--import-memory` (about 0.6 s on an idle Studio; a full no-op
  `build_game.py` run is 18 s, 11 s of it the whole-program pass).
* [`port/core/wasm_layout.py`](../../../port/core/wasm_layout.py) refuses a
  module whose data, BSS symbols, globals or function-pointer table differ:
  only code may change.
* [`port/web/hot-swap.mjs`](../../../port/web/hot-swap.mjs) lets the old module
  finish the frame and stops it when `TaskSystem_RunFrame` returns to
  `AgbMain`'s loop, where no game function is on the wasm stack. The new
  instance shares the same memory and re-enters the loop through
  `port_game_continue`. The director then restores the frame taken before the
  swap. A swap takes about 25 ms in the worker.

Limits: opening another checkpoint, project or trial boots the unedited game.
A game stopped inside a nested wait (not back in the main loop by the end of
the frame) refuses the swap; step a frame and apply again. A swap keeps one
compiled module per code version, up to eight, for undo and rewind.

### Race a course without changing the parked game

Open [Coffin Bike](/bike), load **Six Switches** under **Challenges**,
then choose **Test ride**. Hold A and S on the keyboard for L and R.
Steer down through the first pair of pickups, then alternate lanes at
the gates. In a test ride, collecting all 16 and finishing in 16.439 earned S.
Boosting straight through earned A.

An agent can read a layout with `studio_course`, then use
`studio_try_course` with `project: {version: 1, courses: [source]}`.
When `scripts` is absent the editor adds the course's launch shortcut.
An explicit array supplies the complete set of script edits instead.
The race uses a copy of save 0071 if present or a staged battery.
Save files stay unchanged. `studio_project` returns the active courses,
save and script edits. Use `studio_export_ips` with `coursesOnly: true`
for a patch that leaves the regular story entry alone. The full export
includes the shortcut and writes an editable `project.json` alongside
the patch. Use `studio_return` with `discard: true` after exporting.
The shortcut and progress stay in the trial.

### Give the starting sword a different upgrade

Open [Gradius in the Atlas](/atlas#item:sword/00). **Starter SP recipe…**
pairs an intact Gradius with Leather Armor and selects Gram. Check **All
affected combinations** before applying. Several recipes share the same
upgrade order and material limit. The example affects 97 combinations of
material and condition, 39 of which change the resulting sword. **Apply to
draft** keeps that change in the editor. **Try this recipe** stages the materials
on a temporary copy of save 0000. Your other game stays paused.

Choose **Play example** to let the agent strike the hot spots or tap a
direction to take over. **Skip to result** runs the same inputs at full
speed. After taking over, retry the project for a clean replay. Choose
**Check in mGBA** at the end. This runs both the edited patch and a control
that keeps the shortcut and the same inputs but restores the original
equipment tables. The control produced Gradius +1. The example produced
Gram SP with full durability. Its two modifiers restore energy on a defeat
and make the wearer weak to Dark. The comparison also checks all 48 equipment
records byte for byte against the edited cartridge.

An agent can open the downloaded JSON with `studio_try_project`, read or
modify it with `studio_project` and reopen the result. Version 1 accepts
`gear` (sparse tables keyed by decimal IDs), `courses`, or both. The
`scripts` list overrides `edits`, the list returned by the live editor.
Give `studio_demonstrate` an optional absolute stopping point in `until`.
The clock counts button reads. Loading frames consume no input. Use
`fast: false` for up to 1,200 reads at play speed or omit it to fast forward.
For custom examples, supply `steps` with positive `frames` counts and
optional `keys` like `l+r`. They begin when the game is ready unless
`stepsFrom` is `power-on`, in which case `ready` selects the initial pause.
Each step can set `solar` in addition to `keys` and `frames`. This is the
raw sensor reading (0 is sunny, 255 dark). It changes on the same input
as the buttons and stays fixed until the next change. For example, after
calibrating at 232, use `{"frames":23,"solar":210}` to bring out the sun.
The ordinary step command also accepts `solar`. As with buttons, ordinary
steps count video frames while project recordings count input reads.

Use `studio_compare` to see the changed slots. With `dataOnly: true`,
`studio_export_ips` exports the actual recipe (23 bytes in this example).
A full export also includes the script that skips straight to the forge
(135 bytes together). Use the first patch for regular play. Return from
the trial with `studio_return` after saving your work.

### Keep working on a patch

**Save scripts** downloads the applied changes as a JSON array. **Open
scripts** previews and installs a group from this file or an exported
`scripts.json`. Each entry has an `id` and `source`. This is a merge.
Other script edits remain installed. To start from scratch load a clean
checkpoint first. Export the IPS separately for the cartridge.

An agent can read the same list with `studio_project`. Send a group of
changes to `studio_apply_scripts` with `preview: true`, then apply with
`when` set to `next`, `entrance` or `here`. To revert one applied change,
use an entry with `id` and `remove: true`. Compilation and slot validation
cover the entire group before a single directory entry is changed.
The running game supports up to 128 active procedures. Split large groups
if their compiled source maps exceed the worker mailbox.

## Change a room while playing

Open **Room**. A solid dot marks a placement call in the recent script
history. Empty circles include other paths through the script. The dotted
rectangle shows the current camera. Click a marker, or choose an item from
the list to disambiguate two calls at the same position. Open **Calls and
conditions** to see how the room reached the call. Follow its script link
to edit the surrounding GCL.

In the Sealed Prison's opening cell (scene 2698), let the dialogue finish.
Pick the Solar Fruit and drag it toward the player. **Preview** compiles
the edited procedure and shows the lines that would change. GCL gives
the container a starting cell. The game picks the final coordinates from
the terrain and facing. Look for **Container created** after replaying
the edit. For an example, X 512 and Z 2048 resolve to X 640, Y 256 and
Z 2176 here. Replaying the same buttons can now reach a different chest.

To place a patrol, drag its marker to one of the dots along a path.
In the [White Forest example](../../../gcl/examples/patrol.md), scene
4006 can be empty even when both enemy commands ran. The registry
remembers which instances you defeated. Select the **called** hound
with ID `0x331E`. If the game refused that actor, Studio shows why.
Change the point to 2, level offset to 4 and the ID to an unused
`0x331F`. The new enemy can register even if the original was defeated.
A new identity has its own defeat record. Any references to the old
identity still refer to that one. The alternate mission branch is a
separate call. Check both before deciding which to change.

These are live observations of item creation and actor registration.
An object can move, be collected or leave after the call. Only the latest
visit to each of the 768 most recent distinct command addresses is kept,
with at most eight effects per address. Rewinding restores the history.
An absent record cannot rule out an earlier visit. The map includes
standard scene entries, additional destinations reached by doors and the placements the
[room walker](../../gclsubset/README.md) understands. A missing map or
an unrecognized call is still accessible through **Scene scripts**.

### Find out what changing an item would affect

Open the Yellow Key in the Atlas and follow **Find scripts**. In the list,
pick the unlock call in 3158. **Links** shows the operands of the same
instruction. Follow **Uses** beside the door flag (10). In addition to the
lock itself, 3173 opens it if the timer has expired and 3174 opens it after
pickup. Changing only the required key leaves both paths intact. Click the
source row to edit the script or **Room** to see the physical placement.

A paired agent can make the same trip with `studio_links`. Use
`{"kind":"item","category":"item","item":45}`, then
`{"kind":"script","id":3158,"line":N}` with the line from the unlock result,
then `{"kind":"field","field":"keyed_door_open","index":10}`.
`dynamic:true` lists unresolved indices separately. Results have up to 50
rows. Pass `first` for the next page. Look up `procedure` for callers,
`actor` plus an optional room for instance keys, `native` for engine
handlers or `text` for dialogue. The reference address identifies the
statement and the one-based line and column locate its operand.

Installed edits change the results, including new procedures and relocated
statements. Unapplied text in the editor is a draft. A link shows a possible
path, even if its condition is false on this save. Helper-based field names
describe the stock contract. Inspect the helper if it has changed. Calculated
item IDs, computed script calls and code outside GCL need separate evidence.

### Direct the same change from an agent

1. Use `studio_rooms` with `search` set to `forest dog` for the original
   room list and available checkpoints. Use `studio_room` for the current
   room including installed edits. Filter by `kind` or `search`, and set
   `image` for a map. Other scenes can be inspected by number.
2. Take `scene` from the result and `id` and `address` from the chosen site.
   Use those with `studio_edit_room`, `preview: true` and just the changed
   `values`, such as `{"name":13087,"point":2,"level_offset":4}`. Check
   `change.diff`, `owners` and any warnings. A shared call affects all
   of its users and requires `allowShared: true` to apply.
3. Apply with `preview: false`. The default takes effect on the next call.
   Use `when: "entrance"` to replay the checkpoint entrance or
   `when: "here"` to include the controls recorded since arrival. Look at
   `effects` and the live room to confirm the result. Read the room again
   before another edit. Recompiling moves the instruction to a new address.

To move a door, use **Connect to…** in the room inspector. Each choice
pairs a direct arrival with a player placement. The stage, scene script and
entrance change together. For example, open the fourth save and find the
door from scene 2799 to 2794. Connect it to Vanargand Battle, entrance 47.
After the first conversation, walk down and left out of the room. You can
restore the automatic frame and take the same steps through the old exit.

An agent can find that door using `studio_room` with `kind: "door"` and
`redirectable` set in the result. Use `studio_rooms` with `arrivals: true`
and `search: "Vanargand"`, then pass the site's scene, id and address to
`studio_redirect` with `destination: {scene:6165,stage:512,entrance:47}`,
`when: "here"` and `preview: true`. Inspect the proposed edit and the
conditions in `change.route.placements` before applying it. The player
keeps their inventory, dungeon and story state. A valid arrival alone
cannot guarantee a playable room. Test the actual walk and compare.

**Replay to here** repeats up to 3,600 frames of buttons and sunlight.
It requires the checkpoint room and an uninterrupted recording. Direct
RAM edits and live JavaScript mods can change events in ways a button
recording cannot reproduce. Use **Replay entrance** in that case.
Each edit keeps an undo point with the original code and state.

## Edit the action that put a sprite on screen

Click a sprite, then a procedure number under **Created by**. Studio records
the GCL calls on the stack when the engine allocates the actor. Each link
selects the statement that actually ran. A later instance can reuse the same
address. Only allocations under native commands have this trail. To open a
different procedure use **Scene scripts**, then a recent call or a number.
The variable chips show the first element of each referenced field in live
memory. Hover for the evidence behind a name.

Try a checkpoint in [the Vanargand fight](../../../gcl/examples/vanargand.md)
that starts at entrance 47. Choose the player and open 6161. In the call
that has `entrance: 47`, change `x: 1280, z: 1280` to `x: 880, z: 1440`.
The other entrance uses the same coordinates. Leave it alone. **Replay
entrance** returns to the last quiet stretch of Continue and runs the
changed script before the player appears. The new position puts the player
in reach of the boss. In the local test the player arrives with 384 life
instead of 460. Select the automatic saved frame to restore the previous
position, life and script.

**Apply on next call** keeps playing from the current point. Existing calls
continue in their original storage. The next call goes to the replacement.
Each version uses fresh cartridge space. Even after undo the game might
still need the old code. Restart to reclaim that space. The live compiler
supports existing procedures. Edit main, aliases or new procedures with
the [offline project](../../gclsubset/README.md).

An agent can use `studio_scripts` to find the active edits and calls,
`studio_script` with `id` and the corresponding address from
`origin.sites` to inspect a line, and `studio_apply_script` with a complete
source or a unique find and replace. Set `preview` to compile without
changing the game. Use `when: "entrance"` to replay from Continue. These
options, including `when: "here"`, work with `studio_revert_script`.

### Make a drag permanent

Drag the player, then choose **Use as entrance** in the actor inspector.
The preview shows the source that will change. For a literal position Studio
edits the two arguments on the call that ran. For a box or door it copies the
helper's behavior into that one caller and sets the new position just before
the entrance animation. Other rooms keep calling the shared helper. Rooms sharing the caller can also reach this edit. Check the listed owners. This
requires constant arguments and an unmodified helper. Dynamic placements
stay editable by hand.

`studio_place_player` takes the player's current `ref`, optionally explicit
X and Z game coordinates. Send `preview: true` to inspect the source change
first. Applying it replays the entrance. Check `verified` and `spawn` to see
where the script actually created the player. Compare with the returned
`x` and `z` after walking in or reacting to nearby actors. A new point can
have a different floor height, or be outside the walkable area. Undo and
try another point in that case.

## Check the patch on the cartridge game

**Export IPS** (`studio_export_ips`) rebuilds all applied GCL edits on a fresh
base and writes the IPS and editable sources under
`build/studio/play/exports/<sha256>/`. Your battery, original ROM, temporary
actor edits and unsaved drafts are outside the patch.

**Check in mGBA** (`studio_compare`) pauses, applies the same patch to a
temporary base copy and runs it in the [mGBA harness](../../emu/harness_path.py)
from the same save. It replays up to 10,800 game input reads. The engines
can take different numbers of video frames to reach the same read. The
recorder samples the button mask, sunlight, scene, life in both the player
and game state, energy, coordinates, HUD callbacks and page, previous pad
state and random index at entry to `Input_UpdatePadStates`. The harness gets those
buttons and light levels on its own input clock. Studio compares the
buttons and gameplay fields at each read and the final RGB images. The
first mismatch and changed pixels help diagnose a patch or port issue.

The patch is active from boot in mGBA. An edit made midway in the port,
a temporary drag, a different hardware timer phase or a different number
of frames between inputs can produce differences. A match covers only the
listed observations. No coverage is credited. mGBA uses a fresh temporary
folder and never opens a live save for writing.

## Try a live JavaScript mod

Set up the optional QuickJS runtime once, then open a new Play and edit
tab. The build uses `npm ci` with a pinned lockfile and installation scripts
disabled. The browser only loads files from the local Studio server.

```sh
build/venv/bin/python tools/studio/play/runtime/build.py
```

Ask an agent to *let me leave a double, dodge an enemy, then trade places with
the double*. Or choose **Live mods → Trade places** and click **Apply and
play**. Press left Shift to leave the double. Walk away and press it again
to swap. Edit the color under **Options and fields** and tick **Keep state
on update** to change the effect in the middle of a fight. **Stop** removes
the mod. To reverse a gameplay change, restore its saved frame. **Save file**
downloads a reusable JSON mod. Opening a file shows the source for review.

`studio_mod` gets the active source, options and state. Use
`studio_install_mod` with the body of a single
`function update(game, state, api, options)`. Include `preview: true` to
validate the effect on the current frame. Preview supplies no buttons and
commits no writes. Applying keeps an undo frame. Set `play: true` to return
to real time and `keepState: true` to retain state during a revision.
`studio_remove_mod` stops the current mod.

```js
const p = game.player
if (!p?.position) return
api.consume("select")
if (game.pressed.select) {
  if (state.returnHere && state.room === game.scene) {
    const {x, y, z} = state.returnHere
    api.move(p, x, z, y)
  }
  state.returnHere = p.position
  state.room = game.scene
}
```

The guest sees a fresh JSON copy of the current frame. The mod can read
`game.life`, `game.scene`, `game.frame`, `game.age`, `game.player`,
`game.actors`, `game.keys` and `game.pressed`. Buttons have lowercase
names. Watch specific fields with `watch: {"player":["position.x"]}` or use
an actor's update function in place of `player`. Read
`actor.fields["position.x"]` on a live actor. `api.move` and `api.set`
go through the same field and allocation checks as a drag. Every write in
a frame must be valid for any of them to take effect. `api.press` adds a
button, `api.consume` withholds one. Pause and disconnect remain in Studio.

`api.ghost` projects the current sprite layer at another world position.
A large actor or two actors standing together can share part of that crop.
`api.sprite` draws pixel art and `api.tint` colors the output. These are
visual effects in the browser. Verify a cartridge patch separately. See
[the editable examples](examples.mjs) for the formats.

Each input frame runs in a fresh QuickJS context inside a separate Wasm
module. It has no reference to the game memory, browser, local files or
network. Pass data across frames in `state` (16 KiB of JSON). Rewind restores
the source, state, button edges, effect list and random seed. The time,
memory and write caps stop a failed mod while leaving the game available.
No script runs during the initial Continue sequence. Entrance replay starts
the active mod over at arrival.

## Take over

Press **Space** to play or pause. Use the arrows to move, Z and X for A and B,
A and S for the shoulder buttons, Enter for Start and left Shift for Select.
Press R to go back roughly one second, period to advance one frame or M to
keep the current frame. Click a sprite to inspect its C fields. Drag to
move it or type a number and press Enter to change a field. **Open C**
and the scene link open the corresponding Studio views beside the game.

Only pair on a trusted computer. Pairing writes a private session file under
`build/studio/play/` for tools running in this checkout. The server accepts one
command at a time and binds to loopback. Anyone with access to that file can
control the tab. Disconnect to revoke access. Reloading, switching saves and
closing the tab discard live edits. The page has no route for writing a save.

## Reproduce and test

```sh
build/venv/bin/python port/build_game.py -j 3
build/venv/bin/python port/agent/gametypes.py -j 2
node tools/studio/play/checkpoints.mjs
build/venv/bin/python tests/tools/test_studio_play.py
build/venv/bin/python tests/tools/test_studio_replay.py
build/venv/bin/python tests/tools/test_studio_rooms.py
build/venv/bin/python tests/tools/test_studio_examples.py
build/venv/bin/python tests/tools/test_studio_survey.py
node --test port/tests/call_watch.mjs
build/venv/bin/python tests/tools/test_area_labels.py
node --test port/tests/room_editing.mjs port/tests/rewind.mjs port/tests/live_actors.mjs port/tests/live_scripts.mjs port/tests/live_mods.mjs
```

The replay test compares the included save by default. Set
`BOKTAI3_REPLAY_BANK=1` to check every checkpoint in the local bank.
Studio and the test select the port's RGB888 renderer for the mGBA
comparison. It expands colors before blending. The regular port uses
RGB555 arithmetic, which can differ by a shade in translucent areas.

The game runs with the same fixed local noon as the headless port. The browser
and agent use one [VBlank mailbox](../../../port/web/worker.js). The
[rewind buffer](../../../port/web/rewind.mjs) shares unchanged memory pages.
It restores the active Wasm shadow stack, module data, RAM banks and sprite
ownership. Restores require the same stack depth. The real-save regression
test also checks replayed pixels when the build and checkpoint 0042 exist.

Sprite ownership is estimated by the draw calls associated with each task.
An actor can draw several sprites. Managers can own a whole group. Only
fields within the current heap allocation are editable. Pointers, bitfields,
scheduler headers and unions are excluded. C type checks cannot tell you that
a position is walkable or a particular state transition makes sense. Rewind
to undo an experiment or restart if you enter an invalid game state.
## Try equipment together

Open Wolf Fang under Items → Accessories. Pick **Only Wolf Fang**, then
**Wolf Fang** to see why the item description has a question mark. The four
pieces together reverse several penalties. Select **Trade life for power**,
apply the draft and choose **Try this outfit**. Take over with the keyboard,
or skip through the fight and compare in mGBA. Hover over a power value to
see the individual emulator frames. The editor leaves item text unchanged.

An agent can search with `studio_equipment({"search":"life"})`, then pass

```json
{
  "outfit": [9, 25, 36, 46],
  "gear": {"accessories": {"9": {"effects": [
    {"kind": 60, "amount": 2}, {"kind": 86, "amount": 0}
  ]}}}
}
```

to `studio_equipment`. Slots are head, body, arms and feet, with null for
empty. The result includes the set effects and a project ready for
`studio_try_project`. Run `studio_demonstrate` and `studio_compare`. The trial
uses a temporary copy of 0070.sav. The four slots are a test setup. Export
writes only the data changes. Effect 86 adds at most 20 initial power and drains
one life every 15 eligible updates. No stock item uses it.

In the included take, initial power rises from 86 to 105. The player
still deals 172 on the first hit to a part. The motion update replaces
the initial result with 86 on all 27 collider updates in both runs.
Vanargand goes from 8004 to 7832. The wearer ends with 353 life
instead of 384. This is a costly change for that move.

The cartridge probes read initial power at 0814A830, the power passed to
Collider_SetAttackProperties at 0814D6CC, and boss health stores for body
and part at 081ACCAE and 081ACDB4. A power roll may miss. No other
bosses are tracked by these health probes. Life and energy are
compared with the browser separately on every input. The 48 full records
compared at the end are the blade inventory. See
`tests/tools/test_accessory_effects.py` for isolated flags and set tests,
and `tests/tools/test_studio_outfits.py` for the full fight.

## Direct a story from an agent

An agent can assemble a single project from art, dialogue, GCL and
equipment, try it in the open tab, then edit a procedure while its
neighbors are running. To make a small example locally, run

```sh
build/venv/bin/python -m tools.gclsubset.cursor_scene --travel > build/cursor.json
```

Open the file through **Open project** or send the parsed value as
`project` to `studio_try_project`. Play the example, press a key to
take over, or use `studio_demonstrate` with `until` set to a later
input count. The keys are recorded from power-on. A new procedure
can call other new procedures. The editor checks both directions
of a change, including whether the remaining code would call a
procedure that just got removed. Only changed bodies take up new
space when applying an edit. To remove several mutually dependent
procedures, submit them together to `studio_apply_scripts`.

The version 1 format accepts these additional fields.

* For a story that includes `courses`, add `"startAt": "save"` to start at
  the chosen save. Without that field a course project enters the race
  directly. The story setting also suppresses the trial launcher, so the
  game can travel to the course in its own time.
* `sprites` is a list of original art descriptions. Use `"cursor"`
  for the pointer character, or supply an ID, name, colors, origin
  and same-size frames. See [the letter](../../gclsubset/letter.py).
* `texts` is a list of objects with integer `id` and string `text`.
  New IDs are consecutive starting at 9977. A message can span pages
  and ends with a completion record. See
  [the dialogue builder](../../gclsubset/dialogue.py).
* `english` can be `"release"` or `"revised"` after a local
  [extraction](../../trans/README.md). Both use the current local
  translation data with the two checked-in C replacements. The
  browser mirrors the two geometry changes at the menu hooks.
  Use the command-line importer for the original machine code or
  your own changes to C. No source path is taken from the browser.

**Export trial IPS** includes the scripts. **Assets only** excludes
procedures, so new sprites and messages may have no callers. Both
apply to a clean Japanese cartridge. Every start gets its own ROM
copy. Suspended actors can keep old callback pointers, while the
next lookup sees the edited procedure. Use **Retry** to see the
effect from the beginning and **Return** to continue the parked game.

## Rewrite the line on the screen

Pause on a message, then choose **Text**. The list shows the last text
IDs the game requested. Some are offscreen, such as a hidden menu label.
When a script requested the line you can open its source from here.
The search box accepts a numeric ID, Japanese, or words from the active
translation. A line belongs to every scene that uses the same ID.

**Replay to here** tries the wording in place. For instance, open the sleep
menu in the English release. Find 1298 and shorten its first line.

```text
Press <WEIGHT>SELECT</WEIGHT> + <WEIGHT>L</WEIGHT> + <WEIGHT>R</WEIGHT>
to wake up.
```

The game has already measured the old wording. Studio keeps the current
frame for undo, rewinds to just before the lookup, redirects the string
and plays the same keys and sunlight back to this frame. Text length
can change the timing. Check the result before continuing. A lookup
outside the current room or rewind history, or a running JS mod, needs
**Next lookup** instead. Close the window and open it again.

From an agent, start with `studio_lines`. Send a line's `id`, the
current wording as `expect`, the new `text`, `when: "here"` and
`preview: true` to `studio_rewrite`. Preview checks that the replay
can be made. Repeat without the preview flag to see it in `studio_view`.
`when: "next"` skips replay. Restore the returned `undo.id` through
`studio_history` to put the old wording and game back together.
`studio_project`, `studio_export_ips` and `studio_compare` include the
changed lines, even on a regular checkpoint.

This editor handles text pages that fit the message window, plus the
narrower sleep instructions. Keep the number of choices, procedure tags
and message ending intact. Other UI elements can have their own space
limits. Check the actual screen. Use the translation sources for custom
controls and messages outside this subset.

## Turn a paused screen into a scene

`studio_capture` reads a paused game at its original 240 by 160 pixels.
The result is editable art for a project. Keep exported artwork from your
cartridge in `build/`. Supply the current frame number from `studio_view`
if you need to reject a capture after the player has moved.

1. To make a still background, call `studio_capture` with an unused ID
   and name, for example `{"id":31955,"name":"page"}`. Put the returned
   `backdrop` in the project's `backdrops` array. You can also author a
   backdrop directly with 160 strings of 240 pixel indices. A dot means
   transparent. Digits 1 through F select colors in a 15-color bank. An
   optional `banks` grid of 20 strings of 30 hex digits selects a bank
   for each tile. The packer tries to preserve every color and reports
   when it cannot fit a screen. It does not approximate colors.
2. To pull a glyph from the old English sleep prompt, use
   `{"id":31957,"name":"small_n","cutout":{"x":31,"y":68,"width":10,"height":13,"origin":[5,12]}}`.
   Put the returned `sprite` in `sprites`. The top left color becomes
   transparent unless you set `transparent` to false. For a clean
   background, rewrite that line with a space in place of the glyph
   and capture the whole screen again.
3. In a new scene, load the backdrop and set up the screen-space actor.
   The following GCL assumes a fresh room that has not created other
   background tasks. Supply the rest of the scene and an exit. For a
   different background ID, `tools.gclsubset.backdrops.scene(id)` emits
   the three lines from `Background_LoadMaps` through `Background`.

```text
@create_title_windows();
command Background_LoadMaps() -map(key(0x7cd3)) -target(1) -count(1) -indices(0);
@888(key(0x7cd3), 0, 0);
chara Background(key(0x7cd3)) -flags(0) -layer(2) -map(key(0x7cd3)) -priority(3) -scroll(0, 0);
chara ProjectedSpriteManager(key(0x11c1)) -capacity(2);
command ProjectedSprite_Add() -tag(key(0x7cd5)) -resource(key(0x7cd5)) -frame(0)
  -position(36, 80, 3) -priority(0) -screen_space(1);
```

The native sprite origin lands at pixel (36, 80). Moving this sprite
to (200, 90, 3) over 80 frames carries the glyph across the prompt.
The `screen_space` option sets display flag 16 and bypasses isometric
projection. Earlier sources named it `mirror`, which remains an input
alias. `ProjectedSprite_SetMirror` changes flag four, independently.

The [background linker](../../gclsubset/backdrops.py) deduplicates
8 by 8 tiles including reflections, groups them into 16 by 16 blocks,
then adds entries to the MP and palette directories. Every old ID still
points to its original payload. Both Studio and the cartridge renderer
use these same resources.

## Replay a single procedure

**Replay last call** rewinds to just before the latest lookup of the
selected script. It runs the new procedure with the same buttons and
sunlight up to the current frame. Use it inside a long trial to tune
the timing of an event or move an actor without loading the level again.

In `studio_apply_script` and `studio_apply_scripts` use `when: "call"`.
For multiple edits the replay begins before the earliest of their most
recent uses. Set `from` to a specific procedure ID to include a parent's
setup, for example the scene that scheduled a callback. A preview
includes the chosen ID and replay length. The saved frame restores both
code and state. Replaying a call needs a continuous recording and an
earlier rewind sample. Studio keeps the last few seconds of startup for
recorded projects so you can change a scene already on screen at launch.
If a callback began earlier or the change should affect every visit,
restart the project. Verify the export from power-on before sharing it.

## Change an actor's path in a cutscene

Give a version 1 project a `scenes` list to schedule screen-space movement.
For example, with a captured backdrop at ID 31955 and `"sprites": ["cursor"]`,
replace the Continue scene for save 0004 with this entry. Reserve procedure
16210 for the track. Include neither procedure in the project's other scripts.

```json
{
  "entry": 2799, "track": 16210, "background": 31955,
  "cast": [{"name": "pointer", "sprite": "cursor", "at": [16, 128], "pose": "idle"}],
  "cues": [
    {"at": 0, "actor": "pointer", "to": [65, 103], "over": 45},
    {"at": 45, "actor": "pointer", "pose": "question", "sound": 221},
    {"at": 100, "load": 2201}
  ]
}
```

The entry draws the background and creates the sprites. The other
procedure uses the engine's one-shot scheduler to queue only the next
time. Calls with the same time run in list order. Positions are pixels
from the top left to the sprite's origin. Times are ticks from entry
(about 60 per second), independent of the input poll numbers used by
the recorded route. A movement must include a destination and duration.
For each actor you can change `pose`, `visible` and `flip`. Use `sound`
for a sound effect, `music` for a tracked song and `call` for an ordinary
script call. A room change with `load` must come last.

1. Use `studio_try_project` and take a look with
   `studio_direct({"entry":2799})`. Read the cast, available poses,
   cues, current tick and revision.
2. Seek with `studio_direct({"entry":2799,"seek":50})`. The worker
   rewinds before entry and reuses your controls and sunlight. If
   you seek forward past the recording, it waits with no buttons down.
3. Send `entry`, the read revision as `expect`, `preview:true` and
   `changes:[{"at":0,"actor":"pointer","to":[150,120],"over":45}]`.
   Inspect the replay length and new cues. Repeat without preview with
   the **original** revision to install. Other actors keep their actions.
   To delete this actor's actions at a tick send `remove:true`.
4. Check with `studio_view` and `studio_compare`. Restore the undo ID
   to keep editing the old path. Use `studio_export_ips` for a local
   patch, or Save project for editable source.

In a tab opened on the same project, choose **Motion**. Pick an actor
and use the scene clock to find a movement. Select a destination in
the list or drag its dot over the running game's picture while paused.
Change the time or pose, then choose **Apply & replay**. Use **See arrival**
to jump to the end of that move. Disable **Show on screen** to hide
the guide. Captures always read the underlying pixels.

The saved file contains ordinary GCL. Studio reads the two procedures
back to get the cues. If they contain custom commands that the scene
editor would lose, Studio leaves them alone. Edit them in Scripts.
The editor owns only its own subset of the game's scripting language.

### Score a scene

A project can include `songs`. Put this example in the array and add
`{"at":0,"music":114}` to the scene. Slot 114 must be empty. The linker
keeps the samples local and installs a new native track, header and
instrument table in the same cartridge as the scripts.

```json
{
  "id": 114, "name": "On the run", "bpm": 120,
  "tracks": [
    {"instrument": "bell", "notes": "D5:12 F#5:6 A5:6 | D5+F#5:18 r:6"}
  ]
}
```

A quarter note lasts 24 score ticks. Use `+` for notes struck together
and `r` for a rest. The tempo must be even. See
[score.py](../../gclsubset/score.py) for the instrument list and the
alternate form with explicit pitch, start and length. A changed score
requires reopening the project. A timing change in the GCL can be
replayed in place.
## Replaying a one-poll mistake

`Input timing` lists recording transitions. The number is how many times
the game has already read the buttons. At a boundary, **Earlier** shortens
the preceding hold by one read and **Later** extends it by one. Everything
following the boundary moves together, including chapter marks, light
changes and the initial pause. The trial restarts from its temporary copy
of the battery. Applied scripts and text stay. Kept frames, manual play
and undo history do not survive a restart.

An agent can call `studio_retime({})` to list 64 boundaries at a time,
then `studio_retime({at:2358,offset:-1})` to step onto the first light
bridge one read earlier. Ask for the current boundaries again before
moving another input. Use `studio_project` to save the edited recording.

For a light-sensitive recording, set `timing` to `"cartridge"`, start at
power-on and supply a raw `solar` number in the first step. Opening it
runs the local mGBA harness first. It records timer interrupts and when
the player changed the sensor. Studio feeds the timings into the port's
compiled interrupt handler. A live script edit tests the same recorded
timings. Retry to measure new ones for the changed cartridge. Taking
control releases the timer back to the live game. Compare against mGBA
again for each version, even when the picture looks right.

**This script only** saves an IPS from the applied procedure, without the
rest of the trial. The procedure must already exist and keep its size
and local count. The equivalent agent command is
`studio_export_ips({inPlace:[1074]})`. Several procedure IDs can be
exported together. Include all scripts the change needs. Changes that
introduce dependencies on new art, text or procedures need a full export.

## Change the prize in a chest

Run `build/venv/bin/python -m tools.showcase.restorations --english` after
[importing the English edition](../../trans/README.md). Open
[A photograph for a doll](http://localhost:8642/play?local=prison-guardian)
with the local `0005.sav`. The Japanese project also works without
`--english`. Skip to the result to collect a photograph of Sabata.
Use **Scripts → Rewards** to see what the placing script read.
Select **Change**, choose **Doll · Blues** and **Apply & replay**.
The same input now opens a chest with a doll. The existing pickup flag
still prevents a second claim. **Before reward 210** returns to the photo.

The game reads this list while loading the room. Editing a reward for the
next read alone does not change an already spawned pickup. Replaying the
caller recreates it. **Reward IPS** includes only edited rows. On the
original game this swap changes two bytes. It also changes the drop after
the Guardian fight because 2811 and 2812 share the row. The original way
to earn this photo is gone unless you place it somewhere else.

An agent can do the same work with the paired tools.

1. Use `studio_open_project({key:"prison-guardian"})` and
   `studio_demonstrate({fast:true})`. Or play up to a reward yourself.
2. Ask `studio_links({kind:"rewards"})` for recent reads and the installed
   lines that match them. For a paused game's current flags, try
   `studio_rewards({id:210,start:4,count:3,spawnMode:2})`. The state after
   collecting differs from the state at room entry.
3. Send `studio_swap_reward({id:210,row:4,category:10,item:8,expect:{category:8,item:3},when:"call",from:2811})`.
   The optional `preview:true` checks available history without changing the game.
   Then run `studio_compare({})` and `studio_export_ips({rewardsOnly:true})`.

The live list follows the last twelve runs through the ordered reward
reader. On one frame the game looks up a binary record, then 1132 calls
`ScriptUtility_ReadIndexed` three times to read category, item and flag.
Studio requires the call chain, table and all three values to agree with
a unique line in the current scripts. A successful read does not prove
that the player acquired the item. Random draws and ambiguous locations
can still be explored with `studio_links({kind:"item",category:"photo",item:3})`
and the [reward tables](../../../notes/reward_tables_2026-12-12.md).
