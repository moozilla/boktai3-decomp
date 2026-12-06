# Port versus ROM differences, part 5 (lag VBlanks, conversions, layouts), 2026-12-06

Tags: #port #coverage #timing #layout

Follows [part 4](port-differences-4_2026-12-06.md). Branch `claude/wk-diff5` (`claude/wk-diff4` +
main). Polls are zero-based input polls. All figures measured; long runs under `nice -n 10`.

Regression: `node tools/portcov/tests/port_differences_5.mjs` (11 s) checks section 1;
`build/venv/bin/python port/hw/build.py --mgba-rom baserom.gba` runs the oracle of section 3;
`python3 port/tests/layout_check.py` (14 s) is section 6.

| Commit | Change |
|---|---|
| `fe280bf6bb` | lag VBlank replay on the port (movie `vblanks`), harness command `vblanks WAIT HANDLER`, `tools/portcov/vblanks.mjs record`, recipe `staged-npc-story-route-clock` |
| `c21d63042f` | the outcome audit runs the recipe's clock and VBlank schedule; `staged_diff.mjs` replays the schedule (`--no-vblanks` to turn it off) and gains `--rom-at POLL:COMMAND` |
| `c0bedb8d3d` | `(unsigned)` of a float or double follows the ROM's `Libgcc_ConvertDoubleToUint32`; mGBA oracle |
| `e5b657ddd4` | `port/tests/layout_check.py`; `struct exception` and `struct SoftDoubleNumber` laid out as agbcc does |
| `3e4cc8d2ff` | misaligned open-bus word loads rotate as on the ARM7; BUGS.md I1: where the padding comes from |
| `6504a88969` | `tools/portcov/tests/port_differences_5.mjs` |
| `8be7eb97bf` | `rebuild.py` refuses staged runs when the agent types lose unexpected headers (section 2) |

## 1. Lag VBlanks

**What differs.** The ROM's frame is `TaskSystem_RunFrame`, which ends in
`InterruptsAndVideo_WaitForVBlank` (08213F80, a busy wait on `gVBlankOccurred`). The VBlank
handler `InterruptsAndVideo_OnVBlank` (08213FD8) runs `m4aSoundVSync`, `SunClock_TickFrame` and
`gVBlankFrameCounter++`. When a frame's work takes longer than 280,896 cycles the handler runs
twice (or more) before the next wait: a lag VBlank. The port runs game code in zero time, so it
never lags; the RTC-driven clock, the sun gauge and every counter the handler advances drift by
one frame per lag VBlank. With the clock running (part 4) this is what decides when a minute
turns.

**Fix: the ROM's recorded schedule.** Rather than a cycle model of 3,000 game functions, the
ROM tells the port when it lagged:

* harness `vblanks 8213f80 8213fd8` (tools/emu/harness.c) counts handler entries and wait entries
  and writes `vblanks.tsv`: a sparse list `w K N` at each wait K whose handler count N is not the
  previous plus one, and the same per poll.
* the movie's `"vblanks": {"recorded": "tools/portcov/vblanks.mjs", "waits": [[K, N], ...]}` gives
  those pairs. `port_lag_enter` (port/game/game.c, from `port_hook_enter`) runs at each wait
  entry: it runs scanlines until the handler count reaches the recorded target (N + (wait - K)),
  each extra frame with the frame hook short-circuited (`lag_frame`: audio and bus time pass, no
  movie frame, no poll). It counts waits, handler entries, extra frames, and "ahead" and
  "stalled" (port already past the target, or the target unreachable).
* `node tools/portcov/vblanks.mjs record RECIPE.json --write` iterates port and ROM until the
  ROM's schedule stops changing and writes it.
* every measurement (`measure.mjs romProjection`) records the ROM's schedule again and rejects
  the run (`different`) if it is not the committed one, or if the port was ahead or stalled.
  The ledger SUMMARY lists the replays that use a schedule.

**Why this is not cheating.** The schedule is hardware timing, the same class of input as the
pad: when the ARM7 finished a frame, measured on the ROM in every check run, not copied from it
once. It never writes game memory: the port's own handler code runs at those extra VBlanks
(m4a, the clock, the counters), the port computes everything they change. A wrong schedule
cannot pass, because the ROM recording is compared with it each run and any later state
difference still fails strict portcov-v3. It is opt-in per recipe and named in the ledger.
What it does not do is predict lag: a native port with real timing lags differently, which is
right; the schedule only makes the port reproduce one particular hardware run.

**Measured.** `staged-npc-story-route-clock` (new; the route character recipe from 12:05:00 with
the clock running, its second step 3 polls later so the second character is in place when the
minute turns): 10 schedule pairs, the ROM's handler 80 entries before poll 0 and 4,205 before
poll 3985 (140 lag VBlanks after poll 0); the port runs 204 extra frames (boot included),
ahead 0, stalled 0. Port and ROM agree through the close (poll 3985); the manager's minute
(02010E07) turns 6 at poll 3605 on both, and the second route character (name 28993) enters
state 13 there. Without the schedule the ROM differs from poll 3608 on (`rom: different, 3609
polls`): the port turns the minute 45 polls later. Rebuild: `pass, ROM match`, 1,162 entries,
outcome `staged-route-npc-v1` credited.

**Newly reached.** Against the same recipe without the clock the clock recipe enters only
`PairTable_Lookup` and `NavMesh_StepTowardTarget`, both already credited elsewhere. No "needs real
play" clock or sun function is newly reached: `Clock_WaitCycles`, `Hud_DrawSunClockTimeA`,
`Rtc_Reset`, `Rtc_WriteStatus` and the `TimeResult_*` functions sit behind the HUD clock panel,
RTC error paths and the time result screen, none of which this route reaches. The route recipe
itself credits 16 functions not in the committed ledger (14 marked "needs real play"); they come
in with wk-ledger5's next table.

## 2. `staged/F639` outcome (hp 0 at 1690)

Not a port difference. wk-ledger5 found the cause: a stale `build/port/agent/types.json` in the
failing worktree, where 19 headers had failed to compile, so `PinkSpineState` had no `health`
field and the staged run read 0. Here, with a fresh types build (1 expected failure), `rebuild.py
--only staged/F639` gave `pass, ROM match, 1153 entries` in three runs (one cold, two `--fresh`).
Guard (`8be7eb97bf`): `rebuild.py check_types` refuses every staged run (testbench scenarios,
movies with `commands`, staged batteries) when `types.json` lists a failed header that is not in
`EXPECTED_TYPE_FAILURES` (today only `monsters/scene_actor_chase_step.h`, inline helpers that
need the including unit); ordinary movies still run. Checked with a mocked `types.json`: one
unexpected header refuses `staged/F639`; the real one passes.

## 3. Negative doubles cast to unsigned

agbcc compiles `(unsigned)x` of a double to `Libgcc_ConvertDoubleToUint32` (0824930C):
x >= 2^31 ? `__fixdfsi(x - 2^31) + 2^31` : `__fixdfsi(x)`, so a negative value wraps (-1.0 gives
0xFFFFFFFF). wasm's `fptoui.sat` gives 0. `port/core/armops.py arm_float` rewrites every
`fptoui` in the game IR to the ROM's form (`fptosi.sat`, with the 2^31 split for i32; a truncation
for narrower types). The game has 4 such sites (`port/build_game.py` prints the count): two in
the MJD date code with unsigned operands, two in the trade menu with the constant 0; none sees a
negative value, so no recipe changed. Oracle (`port/tests/hw_mgba.c`, against the ROM routine in
mGBA): `(unsigned)(double): 40000 cases agree with the ROM, 16546 negative values that wrap`,
NaN, infinities and ±2^31 included, plus the u8 form. Not a game bug (BUGS.md, "Checked, not
bugs").

## 4. Misaligned loads

The ARM7 rotates a misaligned word load by 8 × (address & 3). Wild build scan (`game-wild`) over
59 recipes (all 55 `staged-*`, b29, t77, bank0085-dream-strike, ratatosk-pile-driver; 1,042,109
polls, no fault): the only misaligned accesses are the `ProximityVolume_TranslateBounds` i16
stores (handled in part 3) and one i32 load, `FloorTrapPool_FindByName` #3 at E55EC08E (open bus,
poll 1519 of its recipe). That word has two equal halves, so the rotation by 16 changes nothing,
but `port_open_bus_load` now rotates word loads by the address, as the hardware does. No
misaligned halfword load and no misaligned RAM or ROM load occurs in these recipes.

## 5. Struct padding FFFF versus 0000

Source: stack leftovers, not the allocator. `ContactPosition`'s padding (+0x6E..6F of the Otenko
object, for example) is written by a bit-field read-modify-write at 081D0C64-6C whose word comes
from stack slot 03007B36; what that slot holds depends on what ran there before (03000400's word
in one ROM run gave 0300 at poll 1521, another FFFF). The port's stack is not the GBA's, so it
reads 0000. No reader of the padding was found in the terrain or collision code, and the
projection agrees with it. Recorded in BUGS.md I1. Not modeled: the port would need the ROM's
stack layout.

## 6. Layout test

`port/tests/layout_check.py`: for each prepared header, clang's DWARF (wasm32, the header
objects of `port/agent/gametypes.py`) gives each named struct's size and member offsets; agbcc
then compiles the original header with one negative-array assertion per number. First run: 3
differences, all 64-bit members aligned to 8 on wasm32 and to 4 by agbcc's APCS:
`struct SoftDoubleNumber` (size 24 vs 20, `fraction` at 16 vs 12; `gSoftDoubleNaN` lives in
IWRAM) and `struct exception` (size 40 vs 36). `port/core/prepare.py` now declares both
`packed, aligned(4)` for the wasm target. After: `368137 size and offset checks of 1471 records
in 723 headers: 0 differ`.

## Regression

One full rebuild after merging main (`51022f321e`, ledger of PR 1121), under `nice -n 10`:
`rebuild.py -j3 --entry-only --out build/diff5/ledger` (970 recipes, replay 2,937 s). Against
the committed `coverage/ledger.tsv` with `build/portcov/cmp.py ledger`: 7,461 ordinary and
1,216 staged on both (8,677 agreed) before and after; **0 lost, 0 kind changes, 0 gained**.
`staged/F639` `pass, ROM match, 1153`, credited (`outcome:staged-task-v1`);
`auto/staged-npc-story-route-clock` `pass, ROM match, 1219 entries`, agreement through 3985,
credited (`outcome:staged-route-npc-v1`), and the SUMMARY reports `1 replays use the ROM's
recorded lag VBlanks (movie vblanks): auto/staged-npc-story-route-clock (10 pairs, 204 extra
frames)`. It credits nothing new: its functions are already credited by the base route recipe
in rebuild N.

## Still open

* Only `staged-npc-story-route-clock` carries a schedule. Any recipe that runs the clock, or
  whose state reads `gVBlankFrameCounter` across a lag, should get one (`vblanks.mjs record`).
* Controls (the movie without its staging) run without the schedule.
* Lag is injected at the wait, not where the handler interrupted the frame on hardware. State
  the handler touches mid-frame (m4a, counters read partway through a frame) can still differ
  by one frame in the middle of a lagging frame; no recipe shows it so far.
* Misaligned halfword loads cannot be modeled through the i16 IR as written; none occurs.
* Stack leftovers (section 5) are not modeled.
