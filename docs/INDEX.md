# Documentation index

Tags: #process

Where to look, by topic. Read the topic map, then open only what you need;
sizes in the table tell you what a file costs. Two lookups beat reading:

* `python3 tools/docindex.py 08081A20`: every doc and note that names that
  address or covers it with a range, plus its symbol and whether C exists.
* `python3 tools/docindex.py --tag tether`: files and history entries tagged `#tether`.

## Topic map

**Start here.** [README](../README.md) (build, layout) · [CLAUDE.md](../CLAUDE.md)
and [AGENTS.md](../AGENTS.md) (rules) · [HANDOFF](HANDOFF.md) (current state) ·
[WORKER](WORKER.md) (matching playbook) · [scope](../tools/scope/README.md) (the matching
workbench; [loop](../tools/scope/WORKER.md)) · [subsystem runs](../tools/scope/subsystem/README.md)
(Codex workers per subsystem) · [UNIT_WORKER](UNIT_WORKER.md) (unit consolidation brief).

**Matching craft.** [scope facts](../tools/scope/README.md) ("agbcc facts established with scope") · [AGBCC_TIPS](AGBCC_TIPS.md) (pre-scope patterns) · [AGBCC_RULES](AGBCC_RULES.md) (why agbcc chose it; `tools/why.py`) · [REGALLOC](REGALLOC.md) ·
[FOUNDRY](FOUNDRY.md) (asm-to-match pipeline and funnel numbers) · [BIG_FUNCTIONS](BIG_FUNCTIONS.md) (anchordiff, variants, rtlprobe: 500+ instruction functions) · [PERMUTER](PERMUTER.md) (permuter fork, regsolve, litsweep, chunks) ·
[MODEL_BENCHMARK](MODEL_BENCHMARK.md) (explain.py/idioms.py vs check.py with Haiku/Sonnet) ·
[COMPILER_REFERENCES](COMPILER_REFERENCES.md) · [EDS wiki](external/eds/README.md)
(Yu-Gi-Oh! EDS matching-tricks catalog, vendored, MIT) · [SCALAR_APPROACH](SCALAR_APPROACH.md)
(angle/scalar helpers) · [ASM_OUTPUT_QC](ASM_OUTPUT_QC.md) (ABI and credit audits) ·
[fieldlab](../tools/fieldlab/README.md) (every read and write of a byte across struct views, linked by casts and calls; libclang) ·
[LAYOUTS](LAYOUTS.md) (one offset map per RAM object from every file's structs, casts and the ROM; `tools/layoutmerge.py`) ·
[RAM](RAM.md) (the RAM inventory `symbols/ram.csv`, shared declarations, the data measures; `tools/ramlayout.py`) ·
[CANDIDATES](CANDIDATES.md) · [PERMUTER_HANDOFF](PERMUTER_HANDOFF_2026-10-15.md) ·
[DRAFT_INVENTORY](DRAFT_INVENTORY_2026-10-09.md) · libraries:
[LIBGCC](LIBGCC.md), [LIBM](LIBM.md), [RTC](RTC.md), [EEPROM](EEPROM.md), [RFU](RFU.md),
[tasks/m4a](tasks/m4a.md).

**How the engine works.** [ENGINE](ENGINE.md) (tasks, script VM, scenes; the
big one) · [GAME_LAYOUT](GAME_LAYOUT.md) (ROM to gameplay) · [ROM_MAP](ROM_MAP.md) ·
[FINDINGS](FINDINGS.md) · [BUGS](BUGS.md) (bugs in the original game: NULL reads, undefined
returns, overflows; for glitch hunters) · [SOLAR_SENSOR](SOLAR_SENSOR.md) · runtime evidence:
[SCRIPT_TRACING](SCRIPT_TRACING.md), [RUNTIME_CONTEXT](RUNTIME_CONTEXT.md),
[MENU_CONTEXT](MENU_CONTEXT.md).

**Scripts (GCL).** [gcl/README](../gcl/README.md) (names, views, Konami's
naming) · [gcl/examples/scale_quiz](../gcl/examples/scale_quiz.md) (a puzzle read
end to end) · [gcl/examples/prologue](../gcl/examples/prologue.md) (New Game to the
Sealed Prison) · [gcl/examples/sealed_prison](../gcl/examples/sealed_prison.md) (the
first dungeon, room by room; story progress) · [CUTSCENES](CUTSCENES.md) (the event tables SceneMessages plays,
receivers and commands) · [MGS_GCL_MATCHING](MGS_GCL_MATCHING.md) (the matched VM) ·
[PROCESS_REVIEW](PROCESS_REVIEW.md) · [tasks/script_targets](tasks/script_targets.md)
(native routines scripts call, unmatched first) · [tasks/relatives](tasks/relatives.md)
(unmatched functions a matched relative mostly explains; `tools/relatives.py`) ·
[gclsubset](../tools/gclsubset/README.md) (GCL source compiler, exact round trip) ·
[storymap](../tools/storymap/README.md) (who writes and tests a script field;
routes, checkpoint comparisons).

**Subsystems** (one doc per matched family; the title carries the address
range). Bosses: [bosses/VANARGAND](bosses/vanargand.md) (objects, both state machines,
attack choice, damage and defeat). Scene actors: `SCENE_ACTOR_*`, [ACTOR_ATTACHMENT](ACTOR_ATTACHMENT.md),
[ACTOR_ATTACHMENT_MANAGER](ACTOR_ATTACHMENT_MANAGER.md),
[STACKED_ACTOR](STACKED_ACTOR.md), [ROUTE_SPRITE_ACTOR](ROUTE_SPRITE_ACTOR.md),
[HIT_SWITCH](HIT_SWITCH.md), [BOUNCING_OBJECTS](BOUNCING_OBJECTS.md). Scene
panel: `SCENE_PANEL_*`. Inventory: `SCENE_INVENTORY_*`. Input and HUD:
`SCENE_INPUT_*`, `SCENE_HUD_*`, [LEVEL_ADVANCE_DISPLAY](LEVEL_ADVANCE_DISPLAY.md).
Effects: [SPRITE_EFFECT_*](SPRITE_EFFECT_CONTROLLER.md),
[SPARK_PARTICLE](SPARK_PARTICLE.md), [BURST_EMITTER](BURST_EMITTER.md),
[SCENE_EFFECT_SCHEDULE](SCENE_EFFECT_SCHEDULE.md),
[TERRAIN_EDGE_MARKER](TERRAIN_EDGE_MARKER.md). Motion and animation:
[MOTION_0818](MOTION_0818.md), [ANIMATION_081E](ANIMATION_081E.md),
[BACKGROUND_CONTROLLERS](BACKGROUND_CONTROLLERS.md). Report grouping of all of
these: [REPORT_SUBSYSTEMS](REPORT_SUBSYSTEMS.md). Bosses (`docs/bosses/`, one per boss: objects,
state machine, attacks, damage): [Ratatosk](bosses/ratatosk.md), [Hresvelgr](bosses/hresvelgr.md), [Sabata](bosses/sabata.md), [Nidhoggr](bosses/nidhoggr.md).
Code subsystems (`docs/subsystems/`, one per source directory: objects, creation, state
machines, tunable numbers): [scene](subsystems/scene.md) (room actors, the Bat, collision,
damage formula, terrain and navigation), [npc](subsystems/npc.md) (the scene actor, story
characters and their cutscene commands, Trinity's and Phantom Sabata's motions, Kuro, Otenko),
[player](subsystems/player.md) (Django's actor: states, action modes and the trance gauge,
movement, damage and defeat), [ui](subsystems/ui.md) (how a menu screen is built and driven;
the shop, the title demo's Otenko, passwords).

**Assets and data.** [ASSETS](ASSETS.md) (resource archives, sprites, stages,
enemies, areas and the Studio World page) · [DATA](DATA.md) (decoded data
formats) · `data/` (registry, charmap, items, notes).

**Tools and infrastructure.** [CENTAUR](CENTAUR.md) (mGBA script, Studio link,
stage survey) · [port/agent](../port/agent/README.md) (play and probe the source
port: breakpoints, call and script traces, C snippets in the live game) ·
[PROGRESS_CI](PROGRESS_CI.md) · `tools/studio/` · `tools/` docstrings
(`python3 tools/X.py -h`).

**History and process.** [history/](history/README.md) (dated handoff entries,
tagged) · [READABILITY](READABILITY.md) (`tools/readability.py`: every function clean, minor
or hard for a reader, with reasons; the worklist for the source-quality finish line) · [DEVLOG_2026-10-08](DEVLOG_2026-10-08.md) ·
[RETROSPECTIVE_2026-10-08](RETROSPECTIVE_2026-10-08.md) ·
[MODEL_BENCHMARK](MODEL_BENCHMARK.md) · [KNIDL_PROCESS_REVIEW](KNIDL_PROCESS_REVIEW_2026-10-09.md) ·
[PUSH20](PUSH20_2026-10-08.md) · [RESEARCH_2026-10-12](RESEARCH_2026-10-12.md) ·
[BACKLOG](BACKLOG.md) · `notes/` (per-batch worker notes: accepted sources,
skips with reasons, near-matches).

## Tags

Put `Tags: #a #b` in the first lines of a doc or note, and under the heading of
a history entry. Use these where they fit (add a new one only for a topic that
recurs): `#scripts` `#actors` `#scene` `#inventory` `#panel` `#hud` `#menu`
`#wireless` `#tether` `#particles` `#animation` `#sound` `#hardware`
`#library` `#assets` `#text` `#matching` `#tooling` `#progress` `#process`.
Files without a line get tags guessed from their title (shown in italics).
Addresses are their own tags: write them as 8-digit hex, ranges as `A–B`.

<!-- generated by tools/docindex.py: everything below this line -->

| File | Title | Tags | KB |
|---|---|---|---:|
| [docs/ACTOR_ATTACHMENT.md](../docs/ACTOR_ATTACHMENT.md) | Actor attachment state and offsets | *#actors* | 10 |
| [docs/ACTOR_ATTACHMENT_MANAGER.md](../docs/ACTOR_ATTACHMENT_MANAGER.md) | Attachment manager lifecycle and scene actor pool prefix | *#actors #scene #assets* | 8 |
| [docs/AGBCC_RULES.md](../docs/AGBCC_RULES.md) | agbcc rules: why the compiler wrote it that way | #matching #regalloc #tooling | 4 |
| [docs/AGBCC_TIPS.md](../docs/AGBCC_TIPS.md) | agbcc matching tips (pre-scope playbook) | #matching | 8 |
| [docs/ANIMATION_081E.md](../docs/ANIMATION_081E.md) | Animation controller matching batch | *#scripts #animation #assets #matching* | 5 |
| [docs/ASM_OUTPUT_QC.md](../docs/ASM_OUTPUT_QC.md) | Empty-asm outputs and return-value QC |  | 9 |
| [docs/ASSETS.md](../docs/ASSETS.md) | Resources and asset formats | *#scripts #assets #text #tooling* | 40 |
| [docs/BACKGROUND_CONTROLLERS.md](../docs/BACKGROUND_CONTROLLERS.md) | Background controllers and scheduler report groups | *#assets #progress* | 3 |
| [docs/BACKLOG.md](../docs/BACKLOG.md) | Research and development backlog |  | 18 |
| [docs/BIG_FUNCTIONS.md](../docs/BIG_FUNCTIONS.md) | Matching big functions: measure, hypothesise, read the compiler | #matching #tooling | 14 |
| [docs/BOKTAI12_COMPARISON.md](../docs/BOKTAI12_COMPARISON.md) | Boktai 1 and 2 against Boktai 3: preliminary engine comparison | #research #comparison | 22 |
| [docs/BOUNCING_OBJECTS.md](../docs/BOUNCING_OBJECTS.md) | Twelve-slot bouncing objects (080688D0–08069964) | *#particles* | 4 |
| [docs/BUGS.md](../docs/BUGS.md) | Bugs in the original game | #bugs #glitch #hardware | 230 |
| [docs/BURST_EMITTER.md](../docs/BURST_EMITTER.md) | Five-slot burst emitter (tentative identity) | *#particles* | 2 |
| [docs/CANDIDATES.md](../docs/CANDIDATES.md) | Compact checking and candidate checkpoints | *#tooling* | 3 |
| [docs/CENTAUR.md](../docs/CENTAUR.md) | Centaur: playing with the decomp | *#scene #tooling* | 20 |
| [docs/CLOUD.md](../docs/CLOUD.md) | Cloud workers | #tooling #matching | 6 |
| [docs/COMPILER_REFERENCES.md](../docs/COMPILER_REFERENCES.md) | Community references and checked agbcc patterns | *#assets #matching* | 4 |
| [docs/CUTSCENES.md](../docs/CUTSCENES.md) | Cutscenes: the SceneMessages event tables | #scripts #scene #actors | 15 |
| [docs/DATA.md](../docs/DATA.md) | Decoded data |  | 12 |
| [docs/DATA_TRACKING.md](../docs/DATA_TRACKING.md) | Tracking ROM data like code | #data #progress #process | 26 |
| [docs/DECISIONS.md](../docs/DECISIONS.md) | Provisional decisions (for the owner to review) | *#scripts #process* | 17 |
| [docs/DEVLOG_2026-10-08.md](../docs/DEVLOG_2026-10-08.md) | Boktai 3 devlog for October 8 2026 | *#process* | 21 |
| [docs/DONE.md](../docs/DONE.md) | Definition of done | #process #port #coverage #phase3 #gcl | 16 |
| [docs/DRAFT_INVENTORY_2026-10-09.md](../docs/DRAFT_INVENTORY_2026-10-09.md) | Existing-draft inventory (October 9, 2026) | *#inventory #matching* | 12 |
| [docs/EEPROM.md](../docs/EEPROM.md) | EEPROM SDK source matches | *#hardware #library* | 2 |
| [docs/ENGINE.md](../docs/ENGINE.md) | How the Boktai 3 engine works |  | 48 |
| [docs/ENTRY_AND_MENUS.md](../docs/ENTRY_AND_MENUS.md) | Entry point and contiguous subsystem batch |  | 5 |
| [docs/FINDINGS.md](../docs/FINDINGS.md) | Engine findings |  | 5 |
| [docs/FOUNDRY.md](../docs/FOUNDRY.md) | The foundry: asm to a committed match, measured as a funnel | #matching #tooling | 12 |
| [docs/GAME_LAYOUT.md](../docs/GAME_LAYOUT.md) | Boktai 3 game layout: from ROM to gameplay | *#assets #text #tooling* | 40 |
| [docs/GHOUL_CONTACT_RESPONSE.md](../docs/GHOUL_CONTACT_RESPONSE.md) | Ghoul contact response: 0808B3EC | #matching #ghoul #scene-actor #regalloc #0808B3EC | 3 |
| [docs/HANDOFF.md](../docs/HANDOFF.md) | Handoff: current state and how to continue | #process | 16 |
| [docs/HIT_SWITCH.md](../docs/HIT_SWITCH.md) | Hit-counted switch pool (tentative identity) |  | 5 |
| [docs/KNIDL_PROCESS_REVIEW_2026-10-09.md](../docs/KNIDL_PROCESS_REVIEW_2026-10-09.md) | KNIDL workflow review and implications for Boktai 3 | *#process* | 13 |
| [docs/LAYOUTS.md](../docs/LAYOUTS.md) | RAM object layouts merged across files | #tooling #matching | 12 |
| [docs/LEVEL_ADVANCE_DISPLAY.md](../docs/LEVEL_ADVANCE_DISPLAY.md) | Level advancement display (tentative presentation identity) |  | 4 |
| [docs/LIBGCC.md](../docs/LIBGCC.md) | Floating-point runtime identification | *#library* | 4 |
| [docs/LIBM.md](../docs/LIBM.md) | Math-library source matches | *#library #text* | 5 |
| [docs/MENU_CONTEXT.md](../docs/MENU_CONTEXT.md) | Pause-menu config, sleep, and save context | *#menu* | 3 |
| [docs/MGS_GCL_MATCHING.md](../docs/MGS_GCL_MATCHING.md) | Boktai 3 / MGS GCL matching evidence | *#scripts #matching* | 66 |
| [docs/MODEL_BENCHMARK.md](../docs/MODEL_BENCHMARK.md) | Small-model matching benchmark: explain.py vs check.py | #matching #tooling | 13 |
| [docs/MOTION_0818.md](../docs/MOTION_0818.md) | Motion callback family at 0818D754 | *#tooling* | 7 |
| [docs/MUMMY_DISPLACEMENT_RECOVERY.md](../docs/MUMMY_DISPLACEMENT_RECOVERY.md) | Mummy displacement recovery: 080D2584 | #matching #mummy #scene-actor #regalloc #080D2584 | 3 |
| [docs/MUMMY_MOVEMENT_RESPONSE.md](../docs/MUMMY_MOVEMENT_RESPONSE.md) | Mummy movement response: 080DA97C | #matching #mummy #scene-actor #regalloc #080DA97C | 3 |
| [docs/OBJECT_MODEL.md](../docs/OBJECT_MODEL.md) | The object model: how the game builds its things | #engine #structs #cleanup #actors | 26 |
| [docs/PERMUTER.md](../docs/PERMUTER.md) | Solving register allocation in the compiler, then in C | #matching #tooling | 22 |
| [docs/PERMUTER_HANDOFF_2026-10-15.md](../docs/PERMUTER_HANDOFF_2026-10-15.md) | October 15 matching residue and frozen searches | *#matching* | 5 |
| [docs/PILE_DRIVER_COMMANDS.md](../docs/PILE_DRIVER_COMMANDS.md) | PileDriver message and display helpers |  | 3 |
| [docs/PILE_DRIVER_CONFIGURATION.md](../docs/PILE_DRIVER_CONFIGURATION.md) | Pile Driver script configuration and subject creation | *#scripts #scene* | 3 |
| [docs/PILE_DRIVER_EFFECTS.md](../docs/PILE_DRIVER_EFFECTS.md) | Pile Driver particles and time palettes | *#particles #assets* | 10 |
| [docs/PILE_DRIVER_INTERACTION.md](../docs/PILE_DRIVER_INTERACTION.md) | Pile Driver interaction states | *#scene #panel #assets* | 7 |
| [docs/PILE_DRIVER_LIFECYCLE.md](../docs/PILE_DRIVER_LIFECYCLE.md) | Pile Driver lifecycle |  | 2 |
| [docs/PILE_DRIVER_ORCHESTRATION.md](../docs/PILE_DRIVER_ORCHESTRATION.md) | Pile Driver initialization and script controls | *#scripts #panel #assets* | 3 |
| [docs/PILE_DRIVER_RIG_SETUP.md](../docs/PILE_DRIVER_RIG_SETUP.md) | Pile Driver rig setup | *#assets* | 4 |
| [docs/PILE_DRIVER_SUBJECT.md](../docs/PILE_DRIVER_SUBJECT.md) | PileDriver constructor and subject helpers |  | 4 |
| [docs/PILE_DRIVER_SUBJECT_INITIALIZER.md](../docs/PILE_DRIVER_SUBJECT_INITIALIZER.md) | PileDriver subject initializer |  | 3 |
| [docs/PILE_DRIVER_SUBJECT_STATES.md](../docs/PILE_DRIVER_SUBJECT_STATES.md) | Pile Driver subject animation states | *#animation* | 3 |
| [docs/PILE_DRIVER_SUBJECT_TAIL.md](../docs/PILE_DRIVER_SUBJECT_TAIL.md) | PileDriver subject final state and driver |  | 4 |
| [docs/PROCESS_REVIEW.md](../docs/PROCESS_REVIEW.md) | External research review and next experiments | *#scripts #process* | 13 |
| [docs/PROGRESS_CI.md](../docs/PROGRESS_CI.md) | ROM-free progress reports | *#progress* | 13 |
| [docs/PUSH20_2026-10-08.md](../docs/PUSH20_2026-10-08.md) | Matching push toward 20% code | *#matching* | 11 |
| [docs/RAM.md](../docs/RAM.md) | RAM objects: the inventory and shared declarations | #tooling #matching #progress | 8 |
| [docs/READABILITY.md](../docs/READABILITY.md) | Readability census | #process #phase3 #tooling #review | 11 |
| [docs/REGALLOC.md](../docs/REGALLOC.md) | Register allocation in agbcc, and how to steer it from C | *#matching #tooling* | 21 |
| [docs/REPORT_SUBSYSTEMS.md](../docs/REPORT_SUBSYSTEMS.md) | Subsystem report organization | *#tooling #progress* | 10 |
| [docs/RESEARCH_2026-10-12.md](../docs/RESEARCH_2026-10-12.md) | RESEARCH_2026-10-12.md |  | 28 |
| [docs/RETROSPECTIVE_2026-10-08.md](../docs/RETROSPECTIVE_2026-10-08.md) | Boktai 3 matching run retrospective | *#matching #process* | 26 |
| [docs/RFU.md](../docs/RFU.md) | RFU wireless SDK source matches | *#wireless #library* | 6 |
| [docs/ROADMAP.md](../docs/ROADMAP.md) | Roadmap: the four phases and the side threads | #process | 5 |
| [docs/ROM_MAP.md](../docs/ROM_MAP.md) | ROM map — Boktai 3 (U33J) | *#assets #text* | 6 |
| [docs/ROUTE_SPRITE_ACTOR.md](../docs/ROUTE_SPRITE_ACTOR.md) | Route sprite actor pool (tentative) | *#actors #assets* | 9 |
| [docs/RTC.md](../docs/RTC.md) | Cartridge RTC matching evidence | *#hardware #matching* | 4 |
| [docs/RUNTIME_CONTEXT.md](../docs/RUNTIME_CONTEXT.md) | Runtime function context | *#scripts #tooling* | 4 |
| [docs/SCALAR_APPROACH.md](../docs/SCALAR_APPROACH.md) | Scalar approach and period-256 angle helpers | *#inventory* | 9 |
| [docs/SCENE_ACTOR_ANIMATION.md](../docs/SCENE_ACTOR_ANIMATION.md) | Scene actor profile animation selection | *#actors #scene #animation* | 4 |
| [docs/SCENE_ACTOR_ATTACHMENT_RESPONSES.md](../docs/SCENE_ACTOR_ATTACHMENT_RESPONSES.md) | Actor attachment selection and responses | *#actors #animation* | 15 |
| [docs/SCENE_ACTOR_BEHAVIOR.md](../docs/SCENE_ACTOR_BEHAVIOR.md) | Actor behavior and collision setup (0807462C–08076034) | *#actors #animation* | 18 |
| [docs/SCENE_ACTOR_BEHAVIOR_FRONTIER.md](../docs/SCENE_ACTOR_BEHAVIOR_FRONTIER.md) | Scene actor behavior frontier | *#actors #scene #inventory #animation* | 13 |
| [docs/SCENE_ACTOR_CONTACTS.md](../docs/SCENE_ACTOR_CONTACTS.md) | Scene actor contacts and profiles (tentative) | *#actors #scene #assets* | 5 |
| [docs/SCENE_ACTOR_CONTROL_HELPERS.md](../docs/SCENE_ACTOR_CONTROL_HELPERS.md) | Scene actor control helpers, 08083AEC–08084280 | *#actors #scene* | 5 |
| [docs/SCENE_ACTOR_CONTROL_MOTION.md](../docs/SCENE_ACTOR_CONTROL_MOTION.md) | Actor control motion phase, 08083550–08083AEC | *#actors* | 3 |
| [docs/SCENE_ACTOR_CONTROL_PARTICLES.md](../docs/SCENE_ACTOR_CONTROL_PARTICLES.md) | Scene actor control and particle pools (08067148–08068500) | *#actors #scene #inventory #particles* | 10 |
| [docs/SCENE_ACTOR_CONTROL_PHASE.md](../docs/SCENE_ACTOR_CONTROL_PHASE.md) | Actor control phase and animation transitions | *#actors #animation* | 7 |
| [docs/SCENE_ACTOR_EFFECT_LIFECYCLE.md](../docs/SCENE_ACTOR_EFFECT_LIFECYCLE.md) | Actor terrain targets and effect cleanup | *#actors #assets* | 6 |
| [docs/SCENE_ACTOR_MOTION.md](../docs/SCENE_ACTOR_MOTION.md) | Registered actor motion phase (tentative) | *#actors* | 8 |
| [docs/SCENE_ACTOR_PALETTE_SCRIPT_CONTACTS.md](../docs/SCENE_ACTOR_PALETTE_SCRIPT_CONTACTS.md) | Scene actor palette, script properties, and contact lists | *#scripts #actors #scene #assets* | 10 |
| [docs/SCENE_ACTOR_PLACEMENT.md](../docs/SCENE_ACTOR_PLACEMENT.md) | Scene actor placement and event feedback | *#actors #scene #sound #assets* | 4 |
| [docs/SCENE_ACTOR_REACTION_STATES.md](../docs/SCENE_ACTOR_REACTION_STATES.md) | Scene actor reaction callbacks | *#actors #scene #animation* | 8 |
| [docs/SCENE_ACTOR_REACTION_TRANSITIONS.md](../docs/SCENE_ACTOR_REACTION_TRANSITIONS.md) | Actor reaction transitions, 08081290–08082648 | *#actors* | 13 |
| [docs/SCENE_ACTOR_REGISTRY.md](../docs/SCENE_ACTOR_REGISTRY.md) | Scene actor registry (tentative) | *#actors #scene #assets* | 7 |
| [docs/SCENE_ACTOR_REGISTRY_LIFECYCLE.md](../docs/SCENE_ACTOR_REGISTRY_LIFECYCLE.md) | Registry list, message dispatch and update cadence (tentative) | *#actors* | 4 |
| [docs/SCENE_ACTOR_REGISTRY_QUERIES.md](../docs/SCENE_ACTOR_REGISTRY_QUERIES.md) | Actor-registry queries (08070070–08070FA8) | *#actors* | 12 |
| [docs/SCENE_ACTOR_STATUS.md](../docs/SCENE_ACTOR_STATUS.md) | SceneActor_UpdateStatus — exact status update reconstruction | #matching #scene-actor #compiler #regalloc #08078EE8 | 4 |
| [docs/SCENE_ACTOR_TARGET_CONTROL.md](../docs/SCENE_ACTOR_TARGET_CONTROL.md) | Scene actor target and contact control | *#actors #scene #animation* | 2 |
| [docs/SCENE_ACTOR_TERRAIN.md](../docs/SCENE_ACTOR_TERRAIN.md) | Scene actor terrain transitions | *#scripts #actors #scene* | 2 |
| [docs/SCENE_ACTOR_UPDATE.md](../docs/SCENE_ACTOR_UPDATE.md) | Actor timer and pending-flag update helpers | *#actors #animation* | 3 |
| [docs/SCENE_ACTOR_VISIBILITY.md](../docs/SCENE_ACTOR_VISIBILITY.md) | Scene actor visibility and stored motion (tentative) | *#actors #scene* | 6 |
| [docs/SCENE_EFFECT_SCHEDULE.md](../docs/SCENE_EFFECT_SCHEDULE.md) | Scene effect schedule (tentative) | *#scene* | 2 |
| [docs/SCENE_GRID.md](../docs/SCENE_GRID.md) | Scene-grid position helpers (0806E34C onward) | *#scene #assets* | 4 |
| [docs/SCENE_HUD_DISPLAY.md](../docs/SCENE_HUD_DISPLAY.md) | HUD clock, numeric labels and keyframe digits | *#hud #assets* | 3 |
| [docs/SCENE_HUD_MAP.md](../docs/SCENE_HUD_MAP.md) | Scene HUD tilemap helpers | *#scene #hud* | 2 |
| [docs/SCENE_INPUT.md](../docs/SCENE_INPUT.md) | Scene input widgets | *#scene* | 3 |
| [docs/SCENE_INPUT_GRID.md](../docs/SCENE_INPUT_GRID.md) | Scene input grid and pair transition | *#scene* | 4 |
| [docs/SCENE_INPUT_NAVIGATION.md](../docs/SCENE_INPUT_NAVIGATION.md) | Scene input navigation | *#scene* | 2 |
| [docs/SCENE_INPUT_PANEL.md](../docs/SCENE_INPUT_PANEL.md) | Scene input panel display and comparison | *#scene #inventory #panel* | 5 |
| [docs/SCENE_RANGE_WATCH.md](../docs/SCENE_RANGE_WATCH.md) | Scene range watcher (tentative) | *#scripts #scene* | 2 |
| [docs/SCENE_STATE_QUERIES.md](../docs/SCENE_STATE_QUERIES.md) | Scene state, spatial queries and pair records (tentative) | *#actors #scene* | 4 |
| [docs/SCRIPT_TRACING.md](../docs/SCRIPT_TRACING.md) | Script calls in a running game | *#scripts #actors #tooling* | 7 |
| [docs/SEARCH_HOWTO-opus.md](../docs/SEARCH_HOWTO-opus.md) | seek: matching as a search, with you as the policy (worker guide) | *#matching #tooling* | 8 |
| [docs/SEARCH_SPEC.md](../docs/SEARCH_SPEC.md) | A matching search engine: spec and brief (2026-10-28) | #tooling #matching #compiler #process | 24 |
| [docs/SHARED_MONSTER_REACTIONS.md](../docs/SHARED_MONSTER_REACTIONS.md) | Shared monster pursuit and contact operations | #matching #scene-actor #golem #skeleton #ghoul #mummy #regalloc #080C9C04 #080C12FC #0808B3EC #080DA97C #080D2584 #08078EE8 | 9 |
| [docs/SHIFTABILITY.md](../docs/SHIFTABILITY.md) | Shiftable data: how it was proven | #tooling #assets | 1 |
| [docs/SHOP_ACTIONS.md](../docs/SHOP_ACTIONS.md) | Shop action display and transition control |  | 2 |
| [docs/SHOP_CONTROL.md](../docs/SHOP_CONTROL.md) | Inventory action controller | *#inventory* | 7 |
| [docs/SHOP_LIFECYCLE.md](../docs/SHOP_LIFECYCLE.md) | Inventory lifecycle and neighboring controllers | *#scene #inventory* | 9 |
| [docs/SHOP_PANEL.md](../docs/SHOP_PANEL.md) | Shop panel: values, descriptions and grids | *#inventory #panel* | 6 |
| [docs/SHOP_STATES.md](../docs/SHOP_STATES.md) | Inventory transitions and confirmation states | *#inventory* | 4 |
| [docs/SHOP_TAIL.md](../docs/SHOP_TAIL.md) | Inventory controller tail, catalogs and completion | *#inventory #sound #tooling* | 8 |
| [docs/SOLAR_SENSOR.md](../docs/SOLAR_SENSOR.md) | Cartridge solar sensor: code and runtime evidence | *#hardware* | 5 |
| [docs/SOURCE_LAYOUT.md](../docs/SOURCE_LAYOUT.md) | Source layout | #tooling #process | 17 |
| [docs/SOURCE_LAYOUT_DECISIONS.md](../docs/SOURCE_LAYOUT_DECISIONS.md) | Source layout pass 3: decisions | #tooling #process | 15 |
| [docs/SPARK_PARTICLE.md](../docs/SPARK_PARTICLE.md) | Moving tile particles (tentative identity) | *#particles #assets* | 3 |
| [docs/SPRITE_EFFECT_CONTROLLER.md](../docs/SPRITE_EFFECT_CONTROLLER.md) | Sprite effect controllers (tentative) | *#assets* | 2 |
| [docs/SPRITE_EFFECT_STEERING_ACTORS.md](../docs/SPRITE_EFFECT_STEERING_ACTORS.md) | Sprite/effect controllers and steering actors (0806B2C4–0806CA3C) | *#actors #assets* | 13 |
| [docs/STACKED_ACTOR.md](../docs/STACKED_ACTOR.md) | Stacked display actor (tentative identity) | *#actors #particles #assets* | 5 |
| [docs/TERRAIN_EDGE_MARKER.md](../docs/TERRAIN_EDGE_MARKER.md) | Terrain edge marker manager (tentative identity) | *#scripts* | 4 |
| [docs/UNIT_WORKER.md](../docs/UNIT_WORKER.md) | Subsystem unit worker | *#text* | 5 |
| [docs/WORKER.md](../docs/WORKER.md) | Worker playbook: matching with scope | #matching #process | 26 |
| [docs/tasks/m4a.md](../docs/tasks/m4a.md) | Task: lift the MP2K (m4a) sound library from pokeemerald | *#sound #library* | 3 |
| [docs/tasks/relatives.md](../docs/tasks/relatives.md) | Unmatched functions with matched relatives | *#tooling* | 35 |
| [docs/tasks/script_targets.md](../docs/tasks/script_targets.md) | Decomp targets: the code the scripts call | *#scripts #assets #tooling* | 2 |
| [docs/bosses/count.md](../docs/bosses/count.md) | The Count (Lifeless Town vampire boss) | #bosses #count #actors | 13 |
| [docs/bosses/hresvelgr.md](../docs/bosses/hresvelgr.md) | Hresvelgr | #bosses #hresvelgr | 15 |
| [docs/bosses/nidhoggr.md](../docs/bosses/nidhoggr.md) | Nidhoggr (the dragon and the duel) | #bosses #nidhoggr #actors | 9 |
| [docs/bosses/ratatosk.md](../docs/bosses/ratatosk.md) | Ratatosk | #bosses #ratatosk | 12 |
| [docs/bosses/sabata.md](../docs/bosses/sabata.md) | Sabata (the Dark Boy duel) | #bosses #sabata #actors | 9 |
| [docs/bosses/vanargand.md](../docs/bosses/vanargand.md) | Vanargand (`src/bosses/vanargand/`) | #bosses #vanargand #actors #scene-actors | 18 |
| [docs/subsystems/monsters.md](../docs/subsystems/monsters.md) | Monsters: how the game builds and runs its enemies | #monsters #actors #structs #readability | 127 |
| [docs/subsystems/npc.md](../docs/subsystems/npc.md) | NPCs: the scene actor, story characters, Kuro and Otenko | #npc #actors #scene #scripts #animation #subsystems | 16 |
| [docs/subsystems/player.md](../docs/subsystems/player.md) | The player: Django's actor, movement, attacks, damage and the trance gauge | #player #actors #structs #trance #subsystems | 16 |
| [docs/subsystems/scene.md](../docs/subsystems/scene.md) | The scene: room actors, collision, terrain and the managers every room runs | #scene #scene-actors #collision #terrain #subsystems | 26 |
| [docs/subsystems/ui.md](../docs/subsystems/ui.md) | UI: how a menu screen is built and driven | #ui #menus #shop #title #structs #subsystems #modding | 10 |
| [docs/history/2026-10-12.md](../docs/history/2026-10-12.md) | Handoff history: 2026-10-12 | #actors #animation #assets #hardware #inventory #library #menu #panel #particles #scene #scripts #sound #text #tooling #wireless | 49 |
| [docs/history/2026-10-13.md](../docs/history/2026-10-13.md) | Handoff history: 2026-10-13 | #actors #assets #inventory #menu #particles #scene #scripts #text #tooling #wireless | 13 |
| [docs/history/2026-10-14.md](../docs/history/2026-10-14.md) | Handoff history: 2026-10-14 | #actors #animation #assets #hud #inventory #library #menu #panel #particles #scene #scripts #sound #tether #text #tooling #wireless | 83 |
| [docs/history/2026-10-15.md](../docs/history/2026-10-15.md) | Handoff history: 2026-10-15 | #actors #animation #assets #inventory #particles #scene #scripts #sound #text #tooling | 41 |
| [docs/history/2026-10-16.md](../docs/history/2026-10-16.md) | Handoff history: 2026-10-16 | #actors #scripts #text #tooling | 5 |
| [docs/history/2026-10-17.md](../docs/history/2026-10-17.md) | Handoff history: 2026-10-17 | #actors #scripts | 0 |
| [docs/history/2026-10-18.md](../docs/history/2026-10-18.md) | 2026-10-18 | #actor-stats #assets #collision #foundry #history #input #inventory #matching #player #route #scene-actor #scene-hud #scripts #state-actor #stats | 5 |
| [docs/history/2026-10-19.md](../docs/history/2026-10-19.md) | 2026-10-19.md | #history #scripts #tooling | 1 |
| [docs/history/2026-10-23-cx-sol08.md](../docs/history/2026-10-23-cx-sol08.md) | 2026-10-23 — cx-sol08 actor campaign batch | #actors #compiler-debugger #matching #mimic #particles #register-pinning #weather | 2 |
| [docs/history/2026-10-23.md](../docs/history/2026-10-23.md) | Campaign sol05 session 2 wrap-up | #actors #animation #axe #bosses #camera #campaign #charge #compiler #effect-pool #effects #hresvelgr #inventory #ivy #linked-effect #map-menu #matching #monster-book #monsters #mummy #nidhoggr #nonmatching #palette #particles #player #ratatosk #reactions #register-pinning #registry-f3e4 #scene-actor #scene-actors #scene-npc #screamer #script-combat-actor #singleton-slot7 #slime #spider #sprite-effects #tentacle #terrain #vanargand #wireless | 19 |
| [docs/history/2026-10-27.md](../docs/history/2026-10-27.md) | Work history: 2026-10-27 | #matching #ram #tooling | 1 |
| [docs/history/2026-10-29.md](../docs/history/2026-10-29.md) | 2026-10-29: matching search and the largest-function experiment | #compiler #ghoul #golem #matching #monsters #mummy #process #scene-actor #skeleton #tooling #vanargand | 7 |
| [docs/history/2026-10-30.md](../docs/history/2026-10-30.md) | 2026-10-30: monster initializers and shared engine records | #bosses #compiler #cue #data #effects #hresvelgr #matching #monsters #player #presentation #ram #ratatosk #scene-actors #scope-gap #structs #studio #tooling #vanargand | 9 |
| [docs/history/2026-10-31.md](../docs/history/2026-10-31.md) | 2026-10-31: finish-subsystem sessions | #bosses #cleanup #compiler #data #effects #hresvelgr #matching #player #presentation #process #ratatosk #register-pinning #scene-actors #structs #studio #tooling #vanargand | 7 |
| [docs/history/2026-10-early-state.md](../docs/history/2026-10-early-state.md) | Handoff history: state as of October 9-12 | #actors #assets #hardware #inventory #library #menu #process #scripts #sound #tooling #wireless | 22 |
| [docs/history/2026-11-13.md](../docs/history/2026-11-13.md) | 2026-11-13 | #actors #animation #cleanup #compiler #hud #integration #matching #menu #particles #phase3 #port #process #scene #structs #studio #text #tooling #wireless | 10 |
| [docs/history/2026-11-15.md](../docs/history/2026-11-15.md) | 2026-11-15 |  | 11 |
| [docs/history/2026-11-16.md](../docs/history/2026-11-16.md) | 2026-11-16 | #cleanup #compiler #concessions #depin #matching #object-model #round13 #round14 #tooling | 18 |
| [docs/history/2026-11-17.md](../docs/history/2026-11-17.md) | 2026-11-17 | #compiler #depin #matching #phase3 #round13 #round15 #structs | 3 |
| [docs/history/2026-11-20.md](../docs/history/2026-11-20.md) | 2026-11-20 | #actors #compiler #matching #monsters #phase3 #scene #scene-actors #tooling #wireless | 2 |
| [docs/history/2026-11-25.md](../docs/history/2026-11-25.md) | Work log, 2026-11-25 | #actors #assets #compiler #hardware #matching #menu #phase3 #process #scene #tooling | 5 |
| [docs/history/2026-11-26.md](../docs/history/2026-11-26.md) | Work log, 2026-11-26 | #actors #autopilot #bosses #camera #compiler #effects #engine #link #matching #menu #minigames #monster #monsters #phase3 #player #port #scene #script #scripts #system #terrain #tooling #tools #types #ui #verification | 25 |
| [docs/history/2026-11-27.md](../docs/history/2026-11-27.md) | Work log, 2026-11-27 | #compiler #phase3 #tooling | 1 |
| [docs/history/2026-12-01.md](../docs/history/2026-12-01.md) | Work log, 2026-12-01 | #actors #coffin #coverage #hresvelgr #port #scripts #tooling #white-forest | 2 |
| [docs/history/2026-12-02.md](../docs/history/2026-12-02.md) | December 2 | #actors #animation #armor #axe #bestiary #bosses #count #coverage #credits #dark-castle #darkgenerator #dialogue #effects #finance #forging #ghoul #hardware #hresvelgr #inventory #kuro #link #matching #menu #menus #minigames #monsters #naturalize #nidhoggr #npc #octopus #otenko #palette #paradise #particles #phase3 #piletrap #pirate-island #play #player #player-cues #port #process #ratatosk #rtc #sabata #save #scene #scripts #skeleton #storage #tether #tooling #tutorial #vanargand #verification #white-forest #wireless | 72 |
| [docs/history/2026-12-10.md](../docs/history/2026-12-10.md) | December 10 | #actors #bugs #coverage #deadcode #hardware #link #matching #port #scripts #tooling #types #verification #wireless | 18 |
| [docs/history/2026-12-12.md](../docs/history/2026-12-12.md) | December 12 | #compiler #gcl #matching #port #review #scope #studio #translation | 3 |
| [docs/history/HANDOFF_2026-10-23.md](../docs/history/HANDOFF_2026-10-23.md) | Handoff: current state and how to continue | #process | 14 |
| [docs/history/MANAGER_HANDOFF_2026-10-19.md](../docs/history/MANAGER_HANDOFF_2026-10-19.md) | Manager handoff (2026-10-19) | #process #tooling | 6 |
| [docs/history/README.md](../docs/history/README.md) | Handoff history |  | 17 |
| [docs/history/WORKER_2026-10-24.md](../docs/history/WORKER_2026-10-24.md) | Worker brief: family-oriented matching |  | 27 |
| [docs/history/WORKER_ROUND_2026-10-12.md](../docs/history/WORKER_ROUND_2026-10-12.md) | Standard round brief (only when workers are authorized) |  | 3 |
| [gcl/README.md](../gcl/README.md) | GCL: the game's scripts | *#scripts #scene #assets #tooling* | 19 |
| [gcl/examples/containers.md](../gcl/examples/containers.md) | Bring a prison reward closer | *#scene* | 4 |
| [gcl/examples/missions.md](../gcl/examples/missions.md) | Edit mission ranks, rewards and statue locations |  | 3 |
| [gcl/examples/patrol.md](../gcl/examples/patrol.md) | Change a White Forest patrol | *#scene* | 4 |
| [gcl/examples/prologue.md](../gcl/examples/prologue.md) | Worked example: the prologue, from New Game to the Sealed Prison | *#scripts #assets #tooling* | 9 |
| [gcl/examples/scale_quiz.md](../gcl/examples/scale_quiz.md) | Worked example: the Blackbeard Brothers' scale quiz | *#scripts #assets #tooling* | 11 |
| [gcl/examples/sealed_prison.md](../gcl/examples/sealed_prison.md) | Worked example: the Sealed Prison, the first dungeon | *#scripts #assets #tooling* | 6 |
| [gcl/examples/vanargand.md](../gcl/examples/vanargand.md) | Change the arrival point in Vanargand's arena | *#scripts #scene* | 3 |
| [gcl/examples/wanted.md](../gcl/examples/wanted.md) | Make a White Forest hunt pay out a fixed accessory |  | 4 |
| [notes/actor-contact-target-draft.md](../notes/actor-contact-target-draft.md) | Contact target and damage update | #scene-actors #matching | 1 |
| [notes/actor-controller-init-round9.md](../notes/actor-controller-init-round9.md) | TutorialOtenko_InitializeController | *#assets* | 0 |
| [notes/actor-damage-particle-bursts.md](../notes/actor-damage-particle-bursts.md) | Hit reaction particle bursts | #scene-actors #matching | 1 |
| [notes/actor-glyph-trail_2026-11-01.md](../notes/actor-glyph-trail_2026-11-01.md) | Actor glyph trail | *#actors* | 0 |
| [notes/actor-interaction-child-recovery.md](../notes/actor-interaction-child-recovery.md) | TutorialOtenko_ConfigureInteractionChildFromScript | *#scripts #assets* | 1 |
| [notes/actor-marker-launch-fragments_2026-11-01.md](../notes/actor-marker-launch-fragments_2026-11-01.md) | ActorMarker_LaunchFragments (08181514) | #matching #actor-marker #compiler | 1 |
| [notes/actor-move-toward-target-round9.md](../notes/actor-move-toward-target-round9.md) | TutorialOtenko_MoveTowardTarget | *#animation #assets* | 0 |
| [notes/actor-region-children-round9.md](../notes/actor-region-children-round9.md) | TutorialOtenko_UpdateRegionChildren | *#assets* | 0 |
| [notes/actor_animation_controller.md](../notes/actor_animation_controller.md) | Actor animation controller (081E34D0-081EAB64) | *#actors #animation #assets #tooling* | 8 |
| [notes/actor_graphics_and_basic_states.md](../notes/actor_graphics_and_basic_states.md) | Actor graphics and basic states (08021EA8-08024F2C) | #actors #animation | 8 |
| [notes/after_count_2026-12-12.md](../notes/after_count_2026-12-12.md) | The conversations after the Count retreats | *#scripts #text* | 6 |
| [notes/animation-contact-burst_2026-10-14.md](../notes/animation-contact-burst_2026-10-14.md) | Temporary animations and contact-burst effect, October 14 | *#particles #animation* | 7 |
| [notes/area-effect-link_2026-10-14.md](../notes/area-effect-link_2026-10-14.md) | Link variant of area effects (Sol, 2026-10-14) |  | 2 |
| [notes/area-effect_2026-10-14.md](../notes/area-effect_2026-10-14.md) | Rectangular area effect manager (Sol, 2026-10-14) | *#tooling* | 4 |
| [notes/arm-08000430.md](../notes/arm-08000430.md) | sub_08000430: unpinned exact match, and how it works | #matching #compiler #register-pinning #arm | 7 |
| [notes/astra_2026-12-11.md](../notes/astra_2026-12-11.md) | Cleaning up the scene, actor and engine code | #matching #concessions #review #verification #phase3 | 18 |
| [notes/audit-fixes_2026-12-07.md](../notes/audit-fixes_2026-12-07.md) | Fixes for the 2026-12-07 audit |  | 11 |
| [notes/audit-reach-2_2026-12-07.md](../notes/audit-reach-2_2026-12-07.md) | Second audit of reach.py / dead_code.py (2026-12-07) | #port #coverage #dead-code #tooling #audit | 6 |
| [notes/audit-reach_2026-12-07.md](../notes/audit-reach_2026-12-07.md) | Audit of the reachability proof, and the fixes (2026-12-07) | #port #coverage #dead-code #tooling #audit | 14 |
| [notes/audit-solar_2026-12-07.md](../notes/audit-solar_2026-12-07.md) | Audit of the solar-schedule work (PR 1155), 2026-12-07 | #port #coverage #audit #tooling | 12 |
| [notes/audit5-fixes_2026-12-07.md](../notes/audit5-fixes_2026-12-07.md) | Audit 5 fixes (2026-12-07, lane `claude/wk-fix5a`) |  | 8 |
| [notes/audit5-reach_2026-12-07.md](../notes/audit5-reach_2026-12-07.md) | Audit 5, section 3: the reach.py link split and the EEPROM class (wk-fix5b, 2026-12-07) | *#hardware #tooling* | 6 |
| [notes/audit5_2026-12-07.md](../notes/audit5_2026-12-07.md) | Audit 5: PRs 1159, 1158, 1156 (2026-12-07) |  | 9 |
| [notes/audit6-fixes_2026-12-07.md](../notes/audit6-fixes_2026-12-07.md) | Audit 6 fixes (2026-12-07, wk-fix7) | *#scene #tooling* | 1 |
| [notes/audit6_2026-12-07.md](../notes/audit6_2026-12-07.md) | Audit 6: PRs 1167, 1169 and three pass verdicts (2026-12-07) |  | 6 |
| [notes/audit_2026-12-07.md](../notes/audit_2026-12-07.md) | Independent audit of the 2026-12-06/07 night run | *#scripts #tooling* | 5 |
| [notes/autopilot-continuous_2026-11-26.md](../notes/autopilot-continuous_2026-11-26.md) | Continuous Autopilot replay through Lifeless Town | #port #autopilot #verification #scene | 36 |
| [notes/autopilot-port-conformance_2026-11-26.md](../notes/autopilot-port-conformance_2026-11-26.md) | Autopilot checkpoint conformance, 2026-11-26 | #port #autopilot #verification | 6 |
| [notes/autopilot-port-stress_2026-11-25.md](../notes/autopilot-port-stress_2026-11-25.md) | Autopilot port stress run, 2026-11-25 | #hardware #tooling #menu #scene | 2 |
| [notes/axe-trail-playback.md](../notes/axe-trail-playback.md) | Axe trail playback | #monsters #matching | 0 |
| [notes/background-palette-fade_2026-11-01.md](../notes/background-palette-fade_2026-11-01.md) | Background palette fade | *#assets* | 0 |
| [notes/bank-fan-out_2026-12-02.md](../notes/bank-fan-out_2026-12-02.md) | Bank fan-out | #port #coverage #tooling #scripts | 29 |
| [notes/bee-cleanup_2026-11-13.md](../notes/bee-cleanup_2026-11-13.md) | Bee cleanup draft | #monsters #cleanup #bee #volatile | 2 |
| [notes/bg-layer-arguments_2026-12-12.md](../notes/bg-layer-arguments_2026-12-12.md) | Recovering single-layer display operations | #compiler #matching #phase3 #tooling | 4 |
| [notes/bk.md](../notes/bk.md) | bk notes (backlog retry, 45 matches) |  | 5 |
| [notes/boss-base-ratatosk-hresvelgr_2026-12-13.md](../notes/boss-base-ratatosk-hresvelgr_2026-12-13.md) | Ratatosk and Hresvelgr adopt the boss base, 2026-12-13 | #bosses #ratatosk #hresvelgr #structs #readability | 10 |
| [notes/boss-count-sabata-nidhoggr_2026-12-13.md](../notes/boss-count-sabata-nidhoggr_2026-12-13.md) | Boss lane: Count, Sabata, Nidhoggr (2026-12-13) | #readability #bosses #count #sabata #nidhoggr | 9 |
| [notes/boss-ratatosk-hresvelgr_2026-12-13.md](../notes/boss-ratatosk-hresvelgr_2026-12-13.md) | boss-ratatosk-hresvelgr lane, 2026-12-13 | #bosses #ratatosk #hresvelgr | 5 |
| [notes/boss-sabata-nidhoggr_2026-12-13.md](../notes/boss-sabata-nidhoggr_2026-12-13.md) | Boss lane: Sabata and Nidhoggr, second pass (2026-12-13) | #readability #bosses #sabata #nidhoggr | 5 |
| [notes/boss-vanargand_2026-12-13.md](../notes/boss-vanargand_2026-12-13.md) | boss-vanargand: structures, names and the fight doc for `src/bosses/vanargand/` | #bosses #vanargand #structs #naming #cleanup | 6 |
| [notes/bouncing-object-active-round9.md](../notes/bouncing-object-active-round9.md) | BouncingBomb_TickActive | #matching #round9b #bouncing-object | 1 |
| [notes/breakable-prop_2026-10-14.md](../notes/breakable-prop_2026-10-14.md) | Breakable prop, 080515C0–08051A3C | *#particles* | 2 |
| [notes/bugs10_2026-12-10.md](../notes/bugs10_2026-12-10.md) | bugs10: independent check of L38; queue rows 414-495; first src/player/ units | #bugs #review | 8 |
| [notes/bugs11_2026-12-10.md](../notes/bugs11_2026-12-10.md) | bugs11: independent check of L39 and L11's third copy; review from queue row 496 | #bugs #review | 9 |
| [notes/bugs12_2026-12-10.md](../notes/bugs12_2026-12-10.md) | bugs12: independent check of N22 and D44-D47; bugs11's two leads; review from queue row 560 | #bugs #review | 8 |
| [notes/bugs13_2026-12-10.md](../notes/bugs13_2026-12-10.md) | bugs13: independent check and measurement of L40; review from queue row 613, then src/player/ | #bugs #review | 8 |
| [notes/bugs14_2026-12-10.md](../notes/bugs14_2026-12-10.md) | bugs14: independent check of I7 and L41; review from queue row 653, then src/player/ | #bugs #review | 5 |
| [notes/bugs15_2026-12-13.md](../notes/bugs15_2026-12-13.md) | bugs15: objects/scene/npc queue rows 701-1398 and all of src/player/ | #bugs #review | 9 |
| [notes/bugs16_2026-12-13.md](../notes/bugs16_2026-12-13.md) | bugs16: independent check of bugs15's 17 catalog entries (N23, N24, D48, L44-L57) | #bugs #review | 8 |
| [notes/bugs2_2026-12-10.md](../notes/bugs2_2026-12-10.md) | bugs2: original-game bug review, continued (monsters, bosses, then objects/scene/npc) | #bugs #review #actors | 5 |
| [notes/bugs3_2026-12-10.md](../notes/bugs3_2026-12-10.md) | bugs3: independent check of bugs2's entries, gcx numbering fix, objects queue continued | #bugs #review #gcl #tools | 9 |
| [notes/bugs4_2026-12-10.md](../notes/bugs4_2026-12-10.md) | bugs4: independent check of N21 and the B76C U4 row, objects queue continued | #bugs #review #gcl | 8 |
| [notes/bugs5_2026-12-10.md](../notes/bugs5_2026-12-10.md) | bugs5: independent check of L31, the D4E3 U4 row and the D22 addendum; queue rows 70-72 | #bugs #review #gcl | 8 |
| [notes/bugs6_2026-12-10.md](../notes/bugs6_2026-12-10.md) | bugs6: independent check of L32, L33, L34, the 43D6 U4 row and the D10 addendum; queue from row 72 line 902 | #bugs #review #gcl | 8 |
| [notes/bugs7_2026-12-10.md](../notes/bugs7_2026-12-10.md) | bugs7: code review from tether_actor.c line 1730 through the AreaEffect units to queue row 215 | #bugs #review | 6 |
| [notes/bugs8_2026-12-10.md](../notes/bugs8_2026-12-10.md) | bugs8: independent check of L35 and L36; queue rows 216-339 | #bugs #review | 8 |
| [notes/bugs9_2026-12-10.md](../notes/bugs9_2026-12-10.md) | bugs9: independent check of L37 and the 1E98 U4 row; L36 re-check; queue from row 340 | #bugs #review | 8 |
| [notes/cell-gates_2026-10-14.md](../notes/cell-gates_2026-10-14.md) | Cell-based traversal gates and the preceding script entry | *#scripts* | 4 |
| [notes/centipede-retraction_2026-12-12.md](../notes/centipede-retraction_2026-12-12.md) | What survives the retraction calculation | #monsters #centipede #matching #compiler #scope | 3 |
| [notes/cgb.md](../notes/cgb.md) | CgbSound (0x08230AC8) | *#sound* | 3 |
| [notes/claude-warning-run_2026-11-22.md](../notes/claude-warning-run_2026-11-22.md) | Claude warning run, 2026-11-22 to 23 | #process #phase3 | 6 |
| [notes/cloud-08084F44.md](../notes/cloud-08084F44.md) | Cloud task 08084F44 (Bat, unassigned functions) | #matching #cloud | 1 |
| [notes/cloud-080B7C10.md](../notes/cloud-080B7C10.md) | Cloud task 080B7C10 (Skeleton states) |  | 1 |
| [notes/cloud-080BFCC4.md](../notes/cloud-080BFCC4.md) | Cloud task 080BFCC4 | *#actors* | 1 |
| [notes/cloud-080C8774.md](../notes/cloud-080C8774.md) | Cloud task 080C8774 (Golem states) |  | 2 |
| [notes/cloud-080D2194.md](../notes/cloud-080D2194.md) | Cloud task 080D2194 |  | 1 |
| [notes/cloud-080D5778.md](../notes/cloud-080D5778.md) | Cloud task 080D5778 |  | 1 |
| [notes/cloud-080E0750.md](../notes/cloud-080E0750.md) | Cloud task 080E0750 (Dog states, scene-actor defeat) | *#actors #scene* | 2 |
| [notes/cloud-08122DF4.md](../notes/cloud-08122DF4.md) | Cloud task 08122DF4 | *#scene #particles #animation #assets* | 15 |
| [notes/cloud-08132904.md](../notes/cloud-08132904.md) | Cloud task 08132904 |  | 1 |
| [notes/cloud-08132D2C.md](../notes/cloud-08132D2C.md) | Cloud task 08132D2C |  | 1 |
| [notes/cloud-0819E7F0_2026-10-19.md](../notes/cloud-0819E7F0_2026-10-19.md) | Cloud task 0819E7F0: Hresvelgr burst phases (2026-10-19) | #matching #hresvelgr | 2 |
| [notes/cloud-081AA438.md](../notes/cloud-081AA438.md) | Cloud task 081AA438 (Vanargand phase scripts) | *#scripts* | 3 |
| [notes/cloud-08228DB8.md](../notes/cloud-08228DB8.md) | Cloud task 08228DB8: SunClock_GetPhase (and Camera_SetPosition) |  | 3 |
| [notes/cloud-08231A0C.md](../notes/cloud-08231A0C.md) | Cloud task 08231A0C | *#animation #assets* | 1 |
| [notes/codex-armor-fast-locomotion_2026-12-02.md](../notes/codex-armor-fast-locomotion_2026-12-02.md) | Cloud Armor fast locomotion | #port #coverage #armor #verification | 1 |
| [notes/codex-axe-dark-castle_2026-12-02.md](../notes/codex-axe-dark-castle_2026-12-02.md) | The native Axe encounter in Dark Castle | #port #coverage #axe #dark-castle #verification #080F7580 #080F75C0 #080F79A8 | 2 |
| [notes/codex-bestiary-motion_2026-12-02.md](../notes/codex-bestiary-motion_2026-12-02.md) | Monster Book chain and wobble displays | #port #coverage #bestiary #palette #verification | 1 |
| [notes/codex-bosses_2026-11-26.md](../notes/codex-bosses_2026-11-26.md) | Boss actor layouts and state transitions | #bosses #types #matching #phase3 | 3 |
| [notes/codex-centipede-armor-cleanup_2026-11-26.md](../notes/codex-centipede-armor-cleanup_2026-11-26.md) | Centipede and Armor actor cleanup | #monsters #types #phase3 #matching | 3 |
| [notes/codex-count-bat-curtains_2026-12-02.md](../notes/codex-count-bat-curtains_2026-12-02.md) | The Count's four bat curtains | #port #coverage #count #palette #verification #08012D78 #0801310C | 1 |
| [notes/codex-dark-generator-payoff_2026-12-02.md](../notes/codex-dark-generator-payoff_2026-12-02.md) | Dark Loans collection and Dark Generator RTC replay | #port #coverage #darkgenerator #rtc #verification | 3 |
| [notes/codex-earth-armor-approach_2026-12-02.md](../notes/codex-earth-armor-approach_2026-12-02.md) | Earth Armor approach conformance in scene 3466 | #port #coverage #armor #verification | 2 |
| [notes/codex-forging-timing-tutorial_2026-12-02.md](../notes/codex-forging-timing-tutorial_2026-12-02.md) | Solar Smith forging timing tutorial | #port #coverage #forging #tutorial #verification | 1 |
| [notes/codex-high.md](../notes/codex-high.md) | Codex high: task 0808AF38 | #matching #ghoul #slime #register-pinning | 244 |
| [notes/codex-hresvelgr-shot-conformance_2026-12-02.md](../notes/codex-hresvelgr-shot-conformance_2026-12-02.md) | Hresvelgr shot conformance in scene 3588 | #port #coverage #hresvelgr #verification | 2 |
| [notes/codex-kuro-library-departure_2026-12-02.md](../notes/codex-kuro-library-departure_2026-12-02.md) | Kuro's library departure | #port #coverage #kuro #verification | 1 |
| [notes/codex-link-system-engine-script_2026-11-26.md](../notes/codex-link-system-engine-script_2026-11-26.md) | Link play and shared runtime recovery | #link #system #engine #script #types #matching #phase3 | 5 |
| [notes/codex-low.md](../notes/codex-low.md) | Task 080D812C — 2026-10-20 | #matching #dog | 376 |
| [notes/codex-medium.md](../notes/codex-medium.md) | Codex medium worker: task 080D6FDC | #matching #scene-actor #terrain #mummy #dog | 476 |
| [notes/codex-minor-bosses-effects_2026-12-02.md](../notes/codex-minor-bosses-effects_2026-12-02.md) | Boss and effect minor review pass | #matching #process #bosses #effects #particles #animation | 3 |
| [notes/codex-minor_2026-12-02.md](../notes/codex-minor_2026-12-02.md) | Codex minor-review pass, 2026-12-02 | #phase3 #naturalize #matching | 15 |
| [notes/codex-monster-continuation_2026-11-26.md](../notes/codex-monster-continuation_2026-11-26.md) | Monster route, control, and sprite follow-up | #monsters #types #phase3 #matching | 7 |
| [notes/codex-monster-layout-cleanup_2026-11-26.md](../notes/codex-monster-layout-cleanup_2026-11-26.md) | Golem, Dog, Axe and Axe Armor layouts | #monsters #types #phase3 #matching | 3 |
| [notes/codex-monster-minor_2026-12-02.md](../notes/codex-monster-minor_2026-12-02.md) | Monster minor-review queue | #actors #animation #matching #process | 4 |
| [notes/codex-nidhoggr-cannon-conformance_2026-12-02.md](../notes/codex-nidhoggr-cannon-conformance_2026-12-02.md) | Nidhoggr cannon conformance in scene 4906 | #port #coverage #nidhoggr #verification | 2 |
| [notes/codex-nidhoggr-duel-grid_2026-12-02.md](../notes/codex-nidhoggr-duel-grid_2026-12-02.md) | Nidhoggr duel grid patterns | #port #coverage #nidhoggr #verification | 1 |
| [notes/codex-object-type-sweep_2026-11-26.md](../notes/codex-object-type-sweep_2026-11-26.md) | Object type recovery across the six object directories | #matching #types #tooling #phase3 | 4 |
| [notes/codex-octopus-capture_2026-12-02.md](../notes/codex-octopus-capture_2026-12-02.md) | Octopus capture and throw | #port #coverage #octopus #verification | 2 |
| [notes/codex-pile-trap-activation_2026-12-02.md](../notes/codex-pile-trap-activation_2026-12-02.md) | Pirate Island Pile Trap activation | #port #coverage #player #piletrap #verification | 1 |
| [notes/codex-platform-and-otenko-recovery_2026-11-26.md](../notes/codex-platform-and-otenko-recovery_2026-11-26.md) | Moving platform and Otenko source recovery | #actors #types #matching #phase3 | 3 |
| [notes/codex-player-minigame-recovery_2026-11-26.md](../notes/codex-player-minigame-recovery_2026-11-26.md) | Player and minigame source recovery | #player #minigames #types #matching #phase3 #tooling | 7 |
| [notes/codex-projectile-task-recovery_2026-11-26.md](../notes/codex-projectile-task-recovery_2026-11-26.md) | Timed projectile and trail source recovery | #effects #types #matching #phase3 | 2 |
| [notes/codex-ratatosk-damage-conformance_2026-12-02.md](../notes/codex-ratatosk-damage-conformance_2026-12-02.md) | Ratatosk sword contact conformance in scene 5965 | #port #coverage #ratatosk #verification | 2 |
| [notes/codex-remaining-monsters_2026-11-26.md](../notes/codex-remaining-monsters_2026-11-26.md) | Remaining monster state and type recovery | #monster #types #matching #phase3 | 13 |
| [notes/codex-skeleton-revival_2026-12-02.md](../notes/codex-skeleton-revival_2026-12-02.md) | Skeleton defeat and revival in Lifeless Town | #port #coverage #skeleton #verification | 1 |
| [notes/codex-storage-equipped-guard_2026-12-02.md](../notes/codex-storage-equipped-guard_2026-12-02.md) | San Miguel warehouse equipped-slot guard | #port #coverage #storage #inventory #verification | 1 |
| [notes/codex-story-actor-dialogue_2026-12-02.md](../notes/codex-story-actor-dialogue_2026-12-02.md) | Story actor dialogue conformance in scene 3254 | #port #coverage #actors #scripts #dialogue #verification | 2 |
| [notes/codex-story-character-recovery_2026-11-26.md](../notes/codex-story-character-recovery_2026-11-26.md) | Story character layouts and state resets | #actors #types #matching #phase3 | 3 |
| [notes/codex-targeted-conformance_2026-12-02.md](../notes/codex-targeted-conformance_2026-12-02.md) | Tether ring conformance in scene 3107 | #port #coverage #tether #verification #tooling | 4 |
| [notes/codex-trinity-bomber-wall_2026-12-02.md](../notes/codex-trinity-bomber-wall_2026-12-02.md) | Trinity's Bomber wall | #port #coverage #dark-castle #verification #080515C0 | 1 |
| [notes/codex-tutorial-otenko-curve_2026-12-02.md](../notes/codex-tutorial-otenko-curve_2026-12-02.md) | Tutorial Otenko's scripted curve | #port #coverage #otenko #verification | 1 |
| [notes/codex-ui-playback-and-layout_2026-11-26.md](../notes/codex-ui-playback-and-layout_2026-11-26.md) | UI layouts and playback recovery | #ui #types #matching #phase3 #tooling | 4 |
| [notes/codex-ui-scene-minor_2026-12-02.md](../notes/codex-ui-scene-minor_2026-12-02.md) | UI and scene minor review pass | #scene #menu #actors #matching #process | 3 |
| [notes/codex-vanargand-head-departure_2026-12-02.md](../notes/codex-vanargand-head-departure_2026-12-02.md) | Vanargand head shaking departure | #port #coverage #vanargand #verification | 1 |
| [notes/codex-vanargand-sweep-conformance_2026-12-02.md](../notes/codex-vanargand-sweep-conformance_2026-12-02.md) | Vanargand sweep conformance in scene 6165 | #port #coverage #vanargand #verification | 2 |
| [notes/codex-weapon-shop-trade_2026-12-02.md](../notes/codex-weapon-shop-trade_2026-12-02.md) | San Miguel weapon shop purchase and sale | #port #coverage #menus #inventory #verification | 1 |
| [notes/collision-process-pairs-round9.md](../notes/collision-process-pairs-round9.md) | Collision_ProcessPairs |  | 0 |
| [notes/compiler-debugger-2026-10-23.md](../notes/compiler-debugger-2026-10-23.md) | Compiler debugger: first session (2026-10-23) | #matching #tooling #regalloc | 12 |
| [notes/contact-actor-pool_2026-10-14.md](../notes/contact-actor-pool_2026-10-14.md) | Contact actor pool setup and display (tentative) | *#actors* | 7 |
| [notes/contact-actor-states_2026-10-14.md](../notes/contact-actor-states_2026-10-14.md) | Contact actor states and lifecycle, 08042E18–08043F64 | *#actors #tooling* | 5 |
| [notes/contact-sequence-actor_2026-10-14.md](../notes/contact-sequence-actor_2026-10-14.md) | Sequence contact actor pool, October 14 | *#actors* | 6 |
| [notes/contact-swarm_2026-10-14.md](../notes/contact-swarm_2026-10-14.md) | Contact swarm, 08043F64–08044C80 | *#assets* | 4 |
| [notes/countdown-timer_2026-10-14.md](../notes/countdown-timer_2026-10-14.md) | Singleton countdown timer |  | 2 |
| [notes/coverage-plan_2026-12-01.md](../notes/coverage-plan_2026-12-01.md) | Port coverage plan for December 1 | #port #coverage #tooling #process | 12 |
| [notes/crow-cleanup_2026-11-13.md](../notes/crow-cleanup_2026-11-13.md) | Crow unit cleanup |  | 2 |
| [notes/crow-flight-steering.md](../notes/crow-flight-steering.md) | Crow flight steering | #monsters #matching | 0 |
| [notes/cx-astra1.md](../notes/cx-astra1.md) | Campaign worker astra1 | #matching #monsters #register-pinning | 7 |
| [notes/cx-astra2.md](../notes/cx-astra2.md) | Campaign worker astra2 | #matching #monsters #actors | 4 |
| [notes/cx-astra3.md](../notes/cx-astra3.md) | Campaign worker astra3 | #matching #nonmatching #golem #scene-actors | 3 |
| [notes/cx-bugs-bugs-a_2026-12-10.md](../notes/cx-bugs-bugs-a_2026-12-10.md) | Original-game bug sweep: monsters and bosses | #bugs #actors | 92 |
| [notes/cx-cl-bosses_cleanup_2026-11-13.md](../notes/cx-cl-bosses_cleanup_2026-11-13.md) | Bosses, Player and Engine core cleanup, 2026-11-13 | #matching #actors #tooling #process | 26 |
| [notes/cx-cl-field-effects_2026-11-13.md](../notes/cx-cl-field-effects_2026-11-13.md) | Field objects and presentation cleanup | #matching #animation #particles #scene #assets #tooling | 14 |
| [notes/cx-dp-field_2026-11-13.md](../notes/cx-dp-field_2026-11-13.md) | Field concession removal, 2026-11-13 | #matching #phase3 #field | 2 |
| [notes/cx-link_2026-12-10.md](../notes/cx-link_2026-12-10.md) | A link partner for the ROM and port | #link #wireless #port #hardware #verification | 72 |
| [notes/cx-lint-siblings_2026-12-10.md](../notes/cx-lint-siblings_2026-12-10.md) | Grouping-loop sibling inventory, 2026-12-10 | #matching #phase3 #concessions | 15 |
| [notes/cx-lint_2026-12-10.md](../notes/cx-lint_2026-12-10.md) | Linter residue, 2026-12-10 | #matching #phase3 #concessions | 161 |
| [notes/cx-sol01.md](../notes/cx-sol01.md) | cx-sol01 campaign | #player #matching | 19 |
| [notes/cx-sol02.md](../notes/cx-sol02.md) | Campaign worker sol02 | #matching #vanargand | 23 |
| [notes/cx-sol03.md](../notes/cx-sol03.md) | cx-sol03 campaign | #matching #armor #campaign | 19 |
| [notes/cx-sol04.md](../notes/cx-sol04.md) | cx-sol04 campaign | #matching #player #cue #animation #campaign | 23 |
| [notes/cx-sol05.md](../notes/cx-sol05.md) | Campaign worker sol05 | #matching #mummy #campaign | 23 |
| [notes/cx-sol06.md](../notes/cx-sol06.md) | cx-sol06 campaign notes | #matching #hresvelgr | 22 |
| [notes/cx-sol07.md](../notes/cx-sol07.md) | Campaign worker sol07 | #matching #ratatosk #particles #nonmatching #register-pinning | 15 |
| [notes/cx-sol08.md](../notes/cx-sol08.md) | cx-sol08 campaign notes | #matching #actors #particles | 18 |
| [notes/cx-sol09.md](../notes/cx-sol09.md) | Campaign worker sol09 | #matching #axe #scene-actor | 16 |
| [notes/cx-sol10.md](../notes/cx-sol10.md) | cx-sol10 campaign notes | #matching #scene-actors #register-pinning | 14 |
| [notes/cx-sol11.md](../notes/cx-sol11.md) | Campaign worker sol11 | #matching #actors | 13 |
| [notes/cx-step_2026-12-10.md](../notes/cx-step_2026-12-10.md) | Cutscene step and dead-code audit, 2026-12-10 | #port #coverage #deadcode #scripts #tooling | 64 |
| [notes/cx-xhigh.md](../notes/cx-xhigh.md) | Campaign worker xhigh | #matching #monsters #compiler #register-pinning | 9 |
| [notes/data-roundtrip-gfx_2026-12-09.md](../notes/data-roundtrip-gfx_2026-12-09.md) | Data round-trip: graphics (2026-12-09, lane data-gfx) | *#sound #tooling* | 3 |
| [notes/data-roundtrip-snd_2026-12-09.md](../notes/data-roundtrip-snd_2026-12-09.md) | ROM data round-trip: sound and code tables (lane data-snd, 2026-12-09) | *#scripts #sound* | 9 |
| [notes/defeat-stats-template.md](../notes/defeat-stats-template.md) | Defeat-statistics handlers: how sub_08132D2C (5740 bytes) was matched | #matching | 7 |
| [notes/depin-manual-2_2026-10-21.md](../notes/depin-manual-2_2026-10-21.md) | depin-manual-2 worklog (2026-10-21) | *#tooling* | 8 |
| [notes/depin-manual-3_2026-10-21.md](../notes/depin-manual-3_2026-10-21.md) | depin-manual-3 worklog (2026-10-21) | *#actors #tooling* | 7 |
| [notes/depin-manual-4a_2026-10-21.md](../notes/depin-manual-4a_2026-10-21.md) | depin-manual-4a worklog (2026-10-21) | *#tooling* | 6 |
| [notes/depin-manual-4b_2026-10-21.md](../notes/depin-manual-4b_2026-10-21.md) | depin-manual-4b worklog (2026-10-21) | *#scripts* | 3 |
| [notes/depin-manual-5a_2026-10-21.md](../notes/depin-manual-5a_2026-10-21.md) | depin-manual-5a worklog (2026-10-21) |  | 1 |
| [notes/depin-manual-5c_2026-10-21.md](../notes/depin-manual-5c_2026-10-21.md) | depin-manual-5c worklog (2026-10-21) |  | 1 |
| [notes/depin-manual_2026-10-21.md](../notes/depin-manual_2026-10-21.md) | depin-manual worklog (2026-10-21) | *#tooling* | 6 |
| [notes/depin-search-2026-10-23.md](../notes/depin-search-2026-10-23.md) | Faster depin search: measurements and ideas (2026-10-23) | *#tooling* | 10 |
| [notes/dialogue-vm_2026-10-12.md](../notes/dialogue-vm_2026-10-12.md) | Dialogue interpreter and scrolling controller |  | 2 |
| [notes/diff9_2026-12-09.md](../notes/diff9_2026-12-09.md) | diff9, 2026-12-09: the two differing ledger replays, and the 30 entered-without-agreement functions | #port #coverage #tooling | 9 |
| [notes/directional-force_2026-10-14.md](../notes/directional-force_2026-10-14.md) | Directional force controller, 080510B8–080515C0 |  | 2 |
| [notes/display-track_2026-10-14.md](../notes/display-track_2026-10-14.md) | Script-controlled display tracks | *#scripts* | 4 |
| [notes/docs9_2026-12-09.md](../notes/docs9_2026-12-09.md) | Lane docs9, 2026-12-09: status documents measured again | #process #docs | 1 |
| [notes/dog-contact-response_2026-10-30.md](../notes/dog-contact-response_2026-10-30.md) | Dog contact response | #matching #monster #dog #080E25FC #compiler | 1 |
| [notes/dog-unit-blocker_2026-11-13.md](../notes/dog-unit-blocker_2026-11-13.md) | Dog consolidation blocker | *#text* | 2 |
| [notes/dp-link_2026-11-12.md](../notes/dp-link_2026-11-12.md) | Link, hardware, and minigame concession removal, 2026-11-12 | #matching #phase3 #link #compiler | 4 |
| [notes/dp-menus-b_2026-11-13.md](../notes/dp-menus-b_2026-11-13.md) | Menus, HUD and dialogue phase 3: dp-menus-b | #matching #phase3 #scene-panel #scope | 4 |
| [notes/dp-scene1_2026-11-13.md](../notes/dp-scene1_2026-11-13.md) | Scene actor concession removal: first batch | #matching #compiler #scene-actors #phase3 | 6 |
| [notes/dp-scene2-phase3_2026-11-13.md](../notes/dp-scene2-phase3_2026-11-13.md) | Scene actors and NPCs: second-half concession removal | *#actors #scene* | 5 |
| [notes/drawable-reset-playback.md](../notes/drawable-reset-playback.md) | Drawable playback in the monster reset callbacks | #monsters #matching | 1 |
| [notes/effects-background-flash_2026-10-14.md](../notes/effects-background-flash_2026-10-14.md) | Transient sprite effects and BG1 flash controller, October 14 | *#assets* | 7 |
| [notes/encoded-records_2026-10-14.md](../notes/encoded-records_2026-10-14.md) | Encoded records and password callers, 08044C80–080454C0 | *#menu #tooling* | 5 |
| [notes/eneexin_runs_2026-12-09.md](../notes/eneexin_runs_2026-12-09.md) | The eneexin.h strings as translation-unit markers (2026-12-09) | *#text* | 5 |
| [notes/enemy-defeat-counters_2026-12-12.md](../notes/enemy-defeat-counters_2026-12-12.md) | Where an enemy defeat is counted | #matching #game-state #monsters | 8 |
| [notes/english-release_2026-12-12.md](../notes/english-release_2026-12-12.md) | Recovering the English patch and testing its wording | #translation #studio #items #tooling | 4 |
| [notes/ewram-layout_2026-10-27.md](../notes/ewram-layout_2026-10-27.md) | EWRAM shared declarations and layouts (2026-10-27) | #matching #tooling | 11 |
| [notes/ewram-layout_2026-12-12.md](../notes/ewram-layout_2026-12-12.md) | From the heap to the random sample table | #matching #compiler #ram #random #concessions | 9 |
| [notes/far-branch-tails.md](../notes/far-branch-tails.md) | Far-branch tails: big functions that were split in pieces | #matching #tooling | 3 |
| [notes/field_effects_b_cleanup_2026-11-13.md](../notes/field_effects_b_cleanup_2026-11-13.md) | Field effects B cleanup, 2026-11-13 | #actors #particles #animation #matching | 3 |
| [notes/finish-bosses_2026-10-30.md](../notes/finish-bosses_2026-10-30.md) | Boss matching worker: Ratatosk, Vanargand and Hresvelgr | #matching #bosses #ratatosk #vanargand #hresvelgr #compiler | 9 |
| [notes/finish-effects_2026-10-30.md](../notes/finish-effects_2026-10-30.md) | Finish effects and presentation — 2026-10-30 | #effects #presentation #matching #compiler | 22 |
| [notes/finish-player-cue_2026-10-30.md](../notes/finish-player-cue_2026-10-30.md) | Player cue worker batch — 2026-10-30 | #matching #player #cue #compiler | 11 |
| [notes/finish-player_2026-10-30.md](../notes/finish-player_2026-10-30.md) | Finish-player worker batch | #matching #player #compiler #structs #cleanup #data #studio | 12 |
| [notes/finish-scene-actors-3_2026-10-30.md](../notes/finish-scene-actors-3_2026-10-30.md) | Finish scene actors, part 3 | #matching #scene-actors #compiler #scope-gap #register-pinning #structs #data #studio | 13 |
| [notes/flag-accessors_2026-11-25.md](../notes/flag-accessors_2026-11-25.md) | Where Boktai 3 puts the mask in a flag operation | #compiler #phase3 #tooling | 18 |
| [notes/foundry-actor-route-behavior_2026-10-18.md](../notes/foundry-actor-route-behavior_2026-10-18.md) | Actor route and behavior foundry pass | #matching #foundry #scene-actor #route | 2 |
| [notes/foundry-actor-stats-style_2026-10-18.md](../notes/foundry-actor-stats-style_2026-10-18.md) | Actor stats, preview palette and style foundry pass | #matching #foundry #actor-stats #scene-actor | 2 |
| [notes/foundry-display-resources_2026-10-18.md](../notes/foundry-display-resources_2026-10-18.md) | Foundry display resource functions, 2026-10-18 | #matching #assets | 2 |
| [notes/foundry-hud-page-input_2026-10-18.md](../notes/foundry-hud-page-input_2026-10-18.md) | HUD page input and script configuration foundry pass | #foundry #matching #scene-hud #input #scripts | 1 |
| [notes/foundry-inventory-stat-previews_2026-10-18.md](../notes/foundry-inventory-stat-previews_2026-10-18.md) | Inventory stat-preview foundry pass | #foundry #matching #scene-hud #inventory | 2 |
| [notes/foundry-player-action-phases_2026-10-18.md](../notes/foundry-player-action-phases_2026-10-18.md) | Player action phases foundry run (2026-10-18) | #player #matching #foundry | 2 |
| [notes/foundry-player-action-stats_2026-10-18.md](../notes/foundry-player-action-stats_2026-10-18.md) | Foundry player action and stat candidates | #player #matching #foundry #stats | 2 |
| [notes/foundry-player-contact_2026-10-18.md](../notes/foundry-player-contact_2026-10-18.md) | Foundry player/contact worker, 2026-10-18 | #player #collision #foundry | 2 |
| [notes/foundry-player-terrain-camera_2026-10-18.md](../notes/foundry-player-terrain-camera_2026-10-18.md) | Player terrain, force, particles and camera foundry pass | #player #foundry #matching | 2 |
| [notes/foundry-scene-actor-phases_2026-10-18.md](../notes/foundry-scene-actor-phases_2026-10-18.md) | Foundry scene-actor phase run, 2026-10-18 | #matching #scene-actor #foundry | 2 |
| [notes/foundry-scene-hud-action-grid_2026-10-18.md](../notes/foundry-scene-hud-action-grid_2026-10-18.md) | Scene HUD action grid foundry candidates | #foundry #matching #scene-hud #input | 3 |
| [notes/foundry-scene-npc-callbacks_2026-10-18.md](../notes/foundry-scene-npc-callbacks_2026-10-18.md) | Foundry: scene NPC callbacks, 2026-10-18 | #matching #foundry #state-actor | 2 |
| [notes/frontier-near-save-2_2026-12-06.md](../notes/frontier-near-save-2_2026-12-06.md) | Frontier lane: functions near a save, part 2 (2026-12-06) | #port #coverage #play #pilot | 10 |
| [notes/frontier-near-save_2026-12-06.md](../notes/frontier-near-save_2026-12-06.md) | Frontier lane: functions near a save (2026-12-06) | #port #coverage #play | 8 |
| [notes/gcl_2026-12-12.md](../notes/gcl_2026-12-12.md) | Editable GCL, stages and cartridge trials | #gcl #gcx #scripts #maps #actors #text #music #bike #studio | 8 |
| [notes/gcx-layout_2026-12-12.md](../notes/gcx-layout_2026-12-12.md) | The save key and the gap after the last string | #gcx #scripts #gcl #text #save #comparison #boktai1 #boktai2 | 3 |
| [notes/ghost-cleanup_2026-11-13.md](../notes/ghost-cleanup_2026-11-13.md) | Ghost unit cleanup |  | 2 |
| [notes/ghost-init_2026-10-30.md](../notes/ghost-init_2026-10-30.md) | Ghost initializer: typed stores and the reload register pool | #matching #monster #ghost #compiler #ram | 5 |
| [notes/ghost-random-pool_2026-12-12.md](../notes/ghost-random-pool_2026-12-12.md) | How Ghost leaves four bytes of read-only data behind | #matching #compiler #rodata #random #monsters | 5 |
| [notes/golem-charge-windup-round9.md](../notes/golem-charge-windup-round9.md) | Golem_UpdateChargeWindup | *#particles #animation* | 0 |
| [notes/grid_attack_actor.md](../notes/grid_attack_actor.md) | Grid attack actor unit consolidation | #grid-attack-actor #unit #matching #080297E8 #0802C678 | 5 |
| [notes/grid_attack_animation_and_targets.md](../notes/grid_attack_animation_and_targets.md) | Grid attack animation and targets | #matching #bosses | 1 |
| [notes/grid_attack_colliders_and_palette.md](../notes/grid_attack_colliders_and_palette.md) | Grid attack colliders and palette | #matching #bosses | 0 |
| [notes/grid_attack_initialize.md](../notes/grid_attack_initialize.md) | Grid attack initialization | #matching #bosses | 1 |
| [notes/grouping-loops_2026-12-06.md](../notes/grouping-loops_2026-12-06.md) | Grouping loops (2026-12-06, branches `claude/wk-grouping`, `claude/wk-grouping2`, `claude/wk-grouping3`) |  | 29 |
| [notes/hard-sites_2026-11-23.md](../notes/hard-sites_2026-11-23.md) | Hard sites, 2026-11-23 | #matching #compiler #phase3 #linter | 56 |
| [notes/header-dependencies_2026-12-12.md](../notes/header-dependencies_2026-12-12.md) | Rebuilding after an include change |  | 3 |
| [notes/helper8_2026-12-09.md](../notes/helper8_2026-12-09.md) | helper8: the mask-first class under decision 8 (2026-12-09) | #phase3 #naturalize #decision-8 | 12 |
| [notes/housekeeping-2_2026-12-06.md](../notes/housekeeping-2_2026-12-06.md) | Housekeeping, second pass (2026-12-06) | #process #tooling | 8 |
| [notes/housekeeping_2026-12-06.md](../notes/housekeeping_2026-12-06.md) | Housekeeping after the weekend run (2026-12-06) | #process #tooling | 5 |
| [notes/hresvelgr-motion_2026-12-12.md](../notes/hresvelgr-motion_2026-12-12.md) | Hresvelgr motion, burst order and the homing shot pool | #matching #compiler #scope #bosses #random #hresvelgr | 14 |
| [notes/initializer-actor-embedding_2026-10-30.md](../notes/initializer-actor-embedding_2026-10-30.md) | Initializer actor containment | #matching #monster #structs | 1 |
| [notes/interaction-marker_2026-10-14.md](../notes/interaction-marker_2026-10-14.md) | Interaction marker, 080537D0–08053D8C |  | 3 |
| [notes/ivy-matching.md](../notes/ivy-matching.md) | Ivy (080ED914..080F0B8C): matching notes | #matching | 2 |
| [notes/iwram-layouts_2026-10-27.md](../notes/iwram-layouts_2026-10-27.md) | Shared IWRAM object layouts (2026-10-27) | #matching #tooling #ram | 20 |
| [notes/judgment-fixes_2026-12-07.md](../notes/judgment-fixes_2026-12-07.md) | Judgment fixes, 2026-12-07 (wk-fix6) | *#tooling* | 5 |
| [notes/large_scene_animation_controller.md](../notes/large_scene_animation_controller.md) | Large scene animation controller = Nidhoggr boss (081915E0-0819792C) | *#scene #animation* | 5 |
| [notes/ledger-integrity_2026-12-06.md](../notes/ledger-integrity_2026-12-06.md) | Ledger integrity: reviewed outcomes are now required for credit | #port #coverage #tooling | 6 |
| [notes/ledger-rebuild-2_2026-12-06.md](../notes/ledger-rebuild-2_2026-12-06.md) | Ledger rebuild 2: staged actor outcomes, BIOS window, hang verdicts (2026-12-06) | #port #coverage #tooling #testbench | 9 |
| [notes/ledger-rebuild-3_2026-12-06.md](../notes/ledger-rebuild-3_2026-12-06.md) | Ledger rebuild 3: wk-diff3 verified, Sword traced, registry outcomes, CPU open bus (2026-12-06) | #port #coverage #tooling #testbench | 10 |
| [notes/ledger-rebuild-4_2026-12-06.md](../notes/ledger-rebuild-4_2026-12-06.md) | Ledger rebuild 4: stage6/7, pilot-c/d, wk-diff4 port, staged slot and scene outcomes (2026-12-06) | #port #coverage #tooling #testbench | 8 |
| [notes/ledger-rebuild_2026-12-06.md](../notes/ledger-rebuild_2026-12-06.md) | Ledger rebuild, controls and rebuild speed (2026-12-06) | #port #coverage #tooling | 6 |
| [notes/ledger10_2026-12-09.md](../notes/ledger10_2026-12-09.md) | Ledger 10, 2026-12-09: play11's recipes, the continuous playthrough's story-75 sample, two register rows | #port #coverage #review #deadcode | 9 |
| [notes/ledger11_2026-12-09.md](../notes/ledger11_2026-12-09.md) | Ledger 11, 2026-12-09: play12's and play13's recipes, six dead-code rows, the rebuild | #port #coverage #review #deadcode | 9 |
| [notes/ledger12_2026-12-09.md](../notes/ledger12_2026-12-09.md) | Ledger 12, 2026-12-09: the Count rematch recipe, the story-loss rule, the stubtest cache audit, the rebuild | #port #coverage #review #pilot | 11 |
| [notes/ledger13_2026-12-09.md](../notes/ledger13_2026-12-09.md) | Ledger 13, 2026-12-09: play15's three recipes, the NidhoggrDuel dead-code proposal, the rebuild | #port #coverage #review #deadcode #pilot | 12 |
| [notes/ledger14_2026-12-09.md](../notes/ledger14_2026-12-09.md) | Ledger 14, 2026-12-09: the replay cache fix, play16/play17's four recipes, four dead-code groups | #port #coverage #review #deadcode #pilot #tooling | 12 |
| [notes/ledger15_2026-12-09.md](../notes/ledger15_2026-12-09.md) | Ledger 15, 2026-12-09: play18's six recipes, the clock and sensor rulings, a cached rebuild | #port #coverage #review #pilot #tooling | 8 |
| [notes/ledger16_2026-12-09.md](../notes/ledger16_2026-12-09.md) | Ledger 16, 2026-12-09: the visible-volley tactic, play19's three recipes, the puddle upper half | #port #coverage #review #pilot #tooling #deadcode | 13 |
| [notes/ledger17_2026-12-10.md](../notes/ledger17_2026-12-10.md) | Ledger 17, 2026-12-10: play20's two recipes, seven dead-code rows, the linked-play class, the purification tactic | #port #coverage #review #pilot #tooling #deadcode #link | 13 |
| [notes/ledger18_2026-12-10.md](../notes/ledger18_2026-12-10.md) | Ledger 18, 2026-12-10: the three Dark Castle warp-circle recipes, three dead-code proposals | #port #coverage #review #pilot #tooling #deadcode | 10 |
| [notes/ledger19_2026-12-10.md](../notes/ledger19_2026-12-10.md) | Ledger 19, 2026-12-10: the green key and the Sword, the start-variable rule, the table walker | #port #coverage #review #pilot #tooling #deadcode | 11 |
| [notes/ledger20_2026-12-10.md](../notes/ledger20_2026-12-10.md) | Ledger 20, 2026-12-10: linked-play verdicts for the race, Data Distribution and RFU; the verifier's chained fields | #port #coverage #review #link #wireless #tooling | 13 |
| [notes/ledger21_2026-12-10.md](../notes/ledger21_2026-12-10.md) | Ledger 21, 2026-12-10: the Skeleton, Sword exit and Ivy grab recipes; the 13 other RFU recipes; two readings of the one-console share | #port #coverage #review #link #wireless #pilot #tooling | 3 |
| [notes/ledger22_2026-12-10.md](../notes/ledger22_2026-12-10.md) | Ledger 22, 2026-12-10: the two pilot rule changes, the stall rule, eleven recipes, five dead-code proposals | #port #coverage #review #pilot #deadcode | 13 |
| [notes/ledger9_2026-12-09.md](../notes/ledger9_2026-12-09.md) | Ledger 9, 2026-12-09: verdicts from the stub test, and the rebuild | #port #coverage #review | 6 |
| [notes/link-field2.md](../notes/link-field2.md) | Field objects and hazards: open near misses (wip/field2) | *#particles #animation #assets* | 3 |
| [notes/link-menus_2026-10-12.md](../notes/link-menus_2026-10-12.md) | Wireless menus and result panels | *#panel #menu #wireless* | 4 |
| [notes/link-player-palette_2026-11-01.md](../notes/link-player-palette_2026-11-01.md) | Link player palette | *#assets* | 0 |
| [notes/lint-errors_2026-12-09.md](../notes/lint-errors_2026-12-09.md) | Lint errors lane (2026-12-09): single-use-macro and grouping-loop | #phase3 #concessions #matching | 6 |
| [notes/lint-gaps2_2026-12-14.md](../notes/lint-gaps2_2026-12-14.md) | Lint gaps 2: what the reviews found the census and the linter missing (2026-12-14) | #tooling #process #phase3 #review | 11 |
| [notes/lint-gaps_2026-12-13.md](../notes/lint-gaps_2026-12-13.md) | Lint gaps: steering the linter could not see (2026-12-13) | #concessions #linter #review | 7 |
| [notes/lint2_2026-12-09.md](../notes/lint2_2026-12-09.md) | Lint errors, second pass (2026-12-09) | #phase3 #concessions #matching | 4 |
| [notes/lint3_2026-12-09.md](../notes/lint3_2026-12-09.md) | Lint errors, third pass (2026-12-09) | #phase3 #concessions #matching | 8 |
| [notes/lint4_2026-12-09.md](../notes/lint4_2026-12-09.md) | Lint errors, fourth pass (2026-12-09) | #phase3 #concessions #matching | 8 |
| [notes/lun-route-progress-rate.md](../notes/lun-route-progress-rate.md) | Lun route progress rate | #monsters #matching | 0 |
| [notes/matching-idioms-batch_2026-10-19.md](../notes/matching-idioms-batch_2026-10-19.md) | Matching idioms from the 2026-10-19 cloud batch | #matching #agbcc #techniques | 3 |
| [notes/matching-search-completion_2026-10-29.md](../notes/matching-search-completion_2026-10-29.md) | Completing the largest unmatched function in ordinary C | #matching #compiler #tooling #monsters | 13 |
| [notes/matching-search-contact_2026-10-29.md](../notes/matching-search-contact_2026-10-29.md) | Matching the second-largest function and removing the duplicate actor layouts | #matching #compiler #tooling #monsters #skeleton #golem | 9 |
| [notes/matching-search-scale_2026-10-29.md](../notes/matching-search-scale_2026-10-29.md) | Matching search at the largest unmatched function | #matching #compiler #tooling #monsters | 19 |
| [notes/matching-search_2026-10-29.md](../notes/matching-search_2026-10-29.md) | Matching search: implementation, evidence, and next steps | #matching #compiler #tooling #process | 18 |
| [notes/matchsearch-interruption_2026-10-30.md](../notes/matchsearch-interruption_2026-10-30.md) | Formatter interruption regression | #tools #scope | 1 |
| [notes/menus-link-cleanup_2026-11-12.md](../notes/menus-link-cleanup_2026-11-12.md) | Menus, link and hardware unit cleanup | #cleanup #menus #wireless #types | 26 |
| [notes/mgs-gcl-round1.md](../notes/mgs-gcl-round1.md) | MGS/GCL matching round 1 | *#scripts #matching* | 3 |
| [notes/mgs-gcl-round2.md](../notes/mgs-gcl-round2.md) | MGS/GCL matching round 2 | *#scripts #matching* | 2 |
| [notes/mgs-gcl-round3.md](../notes/mgs-gcl-round3.md) | MGS/GCL matching round 3 | *#scripts #matching* | 2 |
| [notes/mgs-gcl-round4.md](../notes/mgs-gcl-round4.md) | MGS/GCL matching round 4 | *#scripts #matching* | 2 |
| [notes/mgs-gcl-round5.md](../notes/mgs-gcl-round5.md) | MGS/GCL matching round 5 | *#scripts #matching* | 1 |
| [notes/mgs-gcl-round6.md](../notes/mgs-gcl-round6.md) | MGS/GCL matching round 6 | *#scripts #matching* | 2 |
| [notes/mgs-gcl-round7.md](../notes/mgs-gcl-round7.md) | MGS/GCL matching round 7 | *#scripts #matching* | 1 |
| [notes/mimic-cleanup_2026-11-13.md](../notes/mimic-cleanup_2026-11-13.md) | Mimic unit cleanup |  | 2 |
| [notes/modifier-display_2026-10-14.md](../notes/modifier-display_2026-10-14.md) | Modifier menu graphics and input (tentative) | *#menu* | 4 |
| [notes/modifier-menu_2026-10-14.md](../notes/modifier-menu_2026-10-14.md) | Modifier selection and stat previews (tentative) | *#menu #process* | 6 |
| [notes/modifier-preview_2026-10-14.md](../notes/modifier-preview_2026-10-14.md) | Modifier menu preview and lifecycle (tentative) | *#actors #menu #process* | 6 |
| [notes/modifier_selection_and_stat_previews.md](../notes/modifier_selection_and_stat_previews.md) | Modifier selection and stat previews (tentative) | #modifiers #menu #matching #unit-consolidation | 4 |
| [notes/monster-init-sequence_2026-10-30.md](../notes/monster-init-sequence_2026-10-30.md) | Shared monster sequence stepping and four initializer matches | *#animation #text* | 6 |
| [notes/monster-initializers_2026-10-30.md](../notes/monster-initializers_2026-10-30.md) | Monster initializer family: 17 exact matches | #matching #monster #compiler #structs #ram #data | 8 |
| [notes/monster_init_primitives_2026-10-30.md](../notes/monster_init_primitives_2026-10-30.md) | Shared initializer script and terrain operations | *#scripts #text* | 5 |
| [notes/monster_init_shared_groups_2026-10-30.md](../notes/monster_init_shared_groups_2026-10-30.md) | Shared monster initialization groups | *#actors* | 4 |
| [notes/monsters-units_2026-11-13.md](../notes/monsters-units_2026-11-13.md) | Monsters unit cleanup | #monsters #cleanup #ghoul #slime | 4 |
| [notes/monsters2-source-recovery_2026-11-20.md](../notes/monsters2-source-recovery_2026-11-20.md) | Golem through Axe source recovery | #monsters #matching #compiler #phase3 #structs | 1 |
| [notes/motion-target-registry_2026-12-12.md](../notes/motion-target-registry_2026-12-12.md) | The active motion target list | #player #matching #compiler #concessions | 5 |
| [notes/named-actor-move-mode-round9.md](../notes/named-actor-move-mode-round9.md) | MovingPlatformActor_SetMoveModeFromScript | #matching #round9b #named-object | 0 |
| [notes/named-object-create-round9.md](../notes/named-object-create-round9.md) | MovingPlatform_CreateFromScript | #matching #round9b #named-object | 1 |
| [notes/names-a_2026-12-09.md](../notes/names-a_2026-12-09.md) | names-a: ROM tables still named gUnk_08... (first half by address) |  | 3 |
| [notes/names-b_2026-12-09.md](../notes/names-b_2026-12-09.md) | names-b: ROM tables still named gUnk_08... (second half by address) | *#sound #tooling* | 3 |
| [notes/naming-debt_2026-11-26.md](../notes/naming-debt_2026-11-26.md) | Source naming debt before the filename pass | *#scripts #inventory* | 10 |
| [notes/naming_2026-12-06.md](../notes/naming_2026-12-06.md) | Naming pass, 2026-12-06 (wk-names) |  | 7 |
| [notes/native-effect-profile-round9.md](../notes/native-effect-profile-round9.md) | ProjectileEffect_CreateFromProfile |  | 1 |
| [notes/naturalize-pilot_2026-11-27.md](../notes/naturalize-pilot_2026-11-27.md) | Review baseline and the naturalize pilot (2026-11-27) | #process #phase3 #tooling #matching | 6 |
| [notes/nav-mesh-route-round9.md](../notes/nav-mesh-route-round9.md) | NavMesh_FindRoute |  | 1 |
| [notes/near-a-save_2026-12-06.md](../notes/near-a-save_2026-12-06.md) | Near a save (wk-near1), 2026-12-06 | #port #coverage #pilot #armor | 13 |
| [notes/nidhoggr-init-parts-match.md](../notes/nidhoggr-init-parts-match.md) | Nidhoggr_InitParts (081940F8) | #matching #nidhoggr #cse #reload | 1 |
| [notes/nidhoggr-restored-collider-ranges.md](../notes/nidhoggr-restored-collider-ranges.md) | Nidhoggr restored collider ranges | #matching #nidhoggr #register-allocation | 1 |
| [notes/night-run_2026-12-02.md](../notes/night-run_2026-12-02.md) | Night run, 2026-12-01 to 12-02: port coverage, the pilot, naturalize | #process #coverage #port #naturalize #review | 5 |
| [notes/not-shown_2026-12-07.md](../notes/not-shown_2026-12-07.md) | Not shown: a pass that withholds named functions (2026-12-07) | *#tooling* | 3 |
| [notes/object-cleanup_2026-11-15.md](../notes/object-cleanup_2026-11-15.md) | Object-model cleanup, items 1 to 5 (2026-11-15/16) | #cleanup #structs #engine #actors #tooling #object-model | 18 |
| [notes/opus-actor-marker-fragments_2026-10-31.md](../notes/opus-actor-marker-fragments_2026-10-31.md) | ActorMarker_LaunchFragments (08181514): holdout | #matching #actor-marker #compiler #reload #local-alloc #combine #scope-gap | 8 |
| [notes/opus-armor-part-damage_2026-11-01.md](../notes/opus-armor-part-damage_2026-11-01.md) | Armor_OnPartDamageCollision (0818C6F8): matched in ordinary C | #matching #armor #twin #random-table #cross-jump | 2 |
| [notes/opus-charged-burst-spark_2026-10-31.md](../notes/opus-charged-burst-spark_2026-10-31.md) | ChargedBurst_EmitSpark (082335F0): matched (2026-11-01) | #matching #charged-burst #random-table #compiler #local-alloc #reload #combine #global-alloc | 13 |
| [notes/opus-golem-charge-pursuit_2026-11-01.md](../notes/opus-golem-charge-pursuit_2026-11-01.md) | Golem_UpdateChargePursuit (080CCD7C): matched in ordinary C | #matching #golem #pre #stack-slots #gcse #integrate #cross-jump #reload | 4 |
| [notes/opus-golem-displacement-recovery_2026-11-01.md](../notes/opus-golem-displacement-recovery_2026-11-01.md) | Golem_ResumeBehaviorAfterDisplacement (080C8774): matched in ordinary C | #matching #golem #random-table #reg-equiv #pre #stack-slots #gcse | 4 |
| [notes/opus-health-restore-burst_2026-11-01.md](../notes/opus-health-restore-burst_2026-11-01.md) | HealthRestoreEffect_StartParticleBurst (08234868): matched (2026-11-01) | #matching #health-restore #random-table #compiler #loop #local-alloc #reload | 10 |
| [notes/opus-inventory-grids_2026-11-01.md](../notes/opus-inventory-grids_2026-11-01.md) | SceneInventory_Populate{Equipment,Item,Consumable}Grid: all three grids matched pin-free | #loop-reduction #goto #reload-rotation #inventory #spilled-locals #giv #incremented-index #live-length | 12 |
| [notes/opus-link-blend-palette_2026-11-01.md](../notes/opus-link-blend-palette_2026-11-01.md) | LinkPlayer_BlendPalette (08239848) and its Player twin sub_0813C9B4: matched without pins | #matching #twin #depin #palette #himode-narrowing #reload | 3 |
| [notes/opus-nidhoggr-init-parts_2026-10-31.md](../notes/opus-nidhoggr-init-parts_2026-10-31.md) | Nidhoggr_InitParts (081940F8): holdout | #matching #nidhoggr #compiler #cse #combine #local-alloc #loop #scope-gap | 7 |
| [notes/opus-orbit-effect-manager_2026-10-31.md](../notes/opus-orbit-effect-manager_2026-10-31.md) | OrbitEffect_UpdateManager (081FE2C4): exact match | #matching #orbit-effect #compiler #loop #giv #gcse #pre #reload | 7 |
| [notes/opus-ratatosk-defeat_2026-10-31.md](../notes/opus-ratatosk-defeat_2026-10-31.md) | Ratatosk_UpdateDefeatSequence (081F4CF8): exact match | #matching #ratatosk #compiler #reload #addressing | 6 |
| [notes/opus-ratatosk-init_2026-10-31.md](../notes/opus-ratatosk-init_2026-10-31.md) | Ratatosk_InitializeFromScript (081FAE0C): exact match | #matching #ratatosk #compiler #cse #reload #defaults | 7 |
| [notes/opus-ratatosk-knockback_2026-10-31.md](../notes/opus-ratatosk-knockback_2026-10-31.md) | Ratatosk_UpdateKnockbackRecovery (081F5290): exact match | #matching #ratatosk #compiler #cse #combine #basic-blocks | 6 |
| [notes/opus-ratatosk-spawn-particle_2026-10-31.md](../notes/opus-ratatosk-spawn-particle_2026-10-31.md) | Ratatosk_SpawnAnimatedParticle (081FC26C): exact match | #matching #ratatosk #compiler #combine #jump2 #flow #dead-code | 9 |
| [notes/opus-resolve-damage_2026-10-31.md](../notes/opus-resolve-damage_2026-10-31.md) | SceneActorReaction_ResolveDamage (08135F70): exact match | #matching #scene-actors #damage #compiler #reload #jump2 #cross-jump | 5 |
| [notes/opus-scene-projectile-pool_2026-10-31.md](../notes/opus-scene-projectile-pool_2026-10-31.md) | SceneProjectile_UpdatePool (081FCA44): exact match | #matching #scene-projectile #ratatosk #compiler #loop #giv #inline #jump2 #cross-jump | 9 |
| [notes/opus-skeleton-rise-recovery_2026-11-01.md](../notes/opus-skeleton-rise-recovery_2026-11-01.md) | sub_080BF0E4 (Skeleton rise and recovery): holdout, allocation order | #matching #skeleton #global-alloc #priority #pre #stack-slots #holdout | 7 |
| [notes/opus-storage-equipment-slots_2026-11-01.md](../notes/opus-storage-equipment-slots_2026-11-01.md) | Storage_RefreshEquipmentSlots (081BE504): matched without pins | #matching #loop-reversal #goto #debug-g #addressof #twin | 5 |
| [notes/opus-timed-effect-manager_2026-10-31.md](../notes/opus-timed-effect-manager_2026-10-31.md) | TimedEffect_UpdateManager (081DA3D8): exact match | #matching #timed-effect #compiler #global-alloc #caller-save #cse #abi | 7 |
| [notes/orbit-background_2026-10-14.md](../notes/orbit-background_2026-10-14.md) | Orbit-positioned background controller |  | 4 |
| [notes/orbit-number-display_2026-10-14.md](../notes/orbit-number-display_2026-10-14.md) | Rotating contact actor and floating numbers, October 14 | *#actors* | 7 |
| [notes/orbiting_particles_2026-10-18.md](../notes/orbiting_particles_2026-10-18.md) | Orbiting particles unit consolidation (2026-10-18) | #particles #types #matching | 3 |
| [notes/outcome-audit_2026-12-06.md](../notes/outcome-audit_2026-12-06.md) | Audit of the reviewed outcomes added on 2026-12-06 | #port #coverage #audit | 43 |
| [notes/outcome-fixes_2026-12-06.md](../notes/outcome-fixes_2026-12-06.md) | Outcome fixes after the reviewed-outcome audit (2026-12-06) | #port #coverage #audit | 12 |
| [notes/paired-procedure-staging_2026-12-02.md](../notes/paired-procedure-staging_2026-12-02.md) | Paired GCL procedure staging | #port #coverage #tooling #scripts | 38 |
| [notes/palette-level-transitions_2026-10-18.md](../notes/palette-level-transitions_2026-10-18.md) | Palette level transitions unit (2026-10-18) | #palette #mosaic #unit-consolidation | 3 |
| [notes/parameterized-motion-pool_2026-10-14.md](../notes/parameterized-motion-pool_2026-10-14.md) | Parameterized motion pool, 080454C0–08045A20 |  | 5 |
| [notes/phase3-dp-bosses_2026-11-13.md](../notes/phase3-dp-bosses_2026-11-13.md) | Bosses, Player and Engine core phase 3 results | #matching #phase3 #bosses #player #tooling | 4 |
| [notes/phase3-dp-field-b_2026-11-13.md](../notes/phase3-dp-field-b_2026-11-13.md) | Field objects and hazards: dp-field-b run | #phase3 #actors #particles #animation #tools | 4 |
| [notes/phase3-holdouts.md](../notes/phase3-holdouts.md) | Phase 3 holdouts | #matching #phase3 #holdouts | 369 |
| [notes/photos_2026-12-12.md](../notes/photos_2026-12-12.md) | Kid's missing photo conversation | *#text* | 3 |
| [notes/pile-driver-rise_2026-12-12.md](../notes/pile-driver-rise_2026-12-12.md) | The pile driver rig's three hover outcomes | #objects #matching #compiler #concessions | 4 |
| [notes/pilot-bosses_2026-12-02.md](../notes/pilot-bosses_2026-12-02.md) | Sabata's repeated sun lure and Nidhoggr's defeat | #port #coverage #nidhoggr #sabata #play | 11 |
| [notes/pilot-continuous_2026-12-06.md](../notes/pilot-continuous_2026-12-06.md) | Continuous pilot playthrough from New Game | #tooling #port #coverage #pilot #play #sealed-prison #san-miguel | 38 |
| [notes/pilot-continuous_2026-12-07.md](../notes/pilot-continuous_2026-12-07.md) | Continuous pilot playthrough, continued (lanes `claude/wk-pilot-h`, `-i`, `-j`) | #tooling #port #coverage #pilot #play #ancient-tree #coffin | 44 |
| [notes/pilot-continuous_2026-12-09.md](../notes/pilot-continuous_2026-12-09.md) | Continuous pilot playthrough, story 74 onward (lane `claude/wk-pilot-l`) | #tooling #port #coverage #pilot #play #ancient-tree | 11 |
| [notes/pilot-coverage_2026-12-02.md](../notes/pilot-coverage_2026-12-02.md) | Lane 6 pilot coverage and first attempts | #tooling #port #coverage #play #ghoul #white-forest | 2 |
| [notes/pilot-haiku.md](../notes/pilot-haiku.md) | pilot-haiku notes |  | 1 |
| [notes/pilot-sabata_2026-12-02.md](../notes/pilot-sabata_2026-12-02.md) | Sabata's sunlit lunge | #tooling #port #coverage #sabata | 1 |
| [notes/pilot-sonnet.md](../notes/pilot-sonnet.md) | pilot-sonnet.md |  | 0 |
| [notes/pilot_2026-12-01.md](../notes/pilot_2026-12-01.md) | Pilot sessions from the story bank | #tooling #port #coverage #hresvelgr #coffin #white-forest | 6 |
| [notes/pilot_2026-12-06.md](../notes/pilot_2026-12-06.md) | Pilot session 2026-12-06 | #tooling #port #coverage #pilot #white-forest #armor | 28 |
| [notes/plainprobe_2026-11-27.md](../notes/plainprobe_2026-11-27.md) | Plain flag and local-constant probes | #compiler #phase3 #tooling | 73 |
| [notes/play-targets_2026-12-07.md](../notes/play-targets_2026-12-07.md) | Play targets: what the game must do to run each live function (wk-targets, 2026-12-07) | *#tooling* | 9 |
| [notes/play10_2026-12-09.md](../notes/play10_2026-12-09.md) | Lane play10: ordinary-input recipes for open functions (successor of play9) | #port #coverage #pilot #recipes | 16 |
| [notes/play11_2026-12-09.md](../notes/play11_2026-12-09.md) | Lane play11: ordinary-input recipes for open functions (successor of play10) | #port #coverage #pilot #recipes | 14 |
| [notes/play12_2026-12-09.md](../notes/play12_2026-12-09.md) | Lane play12: ordinary-input recipes for open functions (successor of play11) | #port #coverage #pilot #recipes | 13 |
| [notes/play13_2026-12-09.md](../notes/play13_2026-12-09.md) | Lane play13: ordinary-input recipes for open functions (successor of play12) | #port #coverage #pilot #recipes #deadcode | 11 |
| [notes/play14_2026-12-09.md](../notes/play14_2026-12-09.md) | Lane play14: ordinary-input recipes for open functions (successor of play13) | #port #coverage #pilot #recipes #deadcode | 11 |
| [notes/play15_2026-12-09.md](../notes/play15_2026-12-09.md) | Lane play15: ordinary-input recipes for open functions (successor of play14) | #port #coverage #pilot #recipes #deadcode | 13 |
| [notes/play16_2026-12-09.md](../notes/play16_2026-12-09.md) | Lane play16: ordinary-input recipes for open functions (successor of play15) | #port #coverage #pilot #recipes #deadcode | 15 |
| [notes/play17_2026-12-09.md](../notes/play17_2026-12-09.md) | Lane play17: ordinary-input recipes for open functions (successor of play16) | #port #coverage #pilot #recipes #deadcode | 14 |
| [notes/play18_2026-12-09.md](../notes/play18_2026-12-09.md) | Lane play18: ordinary-input recipes for open functions (successor of play17) | #port #coverage #pilot #recipes #deadcode | 15 |
| [notes/play19_2026-12-09.md](../notes/play19_2026-12-09.md) | Lane play19: ordinary-input recipes for open functions (successor of play18) | #port #coverage #pilot #recipes #deadcode | 12 |
| [notes/play20_2026-12-10.md](../notes/play20_2026-12-10.md) | Lane play20: ordinary-input recipes for open functions (successor of play19) | #port #coverage #pilot #recipes #deadcode | 12 |
| [notes/play21_2026-12-10.md](../notes/play21_2026-12-10.md) | Lane play21: ordinary-input recipes for open functions (successor of play20) | #port #coverage #pilot #recipes #deadcode | 13 |
| [notes/play22_2026-12-10.md](../notes/play22_2026-12-10.md) | Lane play22: ordinary-input recipes for open functions (successor of play21) | #port #coverage #pilot #recipes #deadcode | 22 |
| [notes/play23_2026-12-10.md](../notes/play23_2026-12-10.md) | Lane play23: the Sword and Axe routes (successor of play22) | #port #coverage #pilot #recipes | 9 |
| [notes/play24_2026-12-10.md](../notes/play24_2026-12-10.md) | Lane play24: the green key and the Sword (successor of play23) | #port #coverage #pilot #recipes | 18 |
| [notes/play25_2026-12-10.md](../notes/play25_2026-12-10.md) | Lane play25: Skeletons, Ivy and the Sword's exit (successor of play24) | #port #coverage #pilot #recipes | 14 |
| [notes/play26_2026-12-10.md](../notes/play26_2026-12-10.md) | Lane play26: the Ivy grab (successor of play25) | #port #coverage #pilot #recipes | 8 |
| [notes/play27_2026-12-10.md](../notes/play27_2026-12-10.md) | Lane play27: Ratatosk's cutscene commands and the Nidhoggr deck (successor of play26) | #port #coverage #pilot #recipes | 21 |
| [notes/play28_2026-12-10.md](../notes/play28_2026-12-10.md) | play28 (2026-12-10): Nidhoggr remainder, Armor group |  | 8 |
| [notes/play29_2026-12-10.md](../notes/play29_2026-12-10.md) | play29 (2026-12-10): the Flame Armor's scatter walk, Armor kinds 10/14/15, remaining groups | #port #coverage #pilot #recipes #deadcode | 10 |
| [notes/play9_2026-12-09.md](../notes/play9_2026-12-09.md) | Lane play9: new ordinary-input recipes for open functions | #port #coverage #pilot #recipes | 11 |
| [notes/player-clone-fill_2026-11-13.md](../notes/player-clone-fill_2026-11-13.md) | Player clone fill-local cleanup | #matching #actors #animation | 2 |
| [notes/player-cue-cleanup_2026-10-30.md](../notes/player-cue-cleanup_2026-10-30.md) | Player cue cleanup — 2026-10-30 | #matching #player #cue #structs #compiler #data #studio | 12 |
| [notes/player-vitals_2026-12-12.md](../notes/player-vitals_2026-12-12.md) | The number over the player's head | #player #contact #damage #port #studio #0815E1F0 #0815E8A4 #0813B6D2 | 3 |
| [notes/player_3.md](../notes/player_3.md) | Player 3 unit consolidation | #player #matching #types | 7 |
| [notes/playing_source_2026-12-12.md](../notes/playing_source_2026-12-12.md) | Following a button from the controller to the save | #input #game-state #player #coffin-bike #inventory #actors #matching #compiler #port | 6 |
| [notes/port-coverage-link-hardware_2026-12-02.md](../notes/port-coverage-link-hardware_2026-12-02.md) | Link menus, adapter setup, and cartridge inputs | #port #coverage #link #wireless #hardware #tooling | 34 |
| [notes/port-coverage-movies_2026-12-02.md](../notes/port-coverage-movies_2026-12-02.md) | Reviewed outcomes for the recorded port movies | #port #coverage #tooling #menu #hardware | 16 |
| [notes/port-coverage-strict_2026-12-01.md](../notes/port-coverage-strict_2026-12-01.md) | Strict source port coverage | #port #coverage #tooling #scripts #actors | 16 |
| [notes/port-coverage_2026-12-01.md](../notes/port-coverage_2026-12-01.md) | Source port coverage baseline | #port #coverage #tooling #scripts #actors | 5 |
| [notes/port-differences-2_2026-12-06.md](../notes/port-differences-2_2026-12-06.md) | Port versus ROM differences, part 2 (soft reset, command results), 2026-12-06 | #port #coverage #ubfix #rfu | 9 |
| [notes/port-differences-3_2026-12-06.md](../notes/port-differences-3_2026-12-06.md) | Port versus ROM differences, part 3 (wild pointers), 2026-12-06 | #port #coverage #bios | 16 |
| [notes/port-differences-4_2026-12-06.md](../notes/port-differences-4_2026-12-06.md) | Port versus ROM differences, part 4 (ARM arithmetic, clock), 2026-12-06 | #port #coverage #bios #rtc | 13 |
| [notes/port-differences-5_2026-12-06.md](../notes/port-differences-5_2026-12-06.md) | Port versus ROM differences, part 5 (lag VBlanks, conversions, layouts), 2026-12-06 | #port #coverage #timing #layout | 11 |
| [notes/port-differences-6_2026-12-06.md](../notes/port-differences-6_2026-12-06.md) | Port versus ROM differences, part 6 (sun sensor, RTC faults, link panels, lag scan), 2026-12-06 | #port #coverage #timing #solar #rtc #link | 17 |
| [notes/port-differences-7_2026-12-06.md](../notes/port-differences-7_2026-12-06.md) | Port versus ROM differences, part 7 (nested solar interrupts, the entered-without-agreement six), 2026-12-06 | #port #coverage #timing #solar | 15 |
| [notes/port-differences-8_2026-12-07.md](../notes/port-differences-8_2026-12-07.md) | Port versus ROM differences, part 8 (solar schedules for every recipe, nest depth, access order), 2026-12-07 | #port #coverage #timing #solar | 16 |
| [notes/port-differences_2026-12-06.md](../notes/port-differences_2026-12-06.md) | Port versus ROM differences, 2026-12-06 | #port #coverage #ubfix | 11 |
| [notes/port-reachability-sample_2026-12-01.md](../notes/port-reachability-sample_2026-12-01.md) | December 1 port reachability sample | #port #coverage #tooling #scripts | 64 |
| [notes/portcheck_2026-12-13.md](../notes/portcheck_2026-12-13.md) | Port check of batch 144 on main, 2026-12-13 | #port #coverage #verification | 8 |
| [notes/portcov-verifier-review_2026-12-02.md](../notes/portcov-verifier-review_2026-12-02.md) | An edited battery receives ordinary coverage credit | #port #coverage #tooling | 6 |
| [notes/projected-display_2026-10-14.md](../notes/projected-display_2026-10-14.md) | Five-entry projected display, 08045A20–08045D18 | *#animation #assets* | 4 |
| [notes/proximity-emitter_2026-10-14.md](../notes/proximity-emitter_2026-10-14.md) | Proximity emitter, 08051A3C–08052130 | *#particles* | 3 |
| [notes/proximity-icon_2026-10-14.md](../notes/proximity-icon_2026-10-14.md) | Player-proximity keyframe icon |  | 2 |
| [notes/push20-astra-e013c.md](../notes/push20-astra-e013c.md) | Push20 Astra 081E013C escalation |  | 2 |
| [notes/push20-high-last.md](../notes/push20-high-last.md) | Final high short pass |  | 1 |
| [notes/push20-high.md](../notes/push20-high.md) | Push20 high worker |  | 7 |
| [notes/push20-low.md](../notes/push20-low.md) | Push20 low range |  | 14 |
| [notes/push20-mid.md](../notes/push20-mid.md) | Push20 mid-range worker | *#text* | 10 |
| [notes/push20-root.md](../notes/push20-root.md) | Push toward 20%: parent matches |  | 8 |
| [notes/raw-battery_2026-12-06.md](../notes/raw-battery_2026-12-06.md) | Raw-battery re-takes of the edited pilot recipes (wk-battery), 2026-12-06 | #port #coverage #pilot | 16 |
| [notes/read-actorbase_2026-12-13.md](../notes/read-actorbase_2026-12-13.md) | Readability lane read-actorbase: the scene actor base members, 2026-12-13 | #readability #scene-actors #monsters #bosses #structs | 14 |
| [notes/read-helpers_2026-12-13.md](../notes/read-helpers_2026-12-13.md) | Readability lane read-helpers, 2026-12-13 | #readability #phase3 #helpers | 11 |
| [notes/read-monsters2_2026-12-14.md](../notes/read-monsters2_2026-12-14.md) | Lane read-monsters2, 2026-12-14 | *#scene* | 10 |
| [notes/read-monsters_2026-12-13.md](../notes/read-monsters_2026-12-13.md) | Readability lane read-monsters (`src/monsters/`), 2026-12-13 | #readability #monsters #structs #armor | 69 |
| [notes/read-npc_2026-12-14.md](../notes/read-npc_2026-12-14.md) | Lane read-npc (2026-12-13/14): src/npc readability | #npc #actors #process | 4 |
| [notes/read-player_2026-12-14.md](../notes/read-player_2026-12-14.md) | read-player, 2026-12-14 | *#scene #tooling* | 10 |
| [notes/read-scene2_2026-12-14.md](../notes/read-scene2_2026-12-14.md) | Lane read-scene2, 2026-12-14 | *#scene* | 5 |
| [notes/read-scene_2026-12-13.md](../notes/read-scene_2026-12-13.md) | Lane read-scene, 2026-12-13 | *#scene* | 6 |
| [notes/read-ui_2026-12-14.md](../notes/read-ui_2026-12-14.md) | read-ui: structures, names and a subsystem doc for src/ui (2026-12-14) | #readability #ui #shop #title #structs | 5 |
| [notes/readability-census_2026-12-13.md](../notes/readability-census_2026-12-13.md) | Readability census, 2026-12-13 | #process #phase3 #review #tooling | 12 |
| [notes/real-scene-fixtures_2026-12-02.md](../notes/real-scene-fixtures_2026-12-02.md) | Real-scene port coverage fixtures | #port #coverage #scripts #actors #menu | 44 |
| [notes/recipes-a_2026-12-07.md](../notes/recipes-a_2026-12-07.md) | Coffin Bike recipes: samples that show each credited function's effect, 2026-12-07 | #port #coverage #audit | 11 |
| [notes/recipes-b_2026-12-07.md](../notes/recipes-b_2026-12-07.md) | Recipe fixes for three failed re-reviews, 2026-12-07 (wk-recipes-b) | #port #coverage #audit | 8 |
| [notes/recipes-c_2026-12-07.md](../notes/recipes-c_2026-12-07.md) | Coffin Bike recipes: a rejected mine spawn, 2026-12-07 | #port #coverage #audit | 6 |
| [notes/region-actor-behavior-round9.md](../notes/region-actor-behavior-round9.md) | IceBoulder_UpdateBehaviorAnimation | *#animation #assets* | 0 |
| [notes/registry-actor-loop_2026-12-12.md](../notes/registry-actor-loop_2026-12-12.md) | Why a normal registry loop can emit the original bytes | #scene-actors #matching #compiler #concessions | 7 |
| [notes/registry-callback-updater_2026-11-01.md](../notes/registry-callback-updater_2026-11-01.md) | SceneActorRegistry_UpdateActors | *#particles* | 2 |
| [notes/registry-date_2026-12-12.md](../notes/registry-date_2026-12-12.md) | The date after the actor registry | #actors #data #comparison #scripts #gcx #boktai1 #boktai2 | 4 |
| [notes/registry-particle-burst.md](../notes/registry-particle-burst.md) | Registry update and contact particles | #scene-actors #matching | 0 |
| [notes/registry_terrain_reactions.md](../notes/registry_terrain_reactions.md) | Registered actor terrain reactions | #matching #scene-actors | 0 |
| [notes/repeated-effect_2026-10-14.md](../notes/repeated-effect_2026-10-14.md) | Contiguous repeated effect cohort (Sol, 2026-10-14) |  | 5 |
| [notes/rereview10_2026-12-09.md](../notes/rereview10_2026-12-09.md) | Re-review 10, 2026-12-09: the three play10 recipes, six dead-code rows, the pilot symbol | #port #coverage #review #deadcode #pilot | 9 |
| [notes/rereview2_2026-12-07.md](../notes/rereview2_2026-12-07.md) | Second re-review of the four Coffin Bike recipes, 2026-12-07 | #port #coverage #audit | 7 |
| [notes/rereview3_2026-12-07.md](../notes/rereview3_2026-12-07.md) | Third review of three rewritten recipes, 2026-12-07 | #port #coverage #audit | 6 |
| [notes/rereview4_2026-12-07.md](../notes/rereview4_2026-12-07.md) | Fourth review: eleven recipes edited after the 2026-12-06 audit, 2026-12-07 | #port #coverage #audit | 4 |
| [notes/rereview5_2026-12-07.md](../notes/rereview5_2026-12-07.md) | Re-review 5, 2026-12-07: reachability-coffin-bike-mine | *#tooling #process* | 2 |
| [notes/rereview6_2026-12-07.md](../notes/rereview6_2026-12-07.md) | Re-review 6, 2026-12-07: notShown passes and eeprom-save | *#hardware #process* | 2 |
| [notes/rereview7_2026-12-09.md](../notes/rereview7_2026-12-09.md) | Re-review 7, 2026-12-09: recipes changed by recorded timing, and a sample audit | *#tooling #process* | 8 |
| [notes/rereview8_2026-12-09.md](../notes/rereview8_2026-12-09.md) | Re-review 8, 2026-12-09: the diff9 recipes, four withheld functions, and one lint rewrite | #port #coverage #review | 9 |
| [notes/rereview9_2026-12-09.md](../notes/rereview9_2026-12-09.md) | Re-review 9, 2026-12-09: the four play9 recipes | #port #coverage #review | 7 |
| [notes/rereview_2026-12-07.md](../notes/rereview_2026-12-07.md) | Re-review of nine needs-re-review recipes, 2026-12-07 | #port #coverage #audit | 5 |
| [notes/research-handoff-2026-10-23.md](../notes/research-handoff-2026-10-23.md) | Research handoff: making matching cheaper (2026-10-23) | *#matching #process* | 7 |
| [notes/resource-station_2026-10-14.md](../notes/resource-station_2026-10-14.md) | Stored-resource station (Sol, 2026-10-14) | *#assets #tooling* | 3 |
| [notes/reviewed-outcomes-auto_2026-12-06.md](../notes/reviewed-outcomes-auto_2026-12-06.md) | Reviewed outcomes for the `auto/` movies (2026-12-06) | *#process* | 29 |
| [notes/reviewed-outcomes-bank_2026-12-06.md](../notes/reviewed-outcomes-bank_2026-12-06.md) | Reviewed outcomes for the bank smoke and checkpoint movies | #port #coverage | 18 |
| [notes/reward_tables_2026-12-12.md](../notes/reward_tables_2026-12-12.md) | Following a chest back to its reward | *#scripts* | 8 |
| [notes/rewrites_2026-12-06.md](../notes/rewrites_2026-12-06.md) | Whole-function rewrites (2026-12-06, branch `claude/wk-rewrite1`) |  | 18 |
| [notes/rodata2_2026-12-09.md](../notes/rodata2_2026-12-09.md) | Unit-owned rodata, lane rodata2 (2026-12-09) |  | 13 |
| [notes/rodata3_2026-12-09.md](../notes/rodata3_2026-12-09.md) | Unit-owned rodata, lane rodata3 (2026-12-09) | *#tooling* | 4 |
| [notes/rodata4_2026-12-09.md](../notes/rodata4_2026-12-09.md) | Unit-owned rodata, lane rodata4 (2026-12-09) | *#tooling* | 6 |
| [notes/rodata5_2026-12-09.md](../notes/rodata5_2026-12-09.md) | Unit-owned data, lane rodata5 (2026-12-09) | *#tooling* | 6 |
| [notes/rodata6_2026-12-09.md](../notes/rodata6_2026-12-09.md) | Original source-file boundaries, lane rodata6 (2026-12-09) | *#assets #tooling* | 8 |
| [notes/room-5717_2026-12-12.md](../notes/room-5717_2026-12-12.md) | A door in Dark Castle that needs an area element | #port #studio #gcl #entrance #5717 #5718 #0809C91C #0809C2D8 #0809CB58 | 3 |
| [notes/room-actor-layout_2026-11-15.md](../notes/room-actor-layout_2026-11-15.md) | The registry actor base: merged layout (2026-11-15) | #object-model #structs #actors #registry #enemies | 10 |
| [notes/root-batch6.md](../notes/root-batch6.md) | Main-thread batch 6 evidence | *#scene #hardware #tooling* | 2 |
| [notes/round1-luna-a.md](../notes/round1-luna-a.md) | Luna A production round |  | 2 |
| [notes/round1-luna-b.md](../notes/round1-luna-b.md) | Production matching round 1 — Luna B | *#matching* | 1 |
| [notes/round1-sol.md](../notes/round1-sol.md) | Production matching round 1 — Sol | *#matching* | 4 |
| [notes/round10b-fan-cannon.md](../notes/round10b-fan-cannon.md) | WindCannon_UpdateActive (08209704) | #matching #fan-cannon #rng #gcse #register-allocation | 1 |
| [notes/round10b-skeleton-rise.md](../notes/round10b-skeleton-rise.md) | Skeleton_UpdateRiseRecovery (080BF0E4) | #matching #skeleton #global-alloc #pre #stack-slots | 1 |
| [notes/round11-c-holdouts.md](../notes/round11-c-holdouts.md) | Round 11-C holdouts |  | 64 |
| [notes/round11-d-holdouts.md](../notes/round11-d-holdouts.md) | Round 11 package D holdouts |  | 23 |
| [notes/round13-batch1_2026-11-16.md](../notes/round13-batch1_2026-11-16.md) | Round 13, batch 1: eight concessions removed | #matching #depin #compiler #round13 | 5 |
| [notes/round13-batch2_2026-11-16.md](../notes/round13-batch2_2026-11-16.md) | Round 13, batch 2: six more concessions removed | #matching #depin #compiler #round13 | 5 |
| [notes/round13-batch3_2026-11-17.md](../notes/round13-batch3_2026-11-17.md) | Round 13, batch 3: eight more concessions removed | #matching #depin #compiler #round13 | 6 |
| [notes/round13-batch4_2026-11-17.md](../notes/round13-batch4_2026-11-17.md) | Round 13, batch 4: seven more concessions removed | #matching #depin #compiler #round13 | 5 |
| [notes/round13-batch5_2026-11-17.md](../notes/round13-batch5_2026-11-17.md) | Round 13 complete: all 36 concessions removed | #matching #depin #compiler #round13 | 7 |
| [notes/round14-accepted-zero-diagnostics.md](../notes/round14-accepted-zero-diagnostics.md) | Round 14: discard zero proofs from rejected combine attempts |  | 3 |
| [notes/round14-address-expressions_2026-11-16.md](../notes/round14-address-expressions_2026-11-16.md) | Round 14: address-expression cleanup checkpoint | #round14 #concessions #matching | 7 |
| [notes/round14-address-followup_2026-11-16.md](../notes/round14-address-followup_2026-11-16.md) | Round 14: address-expression follow-up and open families | #round14 #matching #concessions #cleanup | 10 |
| [notes/round14-animation-constant-review.md](../notes/round14-animation-constant-review.md) | Round 14: bounded animation constant-local pass | #round14 #concessions #matching | 4 |
| [notes/round14-animation-status-paths.md](../notes/round14-animation-status-paths.md) | Round 14: actor animation fields and the sequence-command holdout | #matching #animation #concessions #input | 9 |
| [notes/round14-batch1_2026-11-16.md](../notes/round14-batch1_2026-11-16.md) | Round 14 batch 1: ordinary fields and task state | #round14 #matching #compiler #concessions #object-model | 7 |
| [notes/round14-batch2_2026-11-16.md](../notes/round14-batch2_2026-11-16.md) | Boktai 3 round 14 — checkpoint 2 | #round14 #matching #concessions #tooling #cleanup | 9 |
| [notes/round14-batch3_2026-11-16.md](../notes/round14-batch3_2026-11-16.md) | Boktai 3 round 14 — checkpoint 3 | #round14 #matching #concessions #object-model #cleanup | 11 |
| [notes/round14-batch4_2026-11-16.md](../notes/round14-batch4_2026-11-16.md) | Boktai 3 round 14 — checkpoint 4 | #round14 #matching #concessions #object-model #cleanup | 16 |
| [notes/round14-constant-declaration-diagnostics.md](../notes/round14-constant-declaration-diagnostics.md) | Round 14: distinguish declarations from jumps and returns |  | 2 |
| [notes/round14-decimal-rendering_2026-11-16.md](../notes/round14-decimal-rendering_2026-11-16.md) | Round 14: decimal-rendering once-loop investigation | *#hud* | 5 |
| [notes/round14-downed-control_2026-11-16.md](../notes/round14-downed-control_2026-11-16.md) | Round 14: typed downed-state control transitions | #round14 #matching #once-loop #shared-types #checkpoint4 | 4 |
| [notes/round14-enemy-constant-locals.md](../notes/round14-enemy-constant-locals.md) | Round 14: bounded enemy constant-local pass | #round14 #concessions #matching | 9 |
| [notes/round14-feather-callback-interfaces_2026-11-16.md](../notes/round14-feather-callback-interfaces_2026-11-16.md) | Round 14 checkpoint 4: Feather callback interfaces |  | 10 |
| [notes/round14-fields-warning-review.md](../notes/round14-fields-warning-review.md) | Round 14: field-worker compiler-warning review | #round14 #concessions #matching | 10 |
| [notes/round14-flash-marker_2026-11-16.md](../notes/round14-flash-marker_2026-11-16.md) | Round 14: flash and interaction-marker once-loops |  | 6 |
| [notes/round14-input-camera-warning-audit_2026-11-16.md](../notes/round14-input-camera-warning-audit_2026-11-16.md) | Round 14: input, camera, and compiler-warning audit | #matching #round14 #concessions #input #camera #compiler | 8 |
| [notes/round14-libgcc-multiply-source.md](../notes/round14-libgcc-multiply-source.md) | Libgcc integer multiplication: source evidence | #matching #cleanup #round14 #libraries | 2 |
| [notes/round14-mechanical-constant-review.md](../notes/round14-mechanical-constant-review.md) | Round 14: direct constant values across the remaining source units |  | 3 |
| [notes/round14-numeric-traversal_2026-11-16.md](../notes/round14-numeric-traversal_2026-11-16.md) | Round 14: numeric traversal holdouts | #round14 #matching #once-loop #source-evidence #checkpoint4 | 4 |
| [notes/round14-once-loop-review_2026-11-16.md](../notes/round14-once-loop-review_2026-11-16.md) | Round 14: once-loop inventory and checkpoint-three source recovery | #round14 #matching #once-loop #source-recovery #cleanup | 11 |
| [notes/round14-palette-traversal_2026-11-16.md](../notes/round14-palette-traversal_2026-11-16.md) | Round 14: indexed palette-bank traversal | *#assets* | 4 |
| [notes/round14-placeholder-audit.md](../notes/round14-placeholder-audit.md) | Round 14: placeholder-name audit | #matching #actors #animation #tooling | 12 |
| [notes/round14-player-slots_2026-11-16.md](../notes/round14-player-slots_2026-11-16.md) | Round 14 checkpoint 4: player-slot ownership |  | 15 |
| [notes/round14-pool-cursor_2026-11-16.md](../notes/round14-pool-cursor_2026-11-16.md) | Round 14 checkpoint 4: indexed pool callbacks |  | 7 |
| [notes/round14-proved-zero-expansion-audit.md](../notes/round14-proved-zero-expansion-audit.md) | Round 14: proved-zero reports from compiler expansion intermediates | #matching #tooling #compiler #concessions | 9 |
| [notes/round14-random-draw-operation.md](../notes/round14-random-draw-operation.md) | Round 14: shared random-table draw operation | #round14 #matching #once-loop #random-table | 4 |
| [notes/round14-scoped-constant-review.md](../notes/round14-scoped-constant-review.md) | Round 14: independent block-local constants | #round14 #concessions #matching #cleanup | 4 |
| [notes/round14-state-union-review_2026-11-16.md](../notes/round14-state-union-review_2026-11-16.md) | Round 14: shared state operations and ordinary union alternatives | #round14 #matching #concessions #object-model #cleanup | 4 |
| [notes/round14-statement-expression-review.md](../notes/round14-statement-expression-review.md) | Round 14: remaining statement expressions | #matching #cleanup #round14 #compiler | 8 |
| [notes/round14-structural-followup_2026-11-16.md](../notes/round14-structural-followup_2026-11-16.md) | Round 14: structural follow-up | #round14 #matching #shared-operation #source-evidence #checkpoint4 | 4 |
| [notes/round14-sword-action_2026-11-16.md](../notes/round14-sword-action_2026-11-16.md) | Round 14: sword component action recovery | #round14 #matching #once-loop #shared-operation #checkpoint4 | 3 |
| [notes/round14-union-review.md](../notes/round14-union-review.md) | Round 14: separate unrelated values from two local unions | #round14 #concessions #local-union | 3 |
| [notes/round14-volatile-followon-audit.md](../notes/round14-volatile-followon-audit.md) | Round 14: remaining sequence views and background queue | #matching #animation #backgrounds #tooling | 9 |
| [notes/round14-volatile-known-zero.md](../notes/round14-volatile-known-zero.md) | Round 14: four further known-zero functions remain open | #round14 #concessions #matching | 7 |
| [notes/round14-volatile-stage2.md](../notes/round14-volatile-stage2.md) | Round 14: volatile cleanup and remaining compiler-dead sites | #round14 #concessions #matching | 8 |
| [notes/round14-volatile-view-audit.md](../notes/round14-volatile-view-audit.md) | Round 14: volatile-view audit and RFU field recovery | #matching #animation #wireless #tooling | 13 |
| [notes/round14-wrapper-cleanup.md](../notes/round14-wrapper-cleanup.md) | Round 14: object, trigger and palette wrapper cleanup | #round14 #concessions #matching | 5 |
| [notes/round15-priority-recovery.md](../notes/round15-priority-recovery.md) | Round 15 — priority source recovery | #matching #compiler #structs #phase3 #round15 | 30 |
| [notes/round15-union-review.md](../notes/round15-union-review.md) | Round 15 — union ownership review | #matching #structs #phase3 #round15 | 11 |
| [notes/round2-luna-a.md](../notes/round2-luna-a.md) | Luna A production round 2 |  | 2 |
| [notes/round2-luna-b.md](../notes/round2-luna-b.md) | Luna B production round 2 |  | 1 |
| [notes/round2-sol.md](../notes/round2-sol.md) | Sol production round 2 |  | 5 |
| [notes/round3-luna-a.md](../notes/round3-luna-a.md) | Luna A round 3 notes |  | 1 |
| [notes/round3-luna-b.md](../notes/round3-luna-b.md) | Luna B round 3 |  | 1 |
| [notes/round3-sol.md](../notes/round3-sol.md) | Sol production round 3 |  | 5 |
| [notes/round4-luna-b.md](../notes/round4-luna-b.md) | Round 4 — Luna B |  | 2 |
| [notes/round4-sol.md](../notes/round4-sol.md) | Sol production round 4 |  | 3 |
| [notes/round4-vanargand_2026-10-29.md](../notes/round4-vanargand_2026-10-29.md) | Vanargand initialization — exact ordinary C | #matching #vanargand #palette #motion-track #regalloc #081AE0C0 | 4 |
| [notes/round5-sol.md](../notes/round5-sol.md) | Sol production round 5 |  | 3 |
| [notes/round6-sol.md](../notes/round6-sol.md) | Production round 6 — Sol |  | 3 |
| [notes/round7-actor-command-tables_2026-10-30.md](../notes/round7-actor-command-tables_2026-10-30.md) | Round 7 actor command tables | #data #studio #monsters | 1 |
| [notes/round7-axe-body-contact_2026-10-30.md](../notes/round7-axe-body-contact_2026-10-30.md) | Axe body contact | #matching #monsters #axe #080F75C0 #080FA830 #080F79A8 | 2 |
| [notes/round7-axe-palette_2026-10-30.md](../notes/round7-axe-palette_2026-10-30.md) | Axe palette transition | #matching #monsters #axe #080FB744 | 1 |
| [notes/round7-ghoul-disc_2026-10-30.md](../notes/round7-ghoul-disc_2026-10-30.md) | Round 7: Ghoul disc states | #actors #matching | 2 |
| [notes/round7-monster-recovery_2026-10-30.md](../notes/round7-monster-recovery_2026-10-30.md) | Round 7: recovered work and continued monster matching | #matching #monsters #compiler #structs #tooling | 7 |
| [notes/round7-monsters-early_2026-10-30.md](../notes/round7-monsters-early_2026-10-30.md) | Round 7 early monster matches | #monsters #ghoul #matching | 11 |
| [notes/round7-particle-sample-addresses_2026-10-30.md](../notes/round7-particle-sample-addresses_2026-10-30.md) | Round 7: particle sample addresses | #actors #matching #rng | 2 |
| [notes/round7-sword-task-initializer_2026-10-30.md](../notes/round7-sword-task-initializer_2026-10-30.md) | Round 7: Sword task initialization | #matching #monsters #sword #080F67AC #scope | 2 |
| [notes/round7-tentacle-wander_2026-10-30.md](../notes/round7-tentacle-wander_2026-10-30.md) | Tentacle wander-route selection | #matching #monsters #tentacle #080A8904 | 1 |
| [notes/round7-vorn-defeat_2026-10-30.md](../notes/round7-vorn-defeat_2026-10-30.md) | Round 7: Vorn defeat completion | #matching #monsters #vorn #080AEE08 #scope | 3 |
| [notes/round8-armor-axis-decision.md](../notes/round8-armor-axis-decision.md) | Armor axis attack decision |  | 1 |
| [notes/round8-armor-layered-animation.md](../notes/round8-armor-layered-animation.md) | Armor layered animation | #matching #armor #compiler | 0 |
| [notes/round8-dog-init.md](../notes/round8-dog-init.md) | Dog_Init | #matching #dog #compiler #round8 | 1 |
| [notes/round8-effect-group-fade.md](../notes/round8-effect-group-fade.md) | EffectGroup_FadeFirstActive | #effects #matching #round8 | 0 |
| [notes/round8-feather-ground-scatter.md](../notes/round8-feather-ground-scatter.md) | FeatherEffectPool_SpawnGroundScatter | #matching #effects #compiler #round8 | 1 |
| [notes/round8-linked-effect-variant.md](../notes/round8-linked-effect-variant.md) | LinkedEffect_SetVariant | #matching #effects #compiler #round8 | 0 |
| [notes/round8-particle-sample-origin.md](../notes/round8-particle-sample-origin.md) | Particle sample address origin | #rng #matching #round8 | 2 |
| [notes/round8-player-clone-pool.md](../notes/round8-player-clone-pool.md) | PlayerClone_UpdatePool | #matching #player #compiler #round8 | 0 |
| [notes/round8-player-target-motion.md](../notes/round8-player-target-motion.md) | Player_UpdateTargetMotion | #matching #player #compiler #round8 | 0 |
| [notes/round8-projectile-impact-pair.md](../notes/round8-projectile-impact-pair.md) | Projectile_SpawnImpactPair | #matching #effects #compiler #round8 | 0 |
| [notes/round8-radial-burst.md](../notes/round8-radial-burst.md) | RadialBurstEffect_StartBurst | #matching #effects #compiler #round8 | 1 |
| [notes/round8-runtime-maps.md](../notes/round8-runtime-maps.md) | Runtime state and effect lookup tables | #ram #data #studio #matching #round8 | 2 |
| [notes/round8-scene-effect-messages.md](../notes/round8-scene-effect-messages.md) | Scene effect queue messages | #effects #projection #matching #round8 | 1 |
| [notes/round8-scene-target-begin-move.md](../notes/round8-scene-target-begin-move.md) | SceneTarget_BeginMove | #effects #projection #matching #round8 | 0 |
| [notes/round8-secondary-flicker-burst.md](../notes/round8-secondary-flicker-burst.md) | FlickerParticle_StartSecondaryBurst | #effects #round8 #matching | 1 |
| [notes/round8-sound-test.md](../notes/round8-sound-test.md) | Sound-test song lists | #sound #studio #data #matching #round8 | 1 |
| [notes/round8-spark-particle-spawn.md](../notes/round8-spark-particle-spawn.md) | SparkParticle_Spawn | #matching #effects #compiler #round8 | 0 |
| [notes/round8-spider-health-pins.md](../notes/round8-spider-health-pins.md) | Spider pursuit and health restore entry | #round8 #matching #compiler | 1 |
| [notes/round8-vanargand-part-impact.md](../notes/round8-vanargand-part-impact.md) | Vanargand_UpdatePartImpact | #matching #vanargand #compiler #round8 | 0 |
| [notes/round9-axe-cooldowns.md](../notes/round9-axe-cooldowns.md) | Axe cooldown thresholds | #axe #depin | 0 |
| [notes/round9-cardinal-recovery.md](../notes/round9-cardinal-recovery.md) | Cardinal recovery route at 0807AF94 | *#actors* | 1 |
| [notes/round9-contact-actors.md](../notes/round9-contact-actors.md) | Contact actors | #contact-swarm #matching | 1 |
| [notes/round9-contact-pool-start.md](../notes/round9-contact-pool-start.md) | round9-contact-pool-start.md |  | 0 |
| [notes/round9-contact-route-recovery.md](../notes/round9-contact-route-recovery.md) | Contact route recovery (080800A4) | #matching #scene-actors | 0 |
| [notes/round9-crow-animation.md](../notes/round9-crow-animation.md) | Crow profile animation | #crow #depin | 1 |
| [notes/round9-defeat-burst.md](../notes/round9-defeat-burst.md) | Defeat burst (08080494) | #scene-actors #matching | 1 |
| [notes/round9-ghost-control.md](../notes/round9-ghost-control.md) | Ghost controls | #ghost #depin | 0 |
| [notes/round9-lun-recovery.md](../notes/round9-lun-recovery.md) | Lun recovery | #lun #depin | 1 |
| [notes/round9-reaction-displacement.md](../notes/round9-reaction-displacement.md) | Reaction displacement (0808170C) | #matching #scene-actors | 1 |
| [notes/round9-reaction-motion-mode.md](../notes/round9-reaction-motion-mode.md) | Reaction motion mode (08080BE0) | #matching #scene-actors | 0 |
| [notes/round9-scene-pool.md](../notes/round9-scene-pool.md) | Scene pool | #scene-pool #nonmatching | 1 |
| [notes/round9-slime.md](../notes/round9-slime.md) | Slime callbacks | #slime #contact #depin | 1 |
| [notes/round9-spider-windup.md](../notes/round9-spider-windup.md) | Spider contact windup | #spider #depin | 0 |
| [notes/round9-stimulus-route.md](../notes/round9-stimulus-route.md) | Scene actor stimulus routing (0807F130) | #matching #scene-actors | 1 |
| [notes/round9-sword-orbit.md](../notes/round9-sword-orbit.md) | Sword orbit | #sword #depin | 1 |
| [notes/round9-tentacle-segment-animation.md](../notes/round9-tentacle-segment-animation.md) | Tentacle segment animation status | #monsters #matching #depin | 0 |
| [notes/round9-tentacle-spread.md](../notes/round9-tentacle-spread.md) | round9-tentacle-spread.md |  | 1 |
| [notes/round9-timed-reaction-burst.md](../notes/round9-timed-reaction-burst.md) | Timed reaction burst (08081C98) | #matching #scene-actors | 0 |
| [notes/round9-tracked-contact.md](../notes/round9-tracked-contact.md) | Tracked contact update (0807F81C) | #matching #scene-actors | 0 |
| [notes/round9-vorn-idle-facing.md](../notes/round9-vorn-idle-facing.md) | round9-vorn-idle-facing.md | *#animation* | 0 |
| [notes/round9b-081c0ce4.md](../notes/round9b-081c0ce4.md) | PlayStats_UpdateResults | #matching #round9b | 0 |
| [notes/round9b-081c6780.md](../notes/round9b-081c6780.md) | StoryCharacter_ProcessDirectionMessages | #matching #round9b | 0 |
| [notes/round9b-081ca490.md](../notes/round9b-081ca490.md) | State actor eight-way burst | #matching #state-actor #particles | 1 |
| [notes/round9b-081cbe30.md](../notes/round9b-081cbe30.md) | StoryCharacter_UpdateDelayedAttackEffect | #matching #round9b | 0 |
| [notes/round9b-081d7c68.md](../notes/round9b-081d7c68.md) | ProjectileTask_StartTerminalAnimation | #matching #round9b | 0 |
| [notes/round9b-081d8cf0.md](../notes/round9b-081d8cf0.md) | ProjectileTask_UpdateGrowingImpact | #matching #round9b | 0 |
| [notes/round9b-081d95f0.md](../notes/round9b-081d95f0.md) | ProjectileTask_UpdateExpandingImpact | #matching #round9b | 0 |
| [notes/round9b-081d9904.md](../notes/round9b-081d9904.md) | ProjectileTask_SpawnImpactChildren | #matching #round9b | 0 |
| [notes/round9b-bg-tilemap.md](../notes/round9b-bg-tilemap.md) | Background tilemap window | #matching #background #tilemap | 1 |
| [notes/round9b-npc-dispatch.md](../notes/round9b-npc-dispatch.md) | Scene NPC command dispatch | #matching #scene-actor #commands | 0 |
| [notes/round9b-npc-state-effect.md](../notes/round9b-npc-state-effect.md) | Scene NPC state effect | #matching #scene-actor #particles | 1 |
| [notes/s0.md](../notes/s0.md) | s0 notes | *#tooling* | 11 |
| [notes/s1.md](../notes/s1.md) | s1 notes | *#tooling* | 12 |
| [notes/s2.md](../notes/s2.md) | s2 notes (range 080C9844-0813B134) |  | 11 |
| [notes/s3.md](../notes/s3.md) | s3 notes |  | 18 |
| [notes/s4.md](../notes/s4.md) | s4 notes |  | 21 |
| [notes/s5.md](../notes/s5.md) | s5 notes | *#assets* | 13 |
| [notes/saved-position-marker_2026-10-14.md](../notes/saved-position-marker_2026-10-14.md) | Saved-position marker, 08053D8C–08054294 |  | 2 |
| [notes/scene-actor-apply-hit-response.md](../notes/scene-actor-apply-hit-response.md) | SceneActorReaction_ApplyHitResponse | *#actors #particles* | 1 |
| [notes/scene-actor-behavior-cleanup_2026-11-26.md](../notes/scene-actor-behavior-cleanup_2026-11-26.md) | Scene actor behavior cleanup | #matching #types #phase3 #scene | 3 |
| [notes/scene-actor-cleanup_2026-11-13.md](../notes/scene-actor-cleanup_2026-11-13.md) | Scene actor cleanup, 2026-11-13 | #actors #scene #matching | 7 |
| [notes/scene-actor-collider-contact_2026-11-01.md](../notes/scene-actor-collider-contact_2026-11-01.md) | scene-actor-collider-contact_2026-11-01.md | *#actors #scene* | 1 |
| [notes/scene-actor-components_2026-10-30.md](../notes/scene-actor-components_2026-10-30.md) | Canonical scene actor components | #ram #structs #monster #matching | 6 |
| [notes/scene-actor-contact-route-probe.md](../notes/scene-actor-contact-route-probe.md) | Contact route probe | #scene-actors #matching | 0 |
| [notes/scene-actor-control-cleanup_2026-11-26.md](../notes/scene-actor-control-cleanup_2026-11-26.md) | Scene actor control cleanup | #matching #types #phase3 #scene | 2 |
| [notes/scene-actor-defeat-burst_2026-11-01.md](../notes/scene-actor-defeat-burst_2026-11-01.md) | Defeat burst at 08080494 | #scene-actors #matching #compiler | 1 |
| [notes/scene-actor-evaluate-candidate.md](../notes/scene-actor-evaluate-candidate.md) | SceneActorContacts_EvaluateCandidate |  | 1 |
| [notes/scene-actor-groups_2026-10-30.md](../notes/scene-actor-groups_2026-10-30.md) | Canonical scene actor groups and routes | #structs #ram #monster #matching | 4 |
| [notes/scene-actor-placement-cleanup_2026-11-26.md](../notes/scene-actor-placement-cleanup_2026-11-26.md) | Scene actor placement cleanup | #matching #types #phase3 #scene | 2 |
| [notes/scene-actor-position-curve.md](../notes/scene-actor-position-curve.md) | Scene actor position curve | #scene-actors #matching | 0 |
| [notes/scene-actor-pursuit-recovery.md](../notes/scene-actor-pursuit-recovery.md) | Pursuit after contact release | #scene-actors #matching | 0 |
| [notes/scene-actor-recovery-route.md](../notes/scene-actor-recovery-route.md) | SceneActorRoute_TryRecoveryDetour | *#actors* | 1 |
| [notes/scene-actor-registry-cleanup_2026-11-26.md](../notes/scene-actor-registry-cleanup_2026-11-26.md) | Scene actor registry cleanup | #matching #types #phase3 #scene | 2 |
| [notes/scene-actor-retreat-route.md](../notes/scene-actor-retreat-route.md) | Scene actor retreat route | #scene-actors #terrain #matching | 0 |
| [notes/scene-actor-timed-burst_2026-11-01.md](../notes/scene-actor-timed-burst_2026-11-01.md) | Timed reaction burst | #scene-actor #matching #compiler | 1 |
| [notes/scene-actor-twenty_2026-10-12.md](../notes/scene-actor-twenty_2026-10-12.md) | Scene actors and dialogue: reaching 20% | *#actors #scene* | 3 |
| [notes/scene-actor-warning-cleanup_2026-11-20.md](../notes/scene-actor-warning-cleanup_2026-11-20.md) | Scene actor warning cleanup checkpoint | #scene-actors #phase3 #matching #0801E000 #080297E8 | 1 |
| [notes/scene-actors-second-half_2026-11-20.md](../notes/scene-actors-second-half_2026-11-20.md) | Scene actors and NPCs, second half | #scene #actors #matching #tooling | 2 |
| [notes/scene-arc-effects_2026-10-13.md](../notes/scene-arc-effects_2026-10-13.md) | Scene arc slots and projected ground effects (tentative) | *#scene* | 4 |
| [notes/scene-area-collision-camera-cleanup_2026-11-26.md](../notes/scene-area-collision-camera-cleanup_2026-11-26.md) | Scene area, collision, lifecycle, and camera cleanup | #matching #types #phase3 #scene #camera | 3 |
| [notes/scene-attachment-palette-pool-cleanup_2026-11-26.md](../notes/scene-attachment-palette-pool-cleanup_2026-11-26.md) | Scene attachment, palette, and pool cleanup | #matching #types #phase3 #scene | 2 |
| [notes/scene-camera-receiver-and-reaction-owner_2026-11-26.md](../notes/scene-camera-receiver-and-reaction-owner_2026-11-26.md) | Scene camera receiver and registered reaction owner | #matching #types #phase3 #scene #camera | 2 |
| [notes/scene-contact-pool-start_2026-11-01.md](../notes/scene-contact-pool-start_2026-11-01.md) | scene-contact-pool-start_2026-11-01.md | *#scene #assets* | 0 |
| [notes/scene-departure-display_2026-11-01.md](../notes/scene-departure-display_2026-11-01.md) | Scene departure display | *#scene* | 1 |
| [notes/scene-events_2026-12-12.md](../notes/scene-events_2026-12-12.md) | Scene starts that do not come from a door | *#scripts #scene* | 4 |
| [notes/scene-panel-background_2026-10-14.md](../notes/scene-panel-background_2026-10-14.md) | Scene panel background effects and overlay setup | *#scene #panel* | 2 |
| [notes/scene-panel-rig-states_2026-10-14.md](../notes/scene-panel-rig-states_2026-10-14.md) | Scene panel rig states and animation (tentative identities) | *#scene #panel #animation* | 6 |
| [notes/scene-panel-rig_2026-10-14.md](../notes/scene-panel-rig_2026-10-14.md) | Scene panel rig and contact/movement contracts (tentative) | *#scene #panel #assets* | 4 |
| [notes/scene-panel-schedule_2026-10-14.md](../notes/scene-panel-schedule_2026-10-14.md) | Scene panel scheduled actions (tentative) | *#scene #panel* | 2 |
| [notes/scene-panel-states_2026-10-14.md](../notes/scene-panel-states_2026-10-14.md) | Scene panel state and background controls (tentative) | *#scene #panel* | 2 |
| [notes/scene-pool-manager_2026-11-01.md](../notes/scene-pool-manager_2026-11-01.md) | scene-pool-manager_2026-11-01.md | *#scene* | 0 |
| [notes/scene-pool-states_2026-10-13.md](../notes/scene-pool-states_2026-10-13.md) | Scene pool state family: second contiguous batch | *#scene* | 6 |
| [notes/scene-pool_2026-10-13.md](../notes/scene-pool_2026-10-13.md) | Scene pool and actor controls, 0803CDF0–0803EE58 | *#actors #scene #tooling* | 5 |
| [notes/scene-reaction-cleanup_2026-11-26.md](../notes/scene-reaction-cleanup_2026-11-26.md) | Scene actor reaction cleanup | #matching #types #phase3 #scene | 3 |
| [notes/scene-shared-reaction-route-reset_2026-11-26.md](../notes/scene-shared-reaction-route-reset_2026-11-26.md) | Shared scene reaction route reset | #matching #types #phase3 #scene | 1 |
| [notes/scene-terrain-steering-return-cleanup_2026-11-26.md](../notes/scene-terrain-steering-return-cleanup_2026-11-26.md) | Terrain traps, steering, and attachment return | #matching #types #phase3 #scene #terrain | 2 |
| [notes/scene_actor_animation_route_walk.md](../notes/scene_actor_animation_route_walk.md) | Scene actor route walk | #matching #scene-actors | 0 |
| [notes/scene_actor_contact_candidates.md](../notes/scene_actor_contact_candidates.md) | Scene actor contact candidates | #matching #scene-actors | 1 |
| [notes/scene_body_owner_validation_2026-10-30.md](../notes/scene_body_owner_validation_2026-10-30.md) | SceneBody owner validation | #matching #compiler #structs #ram | 4 |
| [notes/scene_panel_control_and_lifecycle.md](../notes/scene_panel_control_and_lifecycle.md) | Scene panel control and lifecycle unit | #scene #panel #matching #types | 5 |
| [notes/scope-arm-pre_2026-12-12.md](../notes/scope-arm-pre_2026-12-12.md) | ARM sprite builder — tracing an earlier register exchange to a later argument | #compiler #matching #scope #arm #register-allocation #gcse #pre | 7 |
| [notes/scope-call-use_2026-12-12.md](../notes/scope-call-use_2026-12-12.md) | When an optional call changes register allocation | #compiler #matching #scope #tooling #otenko | 8 |
| [notes/scope-cse-copies_2026-12-12.md](../notes/scope-cse-copies_2026-12-12.md) | Finding the pass that removed a pre-call address | #compiler #matching #scope #tooling #hud #scripts #loan | 10 |
| [notes/scope-data_2026-12-12.md](../notes/scope-data_2026-12-12.md) | Distinguishing a source mismatch from a misplaced data reference | #compiler #matching #scope #tooling | 4 |
| [notes/scope-gaps_2026-12-06.md](../notes/scope-gaps_2026-12-06.md) | Scope gaps and wrapper macros, pass 4 (2026-12-06, branch `claude/wk-scope1`) | *#tooling* | 13 |
| [notes/scope-grouping_2026-12-12.md](../notes/scope-grouping_2026-12-12.md) | A frozen test of register and CSE diagnostics | #compiler #matching #scope #tooling | 10 |
| [notes/scope-inverse_2026-12-12.md](../notes/scope-inverse_2026-12-12.md) | Reading a field address or register rotation back into C | #matching #compiler #scope #tooling | 12 |
| [notes/scope-layout_2026-12-12.md](../notes/scope-layout_2026-12-12.md) | When two pointers to the same table compile differently | #scope #compiler #matching #ram | 8 |
| [notes/scope-pre-addresses_2026-12-12.md](../notes/scope-pre-addresses_2026-12-12.md) | A missing shared field address at a branch join | #compiler #scope #matching #phase3 | 10 |
| [notes/scope-throughput_2026-12-12.md](../notes/scope-throughput_2026-12-12.md) | Measuring a complete agbcc investigation | #matching #compiler #scope #tooling | 5 |
| [notes/script-entry-points_2026-10-16.md](../notes/script-entry-points_2026-10-16.md) | Script entry points, batches 1-9 (2026-10-16) | #scripts #text #actors #tooling | 24 |
| [notes/script-keyframe-pool_2026-10-14.md](../notes/script-keyframe-pool_2026-10-14.md) | Script keyframe pool | *#scripts* | 2 |
| [notes/script-selector-display_2026-10-14.md](../notes/script-selector-display_2026-10-14.md) | Script selector and shared display animation | *#scripts #animation* | 7 |
| [notes/script-utility_2026-10-14.md](../notes/script-utility_2026-10-14.md) | Script utility commands and reference ABI | *#scripts #inventory* | 3 |
| [notes/script_virtual_machine.md](../notes/script_virtual_machine.md) | Script virtual machine, merged unit | *#scripts* | 8 |
| [notes/selection_menu.md](../notes/selection_menu.md) | Selection menu unit (tentative) | #selection-menu #translation-unit #matching | 5 |
| [notes/serial-service-round9.md](../notes/serial-service-round9.md) | Serial_ServiceInterrupt |  | 1 |
| [notes/shake-icon-display_2026-10-14.md](../notes/shake-icon-display_2026-10-14.md) | Short-lived shaking keyframe icon |  | 2 |
| [notes/shared-monster-round4_2026-10-29.md](../notes/shared-monster-round4_2026-10-29.md) | Round 4: shared monster operations and five exact matches | #matching #scene-actor #monsters #golem #skeleton #ghoul #mummy #vanargand #compiler #tooling #080DA97C #0808B3EC #08078EE8 #081AE0C0 #080D2584 | 6 |
| [notes/singleton-slot7-recovery_2026-11-01.md](../notes/singleton-slot7-recovery_2026-11-01.md) | Slot-seven presentation | *#assets* | 1 |
| [notes/skeleton-cleanup_2026-11-13.md](../notes/skeleton-cleanup_2026-11-13.md) | Skeleton unit cleanup |  | 2 |
| [notes/skeleton-knocked-flight-round9.md](../notes/skeleton-knocked-flight-round9.md) | Skeleton_BeginKnockedFlight |  | 0 |
| [notes/skeleton-vorn-mummy-recovery_2026-11-26.md](../notes/skeleton-vorn-mummy-recovery_2026-11-26.md) | Skeleton, Vorn, and Mummy class recovery | #matching #types #phase3 #compiler | 17 |
| [notes/sol-family-push-2.md](../notes/sol-family-push-2.md) | Sol family push 2 |  | 3 |
| [notes/sol-family-push-3.md](../notes/sol-family-push-3.md) | Sol family push 3 |  | 8 |
| [notes/sol-family-push-4.md](../notes/sol-family-push-4.md) | Sol family push 4 |  | 2 |
| [notes/sol-family-push-5.md](../notes/sol-family-push-5.md) | Sol family push 5 | *#wireless #library* | 7 |
| [notes/sol-family-push-6.md](../notes/sol-family-push-6.md) | Sol family push 6 | *#wireless #library* | 3 |
| [notes/sol-family-push.md](../notes/sol-family-push.md) | Sol family push |  | 7 |
| [notes/solo-family_2026-10-09.md](../notes/solo-family_2026-10-09.md) | Solo family tranche, October 9 |  | 5 |
| [notes/sonnet-081EEECC-task.md](../notes/sonnet-081EEECC-task.md) | Task 081EEECC worker notes |  | 1 |
| [notes/sonnet-from-end-08241504.md](../notes/sonnet-from-end-08241504.md) | sub_0824261C (Player update by kind) — unfinished |  | 1 |
| [notes/source-layout_2026-11-25.md](../notes/source-layout_2026-11-25.md) | Source directory migration | #tooling #process | 2 |
| [notes/spiral-burst_2026-12-12.md](../notes/spiral-burst_2026-12-12.md) | SpiralBurst — a real particle layout and the lifetime of a table address | #matching #compiler #scope #effects #random | 5 |
| [notes/spread_shot_cleanup_draft.md](../notes/spread_shot_cleanup_draft.md) | Spread-shot cleanup and matching evidence | #matching #scene #particles #structs #compiler | 3 |
| [notes/sprite-unit-revisit_2026-11-13.md](../notes/sprite-unit-revisit_2026-11-13.md) | Sprite unit cleanup | #assets #animation #matching #process | 4 |
| [notes/srcfiles2_2026-12-09.md](../notes/srcfiles2_2026-12-09.md) | Code-side evidence for original source-file boundaries, lane srcfiles2 (2026-12-09) | *#tooling* | 8 |
| [notes/stage-icon-display_2026-10-14.md](../notes/stage-icon-display_2026-10-14.md) | Staged keyframe icon display |  | 3 |
| [notes/staged-actor-scenarios_2026-12-06.md](../notes/staged-actor-scenarios_2026-12-06.md) | Staged-on-both actor scenarios, 2026-12-06 | #port #coverage #testbench #ubfix | 10 |
| [notes/staged-effect_2026-10-14.md](../notes/staged-effect_2026-10-14.md) | Contiguous staged effect subsection (Sol, 2026-10-14) | *#tooling* | 4 |
| [notes/staged-frontier-10_2026-12-07.md](../notes/staged-frontier-10_2026-12-07.md) | Staged frontier, pass 10 (2026-12-07) | #port #coverage #items #dead-code | 8 |
| [notes/staged-frontier-11_2026-12-07.md](../notes/staged-frontier-11_2026-12-07.md) | Staged frontier, pass 11 (2026-12-07) | #port #coverage #items #password #pilot | 8 |
| [notes/staged-frontier-12_2026-12-07.md](../notes/staged-frontier-12_2026-12-07.md) | Staged frontier, pass 12 (2026-12-07) | #port #coverage #items #pilot #tooling | 8 |
| [notes/staged-frontier-13_2026-12-07.md](../notes/staged-frontier-13_2026-12-07.md) | Staged frontier, pass 13 (2026-12-07) | #port #coverage #pilot #monsters | 9 |
| [notes/staged-frontier-2_2026-12-06.md](../notes/staged-frontier-2_2026-12-06.md) | Staged-on-both recipes for the coverage frontier, second pass, 2026-12-06 | #port #coverage #scripts | 7 |
| [notes/staged-frontier-3_2026-12-06.md](../notes/staged-frontier-3_2026-12-06.md) | Staged-on-both recipes for the coverage frontier, third pass, 2026-12-06 | #port #coverage #scripts | 8 |
| [notes/staged-frontier-4_2026-12-06.md](../notes/staged-frontier-4_2026-12-06.md) | Coverage frontier by expected gain, fourth staged pass, 2026-12-06 | #port #coverage #scripts | 14 |
| [notes/staged-frontier-5_2026-12-06.md](../notes/staged-frontier-5_2026-12-06.md) | Coverage frontier by expected gain, fifth staged pass, 2026-12-06 | #port #coverage #scripts | 10 |
| [notes/staged-frontier-6_2026-12-06.md](../notes/staged-frontier-6_2026-12-06.md) | Coverage frontier by expected gain, sixth staged pass, 2026-12-06 | #port #coverage #scripts #bosses | 8 |
| [notes/staged-frontier-7_2026-12-06.md](../notes/staged-frontier-7_2026-12-06.md) | Coverage frontier, seventh staged pass: the entered-without-agreement group, 2026-12-06 | #port #coverage #scripts #audio | 10 |
| [notes/staged-frontier-8_2026-12-06.md](../notes/staged-frontier-8_2026-12-06.md) | Staged frontier, pass 8 (2026-12-06) | *#scene #particles* | 9 |
| [notes/staged-frontier-9_2026-12-06.md](../notes/staged-frontier-9_2026-12-06.md) | Staged frontier, pass 9 (2026-12-06) | *#scene #menu* | 9 |
| [notes/staged-frontier_2026-12-06.md](../notes/staged-frontier_2026-12-06.md) | Staged-on-both recipes for the coverage frontier, 2026-12-06 | #port #coverage #scripts #ubfix | 11 |
| [notes/storage-equipment-slots-round9.md](../notes/storage-equipment-slots-round9.md) | Storage_RefreshEquipmentSlots |  | 1 |
| [notes/structfamilies_2026-11-25.md](../notes/structfamilies_2026-11-25.md) | Private record recovery, 2026-11-25 | #tooling #matching #process | 6 |
| [notes/stubtest_2026-12-09.md](../notes/stubtest_2026-12-09.md) | Stub test, 2026-12-09: measuring whether a recipe shows a function | *#scene #tooling* | 65 |
| [notes/studio-check_2026-12-13.md](../notes/studio-check_2026-12-13.md) | Studio check: driving Play and edit, the agent link and The Missing Letter | #studio #port #mcp #play #showcase #letter #bike #smith #gear | 12 |
| [notes/studio-film_2026-12-12.md](../notes/studio-film_2026-12-12.md) | Playing from a picture in a cartridge recording |  | 5 |
| [notes/studio-hotreload_2026-12-13.md](../notes/studio-hotreload_2026-12-13.md) | Studio hot reload: C edits in the running game | #studio #port #mcp #play #hotreload #wasm | 9 |
| [notes/studio-pair_2026-12-13.md](../notes/studio-pair_2026-12-13.md) | Studio pair: an agent opens its own game | #studio #mcp #play #agent #atlas | 8 |
| [notes/studio_direction_2026-12-12.md](../notes/studio_direction_2026-12-12.md) | From a mark on the screen to a dodge the player can repeat | #studio #port #vanargand #player #contact #gcl #081B28D8 #081B5D8C #081AFB94 #0815E1F0 #0815E8A4 | 6 |
| [notes/sub_082392E8.md](../notes/sub_082392E8.md) | sub_082392E8.md | *#particles* | 1 |
| [notes/subsystem-run_2026-10-25.md](../notes/subsystem-run_2026-10-25.md) | Subsystem scope run, 2026-10-25/26 | #process #tooling #matching | 4 |
| [notes/subsystem-run_2026-10-27.md](../notes/subsystem-run_2026-10-27.md) | Subsystem scope run, 2026-10-27 | #process #tooling #matching #ram | 1 |
| [notes/sun_bridge_2026-12-12.md](../notes/sun_bridge_2026-12-12.md) | A one-frame fall on the Ancient Tree sun bridge |  | 6 |
| [notes/sword-script-kind.md](../notes/sword-script-kind.md) | Sword script kind | #monsters #matching | 0 |
| [notes/t77-first-difference_2026-12-02.md](../notes/t77-first-difference_2026-12-02.md) | t77 first difference comes from the implicit EEPROM | #port #coverage #hardware #tooling | 6 |
| [notes/tentacle-body-cleanup_2026-11-13.md](../notes/tentacle-body-cleanup_2026-11-13.md) | Tentacle body unit cleanup |  | 2 |
| [notes/terrain-footprint-round9.md](../notes/terrain-footprint-round9.md) | Terrain_MoveFootprint |  | 1 |
| [notes/testbench_2026-11-26.md](../notes/testbench_2026-11-26.md) | Source-port testbench and fixture findings | #tooling #scripts #actors #menu | 3 |
| [notes/tether-emission-palette_2026-10-14.md](../notes/tether-emission-palette_2026-10-14.md) | Tether actor emissions, palette and movement effects, October 14 | *#actors #tether #assets* | 8 |
| [notes/tether-initialization_2026-10-14.md](../notes/tether-initialization_2026-10-14.md) | Tether initialization, charge and flagged terrain | *#actors #tether* | 7 |
| [notes/tether-interaction_2026-10-14.md](../notes/tether-interaction_2026-10-14.md) | Tether actor entry, interaction and script controls | *#scripts #actors #tether* | 5 |
| [notes/tether-roaming-states_2026-10-14.md](../notes/tether-roaming-states_2026-10-14.md) | Tether roaming, recovery and lifecycle states | *#actors #tether* | 6 |
| [notes/tether-world-states_2026-10-14.md](../notes/tether-world-states_2026-10-14.md) | Tether world position, player boundary and state callbacks | *#actors #tether* | 6 |
| [notes/tether_actor.md](../notes/tether_actor.md) | Tether actor unit consolidation | #tether-actor #unit #matching #types | 5 |
| [notes/tile-trigger-press-round9.md](../notes/tile-trigger-press-round9.md) | FloorTrap_StepPress | *#assets* | 1 |
| [notes/tilemap-stream-columns-round9.md](../notes/tilemap-stream-columns-round9.md) | TilemapPanel_StreamColumns |  | 0 |
| [notes/uncounted-concessions_2026-11-16.md](../notes/uncounted-concessions_2026-11-16.md) | Steering C the concession scanner does not count (first sweep) | #concessions #phase3 #phase4 #tooling | 4 |
| [notes/unintended-behavior-catalog.md](../notes/unintended-behavior-catalog.md) | Boktai 3 unintended behavior catalog | #glitch #verification #clock #08228848 #08228928 | 6 |
| [notes/unit-context-sensitivity_2026-11-16.md](../notes/unit-context-sensitivity_2026-11-16.md) | Functions that match alone but not inside a unit | #units #selector-macros #scene-actors | 7 |
| [notes/unit-identities_2026-11-25.md](../notes/unit-identities_2026-11-25.md) | Unit identities from checkpoint replays | #actors #scene #assets #tooling | 85 |
| [notes/unreachable_2026-12-07.md](../notes/unreachable_2026-12-07.md) | Unreachable code, proven from the ROM (2026-12-07) | #port #coverage #dead-code #tooling | 32 |
| [notes/volatile-scene-link-list_2026-12-06.md](../notes/volatile-scene-link-list_2026-12-06.md) | The volatile `gSceneLinkList` in the two TargetRegistry_Register* functions (2026-12-06) | #matching #compiler #alias #holdout | 10 |
| [notes/volatile-typedef-scanner_2026-11-13.md](../notes/volatile-typedef-scanner_2026-11-13.md) | Volatile typedef detection in the concession scanner | #tooling #matching #progress | 2 |
| [notes/vorn-approach_2026-12-12.md](../notes/vorn-approach_2026-12-12.md) | How Vorn records an approach | #monsters #vorn #matching #compiler #scope | 3 |
| [notes/w0.md](../notes/w0.md) | w0 notes | *#tooling* | 5 |
| [notes/w1.md](../notes/w1.md) | w1 notes (range 0803CC90-0806FC64) |  | 2 |
| [notes/w2.md](../notes/w2.md) | w2.md | *#tooling* | 2 |
| [notes/w3.md](../notes/w3.md) | w3 notes | *#text #tooling* | 3 |
| [notes/w4.md](../notes/w4.md) | w4 notes | *#tooling* | 3 |
| [notes/w5.md](../notes/w5.md) | w5 notes |  | 2 |
| [notes/w6.md](../notes/w6.md) | w6 notes | *#tooling* | 2 |
| [notes/w7.md](../notes/w7.md) | w7.md | *#tooling* | 1 |
| [notes/weekend-run_2026-11-29.md](../notes/weekend-run_2026-11-29.md) | Weekend run report (2026-11-28 to 2026-11-29) | #process #phase3 #naturalize #autopilot | 5 |
| [notes/windows-wireless_2026-10-12.md](../notes/windows-wireless_2026-10-12.md) | Text windows, dialogue transitions and wireless controller | *#wireless #text* | 2 |
| [notes/wireless-controller_2026-10-12.md](../notes/wireless-controller_2026-10-12.md) | Wireless connection controller | *#inventory #wireless* | 4 |
| [notes/wireless-reloads_2026-12-12.md](../notes/wireless-reloads_2026-12-12.md) | How a discarded address affects two wireless draws | #matching #phase3 #compiler #scope #link #wireless #rng #08038170 #08038448 #0822E618 | 7 |
| [notes/wireless-tether_2026-10-14.md](../notes/wireless-tether_2026-10-14.md) | Wireless link indicator and tether actor, October 14 | *#actors #wireless #tether #assets* | 7 |
| [notes/wireless-warning-cleanup_2026-11-20.md](../notes/wireless-warning-cleanup_2026-11-20.md) | Wireless and result-game warning cleanup | #wireless #menu #actors #matching #tooling | 1 |
| [notes/wireless_game_items_and_display.md](../notes/wireless_game_items_and_display.md) | Wireless game items and display (tentative) | #wireless #matching #types | 6 |
| [notes/wrapper-macros-2_2026-12-06.md](../notes/wrapper-macros-2_2026-12-06.md) | One-statement wrapper macros, second pass (2026-12-06) | #matching #concessions #scope | 12 |
| [notes/wrapper-macros-3_2026-12-06.md](../notes/wrapper-macros-3_2026-12-06.md) | One-statement wrapper macros, third pass (2026-12-06) | #matching #concessions #scope | 9 |
| [notes/wrapper-macros_2026-12-06.md](../notes/wrapper-macros_2026-12-06.md) | One-statement wrapper macros (2026-12-06) | #matching #concessions | 7 |
