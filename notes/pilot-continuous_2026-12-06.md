# Continuous pilot playthrough from New Game

Tags: #tooling #port #coverage #pilot #play #sealed-prison #san-miguel

Lane `claude/wk-pilot-e`: start the one continuous playthrough that
[docs/DONE.md](../docs/DONE.md) item 3 proposes as the ordinary-play finish line, and measure
what it costs. Every frame is pad input on the source port from power-on with an erased
cartridge; no bank save is ever loaded. Each kept segment was replayed on the ROM (mGBA
harness) and matched the port at every input poll.

## Hand-off (current)

See the end of this note, "Hand-off".

## The driver

`tools/pilot/continuous.mjs` keeps a chain of segments.

* **State.** The chain head is the committed recipe
  `tools/portcov/recipes/pilot-continuous.json`: one growing movie from power-on, battery
  `{"erased": true}` (8 KiB of FF, both engines). `tools/pilot/continuous/chain.json` lists the
  kept segments (frames, polls, start and end story/scene/life, play score, scripted damage,
  healing policy, wall-clock seconds of play including search, and of ROM verification).
  Nothing else carries state: `play` opens the pilot with `from` = the head movie, the port
  replays it exactly (about 2,000 to 4,000 frames per second headless) and the segment's
  generator continues from that frame. That replay is the checkpoint; resuming costs seconds.
* **Keeping.** A segment is kept when its objective returns true, its score passes
  `tools/pilot/standards.mjs` (or the segment's declared policy), and the ROM replay of the
  whole movie matches the port at every input poll of the new segment (earlier polls were
  checked when their segment was kept). The driver then appends an `expectedOutcome` review at
  the closing poll (scene, story, player life), rewrites the recipe and appends to chain.json.
  `--dry` runs a generator from the head without keeping anything (exploration probes).
* **One growing recipe, not one per segment.** A segment can only start from power-on (no save
  is loaded), so a per-segment recipe would repeat every earlier segment's input; the ledger
  replays one ordinary run from New Game with a reviewed outcome at every segment boundary. The
  cost is that `rebuild.py --only pilot-continuous` replays the whole movie (90 s for 74,000
  frames).
* **Goals from game state.** `tools/pilot/story.mjs` `advance` plays room by room toward the
  scene whose script raises the story counter to its next value (tools/assets/story.py), routed
  over `build/assets/stages.json` doors with their conditions evaluated now. The bank saves
  (`tools/portcov/bank.json`) serve only as a map: when the next beat's room is done or its
  setter cannot be reached, the door toward the next bank checkpoint's scene is preferred.
  `tools/pilot/continuous/beat.mjs` is the generic segment (`GOAL=story [SCENE=] [HEAL=n]`);
  boss rooms get their own segment module (`bronze-armor.mjs`).

### General tactics added (not room scripts)

| Capability | Where | First needed |
|---|---|---|
| Title, New Game, password prompt, name entry, intro | `untilControl` (menus.js policy `gameStart: 'new'`) | 6554 |
| Evade an unbeatable scripted enemy until its timer | `lookaheadFight` with no target | Vanargand dream 6554 |
| Take the items the beat room places (story item pickups) | `openItems` + `lib.collect` | 2698 solar fruit, story 4 |
| Push blocks / break crates when a door has no path | `p.navigate(..., { allowPush, allowBreak })` | 2724, 2776 |
| A shut door in a room with enemies (trap room) | clear the room with the lookahead, retry | 2744, story 12 to 14 |
| Fight only what comes within 200 units of the route | `navigate stopIf` + lookahead, unnamed contact fight | 2731 spiders, 2789 ghouls |
| Levers: crates with a toggle script | `observe` switches `kind: 'lever'`, `lib.hitAt`, wait for the script | 2782 iron grate |
| Sweep the room for area triggers | `unwalked` cells, door boxes excluded | beat rooms |
| Town and world maps | `lib.hub` + `lib.chooseHub`, least-visited entry first in a beat town | San Miguel 2553 |
| Talk to each person, twice on a second visit | `lib.people` + `lib.interact` | San Miguel tour (10 facility flags + proc 2301's second talk) |
| Spend level-up points as they come | `lib.spendStatPoints` | 2799 |
| Scripted damage reported separately | `standards.sampleFrame(..., scripted)`: script control (gEngineFlags 0x200) or a message open | Lita's "shock therapy" |
| Healing items only by a segment's declared policy, outside fights | `advance({ heal })`, counted in `healingItems` | after Lita |
