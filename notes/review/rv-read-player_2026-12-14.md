# Review rv-read-player, 2026-12-14

Tags: #review #player #actors #structs #readability

Branch `claude/wk-rv-read-player`, from `origin/claude/wk-read-player` (the worker's branch).
origin/main (c7db374ab3, batch 163) is already the worker's merge base, so no merge was needed.
Worker note: [notes/read-player_2026-12-14.md](../read-player_2026-12-14.md). Document:
[docs/subsystems/player.md](../../docs/subsystems/player.md).

## Method

* Before = an export of origin/main (c7db374ab3) with this worktree's tools linked in; after = this
  branch. Linter: `tools/concessions.py` (whole tree, per line, compiler kinds included). agbcc
  warnings: every `src/**/*.c` preprocessed and compiled with `agbcc -O2 -mthumb-interwork`,
  warnings compared with line numbers stripped. Census: `tools/readability.py --list --class all
  src/player`.
* Emulator: `tools/emu/harness` (the main checkout's `build/emu/harness`; the symlinked
  `tools/emu/harness` is an old build without `probemem`). ShinBok2 booted with the first 19
  lines of `tests/save_menus_field.txt`, a full savestate there, then one run per experiment with
  `probemem` on `Player_Update` (0x0815F0D0; the player is at 0x0200B224) reading `kind`,
  `actionMode`, `state`, `statePhase`, `tranceTime`, `tranceCharge`, `actionRequest`,
  `modeChangePending`. Bank saves from `tools/assets/saves.py bank --make`. Scripts are in
  `build/rv/emu/` of the review worktree (not committed).

## Verdicts

| Item | Verdict | One line |
|---|---|---|
| `struct Player` with `struct SceneActorBody body` at 0x24 | KEEP | 0x24 + 0x48 = 0x6C (`animationData`); `Player_InitBodyFromScript` calls `SceneBody_Init(&p->body)` and `SceneBody_SetMovementProbe(body, &p->surface, 30, 30)`, so scene code receives the same bytes as the shared type; the whole ROM matches |
| `struct SurfaceTrack surface` at 0x284 | KEEP | 0x10 bytes, 0x284 + 0x10 = 0x294 (`trapProbeKind`); `CellObject_Init(&p->surface, ...)` and the terrain code take it as the shared type |
| `PlayerSceneBody` folded | KEEP | no definition or use left in `include`, `src`, `tools`, `docs` |
| `SceneVec` merged into `ContactPosition` (266 files) | KEEP | layouts identical (below); no place kept them apart on purpose; 69 agbcc pointer warnings gone, none added |

## (1) The structural change

**Same layout.** `struct SceneVec` was `s16 x, y, z, pad` without an attribute;
`struct ContactPosition` is the same four halfwords with `__attribute__((aligned(4)))`. agbcc's
ARM target gives every struct at least 4-byte alignment (STRUCTURE_SIZE_BOUNDARY 32): compiling
`struct W { u16 a; struct SceneVec v; u16 b; }` with the project's agbcc gives offset 4, size 16,
`__alignof__` 4. So the attribute changes nothing; size 8 and alignment 4 in both. The ROM build
(`make`: `build/boktai3.gba: OK`) is the check for every member that matched code reads.

**Not distinct on purpose.** The only text that discussed the two types is
`notes/boss-vanargand_2026-12-13.md` ("same layout ... one type would fix it") and
`docs/foundry_attempts.tsv` (history). No comment, `concession-ok` or note says a function needed
the second type to match. One leftover: `tools/autopilot/pending_src_fixes/080070D0-...patch`
still named `struct SceneVec` in its context; changed to `ContactPosition`.

**Nothing hidden.**
* `concessions.py` over the whole tree: 3 errors, 5,006 warnings before and after, every kind
  equal. Per line, the 4,698 findings differ only in the renamed text (`p->position` ->
  `p->body.position`, `tetherMode` -> `state`, `SceneVec` -> `ContactPosition`, one file renamed
  with its function); no finding appeared or disappeared.
* agbcc warnings over all of `src/`: 1,141 before, 1,072 after (the worker counted 1,074 with
  its own script); no new warning. All 69 that went away are incompatible-pointer warnings
  between the two vector types (`SceneVec_SetPolarXZ` 9, assignments 9,
  `SceneHud_GetActionIconPosition` 6, `Project` 5, Hresvelgr's travel helpers 6, ...).
* The three Vanargand units the boss review left with one such warning each
  (`Vanargand_GetTargetLateralDistance`, `Vanargand_TestProjectedHorizontalRange`, and the dash,
  named `Vanargand_UpdateTargetDash` in that note, now `Vanargand_UpdateDash`): gone, two
  `Project` warnings in each of the first two and the initialization in `Vanargand_UpdateDash`
  (also gone: one assignment each in `VanargandAction_Dash` and `Vanargand_Init`).
  `src/bosses/vanargand` has no vector-type warning left (its 43 remaining
  incompatible-pointer warnings are `MotionTrack_Initialize`, `Task_SetCallbacks` and
  `VanargandEffect_Create` arguments, all present before).
* Census `src/player`: 427 clean / 268 minor / 79 hard before, 475 / 232 / 67 after (the
  worker's numbers).

Remaining views of the player (the worker lists them; not folded here): `SceneActorChasePlayer`
(19 monster files) and `PileDriverInteractionPlayer`. Folding the first means typing
`SceneActorBody.movementProbe` as `struct SurfaceTrack *` and reading `gPlayers[n]->body` in the
monster code.

## (2) Names, measured

Six of the worker's names re-measured independently (ShinBok2 savestate; probe as above):

| Name | Verdict | Evidence |
|---|---|---|
| `PLAYER_KIND_CONTROLLED` (1) / `PLAYER_KIND_SCRIPTED` (2) | TRUE | 1 in ShinBok2's field and bank 0000; 2 in bank 0009's entrance cutscene and in bank 0001's intro cutscene (state 0x15, kneeling) |
| `PLAYER_MODE_DARK_TRANCE` (1), state 0x0A | TRUE | L with a full gauge: state 0x0A phases 1 (12 frames), 2 (20), 4 (30), mode 1 on the phase-4 frame; screenshot the red-and-black form. R does nothing (the header said "holding R": fixed to L) |
| `tranceTime` 4000, falling 3 a frame | TRUE | 0x0FA0, then -3 every frame in the Dark Trance |
| `tranceCharge` 1000 -> 0 on entry | TRUE | 0x03E8 -> 0 on the phase-4 frame |
| `modeChangePending` / `pendingActionMode` | TRUE | poking 1 and 3 (also 4, 5) gave mode 1 next frame and cleared the request |
| states 3 (B swing), 7 (A tap), 0x0C | TRUE / FIX | B: state 3 phases 0..5; A: state 7 phases 1..4. 0x0C (the Dark Trance attack) comes from **B** (phases 0..5) **or A** (phases 3..4); the doc said only A: doc and header fixed (my first fix said "B, not A"; the second document test caught it, and A was then measured) |

Measured what the worker could not:

* **Mode 2 is the Sol Trance** (TRUE): poking `actionRequest.kind` 1 (ShinBok2 holds 2), L entered
  state 0x0B (phases 1, 2, 4), then mode 2; screenshot: Sol Django (golden, flame hair);
  `tranceTime` 4000 falling by 4 a frame. `actionRequest.kind` is the L action chosen in the
  pause menu: 0 dash, 1 Sol Trance, 2 Dark Trance, 3 pile trap (`Player_SelectRequestedActionMode`);
  commented on `struct PlayerActionRequest`.
* **Mode 6 is Sabata**: new `PLAYER_MODE_SABATA`, replacing the literal in 80 comparisons
  (55 files). Evidence: `TextState_GetPlayerSpeakerLabel` returns speaker 4 for form 6, and
  speaker 4 is the `SABATA` tag in the text interpreter's label table; a sweep of the 83 bank
  saves (probe on `Player_Update`) found actionMode 6 in exactly 0001 (intro, after Vanargand),
  0077 and 0085 (ending part 4); 0001's screenshot shows the player as Sabata with the speaker
  "黒衣の少年" and Sabata's portrait. Poking 6 in ShinBok2: L dashed (state 2) instead of a
  trance, and the HUD's L icon changed. Every other save in the sweep had mode 0 (20 did not
  reach a `Player_Update` within the boot script: menus, the town map, cutscenes).
* **Modes 3, 4, 5** cannot be installed in single player: the latch turns any request above 2
  into 1 (measured for 3, 4, 5), and `sPlayerActionModeUpdates[3..5]` are NULL, so a scene
  creating the player in those modes would crash; only link play installs 4
  (`Player_InitActionCallback`). States 0x0D and 0x0E request 3 and 4 after a secondary-drawable
  animation. Left as numbers; header and doc say so. ("Could not name.")
* **The shadow switch** (`shadowEnabled`, `Player_EnableShadow`/`Player_DisableShadow`): TRUE.
  Poking 0 removed a 7x9-pixel patch under the player's feet (x 114-120, y 89-97 of the frame);
  poking 1 restored the frame exactly. Ratatosk disables it while its player clones are out.

Not re-measured: `Player_BeginDefeat` and the Judgment revival, walk speed 12 (read, consistent
with the code).

## (3) Ten functions that moved to clean

51 functions in `src/player` moved from minor to clean (none from hard straight to clean). Read
on this branch:

| Function | Was flagged for | Clean to a person? |
|---|---|---|
| `Player_UpdateSelectedSpinAttack` | two `(struct ContactPosition *)` view casts | yes: phase enum, named animations and sounds; the casts went because the position is one type now |
| `Player_UpdateOrbitingEffect` | `visualEffects7D0`, `visualEffects7A0` | yes: `orbitingEffect.active/ticks/sprite`, a readable circle of radius 56 at height 350 |
| `Player_ApplyControlPresentation` | `resetState740` | yes: one `if` per `PLAYER_CONTROL_*` flag; left: `collider.flags` bit 4, `animation.flags` 0x200 |
| `Player_Update` | `Player_EnterKindFour` | yes: the frame in order, kinds by name; left: `gGameState->form != 2`, `state != 0x26`, sound 0x393 |
| `Player_ApplyLatchedActionMode` | `actionLatch464/465` | yes; left: the palette ids 0x16F, 0x39, 0x2A and `unk419` (the census does not flag `unkNNN` members) |
| `PlayerCue_Shoot` | `Player_EnterKindTwo` | yes (now with `PLAYER_MODE_SABATA`); glyph and sound ids are numbers |
| `PlayerCue_Kneel` | `Player_EnterKindTwo` | yes (it calls `Player_BeginScriptedControl` twice, as the ROM does) |
| `Player_BeginTerrainInteraction` | `actionLatch464/465` | yes; `actionMode == 5` stays a number (mode 5 is never installed, above) |
| `Player_UpdateFlaggedResourceRecovery` | `resetValue6FC` | partly: the member name is true (`effectOffsetZ`: `effectPosition = body position + offset`, 70 writers), but phases 0-4, animation ids 0/8/9/10 and `held & 1` are raw; it only shed the flagged token |
| `PileTrap_UpdateSolarPileRecovery` | `resetValue6FC` | partly, the same function shape as the one above |

No count moved by hiding: every move comes from a true rename or the vector-type fold. Two of
ten are only "clean" to the census. Fixed after this reading: the button masks in the player
code (`inputKeys->held/pressed & N`) are spelled with `A_BUTTON`, `B_BUTTON`, `R_BUTTON`,
`L_BUTTON` (see the commit); phases and animation ids of the recovery actions remain.

## (4) Document test

A haiku agent, given only the document and `src/player`, `src/link/player`, `include/player`
(the "before" agent got the worker's branch's versions, exported; the "after" agent, a fresh
one, this branch). Answers were verified from the code and the emulator as above.

| # | Question (short) | Answer | Before | After |
|---|---|---|---|---|
| 1 | which `actionMode` is Sabata; what L does there | 6 (`PLAYER_MODE_SABATA`); L dashes, state 2 | cannot tell (0) | 1 |
| 2 | what picks Dark or Sol Trance on L; their states | `actionRequest.kind` 2 -> 0x0A, 1 -> 0x0B (`Player_SelectRequestedActionMode`) | 1 | 1 |
| 3 | Dark Trance length; where to change the drain | 4000, 3 a frame (4 without flag 0x8000); `Player_SelectActionSequence` | 1 | 1 |
| 4 | defeat in `Player_Update`; what prevents it | `Player_ApplyFrameDamage` -> `Player_BeginDefeat` (kind 4, state 0x1F); the Judgment tarot | 1 | 1 |
| 5 | button for state 0x0C, in which mode | B (phase 0) or A (phase 3), Dark Trance | wrong: "A, `pressed & 1`" (0) | 1 (it found the A branch the first fix had denied; doc corrected and A measured) |
| 6 | player position: path, offset, type | `body.position`, 0x30, `struct ContactPosition` | half: path only, type "cannot tell" (0.5) | 1 |
| 7 | walking speed, where | 12, `Player_GetWalkSpeed` | 1 | 1 |
| 8 | `Player_DisableShadow` | `shadowEnabled` = 0, applied by `Player_ApplyControlPresentation`; called by Ratatosk | half: caller "cannot tell" (0.5) | 1 |
| | **score** | | **5 / 8** | **8 / 8** |

Doc fixes from the test: Sabata and modes 3-5, the L action, the Sol Trance measured, state 0x0B,
state 0x0C's two buttons, the position's offset, type and header, the shadow's callers by file,
the drain "3 or 4".

## What remains unreadable

* Modes 3, 4, 5 have no names (never installed in single player; link play's mode 4 draws the
  secondary drawable). States 0x0D/0x0E (`Player_UpdateSpiralRelease`/`Afterglow`) request them.
* The recovery actions (`Player_UpdateFlaggedResourceRecovery`, `PileTrap_UpdateSolarPileRecovery`,
  `Player_UpdateTimedChargeAction`): raw phases and animation ids.
* `unk419`, `unk432` (the pending mode after a trance ends), `tetherStatusFlags` (the old "tether"
  word survives in member names), `gGameState->form` (s16, "guess" comment: it is the saved
  `actionMode`) and `GameState.savedTetherMode` (the saved `state`) are outside the worker's renames.
* `SceneActorChasePlayer` and `PileDriverInteractionPlayer` are still padded views of the player.

## Checks

Every touched unit matches: `make -j4` ends `build/boktai3.gba: OK` after each change.
`tools/test_all.py` passes. Linter 3 errors, 5,006 warnings at every push.
