# Audit of the reviewed outcomes added on 2026-12-06

Tags: #port #coverage #audit

An independent audit of the 205 recipes that gained a reviewed closing outcome right after
the ledger started to require one ([ledger integrity](ledger-integrity_2026-12-06.md)):
74 `auto/bankNNNN-continue` ([bank note](reviewed-outcomes-bank_2026-12-06.md)) and 131
`auto/` recipes ([auto note](reviewed-outcomes-auto_2026-12-06.md)). The recipes were not
changed during the audit.

## Criteria (written before any result was looked at)

The **closing predicate** of a recipe is the conjunction of the closing observations of its
reviewed sources: the last entry of `expectedOutcome`, the last sample of a `portcov-v3`
actor outcome, the last check of a named-check `outcome`, the last sample of a scene-observer
`outcome`, and `stageWitness.after`. It is evaluated with the ledger's own field definitions
(projection fields from `describeSample`, named and scene-observer fields read from the same
addresses the ledger's tick dump reads, fade levels and the Result Menu as the witness
monitor records them).

* **(a) Transition.** The closing predicate is false at the first input poll (poll 0) and
  true at the closing poll, on both engines.
* **(b) Caused by the recipe.** Control B0: the same battery, clock and solar log, every
  controller input replaced by no input, and all stage commands omitted. The closing
  predicate must be false at the closing poll number of the recipe (a control that never
  reaches that poll counts as false, and is reported).
* **(b') Caused by what the credited functions did** (stricter; mechanical aid for (c)).
  Control B1 ("load only"): the recipe's own controller input is kept up to the load poll,
  then no input; all stage commands omitted. The load poll is the first poll at which the
  variable bank holds a story value other than the title screen's, i.e. the battery's state
  (or a new game) has been loaded; when the player record then appears in the same scene,
  the load poll is the poll where it appears. Recipes that never change the story value have
  no B1. Two corrections to this definition were made during the audit, both disclosed here:
  (1) after a six-recipe pilot, a first draft based on a list of front-end scene IDs was
  replaced, because it misclassified the world map 2537 and the late-save room 6595; (2) after
  the first full run, the "player appears" extension was added, because the Continue sequence
  of the smoke movie ends with a fourth A press (video frame 1399) that comes after the story
  change (poll 1309) and places the player; cutting before it left the player absent and made
  B1 fail for a reason unrelated to the recipe's own play. The B1 results below are from the
  corrected definition (rerun of B1 only, `--rerun B1`). Control B2 (recipes with stage commands only):
  the input is kept, the commands are omitted. The closing predicate must be false at the
  closing poll in B1 and in B2. A recipe that passes (b) but fails (b') reaches its
  reviewed outcome by loading the battery alone (B1) or without its stage (B2).
* **(c) Says something about the credited functions.** Judged by reading the recipe, its
  input and its outcome, for a random sample and for every recipe the auto note lists as
  weak. Pass when the closing predicate names state that the credited play changes (a boss
  or actor HP, a shop or forge count, a menu page reached by the input, a room reached by
  walking, a story step). Fail when it states only that a room or save stayed loaded, or
  that time passed.

**Mechanical scope.** (a), (b) and (b') are measured on the port for all 205 recipes. On the
ROM they are measured for a random sample of 40 recipes (`random.Random(20261206)`), with the
harness comparing the full `portcov-v3` projection to the port's at every poll of the
recipe and of each control, and dumping the non-projection fields at poll 0 and at the
closing poll.

**Credit.** A recipe's credit is the set of functions in its strict ROM interval
(`rom.entries` from a partial ledger run on this branch). A function's credit "rests only
on failing outcomes" when the committed `coverage/ledger.tsv` (built before the 205 outcomes
were added) gives it no ROM agreement and every audited recipe that enters it fails a
criterion.

In (c) the whole reviewed list was read, not only its closing entry, because the ledger checks
every entry; the judgment asks whether any checked state is the effect of the functions the
recipe newly credits.

## How it was measured

* Tree: `origin/main` at `4c3889f34d` (the batch that merged both outcome lanes), port built
  here with `rebuild.ensure_build` (entry-only). Recipes unchanged.
* Credit: `rebuild.py -j3 --entry-only --only '^auto/(…205 names…)$'` on this branch (205
  replays, 897 s). Per-recipe `rom.entries` are read back from the ledger's cache records by
  `outcome_audit.py --entries`, which recomputes the cache key.
* Audit: [outcome_audit.py](../tools/portcov/tests/outcome_audit.py) drives
  [outcome_audit.mjs](../tools/portcov/tests/outcome_audit.mjs) for one recipe at a time:
  the recipe and its controls on the port (`monitor` and `describeSample` from the ledger,
  imported, not changed), and with `--rom` the same runs on mGBA in `portcov-v3 … check` mode
  against the port's stream, plus a tick dump of the non-projection fields at poll 0 and at
  the close. Controls run 10% + 600 frames longer than the recipe, so every one of them
  reached the closing poll.
  (c) judgments are in [outcome_audit_c.json](../tools/portcov/tests/outcome_audit_c.json).

```sh
build/venv/bin/python tools/portcov/rebuild.py -j3 --entry-only --only '^auto/(NAMES)$'
nice -n 10 build/venv/bin/python tools/portcov/tests/outcome_audit.py -j4 --rom-sample 40
build/venv/bin/python tools/portcov/tests/outcome_audit.py --entries
build/venv/bin/python tools/portcov/tests/outcome_audit.py --markdown   # table and totals below
```

Results are kept under `build/portcov/audit/NAME/` (`audit-port.json`, `audit-rom.json`,
`audit-B1.json`). Full run here: about 45 minutes for the 205 recipes at `-j4`, plus 20 for the
B1 rerun.

## Totals

| Measure | Count |
|---|---:|
| Audited recipes | 205 (74 bank, 131 auto) |
| Credited by the ledger on `origin/main` (strict interval + reviewed outcome) | 202 |
| Fail (a) | 3 (all three do not reach a strict interval on `main`, see below) |
| Fail (b), control B0 | **0** |
| Fail (b'), B1 load only | 49 of 202 with a load poll (43 bank, 6 auto) |
| Fail (b'), B2 commands omitted | 2 of 27 with commands |
| (c) read | 56 (40 sampled + 18 weak-listed, 2 overlap): pass 26, weak 6, fail 24 |
| ROM sample, 40 recipes, 124 runs (recipe, B0, B1, B2) | 124 byte-equal to the port projection at every poll; verdicts identical to the port's in all 40 |
| Recipes failing the stated criteria (not credited on main, (a), (b) or (c)) | 26 |
| Recipes failing the stated criteria or (b') | 66 |
| C-progress functions newly credited by the 202 (against the committed ledger, 6,855) | **831** |
| Of those, credit resting only on recipes failing the stated criteria | **81** |
| Of those, credit resting only on recipes failing the stated criteria or (b') | **134** |

The notes claimed about 860 (843 auto + 17 bank). The measured 831 is lower because three
recipes do not earn credit on `main` at all.

The 134 by category: Menus, HUD and dialogue 29, Field objects and hazards 27, Link and
wireless 25, Effects and presentation 21, Monsters 20, Scene actors and NPCs 8, Hardware, time
and save 2, Bosses 1, Engine core 1.

Where the 134 come from (functions only that recipe and other failing recipes credit):

| Recipe | Fails | Functions |
|---|---|---:|
| `link-session-record-menu` | B1, B2: closes on scene 6595, story 192 (the loaded state), which holds with load only and without its commands | 29 |
| `lane9-data-cancel` | B1: closes on 6595/192, the state at the load poll | 28 |
| `reachability-coffin-bike-fairy-tail` | (c): boss present at HP 1000 throughout; the projectiles leave no checked effect | 27 |
| `reachability-screamer-defeat` | (c): no Screamer HP or removal in the outcome | 20 |
| `reachability-coffin-bike-sidewinder` | (c): route only | 15 |
| `reachability-coffin-bike-mine` | (c): route only | 13 |
| `reachability-coffin-bike-spread` | (c): route only | 12 |
| `lane9-stop-return` | (c): Sleep page open, not Sleep accepted | 3 |
| `bank0068-continue` | (c), B1: load only | 2 |
| `lane9-clock-doll-monday`, `-sunday` | (c): a walk; the weekday message is not checked | 1 (shared) |

The first two account for all 53 functions that (b') adds over the stated criteria (29 and 28,
4 shared). The auto note says `link-session-record-menu` was verified as "scene 1447, against 6595 in the
control", but its committed `expectedOutcome` closes on 6595, the control's own value.

### Three recipes earn no credit on `main`

Measured with the ledger's own runner on this branch:

| Recipe | Port | Reason |
|---|---|---|
| `auto/lane9-link-unlock-fresh-save` | pass | 32,123 polls observed, 35,691 recorded: no strict interval |
| `auto/lane9-eeprom-reload` | pass | 2,268 polls observed, 3,673 recorded |
| `auto/sound-test-menu` | fault | `memory access out of bounds` in `sub_08000430` from `InterruptsAndVideo_OnGraphicsUpdateTask`, poll 1,447 |

The outcome lanes measured on their own branch heads. `main` has since gained the port's
BIOS open-bus window (`411be4074b`, `dc5910ec9e`, `port/game/game.c`), the only port-side
difference to `claude/wk-pilot-a` checked here; whether it causes these three was not
traced. This is a port regression to hand to the port lane, independent of the outcomes.

## Mechanical results

* **(a)** holds for all 202 credited recipes on the port, and for all 40 sampled on the ROM.
  It is a weak test: every audited recipe starts at the title screen, where no recipe's
  closing state holds.
* **(b)** holds for all 205: with no input the game never leaves the title and attract
  loop, so no closing predicate can hold. As written, (b) cannot fail for a recipe that has
  to press Continue. It measures nothing here; this is a finding about the criterion.
* **(b')** is where the outcomes separate. B1 fails for 49 recipes: their closing predicate
  holds at the closing poll after loading the battery and pressing nothing more.
  * 43 bank recipes (below).
  * `lane9-data-cancel`, `link-session-record-menu` (above), `pirate-island-octopus-despawn`
    (closes on scene 4359, story 118, presence 3, the loaded state; also fails B2; 0 new
    functions), `lane9-link-unlock-input` (closes on the loaded state; its 5 functions are
    credited by other recipes).
  * `lane9-link-no-save` and `lane9-first-boot-empty-slots` start from an erased EEPROM: their
    "load poll" is the poll at which the input creates a file (story -1), so B1 keeps the
    input that causes the outcome. These two B1 failures are an artifact of the control; no
    function depends only on them.
  * B2 fails for `link-session-record-menu` and `pirate-island-octopus-despawn`.
* **ROM.** In all 124 ROM runs the projection matched the port's at every poll, including
  the B0, B1 and B2 controls, and every verdict was the same on both engines.

## (c) by reading

| Verdict | Recipes |
|---|---|
| fail (24) | the 14 sampled bank recipes; `reachability-coffin-bike-fairy-tail`, `-mine`, `-sidewinder`, `-spread`; `reachability-screamer-defeat`; `lane9-stop-return`; `lane9-clock-doll-monday`, `-sunday`; `lane9-link-unlock-input`; `lane9-link-unlock-fresh-save` |
| weak (6) | `lane9-clock-doll-full-moon`, `-other-moon`; `lane9-eeprom-save`; `lane9-gun-equipment-sort`; `reachability-pause-accessory-transactions`; `lane9-first-boot-empty-slots` |
| pass (26) | boss and actor HP outcomes (11 of the 12 `portcov-v3` outcomes in the read set, e.g. `pilot-sabata-return-to-sun`, `reachability-vorn-hidden-recovery`), the three shop balance outcomes, story steps by long play (`b35`, `lane9-flame-shutter`, `t77-erased-opening`, `reachability-dark-castle-purification-orb`, `reachability-trinity-piledriver`), menus reached by input (`lane9-link-local`, `lane9-bike-local`) and staged menus whose control differs (`monster-book-bestiary`, `encoded-record-message-menu`, `result-minigame-opening`, `axe-room-intro-transition`) |

Of the 18 recipes the auto note lists as weak, 10 fail (c), 5 are weak and 3 pass (the three
shop recipes, whose balance field does change through the transactions). The note describes
each weakness accurately; it does not say that for 10 of them the checked state is not an
effect of the functions the recipe newly credits. The `portcov-v3` actor outcomes are the strongest kind read:
each names a boss or room actor whose HP the play changes. The coffin-bike fairy-tail actor
outcome is the exception: its HP never changes.

In the random sample, none of the 26 auto recipes fails (c) and 1 is weak; all 14 bank
recipes fail it. The (c) failures among auto recipes are concentrated in the weak-listed set.
The 89 auto recipes neither sampled nor weak-listed were checked mechanically only.

## The bank question: is "Continue loads the saved room" an outcome?

Measured: B1 (Continue, then no input) reproduces the closing predicate in **43 of the 74**
bank recipes: the 18 map or event scenes without a player, the 23 rooms where the player did
not move, and the 2 where the player appears late (0009, 0038). The 44th non-moving recipe,
`bank0001-continue`, has the title's story value (1), so it has no B1. In the other 30 the
player moves after the load and B1 differs (on position in 26, on saved life in 4); the move is
the 16-unit step of the 2-frame Right press in all but `bank0012` (300 units).

Reasons it is not a meaningful outcome for the functions these recipes credit:

1. What a bank recipe newly credits is not the load path. The boot, title, file select,
   EEPROM read and room setup are entered by every `Continue` recipe and were already
   credited (the 74 recipes enter 703 to 1,275 functions each, 2,662 together, and only 17 are new). The 17 new ones
   are room actors that run while the game idles after the load (Sabata AI in 0033, a
   Hresvelgr projectile pool in 0023, story-character and message-actor states in 0068).
2. The load outcome is the same with or without those actors doing anything. It is a fact
   about the save file and the loader, so it cannot distinguish a port whose Sabata AI is
   wrong in a way the projection misses from one where it is right. That is exactly the
   "equality alone" credit the reviewed-outcome rule was introduced to stop.
3. For the 30 that move, the extra fact is a step, which the player movement code
   produces; that code is credited by hundreds of other recipes.

Count: of the 831 new functions, **3** are witnessed only by bank recipes
(`Sabata_UpdateTimedAttackChoice` by `bank0033-continue`, which moves one step;
`StoryCharacter_StartAnimStep` and `MessageActor_WaitForState5D` by `bank0068-continue`,
which does not move), and **2** only by bank recipes whose outcome holds with load alone.
The other 14 bank-credited functions are also credited by passing auto recipes (the
`pilot-sabata-*` fights). So the bank recipes are almost harmless to the totals, and almost
worthless as evidence: 74 replays (about 2 minutes) for 3 functions.

## Recommendation

1. **Withdraw credit** from the 11 auto recipes that fail (c) or (b') and carry functions
   nobody else credits: `link-session-record-menu`, `lane9-data-cancel`, the four
   `reachability-coffin-bike-*`, `reachability-screamer-defeat`, `lane9-stop-return`,
   `lane9-clock-doll-monday`, `-sunday`, `lane9-link-unlock-input` (134 functions with the
   bank ones below). Each can be strengthened rather than dropped: the coffin-bike recipes
   need an observer on the projectile or the target's HP (the fairy-tail boss never loses HP,
   so the input may need extending until a hit lands); the Screamer needs its room actor in
   the closing `actors` (absent at close); `lane9-stop-return` needs a field set only by
   accepting Sleep; the clock-doll recipes need the message ID; the two front-end menu
   recipes need a closing state the input changes (the panel or the menu scene, not 6595).
2. **Bank recipes.** Drop the credit of the 44 that do not move (43 fail B1, plus 0001), and
   do not count a one-step move as an outcome for room-actor functions: the bank smoke
   movies are a loader and continuity check, not evidence for what runs in the room. Cost of
   dropping all 74: 3 functions (2 for the 44).
3. **Strengthen the weak 6** (`lane9-eeprom-save`, `lane9-gun-equipment-sort`,
   `reachability-pause-accessory-transactions`, the two moon clock-doll recipes,
   `lane9-first-boot-empty-slots`) with the exact field the note names as missing.
4. **Port lane:** the three recipes that do not reach a strict interval on `main`
   (`sound-test-menu` faults) are a regression to trace.
5. **Ledger enforcement.** Enforce (a) in the ledger: it is free (both projection streams
   are already in hand) and catches an outcome that restates the start. Do **not** enforce
   (b) as written: B0 passed all 205 and cannot fail for a Continue recipe. Enforce instead
   the load-only control B1 (closing predicate must be false after load and idle) for every
   recipe with an `expectedOutcome` or actor outcome, and the commands-omitted control B2 for
   every recipe with commands, whatever its outcome kind (today only `stageWitness` gets
   one). Both are one extra replay per recipe on each engine; on this machine the B1 rerun of
   all 205 took about 20 minutes at `-j4`, ROM half included for 40. B1 alone would have
   withdrawn the credit of 49 recipes (55 functions resting only on them). (c) still needs review: the
   coffin-bike and Screamer outcomes pass (a), (b) and (b') and still say nothing about the
   functions they credit.

## Per recipe

Columns: ledger status on `main`; (a); (b) with B0; (b') with B1 and B2 (`-` where the
control does not apply); ROM (sampled recipes only); (c) where read; functions newly credited
by the recipe (its own set, recipes overlap).

| Recipe | Group | Source | Polls | Ledger on main | (a) | (b) B0 | (b') B1 | (b') B2 | ROM | (c) | New functions |
|---|---|---|---:|---|---|---|---|---|---|---|---:|
| `axe-room-intro-transition` (sample) | auto | expectedOutcome | 1648 | credited | pass | pass | pass | pass | equal, same verdicts | pass | 3 |
| `axe-room-white-forest` | auto | expectedOutcome | 1837 | credited | pass | pass | pass | pass | - | - | 0 |
| `b26` | auto | expectedOutcome | 38407 | credited | pass | pass | pass | - | - | - | 15 |
| `b29` | auto | expectedOutcome | 95705 | credited | pass | pass | pass | - | - | - | 4 |
| `b29s` | auto | expectedOutcome | 132487 | credited | pass | pass | pass | - | - | - | 4 |
| `b35` (sample) | auto | expectedOutcome | 136674 | credited | pass | pass | pass | - | equal, same verdicts | pass | 7 |
| `b36` | auto | expectedOutcome | 136674 | credited | pass | pass | pass | - | - | - | 7 |
| `b37` | auto | expectedOutcome | 135900 | credited | pass | pass | pass | - | - | - | 6 |
| `b38` | auto | expectedOutcome | 138933 | credited | pass | pass | pass | - | - | - | 6 |
| `bank0000-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0001-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | - | - | - | - | 0 |
| `bank0003-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0004-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0005-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0006-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0008-continue` (sample) | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | equal, same verdicts | fail | 0 |
| `bank0009-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0010-continue` (sample) | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | equal, same verdicts | fail | 0 |
| `bank0011-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0012-continue` (sample) | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | equal, same verdicts | fail | 0 |
| `bank0013-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0014-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0015-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0016-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0017-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0018-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0021-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0022-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0023-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 1 |
| `bank0024-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0025-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0026-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0027-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0029-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0031-continue` (sample) | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | equal, same verdicts | fail | 0 |
| `bank0032-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0033-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 14 |
| `bank0034-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0035-continue` (sample) | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | equal, same verdicts | fail | 0 |
| `bank0036-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0037-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0038-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0040-continue` (sample) | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | equal, same verdicts | fail | 0 |
| `bank0041-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0042-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0043-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0044-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0045-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0046-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0047-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0048-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0049-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0050-continue` (sample) | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | equal, same verdicts | fail | 0 |
| `bank0051-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0052-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0053-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0055-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0056-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0057-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0058-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0059-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0060-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0061-continue` (sample) | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | equal, same verdicts | fail | 0 |
| `bank0062-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0063-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0064-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0065-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0066-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0067-continue` (sample) | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | equal, same verdicts | fail | 0 |
| `bank0068-continue` (sample) | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | equal, same verdicts | fail | 2 |
| `bank0070-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0071-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0072-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0073-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0074-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | - | - | 0 |
| `bank0075-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0076-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0077-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0078-continue` (sample) | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | equal, same verdicts | fail | 0 |
| `bank0082-continue` (sample) | bank | expectedOutcome | 1842 | credited | pass | pass | pass | - | equal, same verdicts | fail | 0 |
| `bank0083-continue` | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | - | - | 0 |
| `bank0084-continue` (sample) | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | equal, same verdicts | fail | 0 |
| `bank0085-continue` (sample) | bank | expectedOutcome | 1842 | credited | pass | pass | FAIL | - | equal, same verdicts | fail | 0 |
| `cannon-battery-configuration` | auto | stageWitness | 1732 | credited | pass | pass | pass | pass | - | - | 15 |
| `catalog-collection-menu` | auto | stageWitness | 1730 | credited | pass | pass | pass | pass | - | - | 18 |
| `collection-book-navigation` | auto | stageWitness | 1459 | credited | pass | pass | pass | pass | - | - | 20 |
| `course-selection-panel` | auto | stageWitness | 1747 | credited | pass | pass | pass | pass | - | - | 32 |
| `dark-castle-armor-combat-palette` | auto | stageWitness | 1677 | credited | pass | pass | pass | pass | - | - | 8 |
| `dark-generator-control-panel` | auto | stageWitness | 1839 | credited | pass | pass | pass | pass | - | - | 0 |
| `encoded-record-message-menu` (sample) | auto | stageWitness | 1740 | credited | pass | pass | pass | pass | equal, same verdicts | pass | 0 |
| `lane9-bike-local` (sample) | auto | expectedOutcome | 1736 | credited | pass | pass | pass | - | equal, same verdicts | pass | 38 |
| `lane9-clock-doll-full-moon` (weak-listed) | auto | expectedOutcome | 2781 | credited | pass | pass | pass | - | - | weak | 22 |
| `lane9-clock-doll-monday` (weak-listed) | auto | expectedOutcome | 2215 | credited | pass | pass | pass | - | - | fail | 1 |
| `lane9-clock-doll-other-moon` (weak-listed) | auto | expectedOutcome | 2781 | credited | pass | pass | pass | - | - | weak | 21 |
| `lane9-clock-doll-sunday` (weak-listed) | auto | expectedOutcome | 2215 | credited | pass | pass | pass | - | - | fail | 1 |
| `lane9-data-cancel` | auto | expectedOutcome | 2089 | credited | pass | pass | FAIL | - | - | - | 37 |
| `lane9-eeprom-game-clear` | auto | expectedOutcome | 8769 | credited | pass | pass | pass | - | - | - | 1 |
| `lane9-eeprom-reload` | auto | expectedOutcome | 2268 | not credited: pass/incomplete | FAIL | pass | pass | - | - | - | 0 |
| `lane9-eeprom-save` (weak-listed) | auto | outcome | 2267 | credited | pass | pass | pass | - | - | weak | 5 |
| `lane9-first-boot-empty-slots` (sample) | auto | expectedOutcome | 3067 | credited | pass | pass | FAIL | - | equal, same verdicts | weak | 0 |
| `lane9-first-boot-settings` | auto | expectedOutcome | 1541 | credited | pass | pass | - | - | - | - | 0 |
| `lane9-flame-shutter` (sample) | auto | expectedOutcome | 13302 | credited | pass | pass | pass | - | equal, same verdicts | pass | 0 |
| `lane9-gun-equipment-sort` (weak-listed) | auto | outcome | 2124 | credited | pass | pass | pass | - | - | weak | 13 |
| `lane9-link-local` (sample) | auto | expectedOutcome | 2029 | credited | pass | pass | pass | - | equal, same verdicts | pass | 11 |
| `lane9-link-no-save` | auto | expectedOutcome | 3143 | credited | pass | pass | FAIL | - | - | - | 5 |
| `lane9-link-unlock-fresh-save` (weak-listed) | auto | expectedOutcome | 32123 | not credited: pass/incomplete | FAIL | pass | pass | - | - | fail | 0 |
| `lane9-link-unlock-input` (weak-listed) | auto | expectedOutcome | 1872 | credited | pass | pass | FAIL | - | - | fail | 5 |
| `lane9-record-book-sealed` | auto | expectedOutcome | 3392 | credited | pass | pass | pass | - | - | - | 0 |
| `lane9-rfu-cancel` | auto | expectedOutcome | 2570 | credited | pass | pass | pass | - | - | - | 102 |
| `lane9-rfu-no-adapter` | auto | expectedOutcome | 2541 | credited | pass | pass | pass | - | - | - | 83 |
| `lane9-solar-minimum-staged` | auto | expectedOutcome | 32906 | credited | pass | pass | pass | pass | - | - | 9 |
| `lane9-stop-return` (weak-listed) | auto | outcome | 2158 | credited | pass | pass | pass | - | - | fail | 3 |
| `link-connection-panel-disconnected` | auto | stageWitness | 1405 | credited | pass | pass | pass | pass | - | - | 12 |
| `link-score-panel` | auto | stageWitness | 1405 | credited | pass | pass | pass | pass | - | - | 15 |
| `link-session-record-menu` | auto | expectedOutcome | 1800 | credited | pass | pass | FAIL | FAIL | - | - | 70 |
| `lost-paradise-move-sequence` | auto | stageWitness | 1807 | credited | pass | pass | pass | pass | - | - | 37 |
| `monster-book-bestiary` (sample) | auto | stageWitness | 1714 | credited | pass | pass | pass | pass | equal, same verdicts | pass | 0 |
| `nidhoggr-form-two-movement-effects` | auto | stageWitness | 1903 | credited | pass | pass | pass | pass | - | - | 0 |
| `pilot-ancient-tree-coffin` | auto | expectedOutcome | 4856 | credited | pass | pass | pass | - | - | - | 6 |
| `pilot-hresvelgr-central-root` (sample) | auto | outcome:portcov-v3 | 3718 | credited | pass | pass | pass | - | equal, same verdicts | pass | 1 |
| `pilot-hresvelgr-skylight` | auto | outcome:portcov-v3 | 3657 | credited | pass | pass | pass | - | - | - | 6 |
| `pilot-nidhoggr-deck-cannons` | auto | outcome:portcov-v3 | 2469 | credited | pass | pass | pass | - | - | - | 0 |
| `pilot-nidhoggr-deck-defeat` | auto | outcome:portcov-v3 | 5879 | credited | pass | pass | pass | - | - | - | 42 |
| `pilot-nidhoggr-deck-second-phase` (sample) | auto | outcome:portcov-v3 | 4221 | credited | pass | pass | pass | - | equal, same verdicts | pass | 2 |
| `pilot-nidhoggr-duel` | auto | expectedOutcome | 2175 | credited | pass | pass | pass | - | - | - | 13 |
| `pilot-nidhoggr-full-battle` | auto | expectedOutcome | 8897 | credited | pass | pass | pass | - | - | - | 55 |
| `pilot-ratatosk-clone-counter` | auto | outcome:portcov-v3 | 3193 | credited | pass | pass | pass | - | - | - | 0 |
| `pilot-ratatosk-first-volley` (sample) | auto | outcome:portcov-v3 | 2288 | credited | pass | pass | pass | - | equal, same verdicts | pass | 0 |
| `pilot-ratatosk-full-battle` | auto | expectedOutcome | 6094 | credited | pass | pass | pass | - | - | - | 0 |
| `pilot-ratatosk-orbit-counter` (sample) | auto | outcome:portcov-v3 | 2730 | credited | pass | pass | pass | - | equal, same verdicts | pass | 0 |
| `pilot-ratatosk-sun-orb` | auto | outcome:portcov-v3 | 3634 | credited | pass | pass | pass | - | - | - | 0 |
| `pilot-sabata-defeat` | auto | outcome:portcov-v3 | 7312 | credited | pass | pass | pass | - | - | - | 106 |
| `pilot-sabata-ice-lanes` | auto | outcome:portcov-v3 | 5952 | credited | pass | pass | pass | - | - | - | 56 |
| `pilot-sabata-orb-volleys` | auto | outcome:portcov-v3 | 7184 | credited | pass | pass | pass | - | - | - | 101 |
| `pilot-sabata-return-to-sun` (sample) | auto | outcome:portcov-v3 | 4363 | credited | pass | pass | pass | - | equal, same verdicts | pass | 34 |
| `pilot-sabata-solar-flare` | auto | outcome:portcov-v3 | 4776 | credited | pass | pass | pass | - | - | - | 42 |
| `pilot-sabata-sunlit-lunge` | auto | outcome:portcov-v3 | 2339 | credited | pass | pass | pass | - | - | - | 29 |
| `pilot-vanargand-first-break` | auto | outcome:portcov-v3 | 1996 | credited | pass | pass | pass | - | - | - | 0 |
| `pilot-vanargand-left-claw` | auto | outcome:portcov-v3 | 2309 | credited | pass | pass | pass | - | - | - | 2 |
| `pilot-white-forest-bomber` (sample) | auto | expectedOutcome | 8044 | credited | pass | pass | pass | - | equal, same verdicts | pass | 0 |
| `pilot-white-forest-fireball` | auto | expectedOutcome | 20742 | credited | pass | pass | pass | - | - | - | 1 |
| `pilot-white-forest-frost-lens` | auto | expectedOutcome | 16290 | credited | pass | pass | pass | - | - | - | 1 |
| `pilot-white-forest-ghoul` | auto | expectedOutcome | 6316 | credited | pass | pass | pass | - | - | - | 0 |
| `pilot-white-forest-ice-plate` | auto | expectedOutcome | 14655 | credited | pass | pass | pass | - | - | - | 0 |
| `pilot-white-forest-side-door` | auto | expectedOutcome | 2018 | credited | pass | pass | pass | - | - | - | 0 |
| `pilot-white-forest-trinity-wall` | auto | expectedOutcome | 12273 | credited | pass | pass | pass | - | - | - | 0 |
| `pirate-island-cannon-departure` | auto | stageWitness | 1696 | credited | pass | pass | pass | pass | - | - | 29 |
| `pirate-island-octopus-despawn` | auto | expectedOutcome | 1820 | credited | pass | pass | FAIL | FAIL | - | - | 0 |
| `pirate-island-poison-hand-setup` | auto | expectedOutcome | 1404 | credited | pass | pass | pass | pass | - | - | 5 |
| `pirate-island-scene-message` | auto | stageWitness | 1404 | credited | pass | pass | pass | pass | - | - | 6 |
| `pirate-island-ship-wheel` | auto | stageWitness | 1404 | credited | pass | pass | pass | pass | - | - | 4 |
| `reachability-accessory-shop-move` | auto | expectedOutcome | 2400 | credited | pass | pass | pass | - | - | - | 4 |
| `reachability-accessory-shop-transactions` (sample) (weak-listed) | auto | outcome:solar-bank-v1 | 3238 | credited | pass | pass | pass | - | equal, same verdicts | pass | 7 |
| `reachability-bronze-armor-facing-action` | auto | outcome:portcov-v3 | 4609 | credited | pass | pass | pass | - | - | - | 2 |
| `reachability-carmilla-paradise-scene` | auto | expectedOutcome | 4805 | credited | pass | pass | pass | - | - | - | 0 |
| `reachability-coffin-bike-fairy-tail` (weak-listed) | auto | outcome:portcov-v3 | 7526 | credited | pass | pass | pass | - | - | fail | 27 |
| `reachability-coffin-bike-mine` (weak-listed) | auto | expectedOutcome | 5484 | credited | pass | pass | pass | - | - | fail | 13 |
| `reachability-coffin-bike-sidewinder` (weak-listed) | auto | expectedOutcome | 4899 | credited | pass | pass | pass | - | - | fail | 15 |
| `reachability-coffin-bike-spread` (weak-listed) | auto | expectedOutcome | 5484 | credited | pass | pass | pass | - | - | fail | 12 |
| `reachability-coffin-trap-bounce` | auto | expectedOutcome | 9596 | credited | pass | pass | pass | - | - | - | 12 |
| `reachability-count-threshold-transition` | auto | expectedOutcome | 9209 | credited | pass | pass | pass | - | - | - | 11 |
| `reachability-dark-castle-purification-orb` (sample) | auto | expectedOutcome | 12872 | credited | pass | pass | pass | - | equal, same verdicts | pass | 4 |
| `reachability-flame-armor-contact` (sample) | auto | outcome:portcov-v3 | 2701 | credited | pass | pass | pass | - | equal, same verdicts | pass | 0 |
| `reachability-hresvelgr-collider-contact` (sample) | auto | outcome:portcov-v3 | 6314 | credited | pass | pass | pass | - | equal, same verdicts | pass | 2 |
| `reachability-item-shop-transactions` (sample) (weak-listed) | auto | outcome:solar-bank-v1 | 2824 | credited | pass | pass | pass | - | equal, same verdicts | pass | 7 |
| `reachability-monster-book-chain-wobble-blink` | auto | expectedOutcome | 3123 | credited | pass | pass | pass | - | - | - | 0 |
| `reachability-monster-book-palette` | auto | expectedOutcome | 2688 | credited | pass | pass | pass | - | - | - | 9 |
| `reachability-nidhoggr-cannon-contact` (sample) | auto | outcome:portcov-v3 | 1796 | credited | pass | pass | pass | - | equal, same verdicts | pass | 0 |
| `reachability-nidhoggr-duel-contact` | auto | outcome:portcov-v3 | 4782 | credited | pass | pass | pass | - | - | - | 15 |
| `reachability-nidhoggr-phase-two` | auto | outcome:portcov-v3 | 3774 | credited | pass | pass | pass | - | - | - | 0 |
| `reachability-octopus-capture` | auto | outcome:portcov-v3 | 2718 | credited | pass | pass | pass | - | - | - | 0 |
| `reachability-otenko-epilogue` | auto | expectedOutcome | 5293 | credited | pass | pass | pass | - | - | - | 0 |
| `reachability-otenko-sensor-time` | auto | expectedOutcome | 3914 | credited | pass | pass | - | - | - | - | 0 |
| `reachability-pause-accessory-transactions` (weak-listed) | auto | outcome | 3245 | credited | pass | pass | pass | - | - | weak | 20 |
| `reachability-player-resource-dash-bright` | auto | expectedOutcome | 2493 | credited | pass | pass | pass | - | - | - | 1 |
| `reachability-ratatosk-first-threshold` (sample) | auto | outcome:portcov-v3 | 8398 | credited | pass | pass | pass | - | equal, same verdicts | pass | 0 |
| `reachability-ratatosk-sun-orb` (sample) | auto | outcome:portcov-v3 | 10016 | credited | pass | pass | pass | - | equal, same verdicts | pass | 3 |
| `reachability-sabata-projectile-alternate` | auto | outcome:portcov-v3 | 3649 | credited | pass | pass | pass | - | - | - | 28 |
| `reachability-sabata-summon-sequence` | auto | outcome:portcov-v3 | 10479 | credited | pass | pass | pass | - | - | - | 107 |
| `reachability-screamer-defeat` (weak-listed) | auto | expectedOutcome | 3575 | credited | pass | pass | pass | - | - | fail | 20 |
| `reachability-solarsmith-earth-modifier` | auto | outcome:san-miguel-forge-v1 | 8206 | credited | pass | pass | pass | - | - | - | 3 |
| `reachability-solarsmith-first-status` | auto | outcome:san-miguel-forge-v1 | 8786 | credited | pass | pass | pass | - | - | - | 2 |
| `reachability-solarsmith-flame-modifier` | auto | outcome:san-miguel-forge-v1 | 8222 | credited | pass | pass | pass | - | - | - | 3 |
| `reachability-solarsmith-forge-result` | auto | outcome:san-miguel-forge-v1 | 7534 | credited | pass | pass | pass | - | - | - | 0 |
| `reachability-solarsmith-second-status` | auto | outcome:san-miguel-forge-v1 | 8770 | credited | pass | pass | pass | - | - | - | 2 |
| `reachability-solarsmith-sol-modifier` | auto | outcome:san-miguel-forge-v1 | 9815 | credited | pass | pass | pass | - | - | - | 3 |
| `reachability-solarsmith-tutorial` | auto | expectedOutcome | 5654 | credited | pass | pass | pass | - | - | - | 0 |
| `reachability-storage-sword-deposit` | auto | outcome:san-miguel-storage-equipment-v1 | 3112 | credited | pass | pass | pass | - | - | - | 4 |
| `reachability-trinity-piledriver` (sample) | auto | expectedOutcome | 7754 | credited | pass | pass | pass | - | equal, same verdicts | pass | 0 |
| `reachability-vanargand-dark-grab` | auto | outcome:portcov-v3 | 2049 | credited | pass | pass | pass | - | - | - | 1 |
| `reachability-vanargand-head-departure` | auto | expectedOutcome | 7979 | credited | pass | pass | pass | - | - | - | 9 |
| `reachability-vanargand-head-sprite-trail` | auto | outcome:portcov-v3 | 7404 | credited | pass | pass | pass | - | - | - | 0 |
| `reachability-vanargand-part-contact` | auto | outcome:portcov-v3 | 1791 | credited | pass | pass | pass | - | - | - | 0 |
| `reachability-vorn-hidden-recovery` (sample) | auto | outcome:portcov-v3 | 4288 | credited | pass | pass | pass | - | equal, same verdicts | pass | 6 |
| `reachability-warp-circle-ancient-tree` | auto | expectedOutcome | 2525 | credited | pass | pass | pass | - | - | - | 16 |
| `reachability-weapon-shop-transactions` (weak-listed) | auto | outcome:solar-bank-v1 | 3118 | credited | pass | pass | pass | - | - | pass | 2 |
| `result-minigame-opening` (sample) | auto | stageWitness | 1718 | credited | pass | pass | pass | pass | equal, same verdicts | pass | 0 |
| `result-minigame-transformation` | auto | stageWitness | 5418 | credited | pass | pass | pass | pass | - | - | 1 |
| `sound-test-menu` | auto | stageWitness | 1447 | not credited: fault/incomplete | FAIL | pass | pass | pass | - | - | 0 |
| `stage-result-panel` | auto | stageWitness | 1746 | credited | pass | pass | pass | pass | - | - | 26 |
| `t77-erased-opening` (sample) | auto | expectedOutcome | 17767 | credited | pass | pass | pass | - | equal, same verdicts | pass | 0 |
| `v26` | auto | expectedOutcome | 38437 | credited | pass | pass | pass | - | - | - | 15 |
| `v29` | auto | expectedOutcome | 95735 | credited | pass | pass | pass | - | - | - | 4 |
| `wireless-result-panel` | auto | stageWitness | 1404 | credited | pass | pass | pass | pass | - | - | 12 |
| `wireless-startup-and-exit` | auto | expectedOutcome | 1712 | credited | pass | pass | pass | pass | - | - | 95 |

The script's own totals (`--markdown`):

```text
Recipes: 205; credited by the ledger on this branch: 202.
Fail (a): 3; fail (b): 0; fail B1: 49 of 202; fail B2: 2 of 27.
(c) judged: pass 26, weak 6, fail 24 of 56.
Failing recipes, stated criteria (not credited on main, (a), (b) or (c) fail): 26; adding (b'): 66.
New C-progress functions credited by the audited recipes: 831.
Functions whose credit rests only on failing outcomes (stated criteria): 81.
Functions whose credit rests only on failing outcomes (stated criteria plus (b')): 134.
  By category: Menus, HUD and dialogue 29, Field objects and hazards 27, Link and wireless 25, Effects and presentation 21, Monsters 20, Scene actors and NPCs 8, Hardware, time and save 2, Bosses 1, Engine core 1
Bank recipes whose closing predicate holds after load and idling (fail B1): 43 of 74.
Functions witnessed only by bank recipes: 3 (MessageActor_WaitForState5D, Sabata_UpdateTimedAttackChoice, StoryCharacter_StartAnimStep); only by bank recipes that fail B1: 2 (MessageActor_WaitForState5D, StoryCharacter_StartAnimStep).
```
