# Ledger rebuild 3: wk-diff3 verified, Sword traced, registry outcomes, CPU open bus (2026-12-06)

Tags: #port #coverage #tooling #testbench

Branch `claude/wk-ledger4`, follows [ledger rebuild 2](ledger-rebuild-2_2026-12-06.md) and
[port differences 3](port-differences-3_2026-12-06.md). All runs `nice -n 15`, `-j3`. All figures
measured.

## Figures

C progress inventory (11,810 functions); "agreed" is strict agreement with a reviewed outcome.

| Ledger | Recipes | Entered | Agreed | Ordinary | Staged | Symbol agreed / entered |
|---|---:|---:|---:|---:|---:|---:|
| I: committed before this lane (b4baab5898) | 925 | 8,437 | 8,242 | 7,370 | 872 | 8,101 / 8,292 |
| J: + wk-diff3 (BIOS open bus, alignment, dropped low stores), 13 `staged-registry-*` (594efbb470) | 938 | 8,483 | 8,292 | 7,370 | 922 | 8,151 / 8,338 |
| K: + Sword fix, registry-actor outcomes (35bba7569f) | 938 | 8,484 | 8,314 | 7,370 | 944 | 8,173 / 8,339 |
| L: + CPU open bus sites, wk-stage5 | 944 | 8,510 | 8,429 | 7,370 | 1,059 | 8,286 / 8,365 |

I to L: +187 agreed (+50 J, +22 K, +115 L), +73 entered. L against K: no regression (status,
ROM match, credit, ROM-agreed entries); 17 newly credited, all from wk-stage5 (its 6 new recipes
and the 11 recipes whose outcomes it added). The one `different` replay is still
`auto/t77-implicit-intro-control` (a control, different in I too).

Distance to done after L (11,810): agreed in ordinary play 7,370; staged on both engines only
1,059; entered without agreement 81; not entered: needs real play 1,475, never called 750, near a
save 621, needs a peer or hardware 352, stageable 102. 3,381 (28.63%) not agreed.

## 1. wk-diff3 verification (rebuild J against I)

`origin/claude/wk-diff3` merged (7cd8f4e4db); `invoke()` in `port/game/game.c` takes its
`port_bios_open_bus(PORT_BIOS_AFTER_IRQ)`, the earlier 00-3F fill is gone (the file is now
identical to wk-diff3's). Rebuild J replayed all 938 recipes cold (no reuse across the port change).

Recipe by recipe against I's digest (`status`, ROM status, strict interval, credited, polls; and
the set of ROM-agreed entries of each recipe):

* **No regression.** No recipe lost its status, its ROM match, its strict interval or its
  credit; no recipe lost a single ROM-agreed function entry; poll counts are unchanged.
* Improved: the 13 `staged-registry-*` recipes (new on main, not in I) all `pass, ROM match`,
  credited (`outcome:staged-room-actors-v1`): bat, crows, ghosts, ghoul, luns, mimic, mummies,
  octopuses, skeleton-variants, skeletons, slimes, tentacle, vorn.
* Changed entries without agreement loss: 19 recipes enter 1-11 trace IDs more or fewer on the
  port (the latch code moved into port functions). One function is no longer entered anywhere:
  `Modifier_ScaleDefaultStat` (0811E660), entered before only by `auto/native-projectile-effect`
  on the port and never agreed; that recipe now agrees on 2 more functions (881 against 879).
* The named checks: staged 6913, 1E93, CCD3, DFDC, 2687 `pass, ROM match` (1E93 and 2687
  credited by `staged-task-v1`; 6913, CCD3, DFDC credited after K, section 3);
  `port_differences_3.mjs` (Ghosts agree through 7831, Crows through 5146, Bat stops at
  0000000C, ROM 15,378 AgbMain entries), `soft_reset_null_page.mjs` (2 entries, 386 polls after
  the reset), `soft_reset_host_call.mjs` (2 entries, 687 polls after), `port/hw/build.py`
  (native and wasm32 PASS). Rerun after the open-bus change (section 4): same results.

## 2. The Sword (`staged/DB8D`)

| | |
|---|---|
| Symptom | task observer: position port [92, 732, 76], ROM [94, 732, 73] at poll 1764 |
| Series | both engines show the same 3-poll cycle from 1691; the ROM starts its orbit (dash) at 1764, the port at 1804 |
| First RAM difference that matters | `fieldD53` (task + 0xD53, 0200FF77): ROM 1 at poll 1723, port 0 (`tickdiff.mjs` on `stage_rundir.mjs` output) |
| ROM writer | harness `watch 200ff74:4`: frame 1940 pc 080F26D4 `strb` in `Ivy_WaitForPrimaryActionCompletion` (+0x24), after `Callback_InvokeActor(p, p->colorUpdate)` returned nonzero |
| Callback | `colorUpdate` = `Ivy_InitColorTransition` (080F1C08; `watch 200ff14:4`), which falls off the end: r0 is never written, so it returns `p` (0200F224); the caller tests the low byte (24) |
| Port | clang returned 0: the first color step did not count, the pulse needed a second cycle (36 polls), so the dash began 40 polls late |
| C | `src/monsters/ivy/ivy.c` `Ivy_InitColorTransition` |
| Fix | `return (s32)p;` plainly does not match (46 bytes); under `#ifdef UBFIX` it does (`tools/check.py` MATCH), commit 3c1ef72a39 |
| Result | `staged/DB8D` `pass, ROM match`, credited `outcome:staged-task-v1` (acts, close 2358, control fails) |

Also seen, not fixed: the Sword's colliders copy a `struct ContactPackedVector` local whose
fourth halfword is padding never written (`Sword_InitAttackComponents`); the copies differ at
task + 0x1E2 / 0x1EA ... (port FFFF/0000, ROM 0200/6108, GBA stack leftovers). No reader found;
the projection and the task observer agree.

## 3. Registry-actor outcomes (`staged-room-v1`)

The 18 registry actors (RoomActors, no task) now close on the projection's room-actor rows:

| Piece | What it does |
|---|---|
| `staged_outcomes.py` `room_outcome` | for a registry-kind `staged/KEY` run whose ROM status is match: the room rows (category, ID) new one poll after the block (one `afterTick` for all blocks); their position and health form the state; `existence` / `acts` (`changed`) / `destroyed` with the close at the last change, as for tasks |
| `staged_outcome.mjs` `stagedRoomOutcome` | checks every sample on the portcov-v3 samples; the ROM matched them byte for byte at every poll, so one check covers both engines |
| `control.mjs` | returns the control's samples; the predicate must fail there |

Result (rebuild K): all 18 credited, control fails for all: 05A5 98EC 2D30 E131 F836 destroyed;
0AC7 1744 3F99 680E 6913 87E4 9E8D AD03 BEF5 C3BC CCD3 DFDC F8BE acts. Still without an outcome:
11 adopted tasks (0E37 1745 4E69 5941 6273 B164 C0B0 CC28 D854 DFC6 FB8C: no projection row and no
header field changes at the block; they need a watch on the task the block changes), 10 slot
actors, 3 port-only, 8 menu hangs.

## 4. CPU open bus at the wild-scan sites

`python3 port/build_game.py --wild-scan` and `wild_scan.mjs` on b29, bank0085-dream-strike,
staged-effect-object-destroys and staged-scene-queries list the loads from unmapped addresses by
site. Each site now reads the CPU's prefetched opcode: `port_open_bus_load` (core/memory.c) returns
the halfword at the original load + 4 (both halves for a word) when the address is in
00004000-01FFFFFF outside the live wasm stack and data, or 10000000 and up; `align.py` routes the
sites in `OPEN_BUS` through it (keyed by the scan's unit, function and ordinal; a type mismatch
stops the build).

| Site (unit, IR function #ordinal) | Address read | ROM load | Value | Reached in | Evidence |
|---|---|---|---|---|---|
| Anim_SetSequence.c, ReadCommand #1 | 0000E55E | 08220D00 | 4008 | b29 poll 1951 (ordinary) | probe 08220D02 r1 = 4008 (wk-diff3); b29 RAM at 1952: the `0808` frame weights at 0200FF9A and 020100D0 now agree |
| Vanargand_UpdatePartAnimation.c, StepSprite #3 #6 #12, ReadCommand #1 | 0000E55E-E6DC | 081A7326, 081A7332, 081A735E, 081A73F2 | 8228, 4010, 4010, 4008 | bank0085-dream-strike poll 15945 (ordinary) | RAM at 15950 and 15960: the part animation state (0200DF70-0200DFC6, 4 runs) differed before and agrees now |
| background_tilemap.c, BgGfx_LoadTilemap #83 #84 #86 #88 #90 | E55EC002-E55EC112 | 08216C4A, 08216C5E, 08216C68, 08216C76, 08216C80 | 4020, 1960, 18E0, 1960, 3701 | staged-effect-object-destroys poll 2199 (staged) | layer 0's window at 02037000 (2 KiB): before 4 runs (all zero on the port), now 3 runs of 10-62 bytes |
| floor_traps.c, FloorTrapPool_FindByName #3 | E55EC08E | 0810822E | D0E9D0E9 | staged-scene-queries poll 1519 (staged) | static: the slot pointer is the latch word |
| floor_traps.c, FloorTrapPool_IsReadyFromScript #1 | E55EC0C2 | 081082C2 | 0049 | staged-scene-queries poll 1519 (staged) | static |

How the BgGfx group was found: on the ROM the redraw runs inside the staged block (harness probes
do not fire there); after it the ROM's layer 0 has flags 1 and map = metatiles = E55EC002, and
its window holds 1960 in the upper rows and 18E0/3701 in the lower: of the nine metatile groups in
BgGfx_LoadTilemap only 6C6.. and 79A.. give those opcodes (identical in both).

Not explained (residual): in three window rows the ROM's lower-left metatile word is 7047, 4018,
2040, 0028, 4042 or 00FD instead of 18E0, while the other three words of the same metatile are
the opcodes above. In b29 the stored animation data word at 020100CC is E3A0/2000 on the ROM
and E55E/C000 on the port: the after-SWI latch E3A02004, read in the scanline after a SWI with
HBlank interrupts on (not modelled, wk-diff3 note), and 0201004A differs (DF08 against 0). All
strict replays still match.

Strict replays after the change (`rebuild.py --only`): b29, bank0085-dream-strike,
staged-effect-object-destroys, staged-scene-queries all `pass, ROM match`.

## Timings

| Run | Change | Wall | User CPU |
|---|---|---:|---:|
| J | wk-diff3 port change, ROM cache warm (cloned from wk-ledger3) | 27:54 | 5,273 s |
| K | ivy.c and testbench changed (all testbench recipes and units touching ivy rerun) | 25:16 | 5,008 s |
| L | open-bus sites (four units), wk-stage5 | 25:14 | 5,001 s |
| port `build_game.py -j3` | stage 1 cached | 1:10-1:20 | 118-128 s |
| port `--wild-scan` build | | 2:15 | 236 s |
| `wild_scan.mjs`, 4 recipes | | 0:33 | 34 s |

## Next

1. Adopted tasks (11): watch the task the block changes (the creator returns a task present
   before the block), or restage on a fresh scene.
2. The after-SWI latch E3A02004 in the scanline after a SWI (b29 020100CC); the residual
   window words of section 4.
3. Rerun `wild_scan.mjs` over the corpus after each new staged family; extend `OPEN_BUS`.
4. `claude/wk-pilot-c` was not pushed when this lane ended: merge it and rebuild warm.
