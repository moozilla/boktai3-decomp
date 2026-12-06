# Coverage frontier by expected gain, fourth staged pass, 2026-12-06

Tags: #port #coverage #scripts

Continues [the third pass](staged-frontier-3_2026-12-06.md) on branch `claude/wk-stage5`.
Verification as before: `nice -n 15 build/venv/bin/python tools/portcov/rebuild.py -j3
--entry-only --only 'REGEX'` (port pass, strict `portcov-v3` ROM match through the close, the
enforced controls, credit), new credit counted with `stage_gain.py REGEX` against the committed
`coverage/ledger.tsv` (commit `aa689f1fb3`).

**Caveat on the baseline.** The committed ledger does not hold the stage-4 recipes
(`staged-registry-*`, 50 functions credited on `claude/wk-stage4`), although the recipes are on
`main`. The frontier still lists the 47 of them that were unentered before (for example the
registry commands 60FB, 7659, C12A and several Mummy, Ghoul and Skeleton states). The ranking
below inherits that.

**Player death in bank 0063 adds nothing.** Life 1 (C3A7) and the pooled actor controller kill
the player near poll 2039 (life 0, scene unchanged through poll 3040); the port probe enters no
unagreed C progress function besides the port's `ClearModM`. No recipe.

## Ranking: where the 3,568 unagreed C progress functions are

From `coverage/ledger.tsv` and `coverage/frontier.tsv` (C progress inventory; the 25
intentional-assembly functions left out). Grouped by frontier class and by the creator
(registry key or initializer) that reaches them, or by unit when the frontier names none.

| Functions | Class | Group |
|---:|---|---|
| 195 | entered, no agreement | see "The 195 entered without agreement" |
| 201 | needs real play | unit Player |
| 120 | needs a peer or hardware | unit RFU SDK |
| 73 | needs a peer or hardware | unit Wireless connection controller |
| 56 | never called | unit Hresvelgr |
| 51 | near a save | actor Armor (E043), bank/0005 |
| 48 | needs real play | unit Link player |
| 41 | near a save | actor Vanargand (7C56), bank/0001 |
| 40 | near a save | actor Ratatosk (1E93), bank/0001 |
| 39 | needs real play | unit Player cue |
| 35 | near a save | actor Nidhoggr (B06E), bank/0045 |
| 34 | never called | unit Player |
| 32 each | needs real play | units Actor graphics and basic states, Scene HUD, State actor kind 086121C4, Scripted message actor 08612344 |
| 31 | needs a peer or hardware | script Wireless Game Restart Session (8D63) |
| 31 | never called | unit Scalar and vector interpolation |
| 28 each | near a save | actors Axe (2D30), Scene Npc (BB34: Otenko animation states 17-32 through SceneCharacter_OnStateChange) |
| 28 | needs real play | unit Sword |
| 27 | needs real play | unit libgcc runtime |
| 25 | near a save | actor Hresvelgr (C077) |
| 23 | near a save | actor Skeleton (AD03) |
| 22 | needs a peer or hardware | actor Wireless Trade Menu (AF33) |
| 21 | near a save | actor Grid Attack Actor (917F, Nidhoggr duel) |
| 18 | near a save | script Tagged Scene Npc (D774: Kuro modes) |
| 15 | stageable | script Group Objects (E534, bat flock; unreachable from shipped data, third pass) |
| 14 each | near a save | Ghoul (05A5), Mummy (6913) |
| 13 | near a save | script Actor Ensure Controller (8AAB, Tutorial Otenko) |
| 7 | stageable | menu Script Prompt (A67B) — **done here** |

The boss groups ("near a save") are the states a pilot fight did not reach (Armor's paired
projectiles and scripted attacks, Vanargand modes 6/13, Ratatosk's directional reactions,
Nidhoggr one-shot animations 2F-31): they need more real play, not staging.

## The 195 entered without agreement

Each function classified by the best recipe that enters it (`SUMMARY.md` per-recipe columns):

| Functions | Why | Cheapest honest fix | Done here |
|---:|---|---|---|
| 79 | strict ROM match, but the recipe has no reviewed outcome | write one | 74 credited (below) |
| 44 | a credited `staged/*` scenario that closes on existence the poll after its block, before these functions run (TimeResult, NumericOverlay, LootDeposit, Statue, Vulcan Cannon, Screamer, ...) | a recipe that closes after they run | 13 credited (TimeResult, OptionMenu, ResultScreen, password display via `staged-menu-destroys` and `time-result-panel`) |
| 37 | port-only evidence (testbench `actor/*`, `example/*`, `menu/link save`; Link record/score panels, Mimic contacts, scene particles, Health Restore effect, `SceneActorReaction_ApplyCategoryDamage`) | a staged-on-both recipe for the same creator | 7 credited (Health Restore effect, `staged-revive`) |
| 18 | `staged/*` registry actors and adopted tasks without a reviewed outcome (ledger lane item: projection room-actor outcomes) | ledger lane | no |
| 12 | ROM differs: `staged/DB8D` (Sword) position port [92, 732, 76] vs ROM [94, 732, 73] at poll 1764 (Ivy, ColorPulse, PhaseObject, ChildGroup functions) | trace the Sword difference | no; `pirate-island-sword` credits 5 of the Sword's functions without reading its position |
| 3 | outcome fails a control: `bank0000-otenko-tutorial-return`, `bike-shop-solar-city-loop` (outcome also holds after the load alone) | a closing observation the play causes | no |
| 2 | `lane9-link-unlock-fresh-save`: the port stops short of the recorded poll count | port lane | no |

## Recipes and observers (measured)

New tool `tools/portcov/outcome_probe.py RECIPE OBSERVER [--from P] [--at P,...] [--name] [--write]`:
replays a committed recipe on the port with the ledger's monitor (`stage_probe.mjs`), prints
the observer's fields where they change, and appends an observer outcome. Port-only; the ledger
replays both engines. New observer layouts in `scene_observers.mjs`: `staged-panels-v1`
(TimeResult, LinkRecordPanel, OptionMenu, SceneEffectSchedule and its sprite pool),
`staged-menus-v1` (Forging Book cursor, password menu selection), `staged-sword-v1` (Sword
health and callbacks), `staged-menu-destroys-v1` (seven script menus by destroy callback).

| Recipe | Change | Ledger result | Newly credited (unentered before) |
|---|---|---|---:|
| `pilot-hresvelgr-{defeat,full-battle,north-gust,slam-loop,south-rim,boundary-pass}` | reviewed `expectedOutcome` + `portcov-v3` boss outcome: Hresvelgr 1,019 HP at poll 2779 to 0/419/719/569/769 HP at the close, player life 145 throughout, story 83 after the defeat | all six match, `yes: expectedOutcome, outcome:portcov-v3` | 39 (0) |
| `time-result-panel` | `staged-panels-v1`: panel created, state callback at 1401, 1434, 1495, 1556 | match, credited | 9 (0) |
| `link-connection-record-panel` | panel created, update callback, timer 61 at the close | match, credited | 13 (0) |
| `link-text-sequence` | option menu created, timeout counting | match, credited | 4 (0) |
| `pirate-island-scheduled-effect-setup` | schedule and sprite pool created, occupied mask 1 | match, credited | 10 (0) |
| `pirate-island-sword` | `staged-sword-v1`: Sword 1,406 HP, update callback changes at 1433 and 1732 | match, credited | 5 (0) |
| `forging-book-navigation-open` (new) | copy of `forging-book-navigation` ending before B closes the book; category/column/row/entry through categories 0, 9, 8, 7, 6 | match, credited | 2 (0) |
| `password-menu-navigation-open` (new) | copy ending before the menu closes; selection 0 to 1 | match, credited | 1 (0) |
| `staged-menu-destroys` (new) | bank 0063: TimeResult, OptionMenu, results screen, Dark Generator panel (shipped options) and the password display (2C8A, synthesized text) one per 40 polls, then E43C restart; each count 0, 1, then 0 in scene 5931 | match, credited | 21 (7) |
| `staged-menu-script-prompt` (new) | script prompt (A67B, settings CC8D with text 9968, no description), restart | match, credited | 8 (8) |
| `staged-effect-schedule-remove` (new) | schedule 778B, entry added with procedure 1240's options, removed by id (9700, no shipped caller), restart | match, credited | 14 (2) |

| `staged-revive` (new) | bank 0063: item 0x26 (305A), life 1 (C3A7), plasma cannon and pooled actor controller (2D87); the controller's shots take life to 0 near poll 1990, the player consumes the item and the Health Restore effect refills life to 410; close at 2240 with the effect live (`staged-revive-v1`) | match, credited | 16 (9) |

Per-recipe counts above come from runs of one to six recipes. **One combined run of all 16**
(`--only '^auto/(pilot-hresvelgr-(defeat|full-battle|north-gust|slam-loop|south-rim|boundary-pass)|time-result-panel|link-connection-record-panel|link-text-sequence|pirate-island-scheduled-effect-setup|pirate-island-sword|forging-book-navigation-open|password-menu-navigation-open|staged-menu-destroys|staged-menu-script-prompt|staged-effect-schedule-remove)$'`):
every recipe port pass, ROM match through the close, credited; **104 functions newly credited**
(all in C progress), **17 of them unentered before**; the other 87 come from the 195 entered
without agreement. Attributed in that run: boundary-pass 15, slam-loop 13, link record panel
13, effect setup 10, time result 9, menu-destroys 9 (7 new entries), script prompt 8 (8),
defeat 8, sword 5, link text sequence 4, effect-schedule-remove 4 (2), north-gust 3, Forging
Book 2, password menu 1. `staged-revive`, verified alone afterwards (match, credited), adds 16
more (9 unentered before; none overlaps the 104): **120 newly credited in all, 26 of them
unentered before, 94 from the 195.**

`forging-book-navigation` and `password-menu-navigation` themselves cannot take an observer
outcome: they close after the menu is gone, which the stage-omitted control also shows. The
`-open` copies end before the exit. `pirate-island-scheduled-effect-teardown` has the same
problem (schedule and pool destroyed by the close) and has no outcome; its two extra functions
(`SceneEffectSchedule_Destroy`, `AnimatedBodyPool_Destroy`) come through the restart in
`staged-effect-schedule-remove`. `link-record-panel-no-session` changes nothing an observer can
see (the panel fails to initialize and is killed in the same frame).

## Findings

* **Script prompt title overflow (ROM crash, port survives).** `ScriptPrompt_ResetDisplay`
  copies the `-t` title text into `u8 text[32]` on the stack with `while (*src)`, no bound.
  With the long text 9969 as title and the description shown (`-p 1`) the ROM returns to
  7802BE02 (`Jumped to invalid address`, covblock never returns to the scheduler, poll 1519),
  while the port's wasm stack keeps running. No shipped script uses the prompt (A67B and its
  settings CC8D have no caller in the GCX image), so this is a synthesized-argument fault,
  not a shipped one; the recipe uses `-p 0`. A native port with a C stack would corrupt it the
  same way the ROM does; a bound is a candidate `UBFIX` only if a shipped path ever reaches it.
* **TextSequence_OnDestroy is unreachable.** TextSequence registers
  `TextSequence_ReturnZero` as its task destroy callback; `TextSequence_OnDestroy` is entry 4
  of the phase table `gUnk_0824FCA4`, and no code sets phase 4 (`TextSequence_SetState` is
  called with 0-3). The frontier lists it under creator 4DDF; it belongs in "never called".
* **The menu hangs of the first pass were missing settings.** With the options their shipped
  procedures pass (TimeResult -A/-l/-r/-e, results screen 6A0F -e first, Dark Generator
  -r/-a/-p/-e) or synthesized text settings (A67B via CC8D, 2C8A via 6E11) no menu spins;
  without them the prompt and password display read a NULL script pc.
* **Hresvelgr outcomes.** The six Hresvelgr pilot recipes were left out of the 29-recipe
  outcome review (`f5e7c7b936`); their projections already agreed through 12,431 polls.

## The never-called class (750): a sample and a full scan

Sample: 30 of the 750 at random (`random.seed(20261206)` over the address-sorted list):
ScaledShadow_InitializeLargeRange, MessageWindow_ResetInstance, TextWindowManager_ResetInstance,
Centipede_UpdateSegmentWave, LinkLobbyPanel_Close, LargeFragmentEffect_StopAll,
LinkSession_UpdateParticipantScores, ScriptActor_IsLocomotionActiveFromScript,
ScriptActor_EmitEffectsFromScript, ScriptActor_RunToFromScript,
ScriptActor_WindblownVariant4FromScript, sub_08178474, Math_ApproachShortArrayByQuarter,
Math_ApproachAngleArrayBySixteenth, Hresvelgr_ApproachArrayEighth, sub_081CFD3C,
MonsterBook_DrawDetailNumber, sub_081F336C, Projectile_SetTurnParameters,
TextWindow_LoadFramePalette, ScalarApproach_SixteenthAngle, sub_08224EFC, sub_08224F14,
Camera_ReturnZero, sub_082260D8, SunClock_GetSunriseHour, SoundClear, Solar_IsEnabled,
__truncdfsf2, __ltsf2.

Classification by reading callers and tables: each has no C caller (its name appears in
`src/` only at its definition), no Thumb `bl` to it and no pointer word to it (address or
address|1) anywhere in the ROM.

| Kind | Sample | Examples |
|---|---:|---|
| Library code linked whole but not called | 3 / 30 | SoundClear (m4a), __truncdfsf2, __ltsf2 (libgcc) |
| Game code with no reference (dead code; a debug-only caller compiled out leaves the same trace) | 27 / 30 | unused singleton resets, getters (Solar_IsEnabled, SunClock_GetSunriseHour), Camera_ReturnZero, four ScriptActor `...FromScript` handlers absent from every command table |
| Reached through a table the frontier missed | 0 / 30 | — |
| Link-only (reachable only with a peer) | 0 / 30 | — |

Full scan of all 750 (same test over the whole ROM): 734 have no `bl` and no pointer word at
all. The other 16 have only coincidences: 3 decode as `bl` inside data past the code, 11 are
unaligned byte matches inside data or instruction streams, and 2 are aligned words inside sound
or graphics bytes (083AAE1C, 083D615C). **No missed table: all 750 are unreachable by
construction** (barring computed addresses, which the code does not use for calls). 28 of the
750 are library units (libgcc 17, m4a 11), 16 more are link/serial library pieces; the rest is
game code. The frontier needs no correction for this class; it could be moved out of "distance
to done" as unreachable.

## Open, and the next group

1. The 37 port-only and 18 registry-actor functions of the 195: staged-on-both recipes for the
   link record and score panels (30AC, 3960, 33FF: they need a link session), Mimic contacts
   (BEF5) and the scene particle pool (the Health Restore effect is done); registry-actor
   outcomes are the ledger lane's.
2. The Sword position difference (`staged/DB8D`, poll 1764), 12 functions.
3. Mummy death and the Roaming Object Dark Fang (third pass): not attempted.
4. Otenko animation states (BB34, 28) and Kuro modes (D774, 18): reached through
   `SceneCharacter_OnStateChange` / `DispatchCommandState` tables; a staged command to a present
   NPC in bank 0000/0007 is the likely route.
5. Boss states near a save (Armor 51, Vanargand 41, Ratatosk 40, Nidhoggr 35): more pilot play.
