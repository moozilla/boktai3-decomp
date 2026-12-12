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

## Direct an agent

Open **Connect agent** in the game and pair the tab. Configure an MCP stdio
server with the repository as working directory, the command
`build/venv/bin/python` and the single argument
`tools/studio/play/mcp_server.py`. A client that runs shell commands can
use the same tool directly without installing an MCP server.

```sh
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
node --test port/tests/rewind.mjs port/tests/live_actors.mjs
```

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
