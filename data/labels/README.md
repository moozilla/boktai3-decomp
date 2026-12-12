# Labels from a researched pass (2026-10-16)

Codex (`codex exec`, gpt-6-luna) browsing the web in the user's Chrome. Its
sources were the GameFAQs walkthroughs for this game (Devis0r, GX01), the
Boktai wiki, and Darth Nemesis's guide in the translation project
(`boktai3trans/shinbok guide`: dungeon maps, monster list with locations,
item pages). It worked from rendered sprite sheets in exact palettes (the
default from the sprite data, variants the game selects:
`data/sprite_palettes.csv`), the enemy spawner scripts (palette = base + the
`C` option), and per-area room dossiers (strings, debug prints, doors).

| File | Rows | Columns |
|---|---|---|
| `areas.csv` | the original 76 door-graph areas and the prologue (`tools/assets/areas.py`) | area, place, story_order, confidence, evidence, source |
| `area_anchors.csv` | the representative room used to preserve each area number | area, scene |
| `scenes.csv` | rooms, judged one by one | scene, area, place, floor, label, confidence, evidence, source |
| `sprites.csv` | the 377 large sprites (98F5) | hash, label, confidence, frames, evidence, source |
| `palettes.csv` | sprite palette pool entries, per sprite | pool, hash, label, confidence, evidence, source |

High and medium rows are also Studio notes in `data/notes.csv` (kinds `big`,
`pool`, `script`). Low rows are leads, not facts. A first pass of room labels
was discarded because it came from a keyword script; these rows were made
under rules against that.

## Stable area numbers

The original labeling pass grouped rooms by their doors. To recover its
numbers, run the stage walker from `daac7f2a58` on the entry procedures
that start with 861(1), then 864(0) or 864(2), including that walker's
door destinations. The 429 rooms form 76 groups. Their lowest scene IDs
are the first 76 anchors. Every group still belongs to a single component
of today's graph. Scene 6554 preserves the later prologue label at 137.

For groups without a label, the anchors keep the existing area numbers
where they are still available. Assign a new number at the end for a new
component. If a door joins two anchored groups, check whether the door
belongs inside a place before reconciling their numbers and labels.
