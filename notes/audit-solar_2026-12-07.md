# Audit of the solar-schedule work (PR 1155), 2026-12-07

Tags: #port #coverage #audit #tooling

An independent audit of the 2026-12-06/07 solar-schedule work (PR 1155,
notes/port-differences-8_2026-12-07.md) and the ledger built on it. Its findings are first,
as the auditor reported them; then what this lane (wk-judgefix, branch `claude/wk-judgefix`)
verified and changed.

## The auditor's findings

**A. Lapsed reviewed judgments (most urgent, a flattering-number risk).** `reading_failure()`
in tools/portcov/rebuild.py applied a reviewer's `fail` judgment
(tools/portcov/tests/outcome_audit_c.json, `_blobs`) only while `git hash-object` of the
recipe equalled the stored blob. Any re-recording of a recipe silently turned the judgment
off. Of 24 `fail` judgments: 14 are for recipes that no longer exist, 1 still applies
(`lane9-link-unlock-fresh-save`), and 9 have lapsed and are all credited now:
lane9-clock-doll-monday, lane9-clock-doll-sunday, lane9-link-unlock-input, lane9-stop-return,
the four reachability-coffin-bike recipes, reachability-screamer-defeat. Their outcomes were
rewritten minutes after the review (commits a3bbd85570, 3750208479, aa2756a8bf, fc3910bf96)
and never re-read. They witness 276 functions; for 50 no other credited recipe even enters the
function, including `Power_EnterSleep`, `SelectionPanel_WaitThenSleep`,
`SelectionPanel_ProcessChoice`, `Clock_GetWeekdayFromScript`,
`Screamer_HideAndDisableColliders`, `EnemyAttackParticle_DestroyPool` and 44 coffin-bike
projectile, effect-pool and scatter functions. Nothing in the ledger reported a lapsed
judgment.

**B. Schedule holes.**
1. Running short is silent: nothing checks that the port used up the whole schedule. A port
   that makes one solar call fewer than the ROM reads each next sync one early, is never
   "ahead", and the leftover syncs are not counted (one extra call is caught, one fewer is not).
2. The kind of call at each sync is not checked: the harness logs which function each sync
   was; `compareSchedule` ignores it.
3. `compareSchedule` only walks the ROM's lengths, so extra committed syncs, light changes or
   nests are not flagged (the lag-VBlank comparison checks both directions).
4. Sensor-state agreement (GPIO shadow, phase, counter, measuring flag, result) is checked
   only when `record` writes the schedule; the rebuild compares only the portcov-v3
   projection, which holds no solar state.
5. Under a schedule the port's own timer-3 interrupt is suppressed, so a port bug in the
   interrupt or timer setup of `Solar_InitTimer`, `Solar_Enable`, `Solar_Disable` or
   `Solar_ShutdownTimer` is hidden in all scheduled replays.

**C.** No control shows the ledger would catch a solar regression. A cheap one: corrupt one
light-level change or one handler delta in a short recipe's schedule and confirm the ledger
replay is rejected.

**D.** 19 recipes carry no schedule (the 18 in the worker's table plus pilot-continuous); 18
are credited and are the only witness for 238 functions (166 from pilot-continuous),
including `Solar_GetLevelLowerBound` and `Player_ConsumeEnergyWithModifier`; 8 recipes of one
save family differ in sensor state from poll 16302. SUMMARY.md only names them.

**E. Cache key.** tools/testbench/support.mjs reads tools/testbench/catalog.json and
data/items.csv at load; neither is in the replay key. The access-order comparison compares
only the first min(port, ROM) calls, and the regression test does not require equal call
counts.

**What held:** a schedule holds only timing (handler call counts at sync points), the
recipe's own light inputs, and nest points; no computed state is injected; the ROM's schedule
is re-measured on every ROM run and compared with the committed one.

## What this lane verified and changed

### A. Judgments no longer lapse (done)

Verified: of the 24 `fail` judgments with a stored blob, 14 name recipes that no longer exist
(bank0008 ... bank0085-continue), 1 still matches its blob (`lane9-link-unlock-fresh-save`,
after the previous worker updated its blob by hand in 54bc526a71 because only its schedules
changed), and the other 9 recipes changed after the judgment, so `reading_failure()` returned
None and they were credited. The judged blobs are all still in the object store.

Changed (tools/portcov/rebuild.py, `judgment_state`, `judgment`, `orphaned_judgments`,
`review_block`):
* A `fail` judgment applies while the recipe is the judged blob, and also when the recipe
  differs from it **only** in the recorded timing fields `solarIrqs` and `vblanks` (both files
  parsed as JSON, those two top-level keys dropped, the rest compared; `TIMING_FIELDS`). That
  is the previous worker's hand exception made a rule: `lane9-link-unlock-fresh-save` goes back
  to the blob the reviewer read (0be238d8e0), and the tool carries the judgment over.
* Any other change makes the recipe **needs re-review**: it earns no credit (`uncredited()`
  reason "needs re-review") until a reviewer records a judgment for the new blob. An unreadable
  judged blob also counts as needs re-review.
* SUMMARY.md has a "Reviewed judgments" section: the recipes whose `fail` applies, every
  needs-re-review recipe with the functions whose credit it holds back, and the orphaned
  judgments (recipe no longer exists).
* Tests (tools/portcov/test_portcov.py): a changed outcome lapses to needs re-review and earns
  no credit; a timing-only change carries over; timing plus another change does not; orphans.

Numbers (C progress inventory). Committed ledger before this lane: 8,962 agreed (7,837
ordinary, 1,125 staged). The same rule recomputed on this lane's replay set (one rebuild over
main 8ae3802d78, all 1,024 recipes, 1,013 replays from the cache and `auto/pilot-continuous`
replayed): 8,964 (7,839 / 1,125). With the new rule: **8,913 agreed (7,769 ordinary, 1,144
staged)**; 51 functions lose credit (the auditor counted 50), 19 more move from ordinary to
staged witnesses. Held back per recipe: clock-doll-monday 1 (`Clock_GetWeekdayFromScript`);
stop-return 3 (`Power_EnterSleep`, `SelectionPanel_ProcessChoice`,
`SelectionPanel_WaitThenSleep`); coffin-bike-fairy-tail 16, -mine 14, -sidewinder 4, -spread 11
(projectile, effect-pool and scatter functions); screamer-defeat 2
(`EnemyAttackParticle_DestroyPool`, `Screamer_HideAndDisableColliders`); clock-doll-sunday and
link-unlock-input 0 (each function is listed under its shortest would-be witness, so these two
hold back nothing another needs-re-review recipe does not). 14 orphaned judgments, all `fail`,
all bank0008 ... bank0085-continue. These numbers come from that rebuild's per-recipe digest
(the report step stopped on a missing numpy under the system python3, and a venv rebuild
missed the cache), so **coverage/* is not regenerated in this branch**: the next full rebuild
writes them.

I did not re-judge the nine: I am not their reviewer. They stay needs-re-review until one
records a new judgment for the current blobs in outcome_audit_c.json `_blobs`.

### B. Schedule holes

* B1 (running short) and B3 (one direction): fixed. `compareSchedule` (solar_log.mjs) now also
  rejects a committed schedule with fewer syncs than the ROM ran, or with extra sensor changes
  or nested calls before the ROM's end handler count. measure.mjs rejects a port that ends with
  unused syncs or nested calls (`stats.syncs` against the schedule length).
  One subtlety found while testing: the ledger's ROM run stops at the final poll's sync before
  logging it, while the committed schedule (recorded over the port's whole run) holds that
  sync and, for some recipes, syncs past the final poll (sealed-prison-advance-story: 3,246
  committed, 3,244 logged; lane9-rtc-fixed-date: 41 and 40). So the first sync past the ROM's
  log must sit at exactly the ROM's `end` handler count; syncs after the final poll, and
  sensor changes or nests from the end count on, touch no compared call and are allowed. A
  `--through-tick` prefix run (rebuild.py `movie_prefix`, `solarPrefix`) skips the length
  checks, since the ROM stops early there.
* B2 (kind of call per sync): not checked. The committed format (`varint-brotli-2`) carries
  only handler deltas, sensor changes and nests, not the function index the harness logs per
  sync. A format change would mean: a new field (or format 3) in `scheduleFrom` and
  `encodeSolarSchedule`, port/game/game.c checking or logging the index at each
  `solar_enter`, a port rebuild (every replay key changes) and re-recording the 513 scheduled
  recipes (`solar_irqs.mjs record`, one ROM run each, plus a full ledger replay). A cheaper
  alternative without re-recording: the ROM's `s K N F` lines already carry F on every ledger
  ROM run, so the port could hash its own sync-function sequence and measure.mjs compare it
  with the ROM's log; that still needs the port change and a full replay. Not started.
* B4 (sensor state only at record time): stated in SUMMARY.md (below); not changed.
* B5 (timer setup hidden under a schedule): stated in SUMMARY.md with the four functions and
  whether their witness is scheduled; not changed.

### C. Control (done)

tools/portcov/tests/solar_control.py replays a short scheduled recipe
(`auto/lane9-rtc-fixed-date`, 45 frames) through the ledger's own path (rebuild.measure,
run.mjs, measure.mjs) with its committed schedule and four corruptions. Result: committed
schedule `match`; handler delta +1 rejected ("differs at sync 38"); an added sensor change
rejected; one sync too many rejected (the port ends with an unused sync, which the old code
accepted); one sync too few rejected (overrun). `--committed-only` checks a recipe's committed
schedule alone: solar-sensor-midroom, lane9-clock-doll-monday and tutorial-otenko-controller
still match under the new checks, and tools/portcov/replay.test.mjs passes.

### D. Recipes without a schedule

SUMMARY.md now lists the credited movie replays without a schedule and the functions agreed
only through them (computed by dropping those replays and recomputing the witnesses; testbench
scenarios, which cannot carry a schedule, are counted separately). On this lane's replay set:
18 credited movies without a schedule (the auditor's 18, with `auto/pilot-continuous`), 156
credited testbench scenarios, and 87 functions agreed only through those 18 movies. The
auditor's 238 counts the functions those recipes are the recorded witness for; 87 is what
would lose agreement if they were dropped, since scenarios or longer scheduled replays still
witness the rest. The sensor-state split from poll 16302 was not re-checked. The four
timer-setup functions are all witnessed by `auto/pilot-vanargand-first-break`, a scheduled
replay, so none of them has agreement from a run on the port's own timer interrupt.

### E. Cache key (done)

`module_reads()` adds to the replay key every committed file a keyed module names by a
literal `new URL('…', import.meta.url)` or `path.join(root, '…')`: today
tools/testbench/catalog.json, data/items.csv, tests/saves/ShinBok2.sav,
tools/testbench/fixture.py and port/agent/snippet.py. port_differences_8.mjs now requires the
port and ROM to make the same number of handler calls in both access-order checks.

### Open

* Regenerate coverage/* with a full rebuild (`build/venv/bin/python tools/portcov/rebuild.py`):
  the item 2 and 4 changes alter every replay key (measure.mjs, solar_log.mjs, run.mjs and the
  data files now keyed), so this is a full replay, not a cache read.
* A reviewer re-reads the nine needs-re-review recipes and records judgments for their current
  blobs; until then their 51 functions stay uncredited.
* B2 (call kind per sync) and B4/B5 (sensor state and timer setup under a schedule) need a
  port change; see above.

Tests: `build/venv/bin/python -m unittest discover -s tools/portcov -p "test_*.py"`,
`node --test tools/portcov/solar_log.test.mjs tools/portcov/replay.test.mjs`,
`python3 tools/portcov/tests/solar_control.py` (needs the ROM and a prepared port build).
