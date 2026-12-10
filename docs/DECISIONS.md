# Provisional decisions (for the owner to review)

On 2026-12-09 the owner said: use your best judgment on the open decisions for now and write
them down for later review. Every ruling below is **provisional**. Each says what it changes
and how to reverse it. Nothing here has been confirmed by the owner.

Status values: *in force* (work proceeds on this basis), *already done* (the question was
overtaken by work), *no action* (the ruling is to leave things as they are).

## A. `docs/DONE.md` decisions 1 to 6

| # | Question | Provisional ruling | Status |
|---|---|---|---|
| 1 | The two `volatile` reads of `gSceneLinkList`: restructure ten units, or accept | **Accept as documented permanent exceptions.** Two workers found no natural C: the blocker is a compiler alias rule for a pointer copied from the struct-return register (`tools/scope/README.md` fact 265); the closest form is 76 bytes against 72. | no action |
| 2 | Source quality: group A to zero with a residue list and B frozen, or one more 80M-token rewrite pass | **Residue list, B frozen. No further blanket pass.** The reviewed pass on 2026-12-09 fixed about 98 of 344, excused 18, and left about 230 with a named compiler decision each (`notes/review/residue/*.tsv`). Later attempts paid less each time (the last fixed 1 of 20, and that one was a dodge). Targeted work continues only where a new idiom or tool finding covers a class. | in force |
| 3 | Link and hardware (352 functions): out of scope, or build a two-console fixture | **Out of scope for "done".** Reported as their own class, not counted as covered. | no action |
| 4a | Does play from a built bank battery count as ordinary play | **Counts, reported separately.** The ledger keeps three numbers: from power-on, from the continuous playthrough, and from built bank batteries only. The headline for "ordinary play" stays as it is; the bank-only share is shown beside it. | in force |
| 4b | Does agreement under a recorded solar schedule count as agreement | **Yes**, with the two checks added on 2026-12-09 (the port must use the whole recorded schedule; a nested interrupt at the last count is counted). Timer-setup functions that scheduled replays do not exercise are not credited by them. | in force |
| 5 | Name the 805 `gUnk_08` ROM tables, or leave out of scope | **Done** (PR 1175, with a naming review in PR 1178). | already done |
| 6 | GCL scripts: build a compiler and match, or out of scope | **Out of scope for "done".** Scripts stay as extracted data that round-trips. | no action |

## B. Decisions raised during the weekend and reset-burn runs

| # | Question | Provisional ruling | Status |
|---|---|---|---|
| 7 | Stricter single-use-macro rule (branch `claude/wk-idiom`; errors would go from 48 to 130) | **Not adopted.** It reclassifies existing code as errors without a way to fix it. The branch stays unmerged. | no action |
| 8 | About 45 functions match only when a mask constant is passed to a flag helper (the ROM loads the constant before the field) | **Allowed, narrowly.** A helper may be used only when all of these hold: (a) it is typed on a real struct or flag word, not `void *`; (b) at least three ROM sites on the same layout show the constant-first order; (c) it has several callers and each caller's argument is a real per-call value; (d) an independent reviewer passes each use. The `literal-param` count these add is reported on its own line so it can be seen and reversed. This goes against the standing caution that constants moved into helper arguments are not progress, so it is the ruling most worth the owner's review. Reverse by reverting the commits tagged `decision-8` in their messages. | applied to 13 functions (PR to follow); 5 borderline and ~28 same-mask cases left as residue |
| 9 | About 35 functions use a local pointer union for the random-table idiom; no union-free C matches | **Permanent residue. No shared union header.** A shared union would be a steering device with a nicer name. The sites stay listed in the residue files. | no action |
| 10 | Should the ~299 functions reachable only behind unused script commands be counted with the never-called | **No. They stay their own class** ("staged, behind an unused script command"), so the never-called count means what it says. | no action |
| 11 | Port coverage: does a function count as shown when stubbing it only stalls or desyncs the replay | **Counts as shown, flagged "by stall".** A stall proves the function is needed on that path. The flagged set is listed so a stricter rule can drop it later. Boot-only functions whose outcomes also hold in the no-input control stay uncredited. | in force |
| 12 | Port coverage: a stub that only shifts when a sampled event happens | **Counts when the function gates the event** (re-review 8: the shop move functions start a transition the sale waits for). A shift caused only by lag frames or an unrelated knock-on change does not count. | in force |
| 13 | Reviewers' reading-only "not shown" verdicts (about 2,257 functions in `notes/audit7/`) | **Applied only where the stub test confirms them.** Reading alone withholds nothing. | in force, waits for the stub-test results |
| 14 | Emulator clock default for recordings | **Keep the running clock as the default**; recipes that need a fixed clock say so. | no action |
| 15 | Three Nidhoggr / effect_pool tables match only with a non-const declaration before the const definition (batch 78); the port's const declaration is under UBFIX | **Keep** (the original header plausibly lacked const). | in force |
| 16 | Play standard: may a scripted fight Django cannot win keep its damage outside the budgets (`beginFight(name, { storyLoss })`, play14) | **Yes, per fight, with evidence and a live guard** (ledger 12). The fight must be an entry of `storyLossFights` in `tools/pilot/standards.mjs` naming its scene, story, the story value the loss reaches and the script and code evidence; its `guard` reads the state that evidence rests on on every frame (for the Count's first half: his kind 1, `actionMode != 2`, damageGuard > 0, no pending player effect, no area effect). `assess` fails the fight if the guard fails on any frame, the enemy's health falls, or the story does not reach the entry's value. Only the Count's first half (6231, story 87) is listed. | in force |
| 17 | Play standard: is a chosen real-time-clock setting ordinary play (`pilot-full-moon-night-patches` fixes 2025-11-05 22:00, a full moon), and how is its credit reported | **Yes, ordinary play, reported in the recipe** (ledger 15). The game offers the setting: its date menu (`DateMenu_Update` -> `SunClock_SetDateTime` mode 1 -> `Clock_WriteDateTime`) writes any year, month, day, hour and minute to the cartridge RTC, and ordinary recipes reach it (`lane9-first-boot-settings`, `lane9-clock-*`). The harness's fixed `time` is equivalent only if the result does not depend on the clock standing still: the recipe must also pass with `"clock": "running"` from the same time (checked for this recipe: pass, ROM match, the same 1,075 agreed). Credit counts as ordinary, not as its own class; the recipe's `time` field is the report, and a recipe whose credit needs a non-default date or hour says so in its review. Row 14 (running clock as the recording default) is unchanged. Reverse by giving such recipes a weak verdict. | in force |
| 18 | Play standard: a calibrated sensor with a raised sun level (`pilot-ancient-tree-pile-driver-escape`, `pilot-lifeless-town-ghosts-in-sunlight`) | **Follows row 4b** (ledger 15). The calibration is the title's Options -> Solar Sensor Settings (`calibrateSensor`, the game's own menu), and the light level is the player's input (holding the cartridge in sunlight); both engines read the same recorded `solar` changes and the ROM's recorded solar interrupt schedule, and both recipes pass the 4b checks (ROM match under the schedule). `pilot-solar-stand-withdraw` raises no sun (its recipe has no `solar` change): the stand draws on the solar bank, not on sunlight. | in force |

## How to overrule

Edit the ruling in this file and tell the orchestrating session. For 8, 11, 12 and 13 the
affected functions are listed by the tools named in each row, so a reversal is mechanical.
