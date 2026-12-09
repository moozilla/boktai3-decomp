# Audit 7, lane 1: never-judged credited recipes, index 1 mod 3

## Hand-off

* Slice done: all 197 recipes in the slice have a verdict in `notes/audit7/audit7-1.json`
  (the stems of the 590 never-judged credited recipes, sorted, at index 1 mod 3).
* Verdicts: 197 pass, 0 weak, 0 fail. 98 of them carry a `notShown` list, 1,962 functions
  in all. Of the 3,962 functions these recipes witness, 2,000 keep their credit.
* Not done: no replays (none were allowed before 03:00 PST). The register and the audit
  JSON are untouched. Nothing is merged into the ledger.
* Next step: fold `audit7-1.json` into the judgment the rebuild reads, after fixing the
  staged-stem gap below, and decide the boot-infrastructure question (under "Doubtful cases").
* Branch: `claude/wk-audit7-1`.

## Method

* The slice is the credited rows of `coverage/SUMMARY.md` whose stem is in neither
  `outcome_audit_c.json` nor the judged or retired entries of `outcome_judged.json`. It is
  sorted by stem, and I took every third stem starting at index 1.
* A recipe's credited functions are the ledger rows whose `rom_agreement_through_tick`
  witness is that recipe.
* For each recipe I read its outcome (samples, checks, stageWitness or the staged outcome)
  and the C of each credited function.
* A function stays credited only if a stub of it would change a sampled value. Withheld:
  - empty bodies;
  - teardown and destroy callbacks (task existence is the task system's own record, so a
    stub of a destroy callback changes nothing sampled);
  - drawing, palettes, particles, sound and camera;
  - writes that no sample reads.
* "pass" with a `notShown` list is used even when every function is withheld, as long as the
  outcome shows a real change in play. No outcome in the slice failed that test.
* The 76 recipes that witness no function got a light check: is the sampled change real and
  made by game code, not by poking state?
* Large recipes were judged in a mechanical pass, with the pattern rules written in their
  reasons:
  - `pilot-vanargand-first-break` (1,154 functions);
  - `pilot-continuous` (315);
  - `t77` (118, by hand but coarse);
  - `pilot-white-forest-side-door`, `shop-1929-equipment-trade`, `nidhoggr-4915-deep-grid`
    and `reachability-coffin-trap-bounce` (by hand from the full lists).

## Counts

| | recipes |
|---|---|
| pass, every credited function shown | 23 |
| pass, some functions withheld | 79 |
| pass, all credited functions withheld | 19 |
| pass, recipe witnesses no function | 76 |

* Staged recipes (`staged/KEY`, keyed by KEY in the JSON with a `recipe` field): 52.
* Marked doubtful in the reason: 50.

The recipes where every credited function is withheld (the outcome is real, but none of its
credited functions is what changes it):

* 2B8C, 7CA2
* bank0000-continue, bank0016-continue, bank0029-axe-contact, bank0046-continue
* hresvelgr-3588-shot-contact
* lane9-rfu-no-adapter (91)
* link-score-panel
* lost-paradise-outcome
* pilot-dark-castle-dual-armor
* pilot-hresvelgr-first-gust (agrees with re-review 7)
* pilot-pirate-flame-armor
* pirate-island-scene-message
* reachability-monster-book-palette, reachability-pause-status-night,
  reachability-solarsmith-flame-modifier
* staged-menu-destroys
* staged-registry-slimes

## Largest withholdings

| recipe | withheld | why |
|---|---|---|
| pilot-vanargand-first-break | 519 of 1,154 | mechanical: drawing, sound (m4a), menus, effects, teardown, unsampled menus and records |
| pilot-white-forest-side-door | 146 of 187 | the first room's teardown and the second room's untouched contents |
| lane9-rfu-no-adapter | 91 of 91 | the wireless library's paths have no sampled effect |
| nidhoggr-4915-deep-grid | 84 of 136 | display, camera, minions and orbs, the cutscene NPC machinery |
| tether-ring-3107-box-edge | 78 of 91 | everything but the ring's proximity test and the tether's motion |
| staged-revive, pilot-continuous | 73 each | effects and particles; unrelated room setup |
| shop-1929-equipment-trade | 70 of 174 | comparison panels, HUD digits, highlights, prompts |
| pirate-island-guarded-skeleton-outcome | 64 of 78 | crows, crates, indicators, palettes |

## Doubtful cases

* **Boot and save-load infrastructure** (`pilot-vanargand-first-break`): AgbMain, the heap,
  the resource registry, the save load, the real-time clock and the sunrise math are credited
  because the game cannot reach the sampled HP change without them. Whether "a stub stops the
  game" counts as shown is a policy question for the owner. The mechanical pattern list can
  also be wrong in both directions.
* **Long replays** (`t77`, `pilot-continuous`): monster behavior is credited on the ground
  that a stub desyncs the replay and changes a later check. Each function is doubtful on its
  own, since nothing near it is sampled.
* **Placement by arguments**:
  - In `cloud-armor-placement`, `dual-armor-placement` and `iron-armor-placement`, the
    sampled position is the one the recipe passes to the procedure.
  - This is not poking state, but it shows little. None of them carries credit.
* **Result encodings**: in `staged-absent-object-commands-b` and `staged-scene-queries`, the
  recipe does not document the 255 and 256 result values.
* **Outcomes that do not sample what the name promises**:
  - `pilot-pirate-flame-armor` (the counters);
  - `bank0007-weapon-transactions` (no money or equipment sampled);
  - `pilot-vanargand-head-chase-retry` (only two scenes);
  - staged `6913` (the Mummy ends at [17,0,17], which looks like a reset, not a walk).
* **Withheld but arguable**:
  - destroy callbacks in the `*-destroys` recipes;
  - Slime_ResetIdlePlayback (its enrage count);
  - Otenko_ApplyDeceleratingBlink;
  - the player attribute lookups that feed only the shop comparison panel.

## Tooling gaps

* `rebuild.judgment` matches verdicts by `Path(recipe['recipe']).stem`. Staged recipes
  (`staged/KEY`) have no recipe file, so their verdicts here, keyed by KEY, may not be picked
  up. Their blob is the blob of `tools/testbench/staged_outcomes.json`.
* A `weak` verdict keeps credit (known from re-review 7). This lane used none.
* The task-existence observer (staged-task-v1) credits destroy callbacks for a removal that
  the scene change performs; the observer cannot tell the two apart.
