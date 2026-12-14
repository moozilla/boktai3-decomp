# Studio pair: an agent opens its own game

Tags: #studio #mcp #play #agent #atlas

## Hand-off

Branch `claude/wk-studio-pair` (from main 6f08e5411a). Items 1 to 4 of the
2026-12-13 studio-check list are built. An agent configured with only
[`tools/studio/mcp.example.json`](../tools/studio/mcp.example.json) can now
start Studio, open a game, pair, edit, verify and undo with no person and no
visible tab. Its first tool call does it. The proof is
`tests/tools/test_studio_pair.py` (opt-in with `--emu`). Successor: C hot
reload (another lane), and folding `studio_context` (check item 4) onto the
inspector's new Atlas link.

## What changed

* **Self-pairing** ([agent_session.py](../tools/studio/play/agent_session.py)).
  With nothing paired, any tool call (or `studio_session start`) does four
  things. It starts `serve.py` on `STUDIO_PORT` if nothing answers there. It
  launches headless Chrome on a profile under `build/studio/play/agent-chrome/PORT`
  and opens `/play?save=…`. It waits for `window.studioGame`, then calls
  `window.studioGame.connect('agent')`. The page pairs exactly as the
  **Connect this tab** button does, so the bridge's two-key design is
  unchanged. The DevTools client is the one already in
  `tools/showcase/studio_tour.py`, imported rather than copied.
  `studio_session` has four actions: `status`, `start` (with `save`,
  `visible`, `prepare` and `fresh`), `show` and `stop`.
* **Why Chrome and not node.** The port's Wasm does run under node
  (`port/agent/session.mjs`, which `checkpoints.mjs` uses). But the 49 tool
  handlers live in the page: `play.mjs` and 15 modules, the worker's rewind
  buffer, the script compiler round trip and the mGBA comparison. Porting
  them to node would mean a second front end. A headless tab runs them
  unchanged and costs about 1 s to start.
* **Pairing survives a reload and a Studio restart.**
  [bridge.py](../tools/studio/play/bridge.py) adds `suspend`, `resume`,
  `status` and `release`. `pagehide` suspends the pairing, and the reloaded
  page resumes it with the tab key it keeps in `sessionStorage`. That covers
  the same-tab `location.assign` from the bike and Smith pages too. A
  command that was in flight when the page unloaded fails with a clear
  message, where before the call hung for 35 s. A call made while the tab is
  reloading waits up to 10 s for it, then reports "No paired game", and the
  MCP server opens a new one. Studio keeps both keys in a second private
  file (`bridge.json`, 0600), so a restarted server adopts the pairing. The
  page retries `resume` for 60 s after a network error.
* **A person can watch and take over.** `studio_session show` reads the take
  (save, inputs, script edits) and opens a visible Chrome window at the
  save. It pairs that window, replays the take there (`try_project`, then
  `demonstrate` fast) and closes the headless browser. The player ends at
  the same scene and position. Live RAM edits and kept frames don't carry
  over. Alternatively, `start` with `visible: true` gives the person the
  window from the beginning. A person's own paired tab is always used as it
  is.
* **Lifetimes.** A headless browser that the MCP server started closes when
  that server exits (`STUDIO_KEEP_BROWSER=1` keeps it, and CLI calls always
  keep it). A Studio the MCP server started keeps running, and `stop` ends
  it.
* **Docs.** [tools/studio/README.md](../tools/studio/README.md) is the
  one-page quick start: start, connect, and five requests with the tools
  each one uses. The 1,123-line
  [Play guide](../tools/studio/play/README.md) gets a contents block grouped
  by task, and its "Direct an agent" section is rewritten.
* **Object to sprites** (item 4). The Play inspector gains **Sprites ↗**,
  which opens the object's Atlas entry from the code index, and
  `studio_inspect` returns the same `atlas` link. See the next section for
  the Vanargand finding.

## Vanargand and the "Glowing stone slab"

The listing was wrong. `tools/assets/actors.py` scans literal pools for
values that equal a sprite hash. In `Vanargand_Init`, the literal 0x5A2 is a
struct offset: `ldr r2, =0x5A2; adds r0, r6, r2; strh r1, [r0]` stores 200
at `+0x5A2`. Sprite 05A2 (the stone slab) really belongs to the puzzle block
(E02A, type 5, passed as `Script_GetKeywordValue('a', 0x5A2)`).
`sprites_of` now skips literals that are added to a pointer which is then
dereferenced. That removes 4 false links in 3 objects (Vanargand 05A2, Axe
0E48, `GameState_ResetBikeRecords` 081A and 081C), all of them struct
offsets when I checked the disassembly. No true link was lost in that
comparison. The data note on 05A2 no longer says Vanargand uses it.

The right link for a boss drawn as a background is the map its code loads.
Atlas already shows "Other resources its code loads", with a map preview,
for hashes passed to `sub_0821A520(0xC091, hash)`. Vanargand calls the
wrapper `BgGfx_LoadMapCached(0xA96A)` instead, so nothing was found. Atlas
now reads that wrapper too. Vanargand lists map A96A, the arena and body
layer (`/gfx#maps/A96A`), and its sprite section says "it draws on a
background layer from the maps below". Count (D972) gains EA77 the same way.
Eight objects list maps now. The map preview uses the default palette, not
the stage's captured 454B, so the colors are off.

## Timings

These come from `tests/tools/test_studio_pair.py`, run over real MCP stdio,
with machine load 7 to 10. Each figure is the range over three full runs.
Nothing was running before step 1.

| Step | Seconds |
|---|---|
| Start: Studio, headless Chrome, open 0070.sav, pair | 2.7–5.3 |
| `studio_view` with screenshot | 0.01–0.1 |
| Reload the tab (it resumes the pairing) | 2.3 (0.65 with Studio idle) |
| First `studio_view` after the reload | 0.06 |
| `studio_room` (the room index builds on first use, alongside Studio's preload) | 4.3–9.8 |
| `studio_script` 6161 | 0.01 |
| Preview the edit (entrance 47 to x 880, z 1440) | 0.12 |
| Apply and replay the entrance | 0.53–0.55 |
| See it live: `studio_view` (z 1440, life 460 → 384, new screen) | 0.01 |
| Keep the frame | 0.02 |
| Export the IPS (208 bytes) | 0.23–0.24 |
| `studio_compare` in mGBA: 1,689 reads, 0 differences, 0 pixels | 2.6–2.8 |
| Step 120 frames (fast) | 0.23 |
| Rewind 60 frames | 0.01 |
| Undo: restore the automatic frame (x, z 1280, life 460, no edits) | 0.01 |
| `show`: replay the take in a window and pair it | 2.6–3.2 |

Measured by hand:

* A cold CLI `call '{"action":"view"}'` with nothing running took 5.8 s.
* After `stop` and a new call, it took 8.1 s.
* After killing and restarting Studio, the first call took 0.07 s (pairing
  adopted).
* Preparing the port in a fresh worktree took 211 s.

## Still manual

* The first **Prepare the game** (about 4 min) needs a call with
  `prepare: true` or a click. Nothing starts a 4-minute build on its own.
* `show` opens a real window on the person's screen, so the test sets
  `STUDIO_WINDOW_HEADLESS=1`. I didn't watch a visible window.
* `show` moves the take, not the RAM. Live actor edits, mods and kept frames
  stay in the closed headless tab.
* C edits still need the 24 s port rebuild and a page reload. That is
  another lane's job.

## For the Fable list

* Should the repo check in a root `.mcp.json`? I shipped only an example.
  With self-pairing, a root config would let every Claude session in the
  repo start Chrome and Studio on first use.
* Is the auto-start on the first tool call right? It is convenient, but an
  agent that calls a read-only tool starts processes. `STUDIO_AUTOSTART=0`
  turns it off.
* The literal-pool sprite scan is still a heuristic. Offsets used other
  ways, such as `ldr` then `str [rX, rY]`, can still look like hashes.
  paltrace's dataflow is the better source, and the scan could become a
  fallback.

## Not checked

* A visible window. I didn't run `show` without `STUDIO_WINDOW_HEADLESS`.
* Linux and Chromium paths. `chrome_path` looks for them, but they are
  untested.
* Two MCP servers sharing one Studio. The second takes over the pairing,
  as a second Connect click would.
* The full `--emu` suite. I ran only the new emulator test. `tools/test_all.py`
  without `--emu` passed.
