# Staged-on-both actor scenarios, 2026-12-06

Tags: #port #coverage #testbench #ubfix

Follows `notes/port-differences_2026-12-06.md` section 4: the 186 port-only `actor/*` smoke
scenarios spawn by running a synthesized GCL block through `Script_RunBlock`, which the ROM
harness could not replay. This note adds that replay (`covblock`), converts the scenarios,
and traces the port differences it exposed.

## The staged-on-both path

| Piece | What it does |
|---|---|
| `tools/emu/harness.c` `covblock TICK ADDR HEX` | On the first scheduler entry (`TaskSystem_RunFrame`, 0821A054) after poll TICK, checks the bytes at ADDR are zero, writes the block, runs the original `Script_RunBlock(ADDR, 0)` (0821AFB4) on the live stack, returns to the scheduler, restores the interpreter cursor and result, prints `covblock-return TICK ADDR LENGTH SCENE ENTRIES RESULT`. Ordered with `covcall` in one list. |
| `tools/portcov/measure.mjs` | `monitor().stage(command)` runs a block from a hook on the first scheduler entry after a poll and appends it to the command list the ROM replays; `dispatchBlock` is the port twin of `cov_block` (same checks, same proof). `scriptFor` emits `covblock`; the ROM proof is parsed and compared with the port's. |
| Stage region | 0203BC00–0203C3FF: free EWRAM between `gRandomTable` (0203B400, 0x800 bytes) and `gGameStateStorage` (0203C400; `GameState_SelectRamBase` only moves upward). No ROM literal points into it. Blocks are packed 4-aligned, never overlap, and stay in place (an actor may keep pointers into its block). |
| `tools/testbench/scenario.mjs` | `staged: true` with a strict monitor: `s.spawn`, `s.command` and the registry placement (C7DC) stage their blocks instead of writing port scratch, and are not mutations. Any other host call or RAM write still makes the run port-only. Task-actor placement pokes are skipped in staged runs. |
| `tools/testbench/smoke.mjs` | `staged: true` drops the sword equipment pokes and the forced defeat; creation, the 600 idle frames and the input attack stay. |
| `tools/testbench/worker.mjs`, `control.mjs` | kind `staged-on-both` when blocks were the only staging. After a ROM match, the command-omitted control replays the recorded movie without blocks on both engines (`rom.control`); `stageCaused` lists the ROM-agreed functions only the staged run entered. A failed control demotes the run to `incomplete`, as `run.mjs` does for movies. |
| `tools/portcov/run.mjs list` | Adds `staged/KEY` for every spawn entry except the two stage fixtures and the two native pools; `actor/KEY` stays as the port-only case (it keeps the equipment and forced damage). |
| Diagnostics | `tools/testbench/stage_rundir.mjs RUN OUT` makes a tickdiff directory from a staged run; `tools/autopilot/tickdiff.mjs` replays its `commands` on the port and keeps the harness's `covblock` lines; harness `peek ADDR` prints a bus read (open bus included). |

Run one: see "Staged on both" in `tools/testbench/README.md`. Regression test:
`node --test tools/testbench/test.mjs` ('a staged Mummy agrees with the ROM, and the
command-omitted control lacks it').

## Results (measured)

All 188 catalog spawn entries, run with `tools/portcov/run.mjs run` one by one (build/stage),
port wasm at this branch. 181 used blocks only (staged-on-both); 2 stage fixtures (7F5E, AB8E)
need no block and already match as `play`; 5 stay port-only (three link displays inject an
`AreaEffectLinkState`, two native pools call C directly).

| Of the 181 staged-on-both | No BIOS window | Window 055EC002 (committed) |
|---|---:|---:|
| ROM match, control match | 169 | 172 |
| Projection differs | 4 | 0 |
| ROM interval error (port continues) | 8 | 4 |
| Port trap at creation | 0 | 5 |

(An intermediate run with the window word E55EC002 also trapped on 2687, 9053 and E02A.)

The six largest port-only sources named in the previous note all agree (before and after):

| Key | Actor | Polls | Port entries | ROM-agreed | Only with the stage |
|---|---|---:|---:|---:|---:|
| E00D | Scene Palette Fade | 2,374 | 1,097 | 1,058 | 13 |
| DB8D | Sword | 2,374 | 1,170 | 1,131 | 86 |
| BD3D | State Actor | 2,374 | 1,127 | 1,088 | 43 |
| F41A | Roaming Object | 2,374 | 1,096 | 1,057 | 12 |
| 80E2 | Roaming Object B | 2,374 | 1,096 | 1,057 | 12 |
| BEF5 | Mimic | 2,318 | 1,187 | 1,148 | 103 |

Gain against `coverage/ledger.tsv` at `03c887de90` (a scratch script that reads the runs' `measurement.json`):
the ledger has 7,680 symbol functions with ROM agreement, 7,930 entered, 250 port-only. The
172 matching staged runs add 197 functions with ROM agreement: 179 of the 250 port-only and 18
that no recipe entered. All 197 are in the runs' `stageCaused` lists (the command-omitted
controls do not enter them). By category: field objects 52, monsters 45, effects 40, scene
actors 29, menus 22, engine 5, player 2, link 1, bosses 1. Most per run: E00D 13, DB8D 12,
BD3D 11, 80E2 10, F41A 10, 01A2 9, 162E 9. 71 port-only functions stay without agreement.

## Port difference: null-pointer reads see the GBA's BIOS open bus

Four staged runs differed: Mummy 6913 (room actor z 1906 port, 1920 ROM at poll 1695),
Ratatosk 1E93 (boss x 737/720 at poll 1802), room actors CCD3 and DFDC.

Traced for the Mummy with `stage_rundir.mjs` + `tickdiff.mjs --ticks 1689..1695`:

* poll 1690: only `colliderB.offset.pad` differs (port FFFF, ROM 0200): `Mummy_InitCollision`
  leaves `attackOffset.pad` uninitialized and `Collider_Init` copies the 8-byte vector (store at
  0821FEEC). Patching it on the port changed nothing downstream (harmless stack padding).
* poll 1691: behavior, `counter2AC` and `group.homeRoute.point` differ. Per-poll function sets
  (ROM `mark` segments versus the port's coverage map) show the port alone entering
  `SceneActorRoute_AdvanceActorPoint`, `Route_AdvancePoint` and
  `SceneActorMovement_ResolveRoutePosition` on poll 1690.
* Cause: the synthesized Mummy has no home route, so `homeRoute.point` is NULL on both engines.
  `SceneActorRoute_UpdateWaitPhase` reads `point->attributes` (address 6) and
  `Route_GetCurrentPointNodeId` reads `point->nodeAndFacing & 255` (address 4) through NULL.
  The harness probe at 0821E7E8 shows the ROM loading 02 there; the harness's new `peek`
  reads E55EC002 from 00000000 at every sampled frame (the BIOS returns its last fetched
  opcode, the value after an interrupt returns). The ROM waits two frames before advancing the
  route; the port read 00 (its wasm stack bottom, `--stack-first`, plus leftovers of earlier
  null stores, which the GBA drops) and advanced at once.
* Fix (`port/game/game.c`): the port writes the open-bus word over 00000000–00003FFF at boot and
  every frame. All four differences then match the ROM, with matching controls.
* The word is 055EC002, not E55EC002: the GBA ignores address bits 28–31, so either names the
  same palette mirror as a pointer, and 055EC002 stays inside the port's 160 MiB. Bytes 0–2 and
  the low halfword are the measured value; a null word read's top byte or sign is not.
* Cost, measured: five menu creators staged in the field (Mode Menu 0BFE, Name Entry 2687,
  Password Menu 648F, Options 96CD, Script Prompt A67B) build out-of-range addresses from the
  window and trap in the port (`memory access out of bounds`, e.g. in `Menu_DrawText`,
  `NameEntry_Initialize`, `PasswordMenu_BuildLabels`). 2687 matched the ROM while the window
  read zeros; the ROM intervals of the other four ended in a `portcov-v3 error` before the fix
  too. With E55EC002, Scrolling Background 9053 and E02A trapped as well (`BgGfx_LoadTilemap`);
  with 055EC002 they match the ROM. A sample of ordinary recipes with the fix
  (`rebuild.py --only`): `auto/b26`, `auto/b29s`, `auto/t77`, `auto/t77-erased-opening`,
  `auto/pilot-hresvelgr-boundary-pass`, `auto/tutorial-otenko-controller` pass with a ROM match;
  `auto/options-tutorial-otenko` is a runner error, as in `coverage/SUMMARY.md` at `03c887de90`.
  A complete fix for the traps needs GBA address decoding of wild pointers (4 GiB wasm memory
  reads zeros instead of trapping: `new WebAssembly.Memory({initial: 65536})` costs 36 MiB RSS
  in node 19), which touches every host of the port; not done here.

## ROM interval errors (open)

After the fix: Screen Message 3A31, Sound Test 5CBB, Option Menu F86E and Result Prompt B0BC
(the ROM harness timed out, 46 s, at poll 2306). These are menus and prompts created in the field arena
outside their screens. The ROM interval ends in `portcov-v3 error` at the poll when the menu's
own timer or input acts (Option Menu F86E: poll 2290, 600 polls after creation); the port keeps a
valid projection and normal field play. For F86E the ROM still runs `Input_UpdatePadStates` in the
stalled segment (harness `mark` coverage), so the error is the harness's `count_tick` check
(an invalid live projection or an illegal opcode), not missing polls. Not traced further.

## Ledger (owned by the ledger lane)

* No change is needed to credit these: `rebuild.py calculate()` already credits a scenario whose
  measurement has `kind: 'staged-on-both'`, a `portcov-v3` ROM match through the last poll, and
  `rom.entries`. `run.mjs list` now yields the `staged/KEY` cases; the scenario cache key covers
  `tools/testbench/*` and `measure.mjs`.
* Wanted, if committed movie recipes should carry blocks too: in `tools/portcov/recipe.py`
  `stage_commands`, accept `{"afterTick", "op": "runblock", "address", "bytes"}` with `address`
  4-aligned in 0203BC00–0203C3FF, `bytes` lowercase hex, `address + len(bytes)/2 <= 0x0203C400`,
  no overlap between blocks (the same rule as `measure.mjs validBlock` and the harness), and no
  `procedure`/`args`; `rebuild.py movie_prefix` keeps them like `callproc`.
* The port fix changes the wasm, so the next full rebuild reruns every recipe; the sample above
  is the only measurement of ordinary recipes with it.

## Next steps

1. Full ledger rebuild with `staged/*` (ledger lane); the staged runs here add 197 symbol
   functions with ROM agreement against the current ledger.
2. Decide the BIOS window trade-off: keep (four actors agree, five synthetic menus trap) or give
   the port 4 GiB memory so wild GBA addresses read instead of trapping.
3. Trace one ROM interval error (F86E, poll 2290) with `romwatch`-style harness runs: find which
   projection list the Option Menu corrupts on the ROM and what the port does instead.
