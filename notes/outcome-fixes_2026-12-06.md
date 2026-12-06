# Outcome fixes after the reviewed-outcome audit (2026-12-06)

Tags: #port #coverage #audit

Follow-up to [the outcome audit](outcome-audit_2026-12-06.md): the recipes whose reviewed
outcome did not show what the credited functions did now close on state their play causes,
or are deleted. Only recipes, scene observer layouts and the audit script changed; the ledger,
the comparator and `coverage/*` did not.

## Result

* **132 of the 134** functions whose credit rested only on failing outcomes now rest on
  recipes that pass the audit's mechanical checks ((a) first poll false and close true,
  (b) B0, (b') B1 load only and B2 commands omitted) with a closing state the play causes.
  The other **2** (`StoryCharacter_StartAnimStep`, `MessageActor_WaitForState5D`) lose their
  only witness: `bank0068-continue` is deleted (no input changes that room, see below).
* 21 recipes changed, 50 bank Continue recipes deleted (44 non-moving, 6 one-step movers the
  audit read as failing (c)). `bank0033-continue`, the only moving bank recipe with a function
  nobody else witnesses, now plays on until Sabata's attack lands.
* Every changed recipe: `outcome_audit.py --only` passes (a), (b) and B1 (and B2 where it has
  commands), and `rebuild.py -j2 --entry-only --only` gives port `pass`, ROM `match` and its
  reviewed source satisfied on both engines (`yes:` in the partial SUMMARY). Each recipe's
  audit `regain` set (the functions it newly credited before) is fully credited in that
  partial ledger (counted with the partial `ledger.tsv`, column "Credited").
* Recomputed with the audit's `regain.json`: of the 831 newly credited functions, the only
  ones resting solely on deleted or still-failing recipes are the 2 above.

## Observers added

All in [scene_observers.mjs](../tools/portcov/scene_observers.mjs), read through a base
pointer on both engines by the existing movie-outcome tick dump (no harness change).
Callbacks are original Thumb code words on both engines.

| Observer | Base pointer | Fields |
|---|---|---|
| `vanargand-head-hit-v1` | `0x020000d4` (scene actor slot 7, the Vanargand Head) | `contactActive` +0x18a u8, `contactTimer` +0x1ae u16, `slowdownTimer` +0x5c2 s16 |
| `coffin-bike-shot-v1` | `0x020004c8` (bike B-shot pool) | `slot0Callback` +0x18, `slot1Callback` +0xf0, `slot0Lifetime` +0xe0 u16 |
| `coffin-bike-mine-v1` | `0x020004d0` (Mine pool) | `slot0Callback` +0x18, `slot0Lifetime` +0xe0 u16 |
| `coffin-bike-spread-v1` | `0x020004d4` (Spread pool) | `slot0Callback` +0x18, `slot0Lifetime` +0xe4 u16 |
| `screamer-defeat-v1` | GameState | `counter87C` +0x87c, `counter538` +0x538, `counter56A` +0x56a (u16 each) |
| `pause-sleep-v1` | `0x02000214` (SceneHudState) | `hudPage` +0x1414, `hudPageInput` +0xa54, `sleepDelay` +0xa4e, `pageInputCooldown` +0x48bc |
| `clock-doll-weekday-v1` | Script locals, `0x020000dc` (MessageWindow) | `scriptWeekday` locals+0x28c u16, `messageScript` +0x1a4 u32 |
| `clock-doll-moon-v1` | GameVariables, MessageWindow | `doll` vars+0x171 u8, `messageScript` +0x1a4 u32 |
| `gun-equipment-v1` | GameState | `activeLensSlot` +0x54, frame words +0x4c0, +0x4cc, quick frames +0x78, +0x7c, lens words +0x82c, +0x830 |
| `accessory-slots-v1` | GameState | the 16 accessory slots as 8 words from +0x160 |
| `link-unlock-v1` | `0x030052d8` (task list 11 head, the LINK mode menu) | `history` +0x144, `accepted` +0x20c |

`ramSizes` gained the new bases for the standalone verifier. The offsets come from the
decomp headers (`DepartureActor`, `SceneHudState`, `GameState`) or from the read-only
samples the original recipe notes already compared on both engines.

## Per recipe

(c) is one line of reasoning for "the closing state is an effect of what the credited
functions did". Close is the closing input poll. All rows: (a) pass, (b) B0 pass, B1 pass.

| Recipe | Change | Closes on | B1 at close | (c) | Credited |
|---|---|---|---|---|---|
| `reachability-coffin-bike-fairy-tail` | movie cut at poll 7336 (was 7525) | Vanargand Head `slowdownTimer` 7, `contactTimer` 27, `contactActive` 1 (first hit at 6991: 9, 29, 1) | head not spawned | `ScreenPhase_DampenMotion` (credited) sets these when the Fairy Tail shot's `ProjectileEffect_OnColliderImpact` reaches the head; with the B shots omitted they stay 0 | 27/27 |
| `reachability-coffin-bike-mine` | one more A after the movie, close 5545 | Mine slot 0 in `AbilityScatter_TickActive` (0x08139799) with 259 ticks left; route kept | still on the route (scene 2569) | the mine dropped by the appended A is in its credited active state | 13/13 |
| `reachability-coffin-bike-spread` | one more A, close 5545 | Spread slot 0 in `FollowingSpriteEffect_UpdateFollowing` (0x08139FE1), lifetime 239 | scene 2569 | the spread activation runs its credited follow state | 12/12 |
| `reachability-coffin-bike-sidewinder` | one more B, close 4930 | both shot slots in `ProjectileEffect_UpdateRotatingFlight` (0x08113BBD), lifetime 39 | scene 2569 | the two rotating shots are alive in their credited flight state | 15/15 |
| `link-session-record-menu` | movie and poll schedule cut at 1716 (was 1799) | scene 1447, story 192 | 6595 (B2 without commands: 6595) | 1447 is the exit transition `LinkPanel_Close` / `LinkSession_NotifyMenuClosed` start when B closes the staged record menu; every one of its 29 unique functions is entered by 1715 | 70/70 |
| `lane9-data-cancel` | cut at 2062 (was 2088) | scene 1447, story 192 after scene 1451 | 6595 | B cancels the Data Distribution wait; `MessagePanel_RunExitScript` starts the exit transition at 2060; the last unique function enters at 2061 | 37/37 |
| `reachability-screamer-defeat` | outcome added | kill statistics 0x87c 0→1, 0x538 793→794, 0x56a 28→29 (route kept) | 0 / 793 / 28 | `Screamer_HandleDefeat` (credited) increments exactly these at poll 3188 | 20/20 |
| `lane9-stop-return` | cut at 2130 (was 2157) | Sleep page, `SelectionPanel_WaitThenSleep` callback with delay 119 at 2114, then `PauseMenu_BeginSleepPrompt` with cooldown 15 | page 1 | the 30-poll cooldown is set only by `SelectionPanel_WaitThenSleep` when it calls `Power_EnterSleep` (the No path leaves it 0) | 3/3 |
| `lane9-clock-doll-monday` | outcome added | `scriptWeekday` 1, `messageScript` 0x08E01F15 | 0, 0 | `Clock_GetWeekdayFromScript` writes the weekday that selects the doll's message | 1/1 |
| `lane9-clock-doll-sunday` | outcome added | `scriptWeekday` 0, `messageScript` 0x08E01F02 | 0, 0 (script differs) | as Monday; the Sunday message differs | 1/1 |
| `lane9-clock-doll-full-moon` | outcome added | doll 7 → 2 (Kagenko), `messageScript` 0x08E020A0 | doll 7 | the moon phase (`SunClock_GetMoonPhaseIndex`) selects the message for the chosen doll | 22/22 |
| `lane9-clock-doll-other-moon` | outcome added | doll 2, `messageScript` 0x08E020CE | doll 7 | as above, one day later, another message | 21/21 |
| `lane9-eeprom-save` | named check extended | HUD callback `SceneDialog_FinishSuccessfulResult` (0x08176425) at close, after `SelectionPanel_ProcessSecondChoice` at 2160 | page 1 | the success-result callback is installed only when the save write reports success | 5/5 |
| `lane9-gun-equipment-sort` | named checks replaced by `gun-equipment-v1` | moved frame at 2000, then sorted lenses (2,3),(5,-1) and active lens slot 2 | lenses (2,5),(3,-1), slot 3 | the Sort reorders the lenses and remaps the active slot | 13/13 |
| `reachability-pause-accessory-transactions` | named checks replaced by `accessory-slots-v1` | slots 0/1 exchanged at 2500, then the sorted bag with accessory 1 discarded | original bag | Move, Sort and Discard write these slots | 20/20 |
| `lane9-link-unlock-input` | outcome added | mode menu `history` 9 → 15 → 0, `accepted` 0 → 1 at 1871 | accepted 0 | the sixteenth press completes the sequence and sets the accepted flag | 5/5 |
| `bank0033-continue` | movie extended with the first moves of `reachability-sabata-summon-sequence`, close 1960 (`tickKeyRuns` replaced by `skipPollFrames` from the port's poll frames) | life and player life 280 → 260 at 1956 | 280 | Sabata's attack after `Sabata_UpdateTimedAttackChoice` (credited, entered at 1839) hits the player; idling after the load enters none of these Sabata functions | 14/14 |

The coffin-bike target. The audit asked for the boss HP drop. In the 0071 chase (scene 6322)
the head's HP cannot drop: a bike hit runs `ScreenPhase_DampenMotion`, which zeroes
`pendingDamage`, slows the head (velocity to 3/4) and sets the timers above. 360 more B
presses to poll 13,645 left it at 1,000 HP, through its departure and return. On checkpoint
0072 the head does lose HP (1,000 → 0 by 100s from poll 5879, then a 2,000 HP form), but on
foot in scene 6587, not with the bike weapons. The Pirate Island approach (scene 6288) has no
target in any observer (no room, scene or boss actor in the projection), so those three
recipes close on the projectile's own state.

## Bank Continue recipes

Measured on the port with
scratch probes (see How measured): after Continue, idle, hold each direction for 60 frames, press A;
then a second probe pressing A every 40 frames for 4,000 frames.

| Class | Checkpoints | Why the smoke movie's player does not move |
|---|---|---|
| Moves when a direction is held | 0003 0005 0006 0009 0011 0021 0029 0031 0038 0040 0043 0056 0058 0060 0063 | the 2-frame Right tap is too short or faces a wall; holding moves the player 31–196 distinct positions |
| Entry dialogue | 0004 0013 0014 0026 | the room opens with dialogue; after the A presses the player walks (230–278 positions) |
| Event that A advances | 0001 (story 1 → 2 at poll 4517), 0073 (scene 6612 → 6616, story 192 → 193 at 5487); 0077 and 0085 are the same scene 6612 | a scripted scene, no free movement |
| San Miguel overhead map | 0008 0017 0018 0027 0036 0037 0049 0050 0066 0067 | scene 2553 has no player actor; input leaves for the world map 2569 |
| No player actor | 0052 (5056), 0071 0075 0083 (6322), 0072 0076 0084 (6323) | event or Coffin Bike scenes |
| **Player at (0, 0, 0), nothing responds** | 0041 (4671, story 130), 0053 (5082, 155), 0057 (5498, 162), 0068 (6079, 175) | no change of scene, story, presence or position for any button over 4,000 polls (0068: 12,000 idle polls); the screen fade is at its normal 64 |

The last class is open: the player record is present at the origin and no input reaches it.
The audit's ROM sample showed the same projection through poll 1841 for 0068; whether the
ROM also never leaves that state was not run. It looks like a save taken during an event
whose trigger lives in the previous room, but that is not established.

None of the 44 carries a function nobody else witnesses except 0068 (2), and no input can
make 0068's two functions (entered at the load poll, before any input) cause a state that the
load-only control does not also show. All 44 are deleted, per the audit's recommendation.
The six moving bank recipes the audit read as failing (c) (0010, 0012, 0035, 0061, 0078,
0082) carry no function alone and are deleted too. **Open:** the other 23 moving bank
Continue recipes are the same kind (a one-step outcome) and were not judged; they carry no
function alone (recomputed with `regain.json`).

## Still open

* `lane9-link-unlock-fresh-save`, `lane9-eeprom-reload`, `sound-test-menu`: no strict interval
  on `main` (port regression in the audit note), not touched.
* `pirate-island-octopus-despawn` (fails B1 and B2, 0 functions), `lane9-first-boot-empty-slots`
  (weak, 0 functions), `lane9-link-no-save` (B1 artifact): not touched.
* The four Player-at-origin checkpoints above.
* The audit note's table and totals were not regenerated (`--markdown` needs the full audit
  run); `outcome_audit.py` now skips recipes that no longer exist.

## How measured

```sh
build/venv/bin/python tools/portcov/tests/outcome_audit.py -j2 --only '^(NAMES)$'   # (a), (b), B1, B2
nice -n 15 build/venv/bin/python tools/portcov/rebuild.py -j2 --entry-only --only '^auto/(NAMES)$'
```

Five partial runs (4 + 4 + 4 + 3 + 2 recipes), each `pass`, `match`, `yes:` for every recipe.
The per-poll exploration used a port-only replay of the recipe with altered input that dumps
the projection, chosen memory words and first-entry polls (scratch tooling, not committed).
