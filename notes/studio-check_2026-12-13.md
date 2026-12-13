# Studio check: driving Play and edit, the agent link and The Missing Letter

Tags: #studio #port #mcp #play #showcase #letter #bike #smith #gear

## Hand-off

Branch `claude/wk-studio-check` (from main a25051ddc5, after PR 1257). One worker drove
the Studio end to end on 2026-12-13 in headless Chrome over the DevTools protocol (the
client already in `tools/showcase/studio_tour.py`) and a real MCP stdio session to
`tools/studio/play/mcp_server.py`. Screenshots, MCP responses and logs are in
`build/check/` of that worktree, which isn't committed. Two small fixes landed. **Replay my inputs**
no longer reports a player who left the scene as a life loss (test added in
`tools/studio/takes.test.mjs`). The play README now names the Solar Smith button correctly.
Everything else below is a measurement or a recommendation. Successor: build items 1–3 of
the list in (c).

Setup on a worktree from `tools/worktree.sh --here`: `saves.py bank --make` (0.3 s, 83
saves), then **Prepare the game** in the page. That took about 4 min with machine load near 16
(C to IR 71 s, IR to wasm 73 s, types, then 84 checkpoint pictures). After that, opening
`/play` reaches a playable 0070.sav (Vanargand) in 0.7 s.

## (a) Verdicts

| # | Task | Verdict | Evidence (timings on this machine, load 12–35) |
|---|---|---|---|
| 1 | Room → object → C | WORKS | Click Vanargand: **Open C ↗** opens `Vanargand_Update` in a side pane. The C, callees, struct type and `/atlas#actor:7C56` are all links. |
| 1 | object → script | WORKS | **Created by** 6165 › 13052 opens `spawn_vanargand_boss` in the Scripts tab with the creating `chara Vanargand` statement selected. |
| 1 | object → sprites | PARTLY (dead end) | The inspector and the Room placement have no sprite or graphics link. The only route is C → "Vanargand object" in Atlas. It lists a single sprite, "Glowing stone slab 05A2" (the boss body is a BG map, linked only from Room → **Graphics ↗** maps). |
| 1 | C → game | WORKS | `/play?function=Vanargand_Update`: "No recorded example yet". **Record original 0070.sav** took 1.0 s. The replayed call lists 21 changed fields and 5 direct calls, each with Open C and Replay. |
| 2 | Agent link (MCP) | WORKS | `tools/list` = 49 tools. Pairing needs a browser tab and a click on **Connect this tab**. view 0.02 s; move (preview, apply) 0.04 s; step 2 frames 0.06 s; mark, rewind and restore ≤ 0.04 s each. |
| 2 | Script edit, hot | WORKS | `studio_apply_script` 6161 entrance 47 → (677, 1712): preview 0.53 s; apply with `when: entrance` 0.61 s (replays 300 frames). The player spawns at the new spot. The game keeps running and nothing is rebuilt. `studio_compare` 3.1 s: 1,689 reads, 0 differences, 0 pixels. In-place IPS 22 bytes with the SHA-256 the 12-12 note gives. Undo (`restore` of the automatic frame) brought back the old code and position, and `edits: []`. |
| 2 | C edit | BROKEN for "in seconds" | There is no MCP tool for C. An incremental port rebuild after a one-line C change took 24 s (ABI pass 13 s, the rest about 11 s), and the page must reload: the live game and its rewind history are lost. Forge previews C in mGBA, not in Play. |
| 3 | Retry an input (agent) | WORKS | Right for 20 then `studio_take` (life 460→384 at read 1741). `studio_try_take` at 1731 offset +1: 1.56 s, life 460. Compare 2.7 s, 0 differences. `studio_return` restored the parked game. |
| 3 | Take over a recording | WORKS | `tools.studio.play.movie letter-north --start 1258 --tail 156` built in 47 s. In `?watch=1`, seeking to 121.65 s and clicking **Take control** paused at input 8,240 after 1.3 s. Up for 29 through the agent, then compare: 8,269 reads, 0 differences (13.4 s). |
| 3 | Replay my inputs dialog | PARTLY → fixed | On the bike take it said "Life fell from 55 to 0 at read 7105" and preselected that input. The player had only left the scene. Fixed in `takes.mjs`. |
| 4 | The Missing Letter | WORKS | `trans extract` 0.8 s. `python -m tools.showcase.letter --check` 45 s from `baserom.gba`: both routes reached every procedure in order, and the IPS is 637,221 bytes. `studio_open_project` at chapter 1 took 3.7 s (Sleep menu with the loose "n"). **Play example** ran at about 60 fps. Arrow keys took over ("Input interrupted. You have control.") and walked the player in scene 16201. |
| 5 | Bike editor | WORKS | I deleted the crate at X 1000 (obstacles 9→8), then chose **Test ride**. `studio_course` 2193 reports `edited: true` and 10 events. Compare: 2,117 reads, 0 differences. Course-only IPS is 74 bytes. I didn't look for the missing crate on screen. |
| 5 | Solar Smith | WORKS | Gradius → **Starter SP recipe…** (97 combinations, 39 blades) → **Apply to draft** → **Try this recipe** → `studio_demonstrate` (3.3 s). Compare 15 s: 5,914 reads, 0 differences. Slot 0 went from Gradius to Gram with both SP effects, all 48 records match, and the control ran. |
| 5 | Gear | WORKS (agent path only) | `studio_equipment` with the Wolf Fang set and kinds 60 and 86 → `studio_try_project` 1.4 s → demonstrate → life 353 (the README says 353 against 384). Compare 3.1 s, 0 differences. I didn't drive the Atlas UI for this one. |
| – | Point it out | WORKS | I dragged the player and clicked the boss. `studio_direction` resolved `Player_Update` with guarded changes and `entrancePreview`, and `Vanargand_Update` with its script chain. |

## (b) The ten roughest things a first-time user hits

Ordered by how much each one hurts.

1. **An agent can't start anything on its own.** Every MCP call fails ("Open Studio →
   Live → Play and edit, then click Connect agent") until a person opens a tab and pairs
   it. The pairing expires 35 s after the tab stops polling. Reloading or navigating the
   tab, which every project, checkpoint or bike test ride does, drops the pairing, so the
   person has to click again.
2. **C changes never reach the running game.** All live edits are GCL, data, text or RAM.
   A C edit means a 24 s port rebuild and a page reload, and the session is gone. No tool
   does this, and Forge's playable path is mGBA screenshots.
3. **There's too much to read and no front page.** `tools/studio/play/README.md` is 1,123
   lines (61 KB) of recipes. There is no `tools/studio/README.md`, and the brief assumed
   one exists. A newcomer can't find "what can I do here" in under a minute.
4. **No MCP configuration ships.** The command is shown in the pairing dialog, but there
   is no `.mcp.json` or equivalent, so each client is set up by hand.
5. **Actor to sprites is a dead end.** See (a) 1. The game knows which sprite pieces each
   actor draws (`pieces: 11`), but nothing links them to `/gfx`. Atlas offers a stone slab
   for Vanargand.
6. **49 tools, with overlaps.** `studio_apply_script`, `studio_apply_scripts`,
   `studio_edit_room`, `studio_place_player` and `studio_redirect` all change GCL. `refs` go
   stale after every restore, so an agent must call `studio_view` again. The tool list alone
   costs a fresh agent a lot of context before its first move.
7. **Your place is lost easily.** Opening a project, a checkpoint, the bike test ride
   (`location.assign` in the same tab) or the Smith trial replaces the session. The README
   and dialogs warn about it, but a casual click still wipes kept frames.
8. **The Missing Letter assumes a built tree.** Its README starts with `make`, and
   `tools/trans` needs `build/boktai3.elf`. A worktree from `tools/worktree.sh` already has
   it and needs only `trans extract` and `--check` (45 s). A fresh clone needs the full ROM
   build. The README doesn't say which case you're in.
9. **The side pane stays put.** The Code or Atlas pane opened from the inspector stays over
   the game after a new project loads, still showing the old actor. Embedded Atlas shows its
   whole tree above the entry.
10. **Small label and heuristic slips.** One was the take dialog's false life loss (fixed).
    Another was the README's "Try in Play", where the button says **Try this recipe**
    (fixed). The scene header still says "55 life" during the bike race, where the bike HP
    is the meaningful number.

## (c) What is missing for "I describe a change and an agent makes it in the running game in seconds"

Ordered, with rough sizes. The script, data and text paths already meet the bar: about 0.6 s
to apply with a replay, 3 s to confirm against mGBA, and one call to undo.

1. **An agent-owned session (M, about 400 lines).** Let `mcp_server.py` start or attach a
   headless Chrome tab on the running Studio and pair it itself: the
   CDP client in `tools/showcase/studio_tour.py` already works, as this check shows. Keep the pairing
   across reloads and project switches in the same tab. Show the person the same tab with
   `?follow=1`. This removes rough edge 1 and makes every other tool usable from a chat.
2. **Ship the connection (S).** Add a checked-in MCP config and a one-page
   `tools/studio/README.md`: what Studio is, start it, pair, and five example sentences each
   mapped to the 2–3 tools that do them.
3. **C hot reload (L).** Add `studio_apply_c {file, function, source}` → Forge compile and
   `check.py` (is it still matching?) → incremental `build_game.py` → swap the module in the
   worker. Game RAM lives at fixed GBA addresses, so restore the current frame's RAM banks,
   or replay from the last rewind sample, into the new module. Then cut the 13 s whole-program
   ABI pass to per-unit caching (target under 5 s total).
4. **One context call (S–M).** `studio_context {ref}` returns the actor's C function, struct,
   creating GCL statement, sprite resources, Atlas key and recent field changes in one
   response. That is the "everything is connected" graph for agents. It also fixes rough edge 5
   if the sprite resources come from the existing draw-call ownership.
5. **Verify by default (S).** Every applying tool returns a compare summary (reads,
   differences, pixels) when it can run in under 5 s. Otherwise it returns a `verify` token
   for `studio_compare`.
6. **Group the tool list (S).** Keep the 49 operations, but present them as about 10 tools
   with `action` (scripts, room, take, project, history, ...). Return fresh refs from every
   restore.

## (d) The 2026-12-11 drops: what to fold into Studio, and where

Based on `notes/review/a63tools_2026-12-11.md` and the file lists on
`origin/codex/cx-r-a63-lab`. I didn't run the dropped tools.

* **dialoguelab:** fold only its validator (`validate` and `answer_warning`, about 100
  lines) into the Play **Text** tab and `studio_rewrite`. That catches a dropped control
  code or swapped answers before the replay. Leave the workbench out: Text plus
  `tools/live_translation` own that job.
* **resourceimpact:** fold the per-slot pixel count into Studio **Graphics** (palette view:
  "changing slot 6 of bank 75 touches 248 pixels in 10 frames of 6250"). Later, offer it to
  agents with a live recolor preview in Play. Small.
* **replayfinder:** fold its `plan` set cover into `tools/portcov`, as the review said. For
  Studio, feed the coverage ledger's witnesses into the `studio_examples` index. Then **Find
  a playable example** on a Code page also answers for functions no local recording has
  reached. Today it says "No recorded example yet" until you record one.
* **causeway:** fold the input-grid runner as a Play or MCP `studio_sweep` (vary one hold
  across N reads from a kept frame and tabulate typed fields). It would reuse the
  rewind buffer, `studio_try_take` and `studio_compare`, and its certificate replay overlaps them.
  Leave out the separate viewer and the two built-in studies.

## For the Fable list

* Should a checked-in MCP config for the Studio server exist? Every Claude session in the
  repo would then offer it, and it only works with a paired tab until item 1 lands.
* Atlas lists Vanargand's sprite as "Glowing stone slab 05A2". The boss body is drawn on a
  BG layer. Is the actor→sprite attribution wrong for BG-drawn bosses, or is the label wrong?
  I didn't verify this.
* The pairing lifetime (35 s without a poll) is a security choice. An agent-owned session
  changes that trade-off.

## Not checked

The Atlas gear UI (I used the agent path). Live JavaScript mods (the QuickJS runtime isn't
built; `jsReady: false`). Room editing and door redirects. Text rewrite. The Motion editor.
The room survey. Audio. A visual check of the deleted bike crate.
