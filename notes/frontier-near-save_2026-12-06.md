# Frontier lane: functions near a save (2026-12-06)

Tags: #port #coverage #play

Lane: the 727 `near a save` functions of `coverage/FRONTIER.md` (frontier of `main` at
a16d6016bd). Each recipe below is ordinary play: a bank battery as pinned in
`tools/portcov/bank.json`, controller input only, no `solarBaseline`, no staging. Every
one was measured with the partial path

```sh
nice -n 15 build/venv/bin/python tools/portcov/rebuild.py -j2 --entry-only --only '^auto/NAME$'
```

and passed (`pass, ROM match`) with the strict `portcov-v3` comparison through its final poll
and credited through an `expectedOutcome` whose ticks and values were read from the ROM
projection of a first measurement and then confirmed on both engines by the second.

"Frontier entered" counts functions that had no port entry on `main`; "credited" counts
functions whose ROM agreement column was empty on `main` and is now set by the recipe.

## Method

Recipes were found with the ROM harness (`build/emu/harness`, `shot` screenshots) and
converted from the harness `wait`/`hold` script into `keyRuns`. The title boot prefix is the
bank smoke movie's (`wait 949`, A, `wait 144`, START, `wait 144`, A, `wait 144`, A). GCL
callers were found by rendering every procedure with `tools/assets/gclview.py` and searching
for `proc_N`.

## Recipes

| Recipe | Battery | Polls | Play | Frontier entered | Credited (new vs main) |
|---|---|---:|---|---:|---:|
| `password-rejected-new-game` | 0086 | 3,409 | Title, New game, "Enter password?" Yes, one kana, Up, Left, submit (rejected), erase, cancel, No, name entry Left + Select page, Start, confirm; new game intro | 11 | 23 |
| `bike-shop-solar-city-loop` | 0000 | 10,291 | Bike shop coach, Circuit, Solar City Loop, ride to the finish (rank C, 76.4 s), result, course list, B, decline save, back in 2201 | 4 | 60 |
| `bike-shop-custom-rename-race` | 0000 | 5,317 | Coach, Custom: equip Blaster I, L/R part pages, Option and Color tabs; Rename: name entry Left, Select, confirm; Circuit, race start with A+B/R/L | 7 | 50 |

Union of the three (one combined partial run, all cached): **17 frontier functions entered**
(9 near a save, 4 stageable `Password decoding`, 4 needs real play: `GameState_SetResultIndex`,
`Modifier_ScaleKindFourStat`, `Modifier_RemoveSelection`, `ModifierMenu_ToggleSelection`) and
**100 functions newly credited** against `main` (all 17 frontier functions plus 83 that were
entered but had no strict witness: Selection panel 21, Stage results 21, Password menu 17,
Native effect 11, Record panel 7, ...). No ROM difference was found: every run matched through
its final poll.

Closing outcomes:

* `password-rejected-new-game`: poll 1400 scene 6595 story 192 life 460 (the loaded save at
  Game Start); poll 3408 scene 6551 story 1 life 990 (the new game intro).
* `bike-shop-solar-city-loop`: poll 1400 in 2201 at (1280, 256, 1024); poll 5000 in the race
  scene 6269; poll 7000 in the result scene 6353; poll 10290 back in 2201 with the player present.
* `bike-shop-custom-rename-race`: poll 1400 in 2201; poll 5316 in race scene 6269.

## Near-save groups closed or advanced

| Group | Functions | Entered and credited | Recipe |
|---|---:|---:|---|
| Password menu / 648F | 5 | 5 | `password-rejected-new-game` |
| Name entry / 2687 | 2 | 2 | `password-rejected-new-game` |
| Selection panel / 3C9F | 5 | 2 (`RunSelectionScript`, `UpdateConfirmTransition`) | `bike-shop-solar-city-loop` |

Selection panel: `Close`, `CommitSelection` and `OnCloseRequested` run only when
`SelectionPanel_GetLinkModeFlag()` is set (the link Bike Battle course pick); they need a peer.

## Groups examined and not reachable by ordinary play from a bank save

* Armor / E043 (64, rank 2). The kind byte `bb38` selects the per-type decision routine
  (`gUnk_0824F0CC`): 0 `SelectAlignedAttack`, 1 `SelectTimedAttack`, 2 `UpdateAxisAttackDecision`,
  3 `UpdateAlignedAttackDecision`, 4 `sub_081879A8`, 5 `sub_08187F44`, 6
  `UpdateAlignedChargeWithRecovery`, 7 `UpdateAlignedChargeWithDistantStrike`, 8
  `UpdateTimedAttackMode`, 9 `UpdateFacingDecision`, 10 `UpdateAlignedStrikeDecision`, 11
  `UpdateModeAttackDecision`. The GCL spawners are procs 1628-1639 and 7698. Every odd kind
  (3, 5, 7, 9, 13) is the alternate that procs 1630/1632/1634/1636/1638 choose only when
  proc 7699 holds: `gs[0x59e]` odd and `gs[0x5ac] != 8`. `gs[0x59e]` is incremented only by
  proc 543 (called from 6629, the new cycle after the credits), so these are New Game+
  armors; the bank has no New Game+ battery. Kind 11 (procs 1639 from 3327 and 6528) is the
  optional armor behind 6257 -> 6260, gated on `r708[0x6f] == 3`; proc 7697 sets the first
  step only when `gs[0x59e] > 0` and `gs[0x520] > 80000`: also New Game+. Most of the 64 (the
  behaviors 7, 8, 9, 31, 36-45, 51-61 and the whole part family `Armor_UpdatePart` ->
  `gUnk_0824F158`) belong to these kinds. Kind 8 (proc 1636: White Forest 4010 at story 101,
  Dark Castle 5363) is reachable: from bank 0030 the pilot's `navigate('CD23')` reaches 4010
  in 198 frames, but on arrival through entrance 57 the player stays locked at (1664, 2438)
  for 3,600 frames with no Armor task, under A presses too; the on-arrival event
  (`dark_castle_a_4010_on_arrival`) needs a different input or trigger. Open.
  A 960-frame diagonal evasion of the Earth Armor (kind 2) in 3466 from bank 0021 did not
  reach behavior 31 (`collisionCooldown > 300` while unaligned) in a traced ROM run.
* Vanargand head / 5856 and Coffin Bike / E881: from bank 0071 (6322) the head chase begins
  after about 330 A presses of dialogue. Holding A for 3,300 frames kept the bike alive at
  110/630 HP and entered no frontier function on the port (recipe dropped). A run that
  only taps A lets the head kill the bike and restarts the chase; that path was not measured.
  The destroy and ending transitions need the chase won.
* Game over / FB8C: `GameOver_UpdateExitDelay` follows `GameOver_UpdateOpening`, which only
  the staged testbench `actor/162E` enters; the ordinary game overs (b35-b44, t77) use the
  letter animation path. Not identified.
* Dark loan / E9D3: `DarkLoan_BeginAlternateOpening` runs when proc 983 returns 1, that is
  `r708[0x99] & 0x27 == 0` at scene 2148; `ConfirmPreview` needs `exitScript == 0`, which the
  scene 2148 spawn never has (only `DarkLoan_CreateHiddenDisplay` clears it). Not reached.
* Title menus (bank 0086): a tour of Link (Bike Battle "NOT LINKED", data distribution
  cancel, Crossover Battle 2) and Options (region menu, sensor explanation) entered no frontier
  function, and its projection stays at scene 6595 throughout, so it has no reviewable
  outcome; dropped. The sound test (title result 4) needs a fourth title entry that bank 0086
  does not show.

* Message panel / 287D (6): proc 1451 is the title Link "data distribution" panel. The
  outcome callback `MessagePanel_RunOutcomeScript` and the notice/follow-up chain run only when
  the link layer delivers a transfer result; cancelling with B takes `ShowOutcome` directly.
  Needs a peer.

## Next

1. Frost Armor (kind 8) from bank 0030: find what releases the arrival lock in 4010
   (read `dark_castle_a_4010_on_arrival` and procs 4012-4014), then fight it with the pilot;
   splice the field inputs after the raw smoke prefix so the recipe stays ordinary, and
   confirm the splice in the harness before measuring. Same for Dark Castle 5363 from bank 0055.
2. Vanargand head chase from bank 0071: win the chase (the destroy and ending transitions)
   or let the head finish the bike once and measure the restart path.
3. Continue in frontier order with Vanargand (rank 5), Ratatosk (6) and Hresvelgr (7):
   their missing functions are attack modes the existing pilot fights did not draw.

Tools used (scratch, not committed): a harness `wait`/`hold` script to `keyRuns` converter, a
projection dump at chosen polls (`projection.describeSample` over `portcov-v3.bin`) to write
`expectedOutcome`, and a check of the harness `total.exec` map (index = ROM offset >> 1) against
`frontier.tsv` to see which frontier functions a ROM probe entered before measuring on the port.
