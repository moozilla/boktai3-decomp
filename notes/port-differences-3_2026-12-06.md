# Port versus ROM differences, part 3 (wild pointers), 2026-12-06

Tags: #port #coverage #bios

Follows [part 1](port-differences_2026-12-06.md) and [part 2](port-differences-2_2026-12-06.md).
Branch `claude/wk-diff3` (main `7fc9be974b` + `wk-diff2` + `wk-stage4`). Polls are zero-based
input polls. The three places the staged-monster worker worked around
([staged-frontier-3](staged-frontier-3_2026-12-06.md), "Findings") were reproduced with the
skipped handlers put back, run on the ROM, and fixed in the port's memory layer; then the class
was scanned for systematically.

Tools added: `tools/portcov/diagnostics/staged_diff.mjs` (a staged or ordinary recipe on both
engines through the harness's `portcov-v3 check`, RAM dumps at chosen polls, ROM `probe`s, a ROM
savestate at a poll for a free run, `--watch FUNC` for port arguments); `port/build_game.py
--wild-scan` with `port/game/wild.c` and `tools/portcov/diagnostics/wild_scan.mjs` (section 4).

## The port changes (one mechanism)

| Commit | Change |
|---|---|
| `46eaf14107` | `core/memory.c` keeps 00000000-00003FFF filled with the CPU's BIOS latch word: E55EC002 after an interrupt returns; after a system call E3A02004, or E55EC002 when HBlank interrupts are on (IME, IE bit 1, DISPSTAT bit 4: one returns every 1,232 cycles, so a read a few hundred instructions after a SWI sees E55EC002 on the GBA). Every SDK entry (Div ... VBlankIntrWait, `hw_system_call`) ends in `hw_bios_return`. Game code compiled with `-fno-delete-null-pointer-checks` and `-fwrapv-pointer`. |
| `723a62a854` | `port/core/align.py` (stage 2): each naturally aligned 2/4-byte load or store of game code through a non-local pointer goes through `llvm.ptrmask` with the ARM7's alignment (100,296 accesses). Loads read the aligned value without the ARM's rotation. |
| `6f27604c37` | The same pass sends every non-local scalar store below 00004000 to a sink (01FFFF00): the BIOS is read-only, and stores through NULL (`m4aSoundInit`, `Player_InitVisualState`, `Task_Kill`, ... section 4) had overwritten the window. |

mGBA (the comparison engine) models the latch the same way: `src/gba/memory.c` returns
`biosPrefetch` rotated by `address & 3` for any load below 00004000 made outside the BIOS; its HLE
BIOS ends the IRQ return with `.word E55EC002` and the SWI exit with `.word E3A02004`
(`src/gba/hle-bios.s`), and `GBASwi16` sets E3A02004 after the SWIs it runs in C. Not modelled:
E25EF004 while an interrupt handler runs (switching the 16 KiB window twice per interrupt cost
~505 rewrites per poll with HBlank interrupts on; no handler was seen reading through NULL), and
E3A02004 in the first scanline after a SWI while HBlank interrupts are on (seen once, below).
Measured rewrites with the model: 2 per run (`staged-registry-ghosts`, `ratatosk-pile-driver`):
HBlank interrupts are on through ordinary play. Replay time `ratatosk-pile-driver` 6.8-6.9 s before
and after the three commits; module 4,477 KiB -> 6,030 KiB.

Relation to `claude/wk-ledger3` (`6a2c8e8438`, `b4baab5898`): that branch fills 00-3F with
E55EC002 at every interrupt return in `port/game/game.c` `invoke()`. This branch covers the same
word over the whole region (reads at NULL+0x418, +0x452, +0x457 and +0xDF0 occur in ordinary
play, section 4) and adds the SWI word, NULL-load preservation and dropped stores. The two
`invoke()` edits conflict textually; take this branch's (`port_bios_open_bus(PORT_BIOS_AFTER_IRQ)`)
and drop `bios_open_bus`/`BIOS_WINDOW_WORDS` from `game.c`.

## 1. Ghost restore (handler 0), Lifeless Town 3148

| | |
|---|---|
| Recipe | `staged-registry-ghosts` with handler 0 (`registry_steps(..., restore=True)`); block at poll 7010 sends hide + RestoreInactiveDefaults to Ghosts 40675 and 40674 |
| First differing poll | 7012 (`staged_diff.mjs`: `rom: different, 7013 polls`): Ghost 40675 x |
| Address | 00000002, `definition->pointOffset` with `definition` NULL |
| Instruction | `Path_GetPointData` 0821E774 `ldrh r1, [r1, #2]` (called from `Path_GetPointPositionById` 0821E7F8; route ids 248 and 104, room has 5 routes) |
| C line | `src/scene/terrain/path/path.c:69` `return (...)(base + definition->pointOffset);` |
| Hardware (ROM probes, frame 7330) | r1 = E55E for both Ghosts (high half of E55EC002), data = 02030708 + E55E = 0203EC66, `Path_GetPointPosition(.., 0203EC66, 0)` |
| Port before | clang treated the NULL load as unreachable and read the definition past the table instead: data 02030708 and 02031010 (offsets 0 and 0908) |
| Fix | `46eaf14107` (window + `-fno-delete-null-pointer-checks`); port reads 0203EC66 for both, latch E55EC002 |
| Result | port and ROM agree through the close (7831); ledger `auto/staged-registry-ghosts pass, ROM match`, credited (`outcome:staged-room-actors-v1`), both Ghosts at HP 0 |

## 2. Crow target reset, Pirate Island 4683

| | |
|---|---|
| Recipe | `staged-registry-crows` now runs the whole `registry_spec` sequence (hide, resume, target resets 1/0, show, restore, handler 6, 7659, 286B, queries and setters, hide, C12A) on Crows 15497/15495/15494 |
| First difference | the port stops at poll 4067 (`RuntimeError: memory access out of bounds`), the first target reset (handler 5 mode 1 sent at poll 4065) |
| Address | FFFFFFFF, a 2-byte store crossing 4 GiB |
| Instruction | `ProximityVolume_TranslateBounds` 0821FDA2 `strh r1, [r6]` (r6 = route); called from `SceneActorRegistry_ResetRoute` with `actor->group.route` |
| C line | `src/scene/terrain/nav_mesh.c:545` `route->status = 0;` (and the earlier `route->mesh = 0xff;` at +4) |
| Hardware (ROM probes after a savestate at 4066, frame 4403) | `TranslateBounds(r0)` = FFFFFFFF, 003DAB64, 00113024 for the three Crows (a Crow has no route; the Chase-group offset holds other data). All stores land in the BIOS or unmapped space: dropped |
| Port before | wasm adds the store's constant offset without wrapping and cannot hold a 2-byte store at FFFFFFFF: trap |
| Fix | `46eaf14107` (`-fwrapv-pointer`: +4 wraps to 00000003), `723a62a854` (halfword stores at 00000003/FFFFFFFF aligned to 00000002/FFFFFFFE), `6f27604c37` (stores below 00004000 dropped) |
| Result | port and ROM agree through the close (5146); ledger `auto/staged-registry-crows pass, ROM match`, credited; all three Crows at HP 0 |

Not fixed, harmless here: the second and third Crows' stores go to 003DAB64.. and 00113024..,
unmapped on the GBA, inside the port's 4 MiB wasm stack below the live frames (the scan's `low`
class: outside [stack pointer, `__heap_base`)). Unused stack is rewritten before it is read.

## 3. Bat movement setters (60FB, 4E22), saved room of bank 0019

| | |
|---|---|
| Fixture | `tools/portcov/tests/bat_movement_crash.json` (`SPECS['registry-bat-movement']`), the setters in the block at poll 2449 |
| First difference | none before the crash: the ROM agrees through poll 2450 (`rom: complete, 2451 polls`); the port stops after poll 2450 |
| Address | 0000000C (mode 1); 00000004 with mode 0 |
| Instruction | `Callback_InvokeActor` 0824923C `bx r1`, from `SceneActorBehavior_DispatchPrimaryOrEnterState2` (lr 08131BBB) |
| C line | `src/scene/actor/behavior/SceneActorBehavior_DispatchPrimaryOrEnterState2.c`: `Callback_InvokeActor(actor, actor->base.callbacks284[actor->base.behavior2AA]);`. `SceneActorRegistry_SetMovementMode` mode 1 enters chase state 12 on a Bat, whose table has no entry 12 |
| Hardware (mGBA, ROM savestate at 2450, free run of 600 frames) | ARM at 0000000C, the prefetch-abort vector; the HLE BIOS handler returns into garbage, reaches 00000000 (reset vector), jumps to 08000000; `AgbMain` is entered 15,378 times in 600 frames, `Input_UpdatePadStates` never again (`Jumped to invalid address: 35B435B4` in the log). A real BIOS runs its own abort handler; not measured (no hardware), the game state is lost either way |
| Port | `port_icall` finds no code at 0000000C and stops; it now says `call into the BIOS region (the GBA crashes here) 0xc` (`port/game/icall.c`) |
| Decision | no behavior change: both engines stop polling. The setters cannot run on a Bat in a recipe with an outcome; `staged-registry-bat` keeps `movement=False`. The setters are covered with ROM agreement on the Mummies, Ghoul, Skeletons and others |

Regression: `node tools/portcov/tests/port_differences_3.mjs` (25 s) checks all three: Ghosts and
Crows agree with the ROM through their close; the Bat port stop names 0000000C and the ROM, from a
savestate at poll 2450, calls 0000000C once, polls no more in 600 frames and re-enters `AgbMain`
more than 1,000 times. Before the fixes, with the same driver: Ghosts `rom: different, 7013 polls`,
Crows `port: 4067 polls, ... memory access out of bounds`, Bat `call to unknown code address 0xc`.

## 4. Systematic scan: wild accesses by site

`python3 port/build_game.py --wild-scan` (build/port/game-wild/) inserts `port_wild_access(ptr,
site)` before every load and store of game code through a non-local pointer (140,406 sites).
`port/game/wild.c` records an access when its address is in the BIOS (`bios`), in
00004000-01FFFFFF outside the live wasm stack and data (`low`), in a mirror or unmapped GBA range
(`ewram-mirror`, `iwram-mirror`, `io`, `video-mirror`, `rom-open-bus`, `rom-mirror`, `sram`,
`high` = 10000000+), or misaligned. Calls through such addresses show as the run's fatal line.

Scanned (`wild_scan.mjs`, the final port): the 7 long ordinary recipes `t77` (732,878 polls, 226 s),
`lane9-solar-exposure-timestamp` (198,541), `b29` (95,705), `ratatosk-pile-driver`,
`bank0085-dream-strike`, `credits-new-cycle`, `bank0004-seal-release`, and all 31 `staged-*`
recipes. No run faulted or stopped. 62 sites in 34 functions:

| Function (unit) | Site kind | Address(es) | Count, recipes, first | ROM (hardware) | Port now |
|---|---|---|---|---|---|
| `SceneHud_CanOpenSecondarySelection` (ui/pause/menu) | ld u8 `owner->actionMode` before the NULL test | 00000418 | 83,417 in 5, b29@7305 | latch byte 02 (probe 08168E4C: r0 = 02 at 15 hits) | 02 (agrees) |
| `Hud_DrawEnergyMeter` (ui/hud/display/hud.c) | ld u8, ld u32 | 00000418, 00000020 | 13,107, t77@136715 | latch | latch |
| `Hud_DrawWarningMeter` (hud.c) | ld u8 | 00000457 | 13,107, t77@136715 | latch | latch |
| `ActionRecord_CopyFromEntry` (system/inventory) | ld u8 x2, ld u32 | 00000000, 00000004-0C | 901-2,703 in all 38, @1398 | latch | latch |
| `Player_EvaluateItemStatA` (player/stats) | ld u8 | 00000000 | 582 in 38, @1398 | latch | latch |
| `Player_InitVisualState` (player/appearance) | st u16, st ptr | 00000006, 0000000C | 660 in 38, @1398 | dropped | dropped |
| `ReverseResistance` (player_visuals.c) | ld u8 + st u8 | 00000452-55 | 112 in 21 | latch / dropped | latch / dropped |
| `m4aSoundInit` (lib/m4a) | st u8, st ptr | 0000000B, 00000018 | 608 in 38, boot | dropped | dropped |
| `m4aMPlayStop`, `MPlayStart`, `m4aSongNumStop` (lib/m4a) | ld u32 / ld ptr | 00000034, 00000000 | 4,848 in 38; 42; 9 | latch | latch |
| `Anim_SetSequence` (engine/video/anim) | ld u16 `entry->offset`, ld u8 x2 with `data` NULL | 00000005-06 | 1,228 in 5, b29@1951 | E55E, once E3A0 (b29 frame 2174: a SWI in the same scanline) | E55E |
| `DisplaySequence_ReadCommand` (inline in Anim_SetSequence.c) | ld u16 at NULL + the latch offset | 0000E55E, E560, E6DC | 2,188 in 7, b29@1951 | **CPU open bus 4008** (probe 08220D02; the Thumb opcode at the load + 4, `ands r0, r1`) | **0**: differs |
| `DisplaySequence_StepSprite` (bosses/vanargand) | ld u16 x3 | 0000E55E, E6DC | 960 in 2, dream-strike@15945 | CPU open bus | **0**: differs |
| `BgGfx_LoadTilemap` (engine/video/background_tilemap.c) | ld u16 x5 through a latch word used as a pointer | E55EC002-E55EC112 | 1,536, staged-effect-object-destroys@2199 | open bus | **0**: differs |
| `FloorTrapPool_FindByName`, `FloorTrapPool_IsReadyFromScript`, `FloorTrap_TestSlot` (objects/floor_traps.c) | ld u32/ptr at NULL+68/3C, then at E55EC08E (misaligned), E55EC0C2 | | 1-2, staged-scene-queries@1519 | latch, then open bus | latch, then **0** |
| `memcpy` (lib/libc) | ld u32 x4 | 00000000-3C | 4, staged-effect-object-destroys@2199 | latch | latch |
| `ScrollingBackground_Initialize`, `SceneEffectQueue_UpdateEffects` (effects) | ld u8 | 00000000, 00000002 | 1; 300 | latch | latch |
| `ActorSprite_InitPartDrawings` (player/appearance/character_model.c) | ld u32 | 00000044 | 35 in 2, b29@12751 | latch | latch |
| `Dog_LeapTowardTarget` (monsters/dog.c) | ld u8 | 00000000 | 2, b29@37502 | latch | latch |
| `SceneActorTarget_ResetContactResponse` (scene/actor/reaction) | ld u8 | 00000008 | 25 in 2, b29@46261 | latch | latch |
| `Terrain_FindBoxesById` (scene/terrain/path) | ld u8, ld u16 | 00000000, 0E, 1A | 66, b29@9045 | latch | latch |
| `SceneActorAnimation_SelectDirectionalEntry` (scene/actor/animation) | ld u8 x2 | 00000008-0D | 3, staged-registry-bat@2090 | latch | latch |
| `Nav_IsPositionInMesh`, `Path_GetPointData` (scene/terrain) | ld u16 | 00000004; 00000002 | 1; 5 (Ghosts) | latch | latch (section 1) |
| `ProximityVolume_TranslateBounds` (scene/terrain/nav_mesh.c) | st u16 x5 | 00000000-06, 00113024-2A, FFFFFFFF; misaligned | 24 in 7 | dropped | dropped / aligned; `low` stores into dead wasm stack (section 2) |
| `SceneDistance_ClearLinkedEntry` (bosses/ratatosk) | st u32 | 00000DF0 | 12, ratatosk-pile-driver@13654 | dropped | dropped |
| `FrameDisplay_GetCompactFrameIndex` (player/effects/burst) | ld u16 | 00000000 | 8,994, ratatosk-pile-driver@2068 | latch | latch |
| `Task_Kill` (engine/task_scheduler.c) | ld u16 + st u16 | 00000012 | 1, t77@514 | latch / dropped | latch / dropped |
| `Shadow_UpdateTerrain`, `ShadowTerrain_CellIndex` (effects/shadows) | ld u16 x3 | 00000000-04 | 78, t77@634468 | latch | latch |

(Counts are summed over the recipes; "@N" is the first poll in the first recipe. `latch` = the
byte or halfword of E55EC002 at `address & 3`.) No access hit a RAM mirror, the I/O space past
0400, the ROM past the cartridge, the ROM mirrors or SRAM, and no run called into the BIOS or
unknown code.

Before this branch the port read 0 at every `bios` load above (page 0 was never written), and wrote
the `bios` stores into page 0, where later NULL loads read them back. With the model every `bios`
load agrees with the GBA except inside interrupt handlers (E25EF004) and in the first scanline
after a SWI.

### Still differing: CPU open bus (`low`, `high` loads)

Five functions load through an address built from a BIOS read: `Anim_SetSequence` on NULL
animation data takes `entry->offset` = E55E from address 6, so the frame command is read at
0000E55E; `BgGfx_LoadTilemap` and the floor-trap pool use a whole latch word as a pointer
(E55EC0xx). On the GBA those addresses are unmapped and read the CPU's prefetched opcode: measured
4008 for `DisplaySequence_ReadCommand` (the halfword at the load's address + 4, as the ARM7 does
for Thumb code in ROM), so the ROM's `frameWeight` is 8 where the port's is 0. The port has no
program counter for a load, so it cannot produce that value in general; a per-site table (port IR
load -> ROM instruction address -> opcode at +4) would. The strict replays of all seven long
recipes and the staged recipes still match the ROM (below), so none of these reached the
projection in those runs.

## Verification

* `rebuild.py -j3 --entry-only --only` on 22 recipes (all 13 `staged-registry-*`, the eight
  soft-reset recipes of part 2, `pilot-hresvelgr-boundary-pass`) with `723a62a854`: all
  `pass, ROM match`; `staged-registry-ghosts` and `-crows` credited.
* Final port (`6f27604c37`): `rebuild.py -j3 --entry-only --only` on 55 recipes (all `staged-*`,
  the long recipes of the scan, the soft-reset recipes, every `pilot-hresvelgr-*`,
  `checkpoint/lifeless-town-reset`): all 55 `pass, ROM match`; 6,302 symbol functions entered,
  6,248 with ROM agreement; replay 952.9 s. (`238558afa5` only moves the latch code between
  files; `port/hw/build.py` passes native and wasm32.)
* `soft_reset_null_page.mjs` on the final port: `AgbMain entered 2 times, 386 polls after the reset`.

## Next

1. CPU open bus for loads from unmapped addresses: map the scan's five `low`/`high` sites to their
   ROM load instructions and return the opcode at +4 (or rule them unreachable in shipped play).
2. Model E25EF004 inside interrupt handlers only if a handler is found reading through NULL (rerun
   the scan with a handler-entry flag).
3. Move the port's wasm stack and data out of 00004000-01FFFFFF (for example above 10000000), so
   wild stores like the Crows' 003DAB64 cannot reach live port memory; check the tools that assume
   module data below 02000000 (`port/agent/session.mjs` snapshots, the recorder).
4. Rerun `wild_scan.mjs` over the whole corpus when a new staged family lands.
