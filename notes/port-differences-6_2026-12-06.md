# Port versus ROM differences, part 6 (sun sensor, RTC faults, link panels, lag scan), 2026-12-06

Tags: #port #coverage #timing #solar #rtc #link

Follows [part 5](port-differences-5_2026-12-06.md). Branch `claude/wk-diff6` (from main). Polls are
zero-based input polls. All figures measured; long runs under `nice -n 10`.

Regression: `node tools/portcov/tests/port_differences_6.mjs` (12 s) checks section 1;
`build/venv/bin/python port/hw/build.py --mgba-rom baserom.gba` runs the hardware oracle.

| Commit | Change |
|---|---|
| `7713b51a1b` | the port replays the ROM's solar timer interrupts (movie `solarIrqs`); solar GPIO as mGBA models it (the pending lane-9 reset patch, applied); harness `solarirqs`; `tools/portcov/solar_irqs.mjs`; recipe `solar-sensor-midroom`; `port/game/libgcc.c` renamed callbacks (the port did not link on main after PR 1125) |
| `acd0be00da` | nesting in the solar log, the ledger summary line, `tests/port_differences_6.mjs` |
| `376765ba49` | RTC fault switch on both engines: recipe `rtcFault`, harness `rtcfault`, port `hw_set_rtc_fault` |
| `d6ed20c8a2` | recipes `lane9-rtc-fault-{power-fail,twelve-hour,absent}`; BUGS.md D5 |
| `e650b24977` | the port's serial port with no cable, as mGBA models it |
| `72be4a5847` | recipes `link-record-panel-exit`, `link-lobby-answer`, `link-score-panel-session`; observers `rtc-fault-v1`, `link-panels-v1` |
| `998abd3ecb` | `vblanks.mjs record --confirm`; `tools/portcov/vblank_scan.mjs` |
| `c52f4920cd` | poll schedules of two link recipes recorded under the old serial port; recipe `lane9-rtc-fault-absent-clock-screen` |
| this commit | the note; coverage tables regenerated |

## 1. Sun-sensor latency

**What differed.** Changing the sensor in scene 2984 (pilot-continuous) first differed at tick
158,484 in the sun level (`gGameState+0x876`): port 0x0A00, ROM 0.

**The ROM's mechanism.** The sensor is read by the timer-3 interrupt handler
`Solar_OnTimerInterrupt` (08243D28), reload period 0x3128 (12,584 cycles, about 22.3 overflows a
frame). Phase 0 holds the sensor in reset for counter <= 9 and waits until counter > 20; phase 1
toggles the clock and stores counter >> 1 when the light bit goes high; phase 2 ends at counter >
511. The threshold is latched at reset. `Solar_UpdateMeasurement` waits 30 frames, calls Start,
waits 60 and then reads every frame; `Clock_ReadValidatedRtcDateTime` (from `Clock_SyncFromRtc`,
driven by the VBlank handler's `SunClock_TickFrame`) pauses and resumes the measurement, so where
a measurement restarts depends on lag VBlanks too.

Two things make the ROM's measurement late relative to the port:

* **Lost overflows.** While interrupts are masked (SoundMainRAM in the VCount handler) timer 3
  overflows more than once before the handler runs; the ROM runs the handler 20-21 times a frame
  against the port's 22.3. The count of handler calls between two game events is what decides
  which reading a poll sees.
* **Restarts.** Lag VBlanks shift the RTC sync, which restarts the measurement.

**Fix: the ROM's recorded interrupts, replayed by the game's own handler.** As with lag VBlanks
(part 5), the ROM tells the port when the handler ran, and the port runs the original handler:

* harness `solarirqs HANDLER SYNC...` logs, at each of eleven sync points (the solar functions
  08243C10..08243EF0 that read or restart the measurement, and `Input_UpdatePadStates`, where the
  pad and the sensor are polled), how many handler calls the ROM had made (`s K N`), every sensor
  change (`l N V`) and nested calls (`n N PC`).
* the movie's `"solarIrqs": {"recorded": "tools/portcov/solar_irqs.mjs", "syncs": [...], "lux": [...]}`
  carries the counts. The port drops its own timer-3 handler calls and, at each sync point, calls
  the handler (from the IRQ table slot the game installed, 03003A18) until its count equals the
  ROM's; a sensor change is applied at the same handler count, like the pad at the same poll. The
  delay is the game's own sampling code; no game memory is patched.
* `measure.mjs` checks every ledger run: the ROM records the schedule again and the replay is
  rejected if it differs or if the port was ahead, stalled or overran.

**Recipe `solar-sensor-midroom`** (checkpoint 0029, battery with `solarBaseline` 230) changes the
sensor seven times, four of them in White Forest (scene 3865) with Django in the room; outcome
`solar-sensor-v1` (sun level) at 15 samples around each change. 5,908 polls:

| Port condition | Polls where the sun level differs |
|---|---:|
| no lag VBlanks, no solar schedule | first at poll 1008 (port 233 / level 0, ROM 64 / level 10) |
| lag VBlanks only | 36 (among them reviewed samples 2319, 2778, 3308, 4130) |
| lag VBlanks and solar schedule | 0 |

The ROM made 124,953 handler calls, 145 of them nested; port stats ahead 0, stalled 0, overrun 0.
Ledger: `solar-sensor-midroom` passes with ROM match and is credited (staged-on-both, because of
the battery edit).

**Residual: nested handler calls.** 0.12% of the ROM's timer-3 handler calls run nested inside
the handler (IntrMain lets the serial timer nest). A nested call loses one sensor clock edge, so
the measurement result is off by 1-2 and the intensity (`gGameState+0x874`) by 1-2 at 205 polls
of this recipe; the level never differs. Compiled C cannot reproduce an interrupt at an arbitrary
PC inside the handler; the interrupted PCs are spread over the whole handler. Documented, not
fixed; the projection does not include the intensity.

**Live play.** The schedule only exists for replays. The pilot's live play in 2984 still lacks it
and keeps its `setSunWhenIdle` workaround.

## 2. RTC faults

**Switch.** A recipe's `"rtcFault"` is `{"status": N}` (the status register the game reads at
boot) or `{"absent": true}` (no clock chip). The harness applies it with `rtcfault status HEX`
(mGBA's `hw.rtc.control`) or `rtcfault absent` (clears `HW_RTC` from the cartridge devices), the
port with `port_game_set_rtc_fault` / `hw_set_rtc_fault`. With no chip, mGBA keeps an input pin at
the level last driven on it; the port models that (`gpio_latch`), so every byte reads FF on both.

**What the game does with a fault** (`Clock_CheckRtcDate`, 082290F4, from `AgbMain`):

* status & 0xC0 == 0x80 (power failure) or 0 (12-hour mode), or a test-mode second, calls
  `Rtc_Reset` (08248A78), which calls `Rtc_WriteStatus(0x40)` (08248BC8);
* an invalid BCD date makes `Clock_SyncFromRtc` fail; the game falls back to 2005-07-28 12:00
  with `gSunClock.pad9` = 1. Script registry routine 4E30 (`SunClock_GetAuxiliaryState`, 08228E94)
  returns pad9, and the boot script uses it: with no chip, a saved game does not reach the title
  but goes through the first-boot sun sensor explanation and calibration to the clock setting
  screen ("時計の設定", the date menu) preset to 2005-07-28 12:00. That is the RTC error path. Its
  functions (`DateMenu_*`) already agree through `lane9-first-boot-settings`;
  `lane9-rtc-fault-absent-clock-screen` (1,303 polls) walks it with a saved game and matches the
  ROM through the close, uncredited (its `rtc-fault-v1` outcome is not specific to the input).
* `Clock_CheckRtcStatus` returns -1 only when the driver's software lock is held, which cannot
  happen at that point, so the five-try retry loop never retries and `Clock_WaitCycles`
  (082284CC) never runs. BUGS.md D5.

**Recipes** (checkpoint 0086, clock 2008-02-28 23:59:59, 38 polls, outcome `rtc-fault-v1`: the
packed date, base hour and minute, and pad9 at polls 0 and 37), all with ROM match and credit:

| Recipe | Fault | Poll 0 | Poll 37 |
|---|---|---|---|
| `lane9-rtc-fault-power-fail` | status 80 | 2008-03-01 00:00 | 2008-02-28 23:59 |
| `lane9-rtc-fault-twelve-hour` | status 00 | 2008-03-01 00:00 | 2008-02-28 23:59 |
| `lane9-rtc-fault-absent` | no chip | 2005-07-28 12:00, pad9 1 | the same |

The first two show BUGS.md L1 on both engines: the sun clock ticks past midnight from 23:59:59
and skips 02-29 (2008 is a leap year), then the next RTC sync restores the fixed clock.
Credited: `Rtc_Reset`, `Rtc_WriteStatus` (play). `Clock_WaitCycles` stays "needs real play" in the
frontier; it is dead (D5). `Rtc_WriteTime` and `Clock_IsEarlyMorning` have no caller.

**Lag VBlanks.** These recipes run the clock across the boot: without the ROM's schedule poll 0
differs (the port 02-28 23:59, the ROM already past the tick to 03-01). Each recipe carries its
recorded schedule (3 pairs).

**Clock and time screens.** The HUD clock (`Hud_DrawSunClockTimeA/B`) and the 21 time result
screen functions already agree in the committed ledger. `ClockPanel_CaptureTime` (08109C24) is a
link function (it writes the time into the link exchange record); see section 3.

## 3. Link panels

**What differed.** The 15 link-panel functions were entered only by the testbench's port-only
`linkFixture` (a poked `gLinkSession`), so they had no agreement. On one console the shipped
script procedure 6339 creates a real session (`LinkSession_Create`, registry routine 1745) on
both engines, staged like the existing `link-*` recipes. With it, the panels ran but the session
state differed: the ROM cycled 2 (20 polls) and 3 (30 polls), the port stayed at 2.

**Cause: the port had no serial port.** `ScriptPanel_PollSelection` waits for
`Serial_DetectRoleAndEnableInterrupt`, which reads SIOCNT. mGBA without a link driver
(src/gba/sio.c) answers multiplayer mode with SI = 1 (no parent) and SD = 1 (ready), so the game
finds a role and moves to state 3, where `ScriptPanel_WaitForSelectionData` times out after 30
polls. The port kept SIOCNT as plain memory (SD = 0, not ready). The port now models the
no-cable serial port as mGBA does (`port/hw/devices.c` `sio_write_siocnt`, `sio_write_rcnt`):
SIOCNT in multiplayer mode reads SI and SD high, in normal mode SI high, and RCNT's SC floats
high. Transfers are not modeled. After the fix the session state agrees at every poll from 1400 to
1737 of `link-record-panel-exit`.

Two committed recipes had been recorded against the old port: their poll frames (the frames
where the game reads the pad) came from the port's failed-role loop, which skips a poll every 34
frames; the no-cable model skips one every 37. `serial-link-handshake-panel` gets its
`tickKeyRuns` from the new poll frames. `lane9-data-cancel` presses B three frames earlier so
that B still reaches poll 1873, as before, and gets the new `skipPollFrames`; with B at poll 1876
the cancel misses and the panel stays in scene 1451 on both engines. Both match the ROM again and
`lane9-data-cancel` keeps its 20 credits. Ten functions on the serial path agree for the first time:
`ScriptPanel_WaitForSelectionData` and `Serial_ReadLatestPacket` (`link-connection-record-panel`),
`Serial_EnableInterrupt`, `Serial_ReceivePacket`, `SerialLink_QueueSendWord`,
`Serial_DisableGlobalInterrupts`, `Serial_EnableGlobalInterrupts`, `LinkHandshake_UpdateSearch`,
`LinkHandshake_UpdateRestartState` and `SlotMonitor_CheckTimeout` (`lane9-data-cancel`).

**Recipes** (checkpoint 0086, outcome `link-panels-v1`: the panels' task counts and update
callbacks and the session fields they write):

| Recipe | Procedures | What runs | New agreement |
|---|---|---|---|
| `link-record-panel-exit` | 6339, 6345 | the record panel's 240-poll display, exit fade, `LinkSession_SetMenuRequest(1)`, kill | `LinkRecordPanel_UpdateExit`, `_RemoveWidgets`, `_Destroy` |
| `link-lobby-answer` | 6339, 6347 | the lobby's yes/no prompt answered with A | `LinkSession_SetSelectionResponse`, `LinkSession_SetCancelRequest`, `SceneTask_UpdateTextDelay` |
| `link-score-panel-session` | 6339, 6342 | the score reveal, rolling numbers and transfer; A asks for the handshake | `LinkScorePanel_HideSprites`, `_SetNumber`, `_UpdateRollingNumber`, `_UpdateNumberReveal`, `_OnWaitSessionReady`, `LinkMenu_DrawRandomizedFourDigitNumber`, `LinkSession_RequestHandshakeStart`, `SaveMenu_UpdateScoreTransfer`, `SaveMenu_UpdateScoreReveal` |

All 15. Nothing needed a peer: every one of them runs on a session with no partner.

## 4. Lag-VBlank scan

**Question.** Does any committed recipe's agreement change when the port replays the ROM's
lag VBlanks? `tools/portcov/vblank_scan.mjs` runs `vblanks.mjs record --confirm` on every
recipe: round 1 is the port without a schedule against the ROM (the ledger's condition for a
recipe without `vblanks`), round 2 the port with the schedule the ROM just recorded. Each round
compares the `portcov-v3` projection at every poll; the table is `build/wkdiff6/vblank_scan.tsv`
(not committed).

| | |
|---|---:|
| recipes scanned | 515 of 516 (the new `lane9-rtc-fault-absent-clock-screen` came later; it matches in the ledger) |
| polls | 4,874,171 |
| recipes where the ROM lags at all | 515 (every boot has 3 lag pairs) |
| ROM lag pairs, total | 46,978 |
| extra port frames run in round 2 | 199,304 |
| result differs between the rounds | 1: `staged-npc-story-route-clock` (different at poll 3609 without, complete with) |
| different in both rounds | 1: `t77-implicit-intro-control` (already different in the committed ledger, no credit) |

The one recipe whose result depends on the schedule already carries it (part 5): its clock
crosses a minute while lag VBlanks drift the sun clock. Every other recipe gives the same
projection with and without the ROM's lag.

**Why agreement without a schedule is sound.** A lag VBlank runs only the VBlank handler again
(`m4aSoundVSync`, `SunClock_TickFrame`, `gVBlankFrameCounter++`); the game's own frame
(`TaskSystem_RunFrame`) and the pad poll still run once per poll on both engines, so polls stay
aligned. The extra handler runs change sound state, the sun clock's sub-minute frame count and
the frame counter. They reach the game's logic only where game code reads that state: the clock
turning a minute (part 5), the solar measurement restarting through `Clock_SyncFromRtc`
(section 1) and the RTC boot date at poll 0 (section 2). In each of those cases the strict
comparison caught the difference: the recipe failed without the schedule. It did not pass with
a hidden difference. The scan shows that no other recipe's projection depends on lag.

**Limits.** The scan compares the projection, not the reviewed outcome observers. The RTC
recipes show an outcome field can depend on lag while the projection does not (their date at
poll 0). The ledger checks each recipe's outcome in its committed condition, so credits are
sound. A recipe without a schedule whose outcome reads per-VBlank state would fail in the ledger,
not pass falsely. The six recipes that carry a schedule are the ones where it is needed or
cheap (`staged-npc-story-route-clock`, the three RTC fault recipes, `link-record-panel-exit`,
`solar-sensor-midroom`).

## Port-only bugs found

* The port had no serial port model (section 3).
* `port/game/libgcc.c` still named the PR 1125 callbacks `sub_0824538C/90/94`; the port did not
  link on main.

## Hand-off

Done, measured (full ledger rebuild under `nice -n 10`, compared with `build/wkdiff6/cmp.py`
(not committed) against the committed tables: 0 lost):

| | Before | After |
|---|---:|---:|
| entered on the port | 8,838 | 8,853 |
| entered with ROM agreement | 8,809 | 8,839 |
| entered without agreement | 29 | 14 |
| gained / lost agreement | | 30 / 0 |

The 30: the 15 link-panel functions, 10 on the serial path (section 3), `Rtc_Reset` and
`Rtc_WriteStatus`, and three Projectile/SlotRegistry functions from `pilot-continuous`, which
were on main but not yet counted. Coverage tables committed (gain and no loss).

Open:

* **Nested solar handler calls** (section 1): intensity off by 1-2 at 205 polls of
  `solar-sensor-midroom`. A model would need an interrupt inside the handler at a recorded PC.
* **Live play without a solar schedule.** The pilot can't know the ROM's handler counts while
  playing; `setSunWhenIdle` stays. A cycle-count model of the masked sound handler would be the
  next step.
* **Serial transfers** are not modeled on the port (mGBA ends a started transfer after
  `GBASIOCyclesPerTransfer` cycles with zero data). No recipe has needed it.
* **`Clock_WaitCycles`** is dead (BUGS.md D5) but the frontier still lists it as needing real
  play. A data-dependent dead-code class in `frontier.py` would move it.
* Entered without agreement (14): the linear-mote pool (8, dead, BUGS.md D4),
  `Ivy_OnUpdateIdle`, `SceneActorReaction_ApplyCategoryDamage`, C281 (2) and
  `Solar_SaveExposureTimestamp` / `Solar_HasExposureCooldownElapsed`. These are unchanged from
  staged-frontier-8.
* `t77-implicit-intro-control` differs at poll 1632 (story -1 vs 0) with or without lag; it was
  already different on main.

Scratch helpers (`build/wkdiff6/`, not committed): `fill2.py` fills an outcome's sample values
from the engines' first mismatch, `pollframes.mjs` prints a recipe's port poll frames,
`mkdiag.py` makes a one-field per-poll diagnostic observer recipe.
