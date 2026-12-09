# Definition of done

Tags: #process #port #coverage #phase3

A finite finish line for the whole project, with today's values (2026-12-06, main at
51022f321e). `python3 tools/done.py` prints the same checklist from the repo (about 10 s with
the linter's compile cache warm; `--no-lint` reads the linter totals from PROGRESS.md instead).
The project is done when every item below is PASS or has been closed by its stopping rule,
and the owner has made the choices in "Decisions" at the end.

## 1. Matching

| Check (command) | Today | Target |
|---|---:|---:|
| Functions byte-identical, no concession (`tools/progress.py`, PROGRESS.json) | 11,810 / 11,810 | 11,810 |
| `#ifdef NONMATCHING` drafts in `src/` | 0 | 0 |
| Linter errors (`tools/concessions.py`) | 2 | 0 |
| ROM build (`make`) | not run here; OK in notes/housekeeping_2026-12-06.md | OK |
| Shift test (`make shifttest`) | not run here; 35 of 35 in notes/housekeeping_2026-12-06.md | all same |
| Port replays (`make port-verify`) | not run here; 13 of 13 in the same note | all MATCH |
| Unit tests (`tools/test_all.py`) | not run here; 7 of 7 directories in the same note | all pass |

**Left:** the two `volatile` reads of `gSceneLinkList` (TargetRegistry_RegisterActor and
TargetRegistry_RegisterSceneActor; analysis in notes/hard-sites_2026-11-23.md: the global has
to live in an aggregate whose alias set conflicts with `entry->next`, and ten units read it).
**Cost:** no rate exists for hard sites. **Stopping rule:** one bounded attempt by a strong
model (two sessions); if it fails, the owner picks an option in Decisions.

## 2. Source quality

The linter has 5,099 warning uses. They fall into two groups.

* **A, a reviewer would object:** every kind except the two below: `const-local` 370,
  `local-union` 54, `once-loop` 51, `duplicate-branches` 18, `proved-zero` 14, `dead-code` 11,
  `addr-deref` 9, `stmt-expr` 1, `subtract-negative` 1. **529 uses at 434 sites in 354
  functions** plus the two volatile declarations. `python3 tools/done.py --list-target` prints
  the list (function attribution is a text heuristic, so expect a few off by one function). The
  blind reviewer already calls about 258 of these functions contrived, 45 minor, 2 natural,
  49 unjudged.
* **B, cosmetic or not provable from the binary:** `literal-local` 1,694 and `literal-param`
  2,876 (steering debt 4,940). A named constant or a mask passed to an inline flag operation
  compiles the same as several plausible originals, and the ceiling experiment
  (notes/naturalize/ceiling_2026-12-02.md) found that 7 of 30 hard functions keep their flag form
  because the plain operator changes when the mask is loaded.

**Target:** A at zero, where each use is either rewritten, excused with a
`concession-ok(kind)` reason about the original source, or listed in a residue file
(`notes/review/residue.tsv`, to be created: function, kind, the compiler decision that blocks
it). B is frozen: it may fall when a function is rewritten for another reason, never rise
(`done.py` fails if it does).
**Out of scope forever:** driving B to zero; any blind-reviewer percentage as a gate (it has
about 10% re-read noise, so it has no zero; it stays a report); the 828 tracked `goto` that no
A rewrite touches; matching a guessed "original author" style beyond the A list.
**Cost:** a whole-function rewrite is about 40K tokens (notes/naturalize-pilot_2026-11-27.md),
so one pass over 354 functions is about 14M tokens. Measured success per pass: 8 of 12 in the
pilot, 11 of 30 on the hardest blind holdouts (ceiling experiment). Two passes should leave
roughly 40 to 140 functions for the residue list. **Stopping rule:** two passes in ROM order; a
pass ends early when its last 30 attempts produce fewer than 3 fixes (under 10%); what is left
goes to the residue list and the item is closed.

## 3. Source port

Of the 11,810 C functions, 750 are never called: none has a `bl` or a pointer word anywhere in
the ROM (notes/staged-frontier-4_2026-12-06.md), so they are dead and out of scope. That leaves
**11,060 reachable**. 352 more need a link peer or hardware (RFU, wireless controller, link
panels), leaving **10,708 reachable on one console**.
Of the functions without agreement, `tools/portcov/reach.py` (2026-12-07,
notes/audit5-reach_2026-12-07.md) classes 371 as link code, 38 as ordinary functions whose only
callers are link code, and 6 as replaced by the port hardware layer (the EEPROM driver: no recipe
can credit them). Its split of the 371 into adapter alone (54) and needs a partner (317) is an
estimate, not a proof.

| From `coverage/SUMMARY.md` "Distance to done" (ledger 9, 2026-12-09) | Today |
|---|---:|
| Agreed (strict `portcov-v3` with a reviewed outcome, less stub-measured `notShown`), of 11,810 | 8,551 (72.40%) |
| of which ordinary play / staged on both engines | 7,641 / 910 |
| of which credited only through a stall or desync pair (flagged, DECISIONS row 11) | 44 |
| Left: entered without agreement / needs real play / near a save / stageable | 372 / 945 / 456 / 17 = 1,790 |
| Never called in the ROM / needs a peer or hardware (not agreed) | 1,157 / 312 |
| Ledger replays that differ from the ROM, other than the deliberate t77 control | 0 (`pilot-continuous` fails its own expected outcome at poll 379,483; port and ROM agree through 379,500) |

Ledger 9 (notes/ledger9_2026-12-09.md) applied the stub test's measured `notShown` lists: 414
functions lost credit, 24 gained. The agreed count above is not comparable with the 8,677 of
10,708 quoted before; that row excluded the dead and peer functions from its denominator.

**Target:** every one-console reachable function agreed, less an accepted residue. The ordinary
share is whatever one continuous pilot playthrough from New Game to the best ending and to the
worst ending reaches, plus a fixed side-content list (to be frozen from today's "needs real
play" groups in FRONTIER.md). After that, a function that only staging reaches is accepted as
staged-only; a class closed by the stopping rule is accepted as residue. Both are listed in
coverage/SUMMARY.md by count and reason, alongside the 750 dead and the 352 peer or hardware.
**Measured rates this weekend:** staged agreement rose from 534 to 1,216 (+682) between ledgers
F and N (05:33 to 11:27; notes/ledger-rebuild-2 to -4). The orchestrator's log (untracked,
self-reported before ledger checks) has the staged lanes at +249, +50, +120, +117 and +89 for 25
to 45 minutes each. Ordinary agreement rose from 7,365 to 7,461 (+96, 53 of them moved from
staged) over about 4.2 pilot worker-hours: about 23 per hour, about 10 newly agreed per hour;
hopping between bank saves did worse (+8 in 2.9 hours). The log has about 12 Opus worker-hours
per five-hour usage window.
**Cost:** the stageable part (79 + 101 + some of the 474) at 50 to 250 per lane-hour is about
5 to 15 worker-hours if yields hold (they fell all day). The 1,377 that need real play at 10 to
23 per hour is about 60 to 140 worker-hours, 5 to 12 windows. A continuous playthrough has never
been timed, so its cost is unknown. **Stopping rule:** a frontier class closes when two
consecutive lanes of at least one worker-hour each add fewer than 10 agreed functions per
worker-hour; its remainder becomes residue.

## 4. Names, data and docs

| Check (`tools/done.py`) | Today | Target |
|---|---:|---:|
| Functions still named `sub_XXXXXXXX` | 428 | 0 |
| RAM objects still named `gUnk_` | 18 | 0 |
| ROM tables still named `gUnk_08...` | 805 | Decision |
| ROM data without scripts that round-trips (PROGRESS.md) | 79.77% | the identified share, 99.1% |
| GCL scripts matched (no GCL compiler exists) | 0.0% | Decision |

`confidence=low` is not a gate: it is on 11,256 of 11,401 rows of `symbols/functions.csv`
because it is the default for a provisional name, which CLAUDE.md welcomes. The 76 units marked
"(tentative)" are the same. The 428 are mostly link and wireless (79), menus (59), engine (57),
effects (47) and bosses (45). The data gap is about 1.78 MB of graphics, 0.57 MB of sound and
74 KB of code tables. Docs have no numeric gate: INDEX.md is regenerated at each batch
integration and HANDOFF.md says where things stand. **Cost:** no naming or data rate was
measured this weekend, so none is given. **Stopping rule:** each data kind that does not
round-trip gets one encoder attempt; a kind that still fails is listed as residue.

## What done does not mean

Done does not mean the C is what Konami's programmers wrote: it means it matches, has no
compiler-steering construct a reviewer would object to, and documents what is left. It does not
mean the port was verified on hardware, with a link partner, or with the solar sensor and RTC
outside what the emulator models. It does not mean every function was run in ordinary play,
only that it agrees with the ROM in a reviewed replay or sits in a listed residue. It does not
mean the blind reviewer calls every function natural, that `goto` and parked constants are gone,
that every name is certain, or that the scripts decompile.

## Decisions for the owner

1. Linter errors: fund the `gSceneLinkList` restructure across ten units, **or** accept the two
   volatile reads as documented permanent exceptions.
2. Source quality: A to zero with a residue list and B frozen (this proposal), **or** add one
   rewrite pass over the 1,999 blind-contrived functions (about 80M tokens) before stopping.
3. Link and hardware: leave the 352 out of scope, **or** build a two-console fixture and add
   them to the denominator.
4. Ordinary play: one continuous playthrough to both endings plus a frozen side list, **or**
   accept staged agreement for everything the bank saves do not reach.
   Bank batteries are built by `saves.py write_sav` from mid-room savestates, not saved
   by the game (`tools/portcov/README.md`). Of the 7,641 functions agreed in ordinary
   play (ledger 9, 2026-12-09), 2,546 have that evidence only from built bank batteries and
   5,095 have it from an erased battery (power-on). The continuous playthrough credits none
   in ledger 9: its newest segment's expected outcome (story 75 at poll 379,483) fails on
   both engines, so the whole recipe earns nothing until it is fixed (4,625 before). The
   ledger still counts play from a bank battery as ordinary; the ruling is open.
   Also open: under a solar schedule agreement means "given the ROM's interrupt timing, on what
   the projection shows"; the timer-setup functions are not exercised by scheduled replays, and
   a reviewer's `fail` judgment now holds back credit until the recipe is read again
   (notes/audit-solar_2026-12-07.md). Rule whether scheduled agreement counts as agreement.
5. ROM tables: name the 805 `gUnk_08` tables, **or** leave table names out of scope.
6. Scripts: build a GCL compiler and match the scripts, **or** keep GCL out of scope.
