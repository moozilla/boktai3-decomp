# Ledger rebuild 4: stage6/7, pilot-c/d, wk-diff4 port, staged slot and scene outcomes (2026-12-06)

Tags: #port #coverage #tooling #testbench

Branch `claude/wk-ledger5`, follows [ledger rebuild 3](ledger-rebuild-3_2026-12-06.md). Merged
`origin/claude/wk-stage7`, `wk-pilot-c`, `wk-diff4` (18127710a0, ARM shift/division semantics,
running clock) and `wk-pilot-d`, then `origin/main` (docs/BUGS.md). No merge conflicts. All runs
`nice -n 10`, `-j3`. All figures measured.

## Figures

C progress inventory (11,810 functions); "agreed" is strict agreement with a reviewed outcome.

| Ledger | Recipes | Credited recipes | Entered | Agreed | Ordinary | Staged on both |
|---|---:|---:|---:|---:|---:|---:|
| L: committed on main (e1c3d5a071) | 944 | 561 | 8,510 | 8,429 | 7,370 | 1,059 |
| M: + stage6/7, pilot-c/d, wk-diff4 port, two menu recipes | 969 | 586 | 8,756 | 8,675 | 7,461 | 1,214 |
| N: + staged slot-actor and scene outcomes | 969 | 590 | 8,756 | 8,677 | 7,461 | 1,216 |

L to N: **+248 agreed** (ordinary +91: 38 newly agreed and 53 moved from staged to ordinary by the
pilot takes; staged +157: 210 newly agreed less the 53 moved). Distance to done after N: 3,133
(26.53%) not agreed; entered without agreement 79; not entered: needs real play 1,377, never
called 750, near a save 474, needs a peer or hardware 352, stageable 101.

## Regression check

* **Function level, `build/portcov/cmp.py ledger` L against M and N: no function lost ROM
  agreement.** 53 changed kind, all staged to ordinary (Nidhoggr duel states, Nidhoggr burst
  effects, `SceneAnimation_UpdateSlotAnimation*`: the new ordinary pilot takes
  `pilot-nidhoggr-deck-flyby`, `pilot-ratatosk-dark-fang`, `pilot-sabata-dark-fang`,
  `pilot-lost-paradise-ooze`).
* **Recipe level (SUMMARY per-recipe table, L against M and N): no recipe lost credit**, none was
  removed, none changed status, ROM result or trace-ID count. 25 recipes are new and all
  credited (stage6's 9 NPC recipes, stage7's 9, pilot-c 1, pilot-d 4, the two menu recipes below).
* **Digest, `cmp.py digest` M against N** (`rebuild.py --digest`): 969 recipes, no regression, no
  other change (status, polls, ROM status, controls, conformance, entered and ROM-agreed entries).
  There is no digest of L (the ledger4 worktree was removed with its build directory), so L is
  compared through the committed tables only. `cmp.py` (build/portcov, not committed) compares two
  digests or two `ledger.tsv` files.
* The one `different` replay is still the control `auto/t77-implicit-intro-control`. The 16
  hangs are the 8 menu keys in `actor/` and `staged/` (below).
* **`staged/F639` (Pink Spine) passes and is credited** (`staged-task-v1`). wk-diff4 saw it fail
  (port `hp` 0 at tick 1690, expected 1) with and without its port changes. Cause: the scenario
  finds the task's health field by name in `build/port/agent/types.json`, and wk-diff4's worktree
  had a types.json with 19 failed headers, in which `struct PinkSpineState` was the old layout
  (`f136`, no `health`). The watch then carried no `hp` offset and read 0 on both engines (the
  ROM's `staged-task.bin` agrees byte for byte). With a fresh types.json (1 failed header) the
  watch has `hp: 310` again. Not a port difference; a stale agent build. The staged cache key
  already includes types.json, so a rebuild after regenerating it is enough.

## Outcomes added

| Piece | What it does |
|---|---|
| `staged-scene-v1` (`staged_outcomes.py` `scene_outcome`, `staged_outcome.mjs`) | a `staged/KEY` run with no task or room outcome whose block moves the game to another scene: the projection's scene word one poll after the block, then the first poll with another scene; closes there; must fail in the stage-omitted control |
| `staged-room-v1` for slot actors | the projection family is a parameter: room actors (0) for registry actors, scene actors (1) for slot actors that the scene actor manager lists |
| `staged-sound-test-v1` (scene_observers.mjs) | the sound-test task (list 11, `SoundTest_Destroy`): category, first-category index, last played |
| `auto/sound-test-previous-play` | copy of `sound-test-menu`, Left then A: index 0 wraps to 93 and A plays it (close 1740) |
| `auto/password-menu-cursor-down` | copy of `password-menu-navigation-open`, Down: selection 0 to 5 (close 1714) |

All four new staged outcomes and both recipes are credited in N with their controls failing as
required (the rebuild's control checks: false at the first poll, after the load alone for the
movie recipes, and with the stage omitted). The other 152 staged outcomes were regenerated from
the M runs and came out byte-identical to the committed table.

## The 11 reused tasks, 10 slot actors and 8 menu hangs

Measured on the M runs (`stageCaused` = ROM-agreed functions the staged run entered and its
stage-omitted control did not; "open" = of those, not agreed anywhere in M).

| Scenario | Result | stageCaused / open | Why no outcome, or the outcome |
|---|---|---:|---|
| 1745 LinkSession_Create | credited, `staged-scene-v1` | 120 / 0 | the field session finds no peer and exits to scene 1447 (the link exit transition) at poll 2294; control stays in 2776 |
| 0E37 4E69 5941 6273 B164 C0B0 CC28 D854 DFC6 FB8C | no outcome | 0 / 0 | the creator returns the scene's live singleton (for example `Hud_CreateStandardLayout`: `if (gFieldHud) return gFieldHud;`). The run enters nothing the control does not, no projection row appears, the scene does not change: nothing the stage causes can be observed, and an outcome would credit no function |
| 8EA3 BB34 BD3D (slot) | credited, `staged-room-v1` on a scene-actor row | 50, 49, 43 / 0, 0, 11 | existence at poll 1690. The row never changes afterwards, so it closes at 1690: BD3D credits `StoryCharacter_CreateFromScript` and `_CreateFromScriptEntry`; its 9 other open functions (`StoryCharacter_OnUpdateState`, `_OnRender`, `_DispatchCommand`, `Actor_UpdateStateThree` ...) run after 1690 and need an outcome that changes later (a story-character state observer, as stage7's `staged-route-npc-v1`) |
| 0866 377D 62C5 8337 A4FC E02A F04B (slot) | no outcome | 0, 9, 10, 6, 33, 10, 18 / 0 | pool entries with no task, no projection row and no scene change; every stage-caused function is already agreed elsewhere, so an outcome would add nothing. A slot outcome needs a fixed-address watch in the harness (cold ROM cache), not worth it at zero gain |
| 0BFE 3A31 5CBB 648F 96CD A67B B0BC F86E (menu hangs) | hang on both engines | — | the catalog's default options leave the menu reading a NULL script pc and spinning inside one frame (the ROM too). With shipped or synthesized settings the menus run in `staged-menu-destroys`, `staged-menu-script-prompt`, `sound-test-menu`, `password-menu-*`. The last three open functions of these creators (`SoundTest_SelectPrevious`, `SoundTest_PlaySelection`, `PasswordMenu_MoveCursorDown`) are now credited by the two new recipes; no function of the eight creators remains on the frontier |

Also still without an outcome: the 3 port-only `staged/` keys (30AC 33FF 3960, link displays that
inject an `AreaEffectLinkState`).

## Also done

* `notes/port-differences-4_2026-12-06.md`: its "Bugs for docs/BUGS.md" section is replaced by a
  pointer; A1, A2, N11 and I1 were already in docs/BUGS.md on main. `tools/buglist.py` passes.

## Timings

| Step | Wall |
|---|---:|
| Merges (stage7, pilot-c) and cache clone (copy-on-write from the wk-ledger3 and wk-diff4 worktrees) | 3 min |
| Rebuild A on main's port: stopped at 70 / 964 recipes when wk-diff4 finished (no reuse: every reuse record was for another port) | 16:35 |
| Merges (diff4, pilot-d, main), BUGS.md section | 2 min |
| Rebuild M (port change, 0 reused, ROM cache warm; replay 1,551 s) | 26:38 |
| `port/build_game.py -j2` (game.wasm for the probes), two `outcome_probe.py` runs | 1:30 + 2 x 0:40 |
| Rebuild N (testbench changed: staged scenarios rerun, 573 reused; replay 319 s) | 5:20 |

## Next

1. BD3D's 9 remaining StoryCharacter functions: an outcome that closes on a later state change of
   the created story character (`staged-route-npc-v1`-style observer on the staged scenario).
2. The two lines in `staged_outcomes.py` that turn a skipped scenario into an outcome could also
   cover registry actors whose block changes the scene; none needs it now.
3. A types.json check in `rebuild.py`: refuse to run staged scenarios when the agent build failed
   on more than the known header (`monsters/scene_actor_chase_step.h`), so a stale header set
   cannot silently drop watch fields again (the F639 case).
