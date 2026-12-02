# Link menus, adapter setup, and cartridge inputs

Tags: #port #coverage #link #wireless #hardware #tooling

The Lane 9 movies start from translation-bank batteries or erased EEPROM.
The recipes pin the battery's SHA-256 where supplied, fixed UTC clock, raw sensor input,
controller runs and port video frames without input polls. Both engines
sample the same declared keys at every logical poll. The companion observer
checks the menu choice or device outcome at the closing poll and fails on an
incomplete run.

| Recipe | Reviewed outcome |
| --- | --- |
| `lane9-link-local.json` | In the title's LINK menu, move down twice and confirm Crossover Battle 2. Scene 1486 shows the local explanation. The title and menu choices are both 2, and the wireless controller is absent at closing poll 2028. |
| `lane9-link-no-save.json` | Enter LINK after first boot on an erased EEPROM. The menu rejects both save slots and enters state 3. B returns to the title before a wireless controller is created. |
| `lane9-link-unlock-input.json` | On bank 0086, enter the 16-button sequence in LINK. The menu accepts the last Start press and wraps its history index to zero. This bank already exposes all three choices. |
| `lane9-link-unlock-fresh-save.json` | From erased EEPROM, write the first save, then use the sequence to add Crossover Battle 2. Continue and save again. The third choice survives the next soft reset on both engines. |
| `lane9-record-book-sealed.json` | Continue checkpoint 0017, enter the guild through the San Miguel map, and inspect the Record Book. Both engines select the sealed message because the clear count is zero. |
| `lane9-gun-equipment-sort.json` | Continue checkpoint 0034, move an equipped gun frame to an empty slot, then confirm Sort. Both engines compact and order the frames and lenses while retaining the equipped items and the active lens. |
| `lane9-flame-shutter.json` | Continue checkpoint 0009, collect and equip the Flame lens, and open the Lifeless Town shutter. Both engines enter scene 3011 at story 38 with Flame active. |
| `lane9-solar-minimum-staged.json` | Stage the second floor-switch callback in scene 3043 and the item reward in scene 3056. Use Mr. Rainnot from the item menu. The minimum flag becomes 1, and the live solar reading reaches intensity 6 and level 2 in both engines. |
| `lane9-solar-exposure-timestamp.json` | Calibrate in Options, continue checkpoint 0034, and expose the stationary player to bright light. Both engines stamp the 30,000 threshold and retain the stamp when the light dims and particles begin to decay. |
| `lane9-solar-cooldown-rtc-advance.diagnostic` | Extend the dark interval and advance the hardware RTC. Both engines retain 30,000 exposure at 179 elapsed seconds and clear it at 180. |
| `lane9-rfu-no-adapter.json` | Continue through the explanation and confirm the entry. The peer panel shows the local player and an empty remote slot. In scene 1652 the controller enters adapter setup at poll 2384, then wait-for-reset at 2385 with no adapter ID. The closing poll is 2540. |
| `lane9-rfu-cancel.json` | Press B from that no-adapter state. The controller is destroyed and scene 1486 returns by closing poll 2569, with the Crossover selection retained. |
| `lane9-bike-local.json` | Confirm Bike Battle from the LINK menu. At poll 1735, scene 6339 has a cable session in setup state 2 with no participants and no active record panel. |
| `lane9-data-cancel.json` | Select Data Distribution and wait for scene 1451. B at poll 1876 cancels the waiting prompt. Both engines return to scene 6595 with the Data Distribution selection retained at poll 2088. |
| `lane9-rtc-fixed-date.json` | At poll 37 the game clock and hardware BCD data both represent February 28, 2008 at 23:59:59 UTC. The fixed timestamp is set before power-on. |
| `lane9-clock-doll-sunday.json` | Inspect the tracked Otenko doll in San Miguel's Home at Sunday noon. The script writes weekday 0 and leaves message 4952 active at poll 2214. |
| `lane9-clock-doll-monday.json` | Play the same controller movie at Monday noon. The script writes weekday 1 and leaves message 4946 active at the same poll. |
| `lane9-clock-doll-full-moon.json` | Choose Kagenko in the Dolls book, return to Home, and inspect it at midnight. Night phase 5 and moon phase 4 select message 4999 at poll 2780. |
| `lane9-clock-doll-other-moon.json` | Play the same Kagenko movie at midnight one day later. Moon phase 5 selects message 4996 at the same poll. |
| `lane9-eeprom-save.json` | Continue checkpoint 0034 in White Forest and complete both save confirmations. The success flag is set and the slot changes from 0 to 1 at closing poll 2266. Both output batteries retain slot 1. |
| `lane9-eeprom-reload.json` | Soft-reset after that save, return to Game Start, and continue. The settings select slot 1, its distinct play time returns to RAM, and the player reappears in White Forest. |
| `lane9-eeprom-game-clear.json` | Finish bank 0073's ending, advance the statistics and password screens, and let the result prompt save. Both engines reload clear count 1 from slot 1 at the start of the next game. |
| `lane9-stop-return.json` | Accept the Sleep prompt in scene 4025. Both headless engines report the resume flag at poll 2115. At closing poll 2157 the display is active and keypad control has been cleared. |
| `lane9-solar-calibration-timeout.json` | Open Options and start sensor calibration at raw solar 0. Both engines show timeout text 9742 at poll 1925 and preserve the original EEPROM baseline of -2. |
| `lane9-clock-region-confirm.json` | In Region Settings, press R and confirm Niigata. Region 9 reaches EEPROM and the clock uses sunrise 05:39 and sunset 17:28. |
| `lane9-clock-region-cancel.json` | Press B after the same page change. The region task exits and retains Tokyo's region 6, sunrise 05:36, and sunset 17:25. The EEPROM matches the supplied bank checkpoint. |
| `lane9-first-boot-settings.json` | On an empty cartridge, complete the calibration timeout, edit the clock from 12:00 to 12:01, and accept Tokyo. Both engines write the first checksummed header with baseline 230 and region 6. |
| `lane9-first-boot-empty-slots.json` | From an explicitly erased EEPROM, finish first boot and open Game Start. Both slot reads fail validation, and Up and Down leave New Game selected. The settings header remains the sole EEPROM write. |
| `lane9-clock-february-common.json`, `lane9-clock-february-leap.json` | Increase the day from February 28 in the first-boot date editor. The 2007 clock wraps to February 1, and the 2008 clock accepts February 29. |
| `lane9-clock-year-bounds.json` | Change the year on February 29, 2008. The editor clamps the day to 28, stops at 2099 and 2000 under held input, and writes February 28, 2000 to the game clock and outgoing RTC record. |

The base ledger replay of the link recipes includes the original
`TitleDisplay_Update` (081EAB64), `ModeMenu_Update` (081EB8E0),
and `ModeMenu_ShowDescription` (081EB81C). The no-adapter trace also pairs
`WirelessPeerPanel_Create` (08037D80), `WirelessController_UpdateAdapterSetup`
(08034A80), `Wireless_WaitForReset` (0803521C) and `AgbRFU_checkID` (08248284).
Credit for the combined revision comes from the coordinator's replay.
The cancel recipe also pairs `WirelessPeerMenu_UpdateExit` (08037A0C).
It closes on the first restored scene observation. The next pad poll
triggered an invalid live actor projection in the base ledger during
the menu transition, so the longer explorer movie is outside this witness.

The no-save route checks the unavailable-save branch in
`ModeMenu_LoadAvailableSave` (081EB864). At poll 3131, the state is 3,
the save flag is clear, and the slot result is -1. B sets fade state 1
on the next poll. The original menu task has been replaced by the
title task at poll 3142, and the EEPROM still contains only the
first-boot header.

The unlock input uses L five times, R five times, then L, R, L, R,
Select, Start. Bank 0086 already shows Crossover Battle 2. The menu
records 15 buttons before the last press, then accepts the sequence
and wraps the history index at poll 1870. Replacing the final Start
with Select leaves the acceptance flag clear on both engines.

The fresh-save replay uses normal controller inputs through the opening
and the save page in scene 2724. A single confirmation writes slot 1
by poll 31984. The soft reset preserves the selected slot. The LINK
menu starts with two choices and magic 0. At poll 33442, the last
Start press adds Crossover Battle 2, sets magic 0x369F in RAM, and
wraps the menu's input history to zero. A prefix closed at poll 33443
verified magic 0 in the EEPROM header, all three slot 1 checksums, and
erased slot 0 in both engines.

The recorded extension cancels LINK, continues the save, and uses the
save page again in scene 2724. At poll 34423 both engines select slot 0.
The second reset reloads magic 0x369F from the checksummed EEPROM header.
At closing poll 35690 LINK shows three choices with an empty key history
and no sequence accepted since reset. Both slots' checksums validate.
The entire 35,691-poll replay passed the named observer and the ledger
worker's portcov-v3 comparator at `d47e3af03d`.

The guild route starts with the unmodified checkpoint 0017 battery at
story 64. San Miguel's map entry 8 leads to scene 2293. Inspecting the
Record Book at the top right calls procedure 2282, which selects text
5084 when the saved clear count is zero. The named observer and
portcov-v3 agree through closing poll 3391. Every supplied bank checkpoint
has clear count zero. The completion-save replay generates a valid clear
on both engines from the same bank battery.

Checkpoint 0073 enters the worst ending. Start advances the statistics
and password screens. The ending sets clear count 1 in RAM. The result prompt
writes the alternate slot at poll 7730. A dismisses the success
prompt. The movie returns to the title and selects Continue, which
loads count 1 and story 1 in scene 6551. The independent observer checks
the write-state transition, the header and both slots' checksums, and
that the former slot still contains clear count zero. The v3 movie
passes all 8,769 polls and pairs `EncodedRecord_EncodeFields` (08044E6C),
`ResultPrompt_Update` (0800F850) and `Save_WriteAlternateSlotAndSelect`
(0822BE20). The generated battery stays in scratch.

Checkpoint 0034 already holds lenses in order 0, 1, 2, 5, 3.
In the equipment page's rearrange grid, move frame record 3 from slot 1
to slot 6 (zero-based). Both engines report the gap and the moved frame
at poll 2000. Confirming Sort orders the frames and lenses by poll 2122,
and poll 2123 verifies the result and active lens 3. The v3 replay pairs
`sub_0822E764`, `sub_0822E86C`, `sub_0822EB14`, and
`SolarFruit_SortInventorySlots`. Replacing the final A with B
preserves the gap and fails the outcome observer.

The Flame route starts before the lens pickup. From scene 2984, take
CD24 through 2993 to 2999. At the entrance ramp, climb north before
going east. The western walkway leads to the chest. Finish Otenko's
lesson, return to 2984, and assign Flame through the Solar Gun page.
A Flame shot activates B88C and advances story from 36 to 38.
Both engines have Flame active at that transition and at closing
poll 13301 in scene 3011. This is a prerequisite for reaching the
solar item reward, which remains beyond this movie.

## Solar minimum intensity

The staged movie extends the Flame route through scene 3028's
skeleton encounter and into 3043. At poll 30494 the player stands
on the first plate. The first plate flag is set, the second is
clear, and the door is closed. The declared scheduler call to
procedure 3047 activates the second plate's callback. At the
next poll the door flag is set. Controller input then takes
the route through scene 3051 into 3056.

The second scheduler call invokes reward procedure 3066 after
poll 31580, with an open bag slot and both clocks on even seconds.
Both engines award item 27 with text 181. The recording uses the
item from the normal pause menu. At closing poll 32905 the item
slot is empty, the minimum-intensity flag is 1, and solar intensity 6
selects level 2. The two declared calls are the staged operations.
The doll quest's earlier rewards and the simultaneous plate puzzle
are outside this evidence.

The earlier boundary at poll 31552 gave RTC second 31 on the ROM
and 24 on the port. The ROM awarded item 28 and kept intensity at
zero. The ordinary play projection still agreed. Adding 28 neutral
polls before the reward gives RTC seconds 32 and 24, so the named
observer checks the parity used by the script and the resulting item.
The final version passes all 32,906 polls in portcov-v3 and the ROM
executes `Solar_GetLevelLowerBound` (0822C2A0).

## Solar exposure timestamp

This ordinary replay calibrates against raw sensor 232, then sets
raw 40 in White Forest. Both engines saturate at intensity 140 and
accumulate ten exposure per active 64-frame interval. The port
reaches 30,000 at poll 197737 and the ROM at poll 197801. The
timestamp equals the live clock at one of the two pad samples
bracketing each threshold write. On the port the seconds advance
between those samples.

The movie changes the sensor to raw 255 before the overexposure
return. Both engines retain 30,000 and the saved timestamp during
the closing dark interval, while the particle rate falls. The v3
trace and named outcome use one ROM replay. The final comparison
passes all 198,541 polls, and the ROM enters
`Solar_SaveExposureTimestamp` (0822C3B8) and
`Solar_HasExposureCooldownElapsed` (0822C404).

The fixed RTC causes the in-game clock to return to its starting
minute on each resync. The cooldown diagnostic extends the same
movie and sets the hardware clock to 12:03:10 UTC before poll
198541, corresponding to port video frame 198560. The game picks
up that reading on its next RTC sync. Both engines retain 30,000
exposure at an age of 179 seconds. The first cleared samples are
at poll 200978 on port and 200999 on ROM. Both are exactly 180
seconds after their stored stamp. The timestamp survives the reset
and the particle rate and solar level are zero. The v3 projection
passes all 202,281 polls in the same run as the named check. The
named observer applies the mid-replay RTC input. The ordinary ledger
format currently declares RTC time at power-on, so the `.diagnostic`
suffix keeps this movie out of automatic coverage totals.

## Adapter and peer boundary

`Wireless_CheckAdapterReady` (08224D78) advances only when
`rfu_REQBN_softReset_and_checkID` (08245890) returns the adapter identity
0x8001. The independent solo replays stop at the wait-for-reset outcome.
The matched source identifies the first peer event after successful adapter
configuration. `Wireless_StartChildSearch` (08034C28) enters handshake
after starting discovery. `RfuManager_UpdateChildAdmissions` (082245A8)
emits 0x10 when a new connected slot appears. The controller starts using
that slot after event 0x11, when the child's NI name and allowed serial ID
have been accepted. The solo traces end before either event.

The frontier classifies 131 RFU SDK, 31 RFU manager, and 89
wireless controller targets as needing a peer or hardware, for 251 distinct
potential targets across these three units. This bounds the targets to
investigate after providing adapter negotiation and peer discovery. Some
callbacks may be exercised by the solo prefix, and the table does not
establish which later exchanges reach each target.

The stock select menu belongs to `ModeMenu`. The synthetic `link lobby`
and `link save` testbench fixtures create a session owner directly. Their
script entries 6347 and 6342 derive from the separate session setup at
6339. The linked mGBA Bike Battle control is documented in
[the unit identification notes](unit-identities_2026-11-25.md#connected-bike-battle-control).

## Wired serial boundary

The Bike Battle prefix pairs `LinkSession_Create` (0810B914) and
`ScriptPanel_PollSelection` (08109DF8). Data Distribution reaches
paired `Serial_CheckMultiplayerReady` (08223128) and
`Serial_StopCommunication` (08223270).

`lane9-bike-no-peer.diagnostic` adds one poll to the Bike Battle prefix.
At poll 1736, the ROM has state 3, `SIOCNT=0x600F`, and
`gSerialTransferStatus=0`. The port has state 2, `SIOCNT=0x2003`,
and status -1. The idle multiplayer SI/SD bits let the ROM enable its
serial IRQ and proceed to `ScriptPanel_WaitForSelectionData` (08109E98).
The next gate requires a non-FFFF multiplayer packet word for the
active slot. Without that word the ROM retries setup. The standalone
trace contains no accepted participant.

The Serial unit has 15 frontier entries classified as needing a peer or
hardware. They include interrupt service, transfer, and packet handling.
The single-poll diagnostic isolates the disconnected-line change before
the packet gate. A connected replay would determine which of those
operations the Bike Battle handshake uses.

The [pending disconnected-SIO patch](../tools/portcov/pending_src_fixes/lane9-disconnected-sio.patch)
sets the idle line bits only in multiplayer mode with GPIO disabled.
A separate wasm with the candidate passes the one-poll Bike Battle
diagnostic and retains the local Bike Battle and RFU outcomes. The
added native checks fail on stock and pass under ASan/UBSan with the
candidate. The candidate moves the stock movie's B press to poll 1879.
The [retimed Data Distribution movie](../tools/portcov/pending_src_fixes/lane9-disconnected-sio/lane9-data-cancel.json)
starts B three video frames earlier and keeps the original keys at all
2,089 logical polls, including B at 1876–1877. The candidate passes both
the base ledger projection and the independent cancel outcome with this
movie. Its location keeps it available for validation of the pending
patch.

## Hardware differences

The `.diagnostic` files use the same movie schema. Their suffix keeps
them out of the ledger's automatic agreement sweep until the named
hardware observation agrees.

- `lane9-rtc-february-edge.diagnostic` extends the fixed-February boot.
  The original `SunClock_TickFrame` (08228848) rolls February 28 to
  March 1 in the recovered calendar logic, and the fixed host RTC restores
  February 28. After an observed sync, the first carry and resync occur
  at polls 51/52 on mGBA and 53/54 on the port. The carry behavior itself
  is present in both engines.
- `lane9-rtc-write-readback.diagnostic` extends the first-boot settings
  movie by pressing A+B+Select+Start at poll 1641. Both engines show
  12:01 before reset and retain the same EEPROM settings. The first
  renewed RTC read, at poll 1642, returns 12:00 on mGBA and 12:01 on the
  port. The mGBA cartridge model consumes the DATETIME write bytes
  without updating the clock. The port applies the written value as an
  offset from its fixed host clock. The base play projection agrees
  through the reset, so the diagnostic checks the clock separately.
- `lane9-solar-bright-edge.diagnostic` continues checkpoint 0029 into
  White Forest, scene 3865, at raw sensor 232. It switches to 1 at
  port video frame 1705 and 255 at 1845, before aligned polls 1689
  and 1829. mGBA first registers a bright reading at poll 1697 and
  the stock port at 1692. They reach final poll 1968 with measurements
  255 on mGBA and 256 on the port.
  The base play projection alone misses both hardware differences.
- `lane9-solar-calibration-offset.diagnostic` starts calibration at raw
  solar 100. Both engines show success text 9741 at poll 1866. The
  preceding sampled measurements are 100 on mGBA and 101 on the stock
  port. The calibration subtracts two and writes an EEPROM header
  baseline of 98 on mGBA and 99 on the port.

Entry probes on `Input_UpdatePadStates` (08219B24),
`SunClock_TickFrame` (08228848), and `Clock_SyncFromRtc` (08229380)
localize the February difference. mGBA has already called the clock frame
function 73 times at its first pad poll, with another RTC sync after its
80th clock call. The port has called it four times at its first pad poll
and reaches the first carry after 60 calls. During the ROM's startup
`Time_CalculateSunriseSunset` (0822AE00), 67 clock calls occur before
`Script_InitRuntime` (0821B048). Both function entries occur in the same
port frame before the first clock call. This accounts for most of the
startup difference. After the first observed sync, both engines carry
every 60 clock calls.

The solar GPIO oracle isolates an additional discrepancy at
`080000C4`. At threshold 0, writing reset with clock low gives bit 3
high immediately in mGBA and low on the port. A reset write with clock
high also counts one pulse in mGBA. The
[pending patch](../tools/portcov/pending_src_fixes/lane9-solar-reset.patch)
changes those two behaviors. It also retains the solar clock edge
across RTC chip select and wraps the pulse counter at twelve bits.
In the previous candidate, writes `2, 5, 1` at threshold 1 lose the
first solar rising edge and read bit 3 low while mGBA reads it high.
At the 4,096th pulse of an uninterrupted reading, mGBA wraps and reads
bit 3 low while the previous candidate still reads it high.
The extended solar oracle passes all 11,854 comparisons, and the
native hardware tests pass under ASan/UBSan. The full mGBA 0.11
oracle reaches the separate VCOUNT comparison described below.
The isolated candidate wasm agrees with both calibration outcomes,
including the EEPROM write of 98 at raw solar 100. The fixed RTC read
and White Forest save also agree with the candidate. The dynamic
bright-edge replay still diverges. The candidate stays in solar phase 0
after the bright switch and retains 232 at the closing poll. The port
reaches phase 0 at poll 1691 with the GPIO clock shadow high and the
light bit high, which prevents phase 1 from starting. The ROM reaches
phase 0 at 1696 with the shadow and light bit both low. At poll 1713
the ROM is in phase 2 and the candidate remains in phase 0. Between
phase resets in this window, the ROM counter advances 19 to 21 times
per pad poll while the port counter advances 22 or 23 times.
An exploratory replay changing only the first solar edge from 1 to 2
clears phase 0 on the candidate and both engines reach measurement 255.
The raw 1 outcome depends on the GPIO clock level when the phase resets.
The candidate is pending review.

The Timer 3 probe follows the same movie through sixty ROM video frames
around the raw 1 switch. It counts 1,340 overflows and 1,212 solar
IRQ handler entries. At 128 overflows Timer 3 is already pending and
IME is zero, so those overflows share an interrupt request. The PC is
inside the IWRAM `SoundMainRAM` mixer on 127 of them and in `CgbSound`
on the other. The port's synchronous mixer runs during VCount
dispatch without advancing device time. Reproducing that masked
interval is the remaining timing dependency for the raw 1 transition.
The focused probe reports the overflow and handler counts together
and builds its private harness beneath `build/`.

## VCOUNT oracle versions

The focused VCOUNT probe writes `DISPSTAT` five times on scanline 160
without advancing the display. It checks the match bit and pending
interrupt after each write. The installed mGBA 0.10.5 and source
build of 0.11.0 give distinct results. The port and 0.10.5 leave both
bits clear until a scanline transition. The 0.11.0 build updates the
match bit immediately and raises VCOUNT on each write that changes a
mismatch to a match. Repeating a matching write keeps the match bit
set and raises no second interrupt.

The broader oracle assumes the deferred behavior. The focused probe
reproduces why it fails at write 1 under 0.11.0. The two emulator
results establish the version split. A hardware trace can resolve
which behavior the port should use.

## Solar calibration timeout

From the title, press Right twice to select Options. Confirm Solar
Sensor Settings and allow the start prompt to settle before pressing A.
At raw solar 0 the game keeps the pending measurement at -1 and shows
the timeout message. Both engines leave the entire 8 KiB battery equal
to the supplied bank checkpoint. The base ledger pairs
`SolarCalibration_Update` (081DBB4C), `SolarCalibration_Initialize`
(081DBE04), `SolarCalibration_SetParametersFromScript` (081DBF98),
`SolarCalibration_Create` (081DBFEC), and `Solar_CaptureBaseline`
(0822C198).

## EEPROM save

The ordinary save starts on the Items tab. Two L presses reach Save.
Confirm the first prompt and move Left to accept the overwrite prompt.
The base ledger pairs `SceneDialog_SelectResultPhase` (081763D4),
`Save_WriteAlternateSlotAndSelect` (0822BE20), `Save_WriteMainState`
(0822BBD8), `Save_WriteContinuation` (0822BCE4), and `Save_WriteHeader`
(0822BB7C). The companion observer checks the completed RAM outcome and
selected slot in each engine's changed 8 KiB EEPROM image. The existing
`saves.py info` decoder verifies the checksums in both slots on both
engines. The saved scene is 4025, entrance 8, story 114, with life 280.
The port's EEPROM SDK replacements keep their replacement attribution.

The reload movie presses A+B+Select+Start at poll 2267. The next
poll shows cleared scene and player state. Game Start loads slot 1
with play time 1,345,311 at poll 3570. Slot 0 still contains the bank's
1,345,308. Both engines return to scene 4025 with story 114 and a live
player by poll 3672. The observer reads both play times and validates
both main-state checksums in the EEPROM. The existing save decoder
also verifies both complete copies on both engines.

## First boot without a save

Power on with no battery checkpoint at fixed UTC noon. Raw solar 0
leaves the default baseline at 230 after timeout text 9742. In the date
menu, move Right four times, press Up to change the minute to 1, and
press Start. The region menu opens with Tokyo (region 6) selected.
Confirm to reach scene 1470. The game clock reads November 18, 2005
at 12:01 at closing poll 1540.

The ordinary replay uses `save: null`. For header inspection the
observer attaches a backing file filled with 8 KiB of FF bytes to
both engines. The ROM's live observations match its replay without
that backing file. The observer validates the header checksum, and
both engines produce identical EEPROM files with the save slots
still erased. Paired entries include `GameState_LoadSessionOrInitDefaults`
(08225448), `DateMenu_Update` (081DEC2C), and `Save_WriteHeader` (0822BB7C).

The empty-slots movie continues from those settings through the splash
screens, then presses Start and A on Game Start. At poll 2967 both
engines have tried the selected and alternate slots. Up and Down keep
selection 1, New Game, and the save-available flag stays clear at
closing poll 3066. The output EEPROM matches the earlier settings
replay byte for byte. The body entries include
`GameStart_LoadAvailableSave` (081E0D58),
`Save_LoadSelectedSlot` (0822BDB8), and
`Save_LoadAlternateSlot` (0822BDE8).

The movie declares the ledger's `erased` battery form so each engine
starts with the same FF payload. With `save: null`, the stock ledger
reports its first difference at poll 2967: story 0 on mGBA and -1 on
the port after the failed slot read. Attaching the explicit erased
battery produces story -1 on both and the complete projection matches.
The worktree replay supplied the generated battery directly to its
runner. The combined ledger resolves the declared erased form.

For the paired February movies, move Right twice from the year field,
press Up once, and confirm with Start. The edit starts at day 28 in
both movies. At closing poll 1370 the software date and outgoing RTC
day agree on each engine, and both show the Region Settings menu.
The BCD day byte is 0x01 for 2007 and 0x29 for 2008.
These movies end at the menu transition after the game requests an
RTC write. Readback requires another RTC access.

## RTC-driven doll dialogue

Checkpoint 0017 starts with the Otenko doll already tracked. The movie
enters Home from the San Miguel map, approaches the doll from the usable
side, and presses A. Procedure 2512 uses the light phase and
`Clock_GetWeekdayFromScript` (08228F20). The paired recipes differ only
in the fixed UTC date. Each closing observation checks the GCL result
against the clock weekday and resolves the live message-table reference.

Checkpoint 0049 already owns Kagenko. Enter Home, speak to the attendant,
open Dolls, set Kagenko as the tracked entry, and leave the book with B.
Inspect the displayed doll. Procedure 2516 calls
`SunClock_GetMoonPhaseIndex` (082290E8) at night. Fixed November 5 and 6
clocks exercise both outcomes while the recorded controller inputs remain
the same. The observer checks the tracked entry, light and moon phases,
and the message ID at closing.

## Clock region settings

Checkpoint 0086 opens Region Settings on the Tokyo selection. R moves from
page 2, Kanto 2, to page 3, Chubu 1. The observer checks both live selections
before the confirm and cancel inputs. Both movies destroy the region
task and return to Options. They pair
`Time_ShowRegionMenu` (081DC6D0), `Time_HandleRegionKeypad` (081DC7A0),
and `Time_DestroyRegionMenu` (081DCA6C). Confirm also pairs
`Time_OnRegionListSelect` (081DC754) and `Save_WriteHeader` (0822BB7C).
The closing observation checks the fixed-date sunrise and sunset, their
coordinates, and the persisted EEPROM field.

## Headless BIOS Stop return

The Sleep witness pairs `SelectionPanel_WaitThenSleep` (0817610C) and
`Power_EnterSleep` (08227D70). It closes before any wake chord is pressed.
The mGBA HLE Stop implementation signals a frontend callback. This
harness has no sleep callback. The port host's wait hook handles VBlank
and returns immediately for the Stop mask. The witnessed behavior is the
game's request and resume path under these headless engines. Physical
standby and keypad wake remain outside the replay's evidence.

## Replay

From the repo root, generate the bank and build the port and worktree-local
harness as in the [ledger README](../tools/portcov/README.md). Run the
named checks alongside the normal ledger replay.

```sh
build/venv/bin/python tools/assets/saves.py bank --make
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-link-local.json build/lane9/link
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-link-no-save.json build/lane9/link-no-save
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-link-unlock-fresh-save.json build/lane9/link-unlock-fresh-save
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-record-book-sealed.json build/lane9/record-book-sealed
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-gun-equipment-sort.json build/lane9/gun-equipment-sort
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-flame-shutter.json build/lane9/flame-shutter
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-solar-minimum-staged.json build/lane9/solar-minimum-staged
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-solar-exposure-timestamp.json build/lane9/solar-exposure-timestamp
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-solar-cooldown-rtc-advance.diagnostic build/lane9/solar-cooldown
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-link-unlock-input.json build/lane9/link-unlock-input
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-rfu-no-adapter.json build/lane9/rfu
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-rfu-cancel.json build/lane9/rfu-cancel-check
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-bike-local.json build/lane9/bike
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-data-cancel.json build/lane9/data
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-bike-no-peer.diagnostic build/lane9/bike-no-peer
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-rtc-fixed-date.json build/lane9/rtc
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-clock-doll-sunday.json build/lane9/doll-sunday
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-clock-doll-monday.json build/lane9/doll-monday
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-clock-doll-full-moon.json build/lane9/doll-full-moon
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-clock-doll-other-moon.json build/lane9/doll-other-moon
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-eeprom-save.json build/lane9/eeprom-check
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-eeprom-reload.json build/lane9/eeprom-reload
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-eeprom-game-clear.json build/lane9/eeprom-game-clear
build/venv/bin/python tools/assets/saves.py info build/lane9/eeprom-check/port.sav build/lane9/eeprom-check/battery.sav
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-stop-return.json build/lane9/stop-check
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-solar-calibration-timeout.json build/lane9/calibration-timeout-verify
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-solar-calibration-offset.diagnostic build/lane9/calibration-offset-verify
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-clock-region-confirm.json build/lane9/region-confirm-verify
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-clock-region-cancel.json build/lane9/region-cancel-verify
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-first-boot-settings.json build/lane9/first-boot
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-first-boot-empty-slots.json build/lane9/first-boot-empty-slots
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-clock-february-common.json build/lane9/february-common
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-clock-february-leap.json build/lane9/february-leap
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-clock-year-bounds.json build/lane9/clock-year-bounds
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-solar-bright-edge.diagnostic build/lane9/solar
build/venv/bin/python tools/portcov/diagnostics/lane9_solar_timing.py
build/venv/bin/python tools/portcov/diagnostics/lane9_vcount_compare.py
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-rtc-february-edge.diagnostic build/lane9/rtc-carry
node tools/portcov/lane9_observe.mjs tools/portcov/recipes/lane9-rtc-write-readback.diagnostic build/lane9/rtc-write-readback
```

The observer exits nonzero for the diagnostic differences on stock. Pass
`--rom-only` to verify the original ROM outcome independently for those cases.
The staged solar minimum and long exposure observers run the paired
projection and the named check in one trace. The cooldown diagnostic
uses the same paired projection in check mode. Set `BOKTAI3_PORTCOV_MEASURE`
and `BOKTAI3_HARNESS` to matching v3 tools when using an isolated build.
To run the retimed Data Distribution movie, set `BOKTAI3_WASM` to the
wasm built with the disconnected-SIO patch and pass the movie from the
patch's companion directory to the same observer.
