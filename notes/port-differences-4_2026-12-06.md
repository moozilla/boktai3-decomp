# Port versus ROM differences, part 4 (ARM arithmetic, clock), 2026-12-06

Tags: #port #coverage #bios #rtc

Follows [part 3](port-differences-3_2026-12-06.md). Branch `claude/wk-diff4` (main `e1c3d5a071` +
`wk-stage7`). Polls are zero-based input polls. All figures measured; runs under `nice -n 15`.

Regression: `node tools/portcov/tests/port_differences_4.mjs` (27 s) checks sections 1-4;
`build/venv/bin/python port/hw/build.py --mgba-rom baserom.gba` runs the oracles of section 5.
With the port from before this branch (`--wasm` of main's build) the first check fails:
`staged-armor-t5-cloud: rom: different, 2605 polls`.

| Commit | Change |
|---|---|
| `e00691e648` | `port/core/armops.py` (stage 2, game units): every shift by a variable count gets the Thumb register-shift result, every division or remainder by a variable divisor the ROM libgcc result; `hw_bios_div` by zero returns mGBA's value; `port/game/libgcc.c` `__modsi3`/`__umodsi3` by zero return 0; mGBA oracle for both |
| `8f4d15dd42` | `staged-armor-t5-cloud` and `-t11-knight` run the whole fight |
| `c048c8728c` | opt-in running clock on both engines (`"clock": "running"`), `staged_diff.mjs` writes `port.bin`, the regression script and its three fixtures |
| `5a7ee615e9` | mGBA oracle: the ROM's fp-bit soft-float against the port's IEEE arithmetic |

## 1. Variable shifts (a class)

| | |
|---|---|
| Recipes | `staged-armor-t5-cloud`, `staged-armor-t11-knight` with the whole swing circle and a 600-poll tail (`build/diff4/full.py`; the committed recipes closed at 2596 and 3008) |
| First differing poll | t5 2604 (`rom: different, 2605 polls`), t11 3016 |
| Instruction | `ActorController_UpdateDecayingVelocity` 0818353A-2 `asrs r5, r0` (`20 >> (actionCounter >> 1)`) |
| Hardware (ROM probe 0818353A, t5) | r0 (count) 0x1E, 0x1F, then 0x20 at frame 2826: r5 = 0. ARM register shifts use Rs[7:0]; 32-255 give 0 (LSL, LSR) or the sign fill (ASR) |
| Port before | wasm masks the count to 5 bits: 20 >> 32 = 20, the Armor 20 units off in x |
| Fix | `e00691e648`, in the port build, not in `src/`: `armops.py` rewrites each `shl`/`lshr`/`ashr` with a non-constant count into `and count, 255` plus a select (0 for LSL/LSR, a clamp to 31 for ASR). 973 shift sites in the game units; i64 shifts (only `libgcc_dp.c`'s two fraction shifts, counts bounded to 0-56 by the code) use 64. No constant shift count of 32 or more exists in the game IR |
| Result | full t5 and t11 agree with the ROM through 4184 (`staged_diff.mjs`); the committed recipes now run the fight to poll 6184: `rebuild.py --only` both `pass, ROM match`, **30 newly credited** (`stage_gain.py`: t11 29, t5 1, all in C progress, all unentered before) |
| Cost | b29 port-only replay (95,733 frames), alternating runs: before 24.35 / 24.80 / 24.83 s, after 24.49 / 24.92 / 25.10 s (+0.7%); module 6,031 -> 6,035 KiB |

The same pass gives the 27 game divisions by a variable divisor (`sdiv`/`udiv`/`srem`/`urem`) the
ROM's libgcc results (section 2): wasm traps on a zero divisor and on INT_MIN / -1, the ROM
returns 0 (and INT_MIN).

## 2. Kuro jump to a level target: BIOS `Div` by zero

| | |
|---|---|
| Fixture | `tools/portcov/tests/kuro_level_jump.json`: `staged-npc-kuro-states` with command 42 to y 256 (Kuro's own height) instead of 192 |
| First differing poll | 1787 (`rom: different, 1788 polls`) |
| Code | `Kuro_UpdateJumpToTarget`: `duration = Div(Sqrt(0), 10) = 0`, then `Div(ticks * dx, duration)` with ticks 0: `Div(0, 0)` (BIOS SWI 6) |
| Hardware | mGBA's HLE `_Div` (src/gba/bios.c): quotient = numerator < 0 ? -1 : 1, remainder = numerator (logged as a game error). Kuro x/z 1377/1025 from start 1376/1024. The GBA's BIOS loops forever for abs(numerator) > 1 (mGBA's comment, GBATEK); 0, 1, -1 return |
| Port before | `hw_bios_div` returned the opposite sign (`n < 0 ? 1 : -1`): 1375/1023 |
| Fix | `e00691e648`: mGBA's value; `hw_test.c` covers 5/0, -5/0, 0/0 |
| Result | the fixture agrees through its close (2240) |

## 3. The projected Otenko outside its scene (NULL `gSceneCamera`)

| | |
|---|---|
| Fixture | `tools/portcov/tests/otenko_projected_bank0000.json`: bank 0000, `BB34 -n BB34 -p 1344 256 1024 -d 64 -K 1` (runs `Otenko_EnterProjectedIdle`), then commands 1, 0, 1 |
| Read | `Otenko_EnterProjectedIdle` 081D07F8 `ldr r1, [r1, #0x44]` with r1 = 0: `gSceneCamera->x` |
| Why it differed | the stage-5 port predates the BIOS open-bus model: `46eaf14107` is not an ancestor of the stage-5 note commit `f6d96572de`, so that port read 0 (x 1344) |
| Now | port watch at poll 1520: `Otenko_EnterProjectedIdle(0200DFE4, 0200F734)`, latch E55EC002; the NPC's 900 bytes (0200F734..) equal the ROM's at polls 1520, 1521 and 1600 except three halfwords (below); the fixture agrees through its close (1880). No port change |

Still differing, not in the projection: NPC + 0x6E, + 0x11E, + 0x242 are FFFF on the ROM and 0000 on
the port at polls 1520, 1521 and 1600. Each is the fourth halfword after a 3-halfword vector
(+0x68 is `body.position`): a `struct PackedContactVector` copied whole from the stack, whose
padding is the GBA stack's leftover (the class of the Sword's colliders, ledger-rebuild-3).

## 4. The clock: a running RTC on both engines, and lag VBlanks

**Why the minute never changed.** The game keeps its own clock (`gSunClock`, 03005430):
`SunClock_TickFrame` in the VBlank handler counts frames, seconds and minutes; at each minute it
sets `gSleepResumePending`, and the main loop resyncs from the RTC (`Clock_SyncFromRtc`). With the
harness's fixed RTC the resync puts the minute back, so the scene actor manager reads hour 12,
minute 5 forever. So the fixed clock hides every minute-driven state, not only the route schedule.

**Running clock (opt-in, `c048c8728c`).** A recipe with `"clock": "running"`: the RTC is the start
time plus one GBA frame (280,896 cycles at 16,777,216 Hz) per input poll, in whole milliseconds,
then whole seconds. ROM: harness `rtcrun SECONDS` sets mGBA's fixed RTC at every counted tick;
port: the session sets `port_game_set_time` at every `Input_UpdatePadStates`. Polls, not video
frames, because they are what both engines count alike (next paragraph). Recipes without the
field are unchanged: same harness script, same session. `stage_recipe.py` takes `clock` in a spec.

**Timed state reachable.** `tools/portcov/tests/route_running_clock.json`: `npc-story-route` with
the second character given `-T 12,0,12,0` 62 polls after the first (a scan over the delay found the
one where its tick count is a multiple of 16 when the minute changes), time 12:05:00 running. Port:
the manager's minute becomes 6 at poll 3650 and the character enters the route schedule state 13
there (unreachable for it with the fixed clock). ROM: minute 6 at poll **3605**, when the
character's tick count is not a multiple of 16 (10 at poll 3595, state 9 from 3595 to 3650), so no
state 13; the projection differs from poll 3653 (`rom: different, 3654 polls`).

**Why the engines disagree: lag VBlanks.** `gVBlankFrameCounter` (03004264) on both engines, same
recipe with the fixed clock (`routefixed`), every 16 polls:

| Poll | ROM | Port | ROM surplus |
|---:|---:|---:|---:|
| 0 | 80 | 4 | 76 |
| 16 | 112 | 23 | 89 |
| 1312 | 1427 | 1328 | 99 |
| 1408 | 1628 | 1424 | 204 |
| 3968 | | | 204 (unchanged from 1408) |

The ROM runs VBlanks in which the game does not poll: 76 before the first poll (boot), 13 more by
poll 16, 115 around the Continue load (polls 1312-1408); in between the engines step together. The
port runs game code in no time, so it has only the recipe's 16 `skipPollFrames`. The sun clock's
second therefore differs (poll 3500: ROM 12:05:38 frame 16, port 12:05:36 frame 31; poll 100: 0:03
against 0:01), invisibly while the fixed RTC resets the minute, and every ordinary recipe that
crosses an in-game minute has the engines resync at different polls. Until the port reproduces lag
VBlanks (a CPU cost model for loads, or counted VBlanks at the boot and load waits), a running-clock
recipe cannot agree past the first minute change. No running-clock recipe is committed.

## 5. Host versus ARM arithmetic: the list

Tests: `port/tests/hw_mgba.c` `arm_arith_oracle` and `soft_float_oracle` compare
`port/tests/arm_arith_cases.c`, compiled through `armops.py` as the game is, with the emulated ARM7
(single Thumb instructions in EWRAM) and the ROM's own routines (`rom_call`); mGBA 0.10.5 (Homebrew).

| Gap | ROM / hardware | Port before | Now | Test |
|---|---|---|---|---|
| Shift by a register count >= 32 or negative (LSL, LSR, ASR) | Rs[7:0]; 0 / sign fill | count & 31 (wasm), poison in LLVM | ARM result (`armops.py`) | 3 x 4,112 values x 24 counts against Thumb `lsl`/`lsr`/`asr r0, r1`, plus `20 >> (n >> 1)` for n 0-255: PASS |
| `/` and `%` by zero, signed and unsigned (libgcc `__divsi3` 08249274, `__modsi3` 08249350, `__udivsi3` 08249420, `__umodsi3` 08249498) | 0 for all four (`Ldiv0`: `bl __div0; movs r0, #0`) | wasm trap | 0 | 4 x 2,064 x 12 divisors against the ROM routines: PASS |
| INT_MIN / -1, INT_MIN % -1 | INT_MIN, 0 | wasm trap | INT_MIN, 0 | same |
| `port/game/libgcc.c` `__modsi3(a, 0)`, `__umodsi3(a, 0)` (called by address) | 0 | a | 0 | by the measurement above (not linked into the oracle) |
| BIOS `Div`/`Mod` (SWI 6) by zero | mGBA: sign of n (1 for 0), remainder n; GBA BIOS hangs for abs(n) > 1 | opposite sign | mGBA's | 17 numerators by 0 and by -1, INT_MIN / -1 against mGBA's SWI: PASS |
| Signed overflow of `+ - *`, negation | wraps | wraps (`-fwrapv`) | same | 3 x 2,064 pairs against Thumb `muls`, `adds`, `negs`: PASS |
| float / double `+ - * /` (fp-bit soft-float, `__adddf3` .. `__divsf3`) | fp-bit | host IEEE | same | 20,000 random normal pairs per operation, 8 operations: 0 differ (bit for bit). Denormal, infinite and NaN operands not drawn |
| `__fixdfsi` (saturation, NaN), `__floatsidf`, `__truncdfsf2` | fp-bit | wasm `trunc_sat`, IEEE | same | 40,000 each, with 2^31, -2^31, NaN: PASS |
| `(unsigned)` of a negative double | agbcc expands inline (no `__fixunsdfsi` in the ROM); a negative value goes through `__fixdfsi` and wraps | `trunc_sat_u`: 0 | not changed | not measured; 16 IR sites (sun clock MJD `Time_CalculateModifiedJulianDate`, `sub_08229468`, wireless trade menu) |
| 64-bit helpers (`__lshrdi3`, `__muldi3`, `__negdi2`) | only inside `libgcc_dp.c` | i64 IR ops | same for the reachable counts | none added |
| Doubles in memory | high word first | `prepare.py` swaps `libm_compat.h` `msw, lsw`; `game.c` swaps the ROM's six double tables | same | existing |
| `char` signedness | unsigned (ARM) | `-funsigned-char` | same | none added |
| Misaligned loads | LDR rotates the aligned word by (A & 3) * 8; LDRH by 8 | `align.py` reads the aligned value, no rotation | not changed | the part-3 wild scan saw no misaligned load outside the open-bus sites |
| Struct padding and other uninitialized stack bytes copied to RAM | GBA stack leftovers | 0 | not changed | section 3 (Otenko + 0x6E ...), Sword (ledger-rebuild-3); no reader found |
| VBlanks without a poll (CPU time) | 204 more than the port by poll 1408 of a bank load | none | not changed | section 4 |

## Bugs for docs/BUGS.md

`docs/BUGS.md` is not on this branch; entries in its fields.

| Function | Address | What happens on hardware | How to trigger | Shipped play | Evidence |
|---|---|---|---|---|---|
| `ActorController_UpdateDecayingVelocity` | 0818351C (shift at 0818353A) | `20 >> (actionCounter >> 1)` shifts by 32 and more once `actionCounter` reaches 64: undefined in C; the ARM's register shift gives 0, so the velocity ends at 0 as intended. Harmless on the GBA, wrong on any host that masks the count | Cloud Armor second loop (kind 5) or Black Knight (kind 11) fights, behavior through `Armor_UpdateFacingActionSequence` | yes | ROM probe 0818353A: count 0x20, result 0 (section 1) |
| `Kuro_UpdateJumpToTarget` | 081D1E78 | a jump target at Kuro's own height gives duration `Sqrt(0) / 10 = 0`, then `Div(ticks * dx, 0)` every update. The GBA BIOS `Div` loops forever for a numerator of absolute value > 1 (GBATEK; mGBA's HLE returns the sign instead): the game would freeze on the second update with dx != 0 | Kuro command 42 (state 22) with target y equal to the start y | no: no shipped script sends command 42 | `tools/portcov/tests/kuro_level_jump.json`; mGBA returns 1 for 0/0 (section 2). The hang itself is not measured (no hardware, mGBA does not model it) |
| `Otenko_EnterProjectedIdle` | 081D07D8 (read at 081D07F8) | reads `gSceneCamera->x` with `gSceneCamera` NULL when the projected Otenko is created outside the best ending's Coffin Bike scene: the BIOS latch word E55EC002 is added to x, Otenko is placed far off | `BB34 ... -K 1` in a scene without the scrolling tilemap panel | no: procedure 6316 always runs in that scene | `tools/portcov/tests/otenko_projected_bank0000.json` (section 3) |
| `Otenko_CreateFromScript` (and the Sword's `Sword_InitAttackComponents`, ledger-rebuild-3) | 081D0C04 | passes a `struct PackedContactVector` local (`position`, 3 halfwords set) to `Actor_InitMotion`; the object gets three whole 8-byte copies (which writer was not traced); its fourth halfword is never written, so stack leftovers land in the object (Otenko + 0x6E, + 0x11E, + 0x242: FFFF on the ROM) | any creation | yes | RAM dumps at polls 1520-1600 (section 3); no reader found, harmless |

## Regression: full ledger rebuild

`rebuild.py -j3 --entry-only --out build/diff4/ledger --digest build/diff4/digest-after.json` on this
branch (main + wk-stage7 + the port changes), cold (0 reused across the port change): 963 recipes,
52:28 wall, 9,569 s user CPU; replay 3,014 s. 8,568 symbol functions entered, 8,489 with ROM
agreement.

No committed per-recipe digest exists (the earlier ones were in other lanes' build directories), so
the comparison is against the committed ledger and the committed state of each recipe:

* **Function level, against the committed `coverage/ledger.tsv`: no function lost ROM agreement**
  (8,429 agreed there, 8,635 here; 206 gained, all from staged recipes newer than the committed
  ledger: wk-stage6/7's NPC, route, Armor and scene-command recipes, and this branch's t5/t11).
* **Recipe level:** 752 `pass, ROM match`; 193 port-only by design (178 `actor/`, 8 `menu/`, 4
  `example/`, 3 `staged/`); 16 hangs: the 8 known menu-hang keys (0BFE 3A31 5CBB 648F 96CD A67B B0BC
  F86E) in both `actor/` and `staged/`; `auto/t77-implicit-intro-control` `different` (a control,
  different in ledgers I-L); `staged/F639` `outcome-failed` (port `hp` 0 at tick 1690, expected 1).
  F639 fails the same way with `armops.py` switched off and the old BIOS `Div` sign (both rebuilt
  with `--only '^staged/F639$'`), so it is not from this branch's port changes; not investigated.
* The three new fixtures and the two extended recipes: `port_differences_4.mjs` passes.

## Next

1. Lag VBlanks (section 4): count the ROM's VBlanks per poll (`tickdump` of 03004264) in the
   ledger, find which waits they belong to (boot, the Continue load), and decide between a CPU cost
   model for loads and per-wait VBlank counts; then commit a running-clock recipe.
2. `staged/F639`: the outcome expects hp 1 at tick 1690; find whether the outcome or the replay
   changed (wk-stage7 merge).
3. `(unsigned)` of negative doubles at the 16 `fptoui` sites: measure the ROM's inline expansion
   with a ROM probe, then extend `armops.py` if they differ.
4. Misaligned load rotation in `align.py` if the wild scan ever reports a misaligned load.
