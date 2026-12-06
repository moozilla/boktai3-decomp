# Staged-on-both recipes for the coverage frontier, second pass, 2026-12-06

Tags: #port #coverage #scripts

Continues [the first pass](staged-frontier_2026-12-06.md) on branch `claude/wk-stage3`. Same
method (`tools/portcov/stage_recipe.py`, `stage_specs.py`, bank 0063, `runblock` on both
engines), verified with `nice -n 10 build/venv/bin/python tools/portcov/rebuild.py -j3
--entry-only --only '^auto/staged-NAME$'`, new credit counted with `stage_gain.py` against
the committed `coverage/ledger.tsv`.

## Tooling added

| Piece | What it does |
|---|---|
| Observer field kinds (`scene_observers.mjs`) | `chain: [address, o1, ..., on]` follows a pointer chain (word at address, then words at pointer+oi, field at pointer+on); `task: [list, destroy], offset` reads the first live task in `gTaskLists[list]` whose destroy callback is `destroy`; `taskCount: [list, destroy]` counts those tasks; `at: address` reads a fixed address (IWRAM globals). Absent links read as zero on both engines. `readCustomField` is the port reader. |
| Harness `tickdump` regions (`tools/emu/harness.c`) | `A+O1+O2[+O3]:LEN` (chains of up to four offsets), `task:L:D+O:LEN`, `taskn:L:D:LEN`; the ROM side of the kinds above. |
| Readers | `movie_outcome.mjs` (the ledger's outcome check), `tests/outcome_audit.mjs` (the enforced controls) and `stage_probe.mjs` accept the new kinds. No other ledger code changed. |
| `stage_recipe.py` | `inputAfter: N` starts the controller input after block N, so later blocks act on what the input did; the idle after the input covers blocks scheduled after it. |
| Engine command E43C | `Script_RestartScene` (engine command table 08E8791C, not the keyed registry): reloads the room (scene 5846 comes back as 5931), killing every task, so a staged object's destroy callback runs on both engines. `g.Cmd(0xE43C)` in a block. |

## Findings

* **The player in bank 0063 does move**, but input is ignored until about 700 polls after the
  player appears (the first pass struck at 120). Specs with input use `'settle': 800`.
* **`rebuild.py` kept a stale control verdict** after `tests/outcome_audit.mjs` changed
  (`staged-pooled-actor`: "outcome not met at the close" from the run before the audit knew the
  new field kinds); `--fresh` recomputed it and it passed. Recorded for the ledger lane: the
  control result rides on the cached replay record.
* **Roaming Object damage (F41A/80E2 OnDamage, FlashPalette, ApplyImpulse) is not a sword
  path**: `RoamingObject_OnDamage` is registered with `TargetRegistry_RegisterActor`, the player's
  motion-target list (`Player_SelectNearestMotionTarget`), not a contact collider; sword strikes
  next to it change nothing. Their Destroy functions are credited through the restart.
* **E534 bat flock commands are unreachable from shipped data**: `BatFlockBats_DispatchCommands`
  handles kind-10 scene messages of types 0, 1, 2 and 11. A scan of every demo message in
  `gEventBytecodePtrs` (08E8755C, the only source besides C senders) finds 122 kind-10
  messages, all of types 6-13 except 11 (6, 7, 8, 9, 10, 12, 13), and no C sender uses kind 10
  (`SceneMessages_Send` callers use kinds 2, 4, 5). So the eight flock state functions after
  a command (`StartStraightAdvance`, `StartLaunch`, `StartConvergence`, `StartActorChase`, and
  the piece states) cannot run in the shipped game. The flock is created with `chara E534 NAME`
  (the name is its receiver id); `command E534` would pass a leftover register as the id.
* **Monsters do not fight when staged in 0063**: Mummy, Ghoul and Skeleton created with their
  first shipped `chara` options 150 east of the player stay idle through ten strikes (port probe).
* **Password_DecodeWordList (C673)** arguments: `-c` glyph table text and `-n` name table text
  (the shipped password menu passes text 9513 / 9514 as `-P`/`-N` to
  `PasswordMenu_SetParametersFromScript`, BC12), `-d` a first text; it decodes texts d..d+7753.
  With d = 1 no text passes the 24-glyph check (port probe: only the wrapper entered) and
  nothing observable changes, so no recipe.
* **Script selector procedures**: the selector called its selected procedure (task removed
  after A) but neither script-local flag that procedures 3047/3048 clear changed when read back
  by a later block; not traced. The recipe closes on the selector's own state and the block's
  read-back words.
* **Otenko interaction**: with input after the settle, a one-frame direction tap then A passes
  `TutorialOtenko_TryInteraction` (controller mode 1 to 2, the sound-delay handlers entered).
  The release branch needs the partner's flag 16 (not tried).

## Recipes (measured)

| Recipe | Observer | Staged | New credit (unentered before) |
|---|---|---|---:|
| `staged-pooled-actor` | `staged-actor-pool-v1` (chain gActorPoolManager → head) | `command 2D87` with 1000 HP east of the player, four sword strikes (1000 → 881 → 762 → 643), restart (pool and actor destroyed) | 65 (65) |
| `staged-field-object-destroys` | `staged-tasks-v1` (task counts) | bat flock, interaction and saved-position markers (A press: interaction and dormant states), ship wheel, plasma cannon (fires at the player), damage controller (killed by a strike), Sword, palette fade, Roaming Objects A/B; restart | 103 (23) |
| `staged-effect-object-destroys` | `staged-tasks-b-v1` | numeric overlay, clock events, palette frames, effect queue, message sprite, Ooze, Poison Hand, scrolling background, shadow registry; restart | 44 (10) |
| `staged-sound-camera-commands` | `staged-sound-camera-v1` (IWRAM: music slots 10/12 and their m4a players, grayscale, solar flag, gActiveCamera) | solar enable/disable, grayscale set/clear, player-10 volume, channel-12 pause, fade-ins, persistent-song resume, camera track and pan to a Roaming Object, sway clear | 30 (18) |
| `staged-script-selector` | `staged-selector-v1` | `command 8D5C -s 0x11 proc3048 0x22 proc3047`, Down, A | 4 (4) |
| `staged-otenko-interaction-input` | `staged-otenko-v1` | A3AA child, direction taps and A after the settle | 13 (13) |

The per-recipe counts above are from runs of one or a few recipes. One combined run of all six
(`--only '^auto/staged-(pooled-actor|field-object-destroys|effect-object-destroys|sound-camera-commands|script-selector|otenko-interaction-input)$'`):
every recipe port pass, `portcov-v3` ROM match through the close, controls pass, `yes:
outcome:...`; **249 functions newly credited** (all in C progress), **133 of them unentered
before** (field-object-destroys attributes 93 in the combined run, the rest go to the others).

`build/boktai3.elf` disappeared from this worktree mid-run with the shared base checkout
(`../b3-base` was gone); it was rebuilt here with `make` (`build/boktai3.gba: OK`).

## Open

1. More destroy callbacks through the restart: menus (2C8A, A67B, F86E, 1C82, 0F87) were left
   out because staged menus broke ROM intervals in the first pass; TextSequence (4DDF) and the
   Dark Generator panel (B3D1) need text and script arguments.
3. Roaming Object damage through the player's motion-target attack (find the attack that calls
   the registered `onTarget` callback).
4. Monster fights: stage in a room with routes (the frontier's "near a save" saves) instead of 0063.
