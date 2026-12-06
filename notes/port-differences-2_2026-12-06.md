# Port versus ROM differences, part 2 (soft reset, command results), 2026-12-06

Tags: #port #coverage #ubfix #rfu

Follows [part 1](port-differences_2026-12-06.md). Polls are zero-based input polls
(`Input_UpdatePadStates` entries); "frame" is the engine's own video frame count.

## 1. Soft reset

### What the hardware does (traced on the ROM)

`pilot-vanargand-head-chase-quit` (bank 0071), harness probes on the stop path. Everything
happens in one frame; `gSTWIStatus` (03006A50) and `gRfuStatic` (03006A84) are 0 because no
wireless session ever ran `rfu_initializeAPI`.

| Frame | Step | Measured |
|---:|---|---|
| 9039 | last poll (8781), `System_ShutdownAndSoftReset` entered | |
| 9041 | `rfu_REQ_stopMode` -> `AgbRFU_SoftReset` | `ldrb r0,[NULL+0xA]` (timerSelect) = **0x5E**: BIOS open bus, byte 2 of mGBA's post-IRQ latch E55EC002 |
| 9041 | timer wait `while (*timerL <= 0x11)` | timerL = 0x04000278, unused I/O: reads return CPU open bus, the next opcode `cmp r0,#0x11` (0x2811), so the loop ends at once |
| 9041 | `AgbRFU_checkID(8)` | timerSelect read again = **0xA0** (byte 2 of the post-SWI latch E3A02004, after `CpuFill32` in `Sio32IDInit`); timer 0x04000380 is unused I/O, open bus 0x281F ends each wait; returns 0 after 64 tries |
| 9041 | `STWI_poll_CommandEnd` | `sending` = [NULL+0x2C] = **0x02** (not 1): no wait |
| 9041 | `SoftReset(0xDC)` | |
| 9123 | first poll after the reset | 82 frames of boot with no poll: soft-float sun/moon tables (`Time_CalculateLunarLongitude`, `Time_CalculateSunriseSunsetCore`, `__muldf3`, ...) |
| ~9340 | KONAMI logo | |

The stores through NULL are dropped (BIOS ROM). For the NULL-read lane (`claude/wk-ledger3`):
the three NULL reads above are the mGBA HLE latch values the ledger-rebuild note predicted,
E55EC002 after an IRQ return and E3A02004 after an SWI, read at byte `address & 3`.

### (a) the dark screen after the game over's No

Not reproducible on main (`7fc9be974b`): the port resets, reaches the title and agrees with
the ROM. The note's observation came from a port with the BIOS open-bus fill at address 0.
Reproduced by filling the port's page 0 with E55EC002 (`port_after_movie.mjs --null-fill
E55EC002`, `tools/portcov/tests/soft_reset_null_page.mjs`):

| | |
|---|---|
| First differing poll | 8782 (the first poll after the reset): the ROM polls at frame 9123, the port never again |
| Instruction | `AgbRFU_SoftReset` (08244010) +0x16 `ldrb r0,[r0,#0xa]` through NULL `gSTWIStatus`; +0x3A `ldrh r0,[r2]` spins |
| C line | `src/lib/rfu/librfu_stwi.c`: `timerL = &REG_TMCNT_L(gSTWIStatus->timerSelect); ... while (*timerL <= 0x11)` |
| Port cause | the fill gives timerSelect 0x5E as on hardware, but the port reads unused I/O 0x04000278 from its I/O array (`hw_read8`: the 0 the loop stored there), not as CPU open bus, so the wait never ends (wasm stack: `AgbRFU_SoftReset` -> `port_bus_load_i16` -> `port_spin_advance`) |
| Fix | `44a6952437`: under `UBFIX` a NULL `gSTWIStatus` selects timer 0 in `AgbRFU_SoftReset`, `AgbRFU_checkID` and `Sio32IDInit` (units MATCH) |
| Regression | `soft_reset_null_page.mjs`: main wasm `AssertionError: AgbMain runs again after the reset` (AgbMain 1 entry, 0 polls after); fixed wasm `AgbMain entered 2 times, 386 polls after the reset` |

Why timer 0 and not the hardware's zero-time wait: a first version skipped the waits
(`8846ce7c5a`). The port then finished the stop path in the reset frame, as the ROM does, but
polled 7 more times in the same video frames, and the four recipes whose port poll schedules
were recorded through a soft reset lost their ROM match (`Expected 3374 complete polls,
observed 3381` for `lifeless-town-reset`; also `lifeless-town-reset-outcome`,
`lane9-eeprom-reload`, `lane9-link-unlock-fresh-save` +14). Timer 0 is what the port read
from its zeroed page 0 when they were recorded. The comparison is per input poll, so neither
timing is visible to it; the port's frame timing after a reset differs from the ROM's anyway
(5 frames to the first poll against the ROM's 82: the port runs CPU-bound code in no time).

(c), the loop seen with the BIOS fill on `claude/wk-ledger2`, is the same spin.

### (b) staged block running 138E

| | |
|---|---|
| Symptom | `[hook TaskSystem_RunFrame] RuntimeError: unreachable` at `System_ShutdownAndSoftReset` -> `SoftReset` -> `hw_bios_call` |
| Cause | not the game: SWI 0 traps to unwind the native stack to `port/web/run-game.mjs`. A trap raised inside a host call into the game (a hook callback calling `Script_RunBlock`) was caught by `gameapi.mjs`'s hook dispatcher, printed, and the game ran on in the middle of the reset |
| Fix | `8846ce7c5a`: the dispatcher rethrows while `port_game_reset_pending()`; `session.mjs` (hook and frame imports) and `web/worker.js` unwind when a reset is pending after a host callback returns |
| Regression | `tools/portcov/tests/soft_reset_host_call.mjs` (bank 0063, block `6745b703068e130000` at 0203BC00): before, the assertion lists the `unreachable` trace; after, `AgbMain entered 2 times, 687 polls after` |

A staged soft reset still cannot be a recipe: the ROM harness requires a staged block to
return at the scheduler (`covblock ... did not complete`), and the port's monitor records the
trap as the staging error. Both engines reject it.

### Recipes

| Recipe | Change | Result on the fixed port |
|---|---|---|
| `soft-reset-after-game-over` (new) | chase quit, the soft reset, title, START, Continue, A; 11,208 polls; expected scene 6322, story 189 at the close | pass, ROM match through poll 11207 |
| `pilot-vanargand-head-chase-quit` | movie cut after its closing poll's frame (8797). It had been recorded on the spinning port; on main it was `ROM incomplete: Expected 8782 complete polls, observed 8817` | pass, ROM match |
| `lifeless-town-reset-outcome`, `checkpoint/lifeless-town-reset`, `lane9-eeprom-reload`, `lane9-link-unlock-fresh-save`, `wireless-startup-and-exit`, `sound-test-menu` | none | pass, ROM match (all eight with `rebuild.py --only`) |

## 2. Script command results

`python3 tools/assets/gcx.py dis` (61,599 lines): no shipped script uses 930F, FEA2, 90B4,
FD86, A7CE or 1722 at all (no operand with those hashes; `proc 1722` is a procedure number).
So neither the void results (ROM 0x082255A7, port 0) nor the four fall-off results
(`MessageWindow_SetBounds` 0x08030F91, `TextState_SetString` 0x020034AC,
`TriggerManager_DestroyAllOfType` / `Trigger_MoveDropsByItem` 0x0200F594) reach a shipped
script. The 27 commands shipped scripts use as operands (`{ command KEY }`, the only form
that reads `gScriptVm.result`) all return a value in C (`s32`/`u32`/`s16`/`u16`/`u8`).
C callers of the four fall-off functions use them only as statements or pass the result up
to functions whose callers discard it (`TextWindow_SetString`,
`ScrollingDialogue_SetStringArgument`, `MessageWindow_SetBoundsFromScript`). No change.

## 3. Missing positional operands

`Script_GetPc` returns 0 when a command reads a positional operand its caller did not
supply; `Script_DecodeOperand(0, ...)` then reads address 0 (ROM: BIOS open bus; port: its
page 0, and the value stays unwritten). `tools/portcov/diagnostics/null_operand_scan.mjs`
counts those decodes in port replays of movie recipes:

| Recipe | Polls | NULL-cursor decodes |
|---|---:|---:|
| `t77` (new game through the whole story) | 732,878 | 0 |
| `lane9-solar-exposure-timestamp` | 198,541 | 0 |
| `b29` | 95,705 | 0 |
| `ratatosk-pile-driver` | 21,552 | 0 |
| `bank0085-dream-strike` | 16,934 | 0 |
| `credits-new-cycle` (76,843 decodes in all) | 15,154 | 0 |
| `bank0004-seal-release` (127,523 decodes in all) | 14,362 | 0 |

No shipped script path in these replays reads a missing operand; the class stays
staging-only (the TutorialOtenko fades of the staged-frontier note).

## 4. Static checks and long recipes

`python3 tools/port_fallthrough.py -j2`: 209 findings in 6,041 files (part 1 classified 213 as
harmless; none added). The port is wasm32 (32-bit `long` and pointers), so no 64-bit
pointer-width hazard applies to game code.

Long ordinary recipes replayed on this branch's port (`rebuild.py -j2 --entry-only --only`),
strict `portcov-v3` against the ROM: `b29`, `lane9-solar-exposure-timestamp` (198,541 polls),
`bank0029-axe-contact`, `pilot-vanargand-head-chase-retry`, `bank0002-skeleton-finish`,
`credits-new-cycle`: all `pass, ROM match`. No late difference found.

## Next

1. When the NULL-read model lands (`claude/wk-ledger3`), rerun `soft_reset_null_page.mjs` and
   the eight reset recipes; reads of unused I/O still return the port's I/O array, not CPU open bus.
2. If the port ever adopts hardware frame timing for the stop path (skip the waits), the four
   reset recipes need their port poll schedules and outcome ticks re-recorded.
