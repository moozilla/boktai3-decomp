# Definition of done

Tags: #process #port #coverage #phase3 #gcl

A finite finish line for the whole project, with baseline values (2026-12-09, main at
af50013b39, measured by running each check). `python3 tools/done.py` prints the same checklist
from the repo (about 2 minutes with a cold linter cache; `--no-lint` reads the linter totals from
PROGRESS.md instead). The project is done when every item below is PASS or has been closed by
its stopping rule, and the owner has made the choices in "Decisions" at the end. The owner asked
for provisional rulings in the meantime; they are in [DECISIONS.md](DECISIONS.md).

## 1. Matching

| Check (command) | Today | Target |
|---|---:|---:|
| Functions byte-identical, no concession (`tools/progress.py`, PROGRESS.json) | 11,790 / 11,810 | 11,810 |
| `#ifdef NONMATCHING` drafts in `src/` | 0 (PASS) | 0 |
| Linter errors (`tools/concessions.py --summary`) | 42 | 0 |
| ROM build (`make`) | not run here; OK on the merged tree of PR 1204 (batch 91) | OK |
| Shift test (`make shifttest`) | not run here; 35 of 35 on PR 1201 (batch 88, the last data move) | all same |
| Port replays (`make port-verify`) | not run here; 13 of 13 on PR 1205 (batch 92) | all MATCH |
| Unit tests (`tools/test_all.py`) | all directories pass (run for this update) | all pass |

**Worse than the last version, and why.** This file said 2 errors and 11,810 clean functions on
2026-12-06. That evening the linter began scoring two more kinds as errors: a `do { } while (0)`
that only groups statements (`grouping-loop`, commit c87efa799b) and a macro used at one site
(`single-use-macro`). Errors went to 48; work since brought them to 42: `grouping-loop` 22,
`single-use-macro` 18, `volatile` 2. They sit in 20 functions, which is why 20 functions now
count as having a concession. The code did not get worse; the measure got stricter.

**Update, 2026-12-12.** Both target registrations match without `volatile`. The reload
still depends on the `TargetRegistry_Prepend` call boundary: written in place, the same
stores miss (checked 2026-12-13, notes/review/d12-gate_2026-12-13.md).
The [registry trace](../notes/motion-target-registry_2026-12-12.md) covers the
two alias checks responsible for the reload. This closes the two exceptions
that DECISIONS.md row 1 used to allow. For the live list of macro and
loop findings, run `build/venv/bin/python tools/concessions.py --summary`.
The [grouping study](../notes/scope-grouping_2026-12-12.md) records the
compiler decisions for the loops on the December 11 baseline.

## 2. Source quality

The linter has 4,811 warning uses. They fall into two groups.

* **A, a reviewer would object:** every kind except the two below: `const-local` 203,
  `local-union` 52, `proved-zero` 14, `dead-code` 9, `addr-deref` 8, `duplicate-branches` 3,
  `stmt-expr` 1, `subtract-negative` 1. **291 uses at 219 places** (`once-loop` is gone; it was
  51). `python3 tools/done.py --list-target` prints the list (function attribution is a text
  heuristic, so a few rows name a local helper or "file scope").
* **B, cosmetic or not provable from the binary:** `literal-local` 1,643 and `literal-param`
  2,877 (steering debt 4,723). A named constant or a mask passed to an inline flag operation
  compiles the same as several plausible originals, and the ceiling experiment
  (notes/naturalize/ceiling_2026-12-02.md) found that 7 of 30 hard functions keep their flag form
  because the plain operator changes when the mask is loaded.

**Helper kinds (2026-12-13).** The d12 reviews found steering moved where the linter could not
see it: a constant tested inside an inline, store devices, helpers that return a member's
address, single-use predicates and empty counting loops. Five warning kinds now report them, all
in group A (`tools/done.py` puts every kind outside B there): `selector-param`, `store-helper`,
`field-address`, `single-use-predicate` and `empty-loop-body`. They added 586 warning uses
on the day they landed (notes/lint-gaps_2026-12-13.md has the counts). The code did not get worse;
the measure saw more of it. The A figures above predate them.

**The reviewed rewrite pass (2026-12-09).** Nine `nat2-*` lanes rewrote the A functions by
subsystem; two independent reviewers then read every claim
(notes/review/natreview-a_2026-12-09.md, natreview-b_2026-12-09.md). Of 112 claims in five
branches, 75 were natural, 24 dodges and 13 valid excuses; of 44 in the other four, 36 natural,
1 dodge, 1 not a fix, 5 valid excuses and 1 invalid one. Dodges were reverted before merge. A
helper lane then tried mask-first flag helpers under DECISIONS.md row 8; its reviewer
(notes/review/helperreview_2026-12-09.md) passed 13 of 23 functions. Those 13 add **17 listed
calls** (`notes/review/decision8_calls.tsv`), which `done.py` reports on their own line.

**Residue.** `notes/review/residue/*.tsv` (nine files, one row per function: kind, the compiler
decision that blocks it, what was tried) hold 212 open functions, plus 13 rows marked fixed by
the helper lane. By class (a row can name several kinds): `const-local` 129, `local-union` 47,
`grouping-loop` 17, `proved-zero` 10, `addr-deref` 7, `dead-code` 5, `single-use-macro` 3,
`duplicate-branches` 3, `literal-local` 1, `subtract-negative` 1, `address-of` 1. Of the 210
function names in `--list-target`, 200 have a row; the other 10 are mostly attribution artifacts
(a local helper's name, "file scope"). The lint-errors branch adds 19 rows in its own
`lint-errors.tsv`.

| Check (`tools/done.py`) | Today | Target |
|---|---:|---:|
| A uses, unexcused | 291 at 219 places; 200 of 210 named functions in the residue | 0, or each in the residue |
| B `literal-local` | 1,643 (PASS) | at most 1,694 |
| B `literal-param`, less the 17 decision-8 calls | 2,860 (PASS) | at most 2,876 |
| B steering debt | 4,723 (PASS) | at most 4,940 |

**Target:** A at zero, where each use is either rewritten, excused with a `concession-ok(kind)`
reason about the original source, or listed in a residue file. B is frozen: it may fall when a
function is rewritten for another reason, never rise (`done.py` fails if it does).
**Out of scope forever:** driving B to zero; any blind-reviewer percentage as a gate (it has
about 10% re-read noise, so it has no zero; today natural 7,521, minor 1,992, contrived 1,999);
the 823 tracked `goto` that no A rewrite touches; matching a guessed "original author" style
beyond the A list.
**Cost:** a whole-function rewrite is about 40K tokens (notes/naturalize-pilot_2026-11-27.md).
**Stopping rule:** two passes in ROM order; a pass ends early when its last 30 attempts produce
fewer than 3 fixes. The reviewed pass fixed about 98 of 344; later attempts paid less each time
(the last fixed 1 of 20, and that one was a dodge). DECISIONS.md row 2 provisionally closes the
blanket passes: what is left goes to the residue list. Writing the rows for the last 10 named
functions closes this item.

## 3. Source port

`tools/done.py` and `coverage/SUMMARY.md` (ledger 17, 2026-12-10) give these numbers. 1,180 of
the 11,810 C functions are never called in the ROM (no branch, no pointer word, or a reviewed
dead-code group), so 10,630 are reachable. 311 more need a link peer or hardware and were never
entered, leaving **10,319 reachable on one console**.

| From `coverage/SUMMARY.md` "Distance to done" | Today |
|---|---:|
| Agreed (strict `portcov-v3` with a reviewed outcome, less stub-measured `notShown`), of 11,810 | 8,638 (73.14%) |
| Agreed, of the 10,319 one-console reachable (`done.py`) | 83.71% |
| of which ordinary play / staged on both engines | 7,747 / 891 |
| ordinary play only from built bank batteries / from power-on / from the continuous playthrough | 2,556 / 5,191 / 4,802 |
| of which credited only through a stall or desync pair (flagged, DECISIONS.md row 11) | 43 |
| Linked play, scripted peer, agreed only there (own class beside the totals, not agreed for done; DECISIONS.md row 21) | 6 |
| Left: entered without agreement / linked only / needs real play / near a save / stageable | 357 / 6 / 894 / 408 / 16 = 1,681 |
| Never called in the ROM / needs a peer or hardware (not entered) | 1,180 / 311 |
| Ledger replays that differ from the ROM, other than the deliberate t77 control | 0 (PASS) |
| Reviewer register (`build/venv/bin/python tools/portcov/judged.py --check`) | clean: 249 judged recipes (244 pass, 4 weak, 1 fail), 14 retired |
| Dead-code register (`tools/portcov/dead_code.py`) | 19 proven groups (102 functions), 11 candidates (28 functions) |

**The agreed count fell, and why.** The ledger before the stub test credited 8,941. Ledger 9
(notes/ledger9_2026-12-09.md) replaced reading with measurement: the stub test
(notes/stubtest_2026-12-09.md, `tools/portcov/stubtest.py`) replays a recipe with one function
stubbed out and records whether any compared sample changes. Of 2,838 measured pairs, 912 were
shown, 87 stalled and 1,839 showed nothing. A function the stub does not show goes in its
recipe's `notShown` list, and the register records each verdict with the recipe's blob and a
content fingerprint, so a renamed copy cannot earn the credit back. 414 functions lost credit
and 24 gained (8,941 to 8,551). Ledger 10 (notes/ledger10_2026-12-09.md) added 18 (8,569) and ledger 11
(notes/ledger11_2026-12-09.md) added 3 (8,572) and ledger 12
(notes/ledger12_2026-12-09.md) added 21 (8,593) and ledger 13
(notes/ledger13_2026-12-09.md) added 10 (8,603) and ledger 14
(notes/ledger14_2026-12-09.md) added 21 (8,624) and ledger 15
(notes/ledger15_2026-12-09.md) added 9 (8,633; 17 more in ordinary play, 8 of them from staged) and ledger 16
(notes/ledger16_2026-12-09.md) added 3 (8,636; 4 more in ordinary play, 1 of them from staged) and ledger 17
(notes/ledger17_2026-12-10.md) added 2 (8,638; both ordinary) plus 6 in the linked class.
The new number is lower and more trustworthy.

**The stub-test rule** (DECISIONS.md rows 11 to 13): a recipe credits a function only if
stubbing it changes a sample or the outcome. A stall or desync counts but is flagged (45
functions credited only that way). A shift that only moves when a sampled event happens counts
when the function gates the event. A reviewer's reading-only "not shown" withholds nothing
until the stub test confirms it.

**Target:** every one-console reachable function agreed, less an accepted residue. The ordinary
share is whatever one continuous pilot playthrough from New Game to the best ending and to the
worst ending reaches, plus a fixed side-content list (to be frozen from the "needs real play"
groups in FRONTIER.md). After that, a function that only staging reaches is accepted as
staged-only; a class closed by the stopping rule is accepted as residue. Both are listed in
coverage/SUMMARY.md by count and reason, alongside the dead and the peer or hardware functions.
The continuous playthrough is at story 80 (430,210 frames; notes/pilot-continuous_2026-12-09.md).
**Measured rates (2026-12-06 weekend):** staged agreement rose about 680 in six hours of staged
lanes; ordinary agreement about 10 newly agreed per pilot worker-hour. Today's play lanes added
1 to 8 functions per recipe (ledger 10).
**Cost:** the 904 that need real play at 10 to 23 per hour is about 40 to 90 worker-hours.
**Stopping rule:** a frontier class closes when two consecutive lanes of at least one
worker-hour each add fewer than 10 agreed functions per worker-hour; its remainder becomes
residue.

## 4. Names, data and docs

| Check (`tools/done.py`) | Today | Target |
|---|---:|---:|
| Functions still named `sub_XXXXXXXX` | 0 (PASS) | 0 |
| RAM objects still named `gUnk_` | 0 (PASS) | 0 |
| ROM tables still named `gUnk_08...` | 11 (was 805; named in PR 1175) | 0, or out of scope |
| ROM data without scripts that round-trips (PROGRESS.md) | 99.89% (PASS) | the identified share, 99.8% |
| Code tables (`.rodata` of the C files) that round-trip (PROGRESS.md) | 97.4% of 78,412 bytes | - |
| Units that own their tables (`symbols/c_rodata.csv`) | 380 units, 441 ranges, 76,377 bytes | - |
| GCL compilation and structure | run `tools/done.py` and `python3 -m tools.gclsubset check` | rebuild every procedure and main from editable source, account for directory, lengths, signature and any remaining unknown bytes |
| GCL meaning | see [the evidence manifest](../gcl/progress.csv) | review names, arguments and storage in context and justify every required binding |

**Script review (2026-12-11).** A byte-exact script can still be incomprehensible.
When an editor asks which part of a puzzle to change, they should be able to follow
a call to its condition, identify the variables controlling it and edit just that
outcome. [The scale judge](../gcl/examples/scale_quiz.md) gives a reproducible
example. Verify a change in the game and check the other decisions it might
affect. Keep inferred names and weak evidence visible. The compiler can prove
the bytes and expose gaps in symbol bindings. A human still has to judge whether
a script explains its behavior. Recovering Konami's spelling is optional.

**Unit-owned data (2026-12-09).** Lanes rodata2 to rodata6 moved ROM tables into the C files
that read them. 255 of the 380 units own a range in `.data` (from `08603300` on, 66,608 bytes);
the rest own `.rodata` only. Rules found on the way are in HANDOFF.md.

`confidence=low` is not a gate: it is on 11,689 of 11,853 rows of `symbols/functions.csv`
because it is the default for a provisional name, which CLAUDE.md welcomes. The 76 units marked
"(tentative)" are the same. Docs have no numeric gate: INDEX.md is regenerated at each batch
integration and HANDOFF.md says where things stand. **Stopping rule:** each data kind that does
not round-trip gets one encoder attempt; a kind that still fails is listed as residue.

## What done does not mean

Done does not mean the C is what Konami's programmers wrote: it means it matches, has no
compiler-steering construct a reviewer would object to, and documents what is left. It does not
mean the port was verified on hardware, with a link partner, or with the solar sensor and RTC
outside what the emulator models. It does not mean every function was run in ordinary play,
only that it agrees with the ROM in a reviewed replay or sits in a listed residue. It does not
mean the blind reviewer calls every function natural, that `goto` and parked constants are gone,
that every name is certain, or that script syntax mirrors the historical tools.

## Decisions for the owner

The owner asked on 2026-12-09 for provisional rulings, written down for review. They are in
[DECISIONS.md](DECISIONS.md). The owner revisited staging and script recovery on 2026-12-11.

1. The motion target registry was restructured. No exception is needed for its two
   registrations (row 1).
2. Source quality: A to zero with a residue list and B frozen, **or** another blanket rewrite
   pass over the 1,999 blind-contrived functions (about 80M tokens). *Provisionally settled:*
   residue list, B frozen, no further blanket pass (row 2). Mask-first flag helpers are allowed
   narrowly (row 8): the 17 listed calls. That ruling is the one most worth the owner's review.
3. Link and hardware: leave the 312 out of scope, **or** build a two-console fixture.
   *Provisionally settled:* out of scope, reported as their own class (row 3).
4. The owner accepts staged play and existing saves as evidence. Keep the separate classes
   and the agreement checks. Continuous play from a blank save is optional (rows 4a, 4b and 4c).
   Bank batteries come from mid-room snapshots via `saves.py write_sav`. A recorded solar
   schedule requires the checks in row 4b. See [the coverage rules](../tools/portcov/README.md).
5. ROM tables: name the `gUnk_08` tables, **or** leave table names out of scope.
   *Overtaken:* named in PR 1175 (row 5); 11 remain.
6. The owner includes readable, editable, recompilable GCL in the finish line (row 6).
