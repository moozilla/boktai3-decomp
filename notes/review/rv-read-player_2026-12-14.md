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
