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
| Light a scripted Breakable (candlestick) with an owned lens carrying its state's flag | `breakerMeans` (tools/autopilot/breakers.py data) + `lightBreakable` (Quick Change, Solar Gun, `hitAt` from 2/1/3 cells) | 2984's B88C (Flame; story 36 to 38) |
| Explore when the beat room wants a means the bags lack: open chests, least-visited doors, until the bags change | `explore` in `advance`, `closedChests` | Flame lens chest in 2999 |
| Charge the gun: hold the sensor in light while a shot waits for energy, charge where the player's sun flag (0x10) shows | `needEnergy`, `p.setSun`, `lib.chargeEnergy` | 2973 street, for 2984's shot |

## Take standards and where they were relaxed

The take standards of `tools/pilot/standards.mjs` hold for every kept segment: room and fight
damage at most 12% of max life, at least 75% of strikes connect, attack-area overlap at most 8%,
no healing items. Two separations were added, and one per-segment policy:

* **Scripted damage is not room damage.** Damage taken while a script holds the player
  (gEngineFlags 0x200) or a message is open is counted as `scriptedDamage`, not against the room
  budget. The case: in San Miguel, Lita's "shock therapy" scene sets Django's life to 1 as part of
  the story (text 2928). No input can avoid it. The story-32 segment recorded 94 scripted damage:
  that scene plus the life already lost before it.
* **Healing items by declared policy.** After that scene the player stands at 1 life, so the
  story-32 segment declares `heal: 4` (policy `{healingItems: 4}`). Between rooms and never in a
  fight, when life is under half, the pilot uses an item from the pause menu. Three solar fruit
  were used (43 to 95, then 1 to 53 to 105). Every later segment declares the same policy; none
  has used an item since.
* Damage accepted within the normal budget: 2 in 2731 (spider contact), 2 in 2789 (Ghoul
  contact), 3 in the Bronze Armor fight (32/32 swings connected), 9 in 2973 (Lifeless Town
  undead, 7% of 130).

## Port and ROM differences met (not fixed; port/core untouched)

* **Solar sensor change during a measurement.** Recipe: the story-40 attempt from the story-33
  head (`GOAL=40 HEAL=4 beat.mjs`, with an immediate `p.setSun`). The sensor went from lux 232 to
  64 at frame 158,503 while Django stood in 2984. First difference: tick 158,484 (frame 158,512),
  field `sun` (gGameState+0x876, the level Solar_UpdateMeasurement stores): port 0x0A00, ROM 0.
  The ROM's sensor converts over many timer interrupts (docs/SOLAR_SENSOR.md); the port reads the
  new threshold at once, so the new level arrives earlier on the port. **Way around:**
  `Pilot.setSunWhenIdle` holds a sensor change until gSolarEnabled is 0 (about 30 frames of each
  room transition), so both engines start their next measurement with the same light.
