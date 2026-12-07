# Staged frontier, pass 11 (2026-12-07)

Tags: #port #coverage #items #password #pilot

Lane wk-frontier11, branch `claude/wk-frontier11`. Work list from the hand-off of
[staged-frontier-10](staged-frontier-10_2026-12-07.md): the password decoder, the tarot cards,
GariGari Soda and Cola, then the solar stand transfer and camera offset if time remained.
Every recipe here is ordinary play from an unedited bank battery (`rawBattery`); no staged
recipe was added, no check was weakened, and `src/`, `include/`, the port layer and the
continuous pilot were not touched.

## Counts

C progress inventory (11,810). Before: `coverage/*` at the branch point (main `a96366ace2`).
After: `git merge origin/main` (already up to date), `make gen/code.s`, then
`nice build/venv/bin/python tools/portcov/rebuild.py -j4` with the saved replay caches.

| Group | Before | After | Change |
|---|---:|---:|---:|
| Agreed in ordinary play | 7,809 | 7,827 | +18 |
| Agreed, staged on both engines only | 1,126 | 1,124 | -2 |
| **Agreed, all** | **8,935** | **8,951** | **+16** |
| Not agreed | 2,875 | 2,859 | -16 |
| Frontier "needs real play" | 1,168 | 1,158 | -10 |
| Frontier "stageable" | 68 | 63 | -5 |

No function lost agreement (a per-address diff of `rom_agreement_kind` shows only the 18 gains
below). 1,021 recipes. Only 13 port replays came from the cache: the port side replayed in
full (1,658 s, 28 minutes) while the ROM side came from the saved `romcache`, so the saved port
cache keys did not match this worktree's port build; not investigated further.
`staged/F86E` still hangs on the port.

## Recipe: `pilot-password-accepted-new-game` (bank 0086, 6,402 polls)

Segment `tools/pilot/segments/password-accepted-new-game.mjs`, encoder
`tools/pilot/tactics/password.mjs`. Title, New Game, "Enter password?" Yes (left, A; the
existing `password-rejected-new-game` uses the same inputs), then the 24 symbols and A on the
confirm key. The game answers that the data of *Zoku Bokura no Taiyou* (Boktai 2) was carried
over, and the new game runs through the intro to the first field (6554), where the recipe
closes. Observer `password-entry-v1` (new): GameState `values08[0..3]` and the first name
glyphs, before the menu (0, the bank's name), after the password (1 and `80 01 80 02`) and in
the field. ROM replay matched at every poll.

The 19 unconfirmed key codes are settled from the ROM's own strings: key k shows text
9447 + k, the decode table is text 9513 (65 glyphs). Keys 0-37 and 45-63 type codes 0-37 and
45-63 (the `<WEIGHT>` tags are stripped by `Text_CopyWithoutTags`), keys 38-44 type 43, 44,
38-42, and key 64 shows the table's 65th glyph (`80 4F`), which `GlyphTable_FindPair` never
reaches (it scans 64 pairs), so a password containing it is always rejected. The cursor graph
(`PasswordMenu_MoveCursor*`) is transcribed in the tactic and routed by BFS; keys 60-64 are the
column on the right, 65 is the confirm key. The password used: version 1, key 0, every field
zero, name `80 01 80 02 80 03`; symbols
`37 56 5 1 3 16 56 49 55 24 12 9 27 16 16 17 15 44 36 57 16 16 8 49`.

New in ordinary play (8): `Password_ValidateNameGlyphs`, `NameEntry_DecodeAndValidate`,
`Password_ApplyDecoded`, `EncodedRecord_ReadBits`, `EncodedRecord_DecodeAlternateFields`,
`Crc_ComputeCcitt16` (from none), `PasswordMenu_MoveCursorDown`,
`PasswordMenu_MoveCursorRight` (from staged).

## The merchant room is decided by the clock, not at random

Correction to pass 10: in a dungeon's merchant room (3227, 3690, 4142, 4611) procedure 1792
places the occupant, and on entry by a door other than the last one it calls procedure 1783,
which reads `SunClock`'s light phase (`SunClock_GetLightPhaseFromScript`): phases 1-3 (the
clock between sunrise and sunset) give `r708[0x178] = 14`, **GariGari-kun's stall**; the unlit
phases give 23, **the traveling merchant**. Scene 1811 then creates
`Shop_CreateGariGariKunStall` (14) or `Shop_CreateTravelingMerchant` (23). With the fixed
12:00 clock every recipe meets GariGari-kun; a recipe with `"time": "...T21:00:00Z"` (the
cartridge clock, an input like the sensor) meets the merchant. Pilot segments may now set
`time` (`tools/pilot/pilot.mjs`, `run.mjs`, `record.mjs`, `recipe.mjs`; the default is unchanged).

Route (`tools/pilot/tactics/white-forest-merchant.mjs`): bank 0032 (4217, story 110),
4217 CD22 -> 4192 CD22 -> 4158 CD22 -> 4136 CD26 -> 4142. In 4136 a QuestBarrier
(`proc_1091` at (512,1536), callback procedure 4140) closes CD26; the bank owns the Bomber
frame (9), one grenade from (1000,1249) breaks it. The Ancient Tree room from bank 0022 has no
path to 3569's CD24 (the navigator finds none); not pursued.

### Recipe: `pilot-white-forest-garigari-soda` (bank 0032, 5,009 polls)

The bag is full, so first an energy item (12; use condition 3) frees a slot without healing:
the ice pop is a life item (use condition 2, `SceneHud_CanApplySelectedAction`) and the bank's
life (231 of 280) must stay below the maximum. Talk to GariGari-kun, buy a GariGari Soda (10),
leave, eat it from the pause item page (action kind 16). The stick drawn was 30. Observer
`consumable-bag-v1` (new; the sixteen bag slots) on arrival, after the purchase and after
eating. ROM replay matched.

### Recipe: `pilot-white-forest-traveling-merchant` (bank 0032, clock 21:00, 5,203 polls)

Same route after dark; the first meeting has a long talk (texts 4402-4419), then "Buy" opens
the merchant's list and A buys its first item (24). Observer `consumable-bag-v1`. ROM replay
matched.

New in ordinary play from both (10): `Shop_ReadScriptCatalog`, `Shop_CreateTravelingMerchant`,
`Shop_CreateGariGariKunStall`, `Inventory_RestoreLifePercent`,
`SceneHud_BeginSelectedActionTransfer`, `SceneHud_BeginRandomActionReturn`,
`SceneHud_FinishRandomActionReturn`, `InventoryGrid_UpdateNumberPhase`,
`InventoryGrid_BeginNumberPhase`, `Inventory_RollIcePopStick`.

Bug found: `SceneHud_BeginRandomActionReturn` draws the stick twice, shows the first and keeps
the second (docs/BUGS.md L6).

## Not reached, and why

* **Cola (11).** GariGari-kun trades a Winner Stick (31) for a Cola; `Inventory_RollIcePopStick`
  gives 31 when `RANDOM_NEXT() % 100 < 2`. Each try costs a purchase, a bag slot and an eat; the
  random index also moves with other draws, so the timing of the eat chooses the result. Not
  searched: a pilot search over the frame of the confirming A press (rewinding with
  `p.checkpoint`) is the way; about 50 draws on average without it.
* **Tarot cards.** New lead: bank 0032 reaches 4121 (4136 CD22 -> 4116 CD22 -> 4121, through
  two hounds that did not attack), whose chest is `proc_1131 text#9942 2 4` at (1536,1280):
  entry 4 of table 9942 (a tarot entry) unless taken. The chest is hidden while the room's slime
  lives. Sword combos took it from 108 to 23 and then did nothing more while it drained the
  player (the take died); `Slime_ResolveDamageReaction` sends it idle below `halfHealth` and only
  hits whose `statRewardFlags` match its `hitReactionFlags & 0x7f` count, so the finishing blow
  likely needs a particular element. Gun shots (quick change to the gun, lens 3, sensor
  calibrated) from range never hit it: it sits still at (1152,1152) and the eight-way aim missed.
  Bank 0021 (3466) cannot leave by CD22 (a numbered gate stays shut after the Earth Armor
  cutscene entrance 97).
* **Solar stand transfer, camera offset.** Not started.

## Hand-off

* **Tarot (4121 from bank 0032).** Find which hit kind finishes the slime: read
  `SceneActorReaction_ResolveDamage` and the slime's `hitReactionFlags` (MonsterInit keywords),
  then aim the gun along an axis (stand on the slime's row or column) with the matching lens.
  The route to 4121 is in `tools/pilot/tactics/white-forest-merchant.mjs` (`cross` plus 4136
  CD22, 4116 CD22).
* **Cola.** Reuse `pilot-white-forest-garigari-soda`; buy several pops (money 9,999), and search
  the eat timing with checkpoints until `Inventory_RollIcePopStick` gives 31, then talk to
  GariGari-kun again (second choice) for the trade (text 4532).
* **Merchant rooms in other dungeons** (3227, 3690, 4611) would repeat the same functions; no
  gain expected.
