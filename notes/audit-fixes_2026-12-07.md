# Fixes for the 2026-12-07 audit

Worker wk-auditfix, branch `claude/wk-auditfix`. This covers the six items taken from
[the audit](audit_2026-12-07.md). Each item says what changed and what it does to a number.
Where a fix lowers a number, the number is lowered.

## Numbers

| | Before (origin/main at the merge) | After (this branch, merged) |
|---|---|---|
| Strict agreement, all | 8,965 | 8,962 (-3) |
| Ordinary play | 7,841 | 7,837 (-4) |
| Staged on both engines | 1,124 | 1,125 (+1) |

Entered on the port is unchanged (8,977). Port-only without agreement went from 12 to 15, and strict intervals that earn credit went from 646 to 631. Every change comes from item 2: the stricter controls, which now apply to every recipe whose outcome has `checks` or a targeted observer. The full rebuild covered 1,023 recipes in 3,281 s, and the post-merge rebuild covered 1,024 recipes in 471 s. The shared cache gave 28 hits, so nearly everything replayed.

## 1. Healing counter (audit "flatter" 4)

The pilot no longer hooks `HealthBurstEffect_Create`, which is dead code (BUGS D8).
`tools/pilot/standards.mjs` `lifeGainCauses` names every routine that writes Django's
life upward and gives each one a class: item, drain, ability, regeneration, script,
scene, link. The pilot hooks all of them (`tools/pilot/pilot.mjs`). Each frame where
life rose is recorded with the writers that ran on that frame and its class. A frame
where life rose and no known writer ran is recorded as `unknown`. Consecutive frames
with the same class are merged into one gain. Item gains increment `healingItems`. The
story helper's own increment is gone, so a heal is counted exactly once.

`PauseMenu_ApplyItemSlot` uses are also listed (`itemUses`).

`assess` fails a take on any gain from drain, ability, regeneration or unknown unless
its policy allows it (`policy.lifeGains`). `summarize` returns `lifeGains`,
`lifeGainsByClass` and `itemUses`.

Tests: `node tools/pilot/test.mjs` (a new test covers the cause accounting and the
policy).

### Re-check of the kept continuous segments

I replayed the continuous head movie on the port with the new accounting
(`build/auditfix/chain_gains.mjs`, which is not committed). Every rise in life was
explained by a known writer, so there were no `unknown` gains.

* `dream-vanargand`: one scene gain, 170 to 990 (`Player_InitializeStatsFromScript`,
  the dream sets the stats). This is not limited.
* `story-32`: three item gains, +156. This matches the recorded `healingItems` 3.
* `iron-armor`: one **drain** gain, 87 to 130 (+43). `Player_UpdateGrabMotion` ran, so
  this is a Dark Fang bite. The recorded score has `healingItems` 0.
* `count`: one **drain** gain, 130 to 150 (+20), from a Dark Trance bite. The recorded
  score has `healingItems` 0.

No item use went uncounted. Under the new default policy (drain 0), `iron-armor` and
`count` would fail as they stand.

### Hand-off to wk-pilot-h (owner of `tools/pilot/continuous*`)

* `continuous.mjs` already calls `assess(run.metrics, {...limits, ...segment.policy})`,
  so life gains are gated with no change on your side.
* Record `run.metrics.lifeGains`, `lifeGainsByClass` and `itemUses` in each segment's
  score in `chain.json` (use `summarize(run.metrics)`).
* Give the Dark Trance segments that bite (`iron-armor`, `count`) an explicit
  `policy: { lifeGains: { drain: N } }`. `healingItems` still bounds item heals.
* `story.mjs`'s heal helper no longer increments `healingItems` itself; the item hook
  does it.

## 2. Observer outcomes get a control that can fail (audit "flatter" 5)

`tools/portcov/rebuild.py` (rule `observer-load-v1`, in the controls key) now treats a
recipe as an observer outcome if it has `outcome.checks` or an observer other than
`portcov-v3`. Such a recipe gets two controls:

* B0, no input. It decides only when there is no load poll.
* B1, input up to the load poll and none after.

Its outcome must also be false at the load poll. Previously it only had to be false at
poll 0, which is the title screen.

`tools/portcov/tests/outcome_audit.mjs` evaluates the outcome at the load poll. It used
to keep memory values only at poll 0 and at the close, so the load poll read null and
the check could not fail. It now keeps every poll at which a value changes.

All 18 pilot observer recipes pass: the outcome is false at the load poll with real
values, and B1 is false. Ledger-wide failures: the full ledger lists 15 recipes that now fail, all outside the pilot set:

* The outcome already holds at the load poll: `coffin-bike-coach-custom`, `credits-outcome`, `lifeless-town-after-armor-outcome`, `lifeless-town-swords-outcome`, `lifeless-town-trinity-after-count`, `san-miguel-outcome`, `sealed-prison-outcome`, `title-otenko-tutorial-outcome` and `world-map-outcome`. In each, the closing observation is the loaded state, and only the intermediate checks show the play in between.
* The outcome also holds in the load-only control (B1), which now applies to named outcomes too: `ancient-tree-outcome`, `dark-castle-outcome`, `lifeless-town-reset-outcome` and `solar-sensor-midroom` (staged).
* The outcome also holds with no input at all (B0): `lane9-rtc-fault-power-fail` and `lane9-rtc-fault-twelve-hour`. The game handles the RTC fault at boot whatever the input.

Four functions lose ordinary credit:
* `ModifierMenu_DrawUnavailableStat` loses agreement entirely (it came through the coffin-bike coach recipe);
* `Rtc_Reset` and `Rtc_WriteStatus` lose agreement entirely (they came through the RTC-fault recipes);
* `Player_ModifyValueByMissingLife` falls to staged.

None of these is a cheap fix. Each needs a closing observation that the play changes, for example the equipment the menu recipes select or the coach choice once it is kept. I fixed none of them and leave them to whoever owns those recipes. The RTC-fault pair is boot-time code. A fair witness for it would be a recipe whose outcome after the fault screen depends on input.

## 3. Solar Station and bike exchange (audit "flatter" 2 and 7)

**Solar Station, cut down.** At story 23 energy cannot be spent, so it stays 150 of 150.
I tested sword strikes, held B, and L with every Select ability. Django has no gun.
Because energy is full, the station moves nothing.

The recipe now says so:
* it has a `note`;
* its outcome is "Wall look-out with R (camera offset); the Solar Station hold at full
  energy moves nothing";
* the segment title and comment match.

A real station recipe needs a bank with energy already spent. Bank 0003 (energy 40/150,
scene 2744) is the nearest candidate. Whether a station is reachable there is not
checked.

**Bike exchange, shows the effect.** The new observer layout `weather-items-v1` reads the
carried slot and the GameState forecasts at +0x610 (sun) and +0x612 (rain). The segment
requires:
* no forecast before the Clog is used;
* a forecast after it, with a review right after the use;
* a close with rain 1 and sun 0.

The Clog lands on rain whether the take waits 0 or 40 frames, so a later Tonniar write
of the same value would not be visible. The re-take was kept and matches the ROM.

## 4. BUGS D8 (audit "D8")

`docs/BUGS.md` D8 now lists every source the first proof left out, each with its bound,
checked from code and scripts:
* aging (`Inventory_AgeItems` constants 7, 8 and 21; `Inventory_GetAgedItemReplacement`
  2, 5, 14, 30/31 or -1);
* drop tables 5455 and 5456 (at most 25, through procs 1139 and 1143);
* proc 2535 (two 14-entry lists, at most 42);
* proc 6384 with 6382 and 6383 (four 5-entry lists, at most 45);
* the password proc 546 (constants, at most 37);
* the script VM's GameState access (constant offsets only; proc 907 only reads the bag).

`python3 tools/buglist.py` passes.

## 5. Bank batteries (audit "flatter" 1)

A bank battery is not a save the game wrote. `saves.py write_sav` builds it:
* it copies the vars, game and game2 regions of a mid-room emulator savestate into a
  template battery, keeping the template's header;
* it stamps the script timestamp;
* it sets the "has saved" bit;
* it writes both copies with their footers.

This is now stated in `tools/portcov/README.md` ("What a bank battery is") and in the
generated `coverage/SUMMARY.md`. The summary also has a new table that splits ordinary
credit by where play starts. Nothing is reclassified. `docs/DONE.md` decision 4 has a
line with the counts.

| Functions with ordinary-play evidence | Count |
|---|---|
| Only from bank batteries (built saves) | 2,633 |
| From an erased battery (power-on) | 5,204 |
| From the power-on continuous playthrough | 4,257 |

## 6. The frozen clock (audit "flatter" 3)

**What reads the clock.** The cartridge RTC is read by:
* `Clock_ReadValidatedRtcDateTime` and `Clock_CheckRtcDate`, through `Rtc_ReadDateTime`
  and `Rtc_ReadTime`;
* `Clock_SyncFromRtc`.

The game keeps its own sun clock. `SunClock_TickFrame` advances it every frame, and
`Clock_SyncFromRtc` resyncs it from the RTC once per in-game minute, so with a frozen
RTC the sun clock is pulled back each minute. Clock values then reach play through:
* `SunClock_GetPhase`, `SunClock_GetWeekday` and `SunClock_GetMoonPhase*`;
* the script getters (`SunClock_GetDateTimeFromScript` and the light-phase and
  sunrise/sunset spans);
* the HUD time (`Hud_DrawSunClockTime*`, `FieldHud_UpdateTimeDigits`);
* `Solar_ResetDailyExposureIfNewDay`, which resets the daily exposure and the
  +0x610/+0x612 forecasts when the day changes;
* scripts that read it: proc 2535 (Doronbo, date), the braided girl proc 3065 (seconds
  parity), the clock doll (weekday and moon), and the day/night traveling merchant.

**Credited outcomes that depend on it.** Eight recipes depend on the clock's *value*.
The pilot's `time` option sets that value, and it stays fixed:
* the lane9 clock-doll recipes (weekday, moon phase);
* the RTC-fault recipes.

None depends on the clock *moving*. One recipe runs the clock:
`staged-npc-story-route-clock`.

No credited outcome crosses midnight or relies on minutes passing. At a frozen 12:00:00
the sun phase, weekday and moon phase never change within a recipe.

**Can the pilot default to running?** On the port, every recorded pilot recipe plays the
same with a running clock. I replayed all 78 `pilot-*` recipes, the 254,353-frame
continuous run included, with the RTC frozen and with it running
(`build/auditfix/clock_ab.mjs`). Scene, Django's position, life and energy were
identical on every frame of every recipe.

I did not change the default:
* agreement with the ROM under a running clock was not measured;
* the brief's condition is that every recorded recipe still *agrees*.

Switching means making three changes in one go, then a full ledger pass on the pilot
recipes:
* `openPilot` passes `runClock`;
* `recipe.mjs` writes `"clock": "running"`;
* `record.mjs` replays with `rtcrun` instead of `rtc`.

**The cost of staying frozen.** In-game time never passes, so these are not exercised by
ordinary play:
* day changes (`Solar_ResetDailyExposureIfNewDay`'s reset branch);
* sunrise and sunset transitions;
* any minute-by-minute script logic.

The minute resync also keeps snapping the sun clock back. The port-side evidence
suggests the switch is cheap, and a later worker should make it with the ledger pass.

## Not checked

* Ledger agreement under a running clock (item 6), as above.
* A real Solar Station recipe from bank 0003.
* The cache-key gaps (wk-diff8's). The claude-run cache gave no port hits in this
  worktree, so every replay ran.
