# Staged frontier, pass 10 (2026-12-07)

Tags: #port #coverage #items #dead-code

Lane wk-frontier10, branch `claude/wk-frontier10`. Three work items: the items no recipe had
obtained (10, 11, 27-29, 32-35), the probably-dead item action kinds 10-14 and
`StatusPanel_BeginAccountSelection`, and, if time remained, the solar stand transfer, the
camera offset and the password decoder. Everything credited here is ordinary play from an
unedited bank battery (`rawBattery`); no staged recipe was added, no check was weakened, and
`scene_observers.mjs`, `tools/pilot/continuous.mjs`, `src/` and `include/` were not touched.

## Counts

C progress inventory (11,810). Before: `coverage/*` at the branch point (main `df99ab9eab` plus
the frontier-9 ledger). After: `git merge origin/main` (already up to date), then
`nice build/venv/bin/python tools/portcov/rebuild.py -j4` (1,018 recipes; the ROM cache was
cold, so it took 44 minutes).

| Group | Before | After | Change |
|---|---:|---:|---:|
| Agreed in ordinary play | 7,795 | 7,804 | +9 |
| Agreed, staged on both engines only | 1,131 | 1,126 | -5 |
| **Agreed, all** | **8,926** | **8,930** | **+4** |
| No agreement | 2,884 | 2,880 | -4 |
| Frontier "never called" | 741 | 794 | +53 |
| Frontier "needs real play" | 1,256 | 1,199 | -57 |

No function lost agreement (a per-address diff of `rom_agreement_kind` shows only the nine
gains below). `staged/F86E` hangs on the port as it did before this pass.

## Recipe: `pilot-bike-exchange-weather-items` (bank 0066, 5,693 polls)

Segment `tools/pilot/segments/bike-exchange-weather-items.mjs`. Continue at San Miguel, town
map `r r r a` to the bike circuit (scene 2201), talk to the exchange clerk (procedures
2193-2197) and redeem 300 points, then 600 points twice. Bank 0066 holds 1,662 points; with the
fixed RNG sequence the draws are item 0, then weather items 28 and 29 (a 600 draw first gives
27, then 28). Then the pause menu swaps each weather item to the first bag slot and uses it.
Outcome: `san-miguel-storage-v1` samples of the first carried slot (4, 29, 28, then -1 after
both are used). ROM replay matched at every poll.

| Change | Functions |
|---|---|
| none -> ordinary | `SceneHud_LaunchActionIcon`, `SceneHud_UpdateBouncingActionIcon`, `PauseMenu_OnCharacterSelectionUpdate`, `SceneMenuPanel_ShowTimedResult` |
| staged -> ordinary | `PauseMenu_ApplyCharacterSelection`, `PauseMenu_BeginCharacterItemUse`, `MenuTransition_UpdateSelectionMessage`, `MenuTransition_UpdateSelectionFade`, `MenuTransition_FinishSelectionMessage` |

## Proofs: two dead-code groups (`tools/portcov/dead_code.py`, docs/BUGS.md D7, D8)

Both print PROVEN and are rechecked on every ledger build.

* **status panel account selection** (16 functions). `StatusPanel_BeginAccountSelection`
  (0816A578) has no branch, no code address load and no pointer word at any byte offset. The
  quantity input, projected balance, detail view and delayed-choice prompt below it are
  installed only from inside the group. The live valuables account panel (`Hud_BeginRetryPanel`,
  `DarkLoan_OpenDisplay`) does not use them. Unused content, not a bug.
* **item action kinds 10-14** (38 functions plus table entries 10 and 12-14 of the item-effect
  table at 08611BF0). `SceneHud_DispatchSelectedAction` (4 references) and
  `SceneHud_FinishPageExit` (1, the Health burst behind `+0x487C`) are the reviewed guarded
  callers. The argument: the item definitions at `gUnk_08E61280` (16-byte rows, kind at +2)
  have kinds {0-5, 7, 8, 9, 16} in rows 0-54, and the first row with kind 10-14 is 317. Every
  writer of the consumable bag (`+0xA0`) and the valuables bag (`+0x838`) was traced to its id
  sources: script constants 1-43, chest and drop tables (all item entries at most 52), the
  bike exchange lists, shop catalogs, the ice-pop and aging replacements, and byte-sized
  fields. None reaches 317. Kind 6 is also unused, but its code is shared with kind 7, so it is
  not a group.

`PYTHONPATH=.:tools/portcov build/venv/bin/python -m unittest tools.portcov.test_portcov`
passes (23).

## Item sources (work item 1)

Found from the GCL image (`tools/gcx.py dis`; "proc N" there is call id N+1) and the chest
tables (u16 triples type, item, flag in `text#210`, `211`, `9941`-`9948`; flag state in r708
bits 0x41/0xec/0x10c, 2 = taken).

| Item | Source | Recipe |
|---|---|---|
| 10 Garigari Soda | The GariGari-kun stall (`Shop_CreateGariGariKunStall`) in merchant scene 1811, reached from dungeon rooms 3227, 3690, 4142, 4611; the stall replaces the merchant at random (r708[0x178] 14 vs 23, proc 1783) | none |
| 11 Cola | Proc 1860 trades a Winner Stick (31) for 11; sticks 30/31 come from eating 10 or 11 (`Inventory_RollIcePopStick`) | none (needs 10 first) |
| 27, 28, 29 weather items | Bike exchange 600 tier (procs 2195-2197); the braided girl in scene 3056 (27 or 28 by RTC seconds parity, proc 3065); the Wanted-monster lady's random chest `text#9834` in scene 2293; a reward table in proc 6383 | 28 and 29: `pilot-bike-exchange-weather-items`. 27 is the same code path (kind 8, effectValueA 0) |
| 32-35 tarot cards | Entries 0, 2, 4, 6 of each dungeon chest table; first chest of each pair. Lifeless Town 3022/2979/3182/3087, Ancient Tree 3478/3452/3729/3665, White Forest 4076/3885/4121/3900, Pirate Island 4884/4894/4763/4479, Dark Castle 5251/5255/5646/5722 | none |

Not reached, and why (both groups stopped under the yield line, about 5 functions per hour):

* **Tarot cards.** Banks with untaken cards include 0012, 0021, 0029, 0040, 0044, 0047. Tried:
  0012 (the Trinity puzzle cutscene holds the door), 0029 to room 3885 (three Lun enemies took
  no damage from the lookahead fight and the chest stayed hidden), 0040 (the 4579 CD23 door did
  not transition), 0044 (stuck in 4847), 0047 (4595 CD24 does not transition, no path to CD23).
* **Garigari 10 and Cola 11.** The stall is random against the merchant and needs a dungeon
  room adjacent to 1811 in a bank; not attempted after the tarot attempts used the time.

## Password decoder (work item 3, not finished)

`password-rejected-new-game` (bank 0086) reaches the PasswordMenu but fails in
`EncodeSymbols`; still at "none": `Password_ValidateNameGlyphs`, `Password_ApplyDecoded`,
`NameEntry_DecodeAndValidate`, `EncodedRecord_ReadBits`, `EncodedRecord_DecodeAlternateFields`,
`Crc_ComputeCcitt16`. A valid password is computable; the format, worked out from the ROM:

* 24 symbols of 6 bits (144 bits, LSB-first within each symbol). Bits 0-15 CRC, 16-17 zero,
  18-20 version (must be 1), 21-23 key/skip. From bit 24 the fields in the order of
  `EncodedRecord_EncodeAlternateFields`: sessionValue 6, value660 3, value662 4,
  counter538>>3 8, value664 7, value7B4 6, reserved 6, value520>>12 10, value51C>>8 8,
  elapsedUnits 6, value536 16, then 5 name bytes of 8; zero-padded.
* Then `EncodedRecord_XorRange(codes, 4, 24, seed 0xB8E6E, skip, mask 63)`: the generator is
  `seed = seed * 0x6262C05D + 1`; the word starts at 0xFFFF and XORs `skip + 4` mask words
  first, then each symbol gets `^= word & 63` and the word XORs the next mask word.
* CRC: `Crc_Compute16(codes, 3, 24, 0x1021)`, MSB-first, init 0xFFFF, complemented, low 16
  bits, written to bits 0-15.
* Checks: name[0] nonzero; each nonzero name byte is the second byte of a glyph in
  `text#9514`/`9515` (prefix 0x80) or 0xFF. `Password_ApplyDecoded` sets
  `gSessionState->region` from sessionValue.
* Keys: keyboard selection k shows `text#(9447 + k)`; the decode table `text#9513` maps code c
  to glyph 0x80 0x01..0x4f. c 0-37 -> k = c, c 38-42 -> k 40-44, c 43 -> k 38, c 44 -> k 39.
  Keys 45 and up are `<WEIGHT>`-tagged strings (stripped by `Text_CopyWithoutTags`); they very
  likely carry codes 45-63 in order, but that mapping was not confirmed.

## Hand-off

* **Password recipe**: write the encoder in a pilot segment from bank 0086 following
  `password-rejected-new-game` (New Game, "Enter password?" Yes), read
  `gSessionState->region` live, pick a short name, drive `PasswordMenu.selection` to each key,
  then OK. Confirm the tagged-key mapping first (or retry `skip` 0-7 until every symbol falls
  in codes 0-44). About 6 functions plus the accepted-password path.
* **Tarot cards**: a bank in Pirate Island or Dark Castle with an untaken first chest of a pair
  and a working route; the 0029 Lun fight needs the Sol gun charged or a different weapon.
* **Garigari 10, Cola 11**: find a bank in a dungeon room next to 1811, reroll the stall by
  re-entering, buy 10, eat it for a stick, trade.
* **Solar stand transfer, camera offset**: not started.
