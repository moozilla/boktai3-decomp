# Frontier lane: functions near a save, part 2 (2026-12-06)

Tags: #port #coverage #play #pilot

Continues [part 1](frontier-near-save_2026-12-06.md) against the frontier of `main` at
4c3889f34d. Every recipe below loads a bank battery unchanged (no `solarBaseline`, no
derivation, no commands), so it is ordinary play, and was measured with

```sh
nice -n 15 build/venv/bin/python tools/portcov/rebuild.py -j2 --entry-only --only '^auto/NAME$'
```

"Frontier entered" counts functions with no port entry on `main`; "credited" counts functions
whose ROM agreement column is empty on `main` and is set by the recipe (compared with
`coverage/ledger.tsv` and `coverage/frontier.tsv` of `main`).

## Tooling

* `tools/pilot/pilot.mjs`: `openPilot({ rawBattery })`, set by a segment's `rawBattery: true`.
  The pilot then loads the bank battery as is; the game's own boot screens set the sensor
  baseline, and `tools/pilot/recipe.mjs` writes the plain bank reference, so the ledger
  classifies the recipe as `play` rather than staged. (The pilot's default still copies the
  battery with the 230 baseline, which the ledger counts as staged on both.)
* `tools/pilot/recipe.mjs --unscored`: accepts a take that met its objective but has no
  play score because the scene has no field player (the coffin bike chase). The strict ledger
  replay still decides agreement.
* The pilot lane's tools and Frost Armor recipe were taken file-for-file from
  `claude/wk-pilot-a` (a full merge conflicts with `main` in 28 reviewed recipes).

## Recipes

| Recipe | Bank | Polls | Closing outcome | Frontier entered | Credited |
|---|---|---:|---|---:|---:|
| `pilot-ancient-tree-earth-armor` | 0021 | 3,981 | Earth Armor (`0x80000002`) 836 HP at poll 1533, absent at 3980 | 16 | 16 |
| `pilot-vanargand-head-chase` | 0071 | 11,043 | scene 6322 at poll 1787, scene 6323 (chase won) at 11042 | 2 | 2 |
| `pilot-vanargand-head-chase-retry` | 0071 | 18,146 | as above, after one game over and the dark loan's Yes | 2 | 2 |
| `pilot-vanargand-head-chase-quit` | 0071 | 8,782 | head boss absent at 1787, present (1000 HP) at 8781 after the game over's No | 1 | 4 |
| `pilot-worst-ending-finale` | 0072 | 6,864 | scene 6323 story 189 at 1787, end roll 6595 story 191 at 6863 | 0 | 2 |

All five pass with `ROM match` through the closing poll, credited by `expectedOutcome` (and
`outcome:portcov-v3` where listed). Union of the five (one combined partial run): 1,941
symbol functions entered, 1,935 with ROM agreement; **19 frontier functions entered, 24
functions newly credited** (Armor 9, Actor palette 4, Game over 3, Actor controller 3, Coffin
Bike 1, Registry E7BC 1, Player 1, Vanargand head 1, Sprite particle 1).

### Earth Armor falling parts (bank 0021, scene 3466)

Kind 2 (`Armor_UpdateAxisAttackDecision`). In grid mode (flags `0xB32` bit 0 set) it never
drops its parts. Below about half life (seen at 409 of 836) the bit clears: the Armor comes
apart and the mode-0 branch counts `collisionCooldown` (`+0x1126`) up on each decision tick
spent not lined up next to Django. Past 300 it takes behavior 31, which is
`Armor_UpdateAction10Sequence` (behavior table `gUnk_0824F014` index 31), and
`Armor_QueueFallingParts` drops the parts. The pilot's lookahead stays too close for the count
to reach 300 (it reached 148 in 1,800 frames), so the take walks away from the Armor, bent
toward the room center, whenever it is within about 2.7 cells; the rain came at 300 after
about 800 frames. Then the lookahead finishes it with the sword. Django ends at 176/220
(24 damage). The ledger's boss observer follows the Armor task until it is removed about 70
frames after the pilot's own `enemies` view drops it; the take closes after the removal.

Newly entered and credited: `Armor_UpdateAction10Sequence`, `Armor_QueueFallingParts`,
`Armor_IsSequenceIncomplete`, `Armor_UpdatePart`, `Armor_UpdatePartColliders`,
`Armor_InitPartDescent`, `Armor_UpdatePartDescent`, `Armor_UpdatePartRebound`,
`Armor_UpdateAlternateDeathSequence`, `ActorController_UpdateBreakApartTransition`,
`ActorController_UpdateFadeAnimationTransition`,
`ActorController_UpdatePaletteAnimationTransition`, `ActorPalette_FadeWhiteFast`,
`Armor_StartFastWhiteFade`, `ActorPalette_BlendSavedBanks`, `Armor_StartPaletteTransition`.

### Vanargand head chase (bank 0071, scene 6322)

The chase is won by reaching course x 29440 (`ScriptObjectPool` of proc 6331, procedure 6334,
which saves health and moves on to 6323). The bike scrolls about 3 units a frame on its own;
lane changes (Up/Down) dodge the head's fireballs and the ice blocks; L or R speed it up
slightly. Bike HP is `CoffinBike + 0x74` (630). `tools/pilot/segments/vanargand-head-chase.mjs`
picks each 8-frame input by trial (six lane inputs, each followed by the first steady
continuation that loses no HP over 60 frames) and finishes with 300/630 HP. Holding a single
input loses the bike near x 21,600 (part 1's 3,300-frame hold of A could not have reached
the end either way).

The restart path: with no lane changes the bike is destroyed (HP 0 at frame 8211); the game
over (letter animation) asks to pay the dark loan 100 sol to continue. Yes reloads the chase
(the exchange plays again) and the rerun is won with the same inputs as the first take.
No takes `GameOver_UpdateOpening` -> `GameOver_UpdateExitDelay` and a soft reset.

The head's destroy, ending and final transitions (`VanargandHead_UpdateDestroyTransition`,
`UpdateEndingTransition`, `BeginFinalTransition`, ...: states 6-8 of `gUnk_08613DA8` and the
`gUnk_08613DCC` table) were not entered by the won chase, the retry, or the finale from 0072,
so they are not the chase's ending. Open.

### Worst-ending finale (bank 0072)

From 0072 the 6323 exchange leads to scene 6587 (story 191, the last stand with Sabata). The
messages wait for A: the control (same boot, no input after Continue) stays in 6587 through
frame 13,804. With A taps the countdown runs out into the end roll (6595, story 191) at frame
6,820 with no attack input. Enters no frontier function.

## Differences

* **Soft reset after the game over's No (port).** In `pilot-vanargand-head-chase-quit` both
  engines agree through the closing poll 8781. After it, the ROM runs
  `System_ShutdownAndSoftReset` and is back at the KONAMI logo about 300 frames later and the
  title by 900 (harness screenshots). The port enters `System_ShutdownAndSoftReset`,
  `rfu_REQ_stopMode`, `AgbRFU_SoftReset`, then polls input no more and shows a dark screen
  for at least 1,600 frames; its task list still holds the old `GameOver_OnUpdate`. Suspect:
  `rfu_waitREQComplete` -> `STWI_poll_CommandEnd` spins on `gSTWIStatus->sending` with no
  adapter, which on hardware ends through the STWI timer interrupt, or the SWI 0 resume path
  of `port/web/run-game.mjs`. Not traced further; for the differences lane. The recipe ends
  on the last common poll, so its credit is unaffected.
* **Bank 0053 is unplayable on the ROM too.** Continue loads scene 5082 at story 155 through
  entrance 96 (`entrance_at_door_actor_920`, door actor `0x675a`). On the ROM the screen is
  black with the HUD, START does nothing, and gGameState holds position (0, 0, 0) for 2,000
  frames after the load and through holds of every key: the same as the port. Not a port
  difference; the battery was saved mid-transition. Use 0052 or 0054 for Dark Castle.

## Not done, and why

* White Forest Frost Armor (0030): defeated and recorded by the pilot lane
  (`pilot-white-forest-frost-armor`, staged by its `solarBaseline` 230). With `rawBattery`
  the same segment could be replayed as ordinary play; not redone, per the coordinator.
* Dark Castle Frost Armor (0055): same kind 8 and decision routine as White Forest; not
  played. The Earth Armor shows that the part-rain behaviors need the Armor to come apart
  and the player to stay away, which the lookahead fights avoid; a Frost Armor take that
  kites after the split may add the kind-8 equivalents.
* Ratatosk, Hresvelgr, game over exit beyond the above, the dark loan's alternate opening
  and confirm screen: not reached in this session.

## New Game+ (armor kinds 3, 5, 7, 9, 13; kind 11)

Measured on the ROM harness from bank 0086 (smoke prefix, Continue): the saved scene 6595 is
the end roll. After about 7,200 frames of credits, the epilogue (A to advance) and the result
screen (START, which only takes once its "START" label shows), proc 6627 runs
`proc_543(scene_6551)`: `gs[0x59e]` becomes 1, story 1, scene 6551, and the EEPROM is written
(230 bytes differ from the bank battery). The whole sequence is about 20,100 frames of
ordinary input. `gs[0x59e]` odd with `gs[0x5ac] != 8` makes proc 7699 true, which is what
procs 1630/1632/1634/1636/1638 test for the odd armor kinds. The bank has no New Game+
battery and no later save in `../boktai3trans/saves` (0086 is the last).

The cheapest honest route is therefore one movie: bank 0086 -> credits -> New Game+ (story 1)
-> play the new cycle to the first odd armor. The earliest is the Earth Armor alternate (proc
1630, kind 3) in the Ancient Tree, story about 66, so the movie would contain most of the first
third of the game. A battery saved after the credits would be a named derivation, which the
ledger counts as staged on both. Not built. The harness script is reproducible from the note:
`wait 949, A, wait 144, START, wait 144, A, wait 144, A, wait 7200`, A every 60 frames for
130 taps, `wait 300`, START, `wait 200`, START, A every 60 frames.

## Next

1. Differences lane: the port's soft reset after the game over's No (above).
2. Ratatosk (rank 6) and Hresvelgr (rank 7) attack modes with the pilot on `rawBattery`.
3. Dark Castle Frost Armor (0055) with a kite after the split, if the White Forest take did
   not enter the kind-8 part behaviors.
4. The Vanargand head destroy/ending transitions: find what sets head `statePhase` 6-8
   (`VanargandHead_UpdateMotionPhase` and the `gUnk_08613DCC` users).
