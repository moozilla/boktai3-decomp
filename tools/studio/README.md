# Studio: quick start

Studio is the project's local editor for Boktai 3. It runs on this computer
and reads only what the build extracted from your own `baserom.gba`. Its
pages browse the game: **Atlas** (actors, bosses, story, gear), **Code**
(every function's C), **Scripts** (GCL), **World**, **Gfx**, **Sound** and
**Text**. **Play and edit** runs the decompiled C as WebAssembly: the game
plays in a tab, and you or an agent edit scripts, rooms, text, rewards,
actors and the C itself while it runs, rewind, and check the result against
the original cartridge in mGBA.

The agent is the main way in. Its MCP server is
[`play/mcp_server.py`](play/mcp_server.py) (54 tools named `studio_*`). The
agent doesn't need a browser tab: its first call starts Studio and a headless
Chrome tab and pairs with it.

## 1. Start

From the project root, once per checkout, after the ROM build (`make`; a
worktree from `tools/worktree.sh --here` already has it):

```sh
build/venv/bin/python tools/assets/saves.py bank --make    # 83 checkpoint saves, under a second
build/venv/bin/python tools/studio/serve.py                  # then open http://localhost:8642
```

If the browser port isn't built, ask the agent to call
`studio_session {"action":"start","prepare":true}`, or open
<http://localhost:8642/play> and choose **Prepare the game** (about 4 minutes).
An agent doesn't need the server running: it starts one on the same port.
A shell-only agent can use `mcp_server.py start [SAVE]`, `call '{"action":"view"}'`
and `stop` instead of MCP.

## 2. Connect an agent

Add the server from [`mcp.example.json`](mcp.example.json) to your client's
MCP configuration (for Claude Code: `.mcp.json` in the project root, or
`claude mcp add boktai-studio -- build/venv/bin/python tools/studio/play/mcp_server.py`).
The working directory must be the project root.

* No tab is needed. Nothing paired means the first tool call opens one.
* To watch, ask for `studio_session {"action":"show"}`. The game moves to a
  visible window that stays paired, and the keyboard takes over at any moment.
* To share your own tab instead, choose **Connect agent → Connect this tab**
  in Play and edit. Reloading the tab or restarting Studio keeps the pairing.

## 3. Six things to try

Each line is a request an agent can act on. The tools it will use follow.

1. *Open the Vanargand fight and show me the screen.*
   `studio_session` (`start`, `save: "0070.sav"`), `studio_view`.
2. *In script 6161, move entrance 47's start from x 1280, z 1280 to x 880,
   z 1440, replay the entrance and tell me what changed.*
   `studio_script`, `studio_apply_script` (`find`/`replace`, `when: "entrance"`), `studio_view`.
3. *Check that edit on the original cartridge in mGBA, export the IPS, then
   undo it.* `studio_compare`, `studio_export_ips`, `studio_history` (`restore` the returned `undo.id`).
4. *Find who takes 76 life from the player when they walk up to Vanargand,
   and open that C function.* `studio_inspect`, `studio_follow`, `studio_watch`.
5. *List the text the game just looked up, then reword the line on screen
   and replay it in place.* `studio_lines`, `studio_rewrite` (`expect` the old
   text, `preview` first, then `when: "here"`).
6. *Make the player walk faster: in `Player_GetMovementSpeed` change the 12
   to 16, show me, then undo it.* `studio_c` (read the function),
   `studio_apply_c` (`name`, `find`/`replace`), `studio_play` (walk),
   `studio_revert_c`. See [the C loop](#the-c-loop).

A full run of 2 and 3 with no person takes about 15 seconds; the
[test](../../tests/tools/test_studio_pair.py) does it on every `--emu` run.

## The C loop

A C edit runs in the game that is already playing, from the frame you are on,
in about 1 to 3 seconds. Nothing reloads: RAM, VRAM, the port's hardware
state, kept frames and the rewind history stay.

1. `studio_c {"name": "Player_GetMovementSpeed"}` returns the function as the
   running game has it (with any C edits already applied).
2. `studio_apply_c` with the function `name` and either its whole new `source`
   or `find`/`replace`. Studio rebuilds only that unit
   ([`port/hot_build.py`](../../port/hot_build.py)), relinks the port, and the
   game swaps to the new code at the end of the frame
   ([`port/web/hot-swap.mjs`](../../port/web/hot-swap.mjs)), then goes back to
   the frame you saw. The answer has `matchesRom` from `tools/check.py`:
   `true` means the C still compiles to the ROM's bytes (decomp work), `false`
   means you are making a mod. It also has `timings` for every stage and an
   `undo` frame.
3. Play it (`studio_play`, or the keyboard in a visible window).
4. `studio_revert_c` swaps the previous code back at the current frame.
   Restoring any kept frame (`studio_history`) brings back the code that frame
   ran, so rewinding to the `undo` frame is the other way back.
5. `studio_export_c` writes a patch under `build/studio/play/c-exports/`.
   Edits never touch `src/` unless you pass `keep: true`.

A change to a struct, a global, a string literal or a function's signature
changes memory layout or other units, so Studio refuses it and says a full
reload is needed (`port/build_game.py`, then open the game again). In the
page the same loop is the **C** tab of Play and edit. A full run of the loop
with no person is [a test](../../tests/tools/test_studio_hotreload.py).

## Where next

* [Play and edit guide](play/README.md): every recipe, with a table of
  contents by task (rooms, C, text and story, gear and bike, patches).
* [The Missing Letter](../showcase/letter/README.md): a finished story mod
  built with these tools.
* `python3 tools/studio/serve.py --help` and the docstring in
  [serve.py](serve.py) list the other pages and their data.
