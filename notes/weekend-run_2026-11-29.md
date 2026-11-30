# Weekend run report (2026-11-28 to 2026-11-29)

Tags: #process #phase3 #naturalize #autopilot

What changed on `main` between PR 1083 and PR 1100, measured by the blind reviewer and by ROM-verified
Autopilot runs. Worker self-grades are not used anywhere in this note.

## Result in one table

| Measure | Before (Sat morning) | After (Sun evening) |
|---|---|---|
| Blind verdict: natural | 6,300 (54.7%) | 7,222 (62.7%) |
| Blind verdict: minor | 3,020 | 2,306 |
| Blind verdict: contrived | 2,192 | 1,984 |
| Queue (not natural) | 5,212 | 4,290 |
| Linter errors | 2 | 3 |
| Linter warnings | 6,353 | 5,116 |
| Autopilot, continuous run verified on the ROM | story 57 (4,311 ROM functions) | story 82 (5,092 ROM functions) |
| Autopilot, furthest verified from a bank save | none | story 99 (save 0029) |
| Code matched | 100% (11,810 functions) | 100% (11,810 functions) |

The "before" blind counts are the first whole-tree review (PR 1089), which was taken after batches 1 to 3
had landed; there is no blind measurement of the tree before those batches. The linter and Autopilot
"before" figures are from before batch 1.

## What landed

* **Rewrites:** about 2,570 per-function naturalize commits since the first blind review, in five
  integrations (PRs 1090, 1092, 1094, 1096, 1098); about 6,200 more in batches 1 to 3 before it
  (PRs 1084, 1086, 1088). `src` and `include` since the first review: 1,917 files changed, 16,886 lines
  added, 23,041 removed.
* **Review process:** the rubric now asks whether a programmer would write the function this way and
  whether a reader can see what the game does; flag accessors are an interim fudge (PR 1083); only the
  blind verdict counts (PR 1087). `tools/review/blind.py` judges the whole tree and re-judges only
  functions whose text changed; the table is `notes/review/blind.tsv` (PRs 1089, 1091, 1093, 1095,
  1097, 1099). Write-ups: `notes/review/blind-review_2026-11-28.md`,
  `notes/review/blind-rejudge_2026-11-28.md`, `notes/review/blind-rejudge_2026-11-29.md`.
* **CI:** green again (PRs 1084, 1085); it had failed since 2026-11-16 on two missing Python packages
  and a test that assumed `build/` exists.
* **Autopilot:** switches, block pushes, traps, candles, moving floors, lifts, per-entrance routes,
  door conditions, the Bomber frame, boss handling; two port fixes found by replaying against the ROM
  (below). Notes: `notes/autopilot-continuous_2026-11-26.md`.

## What the blind re-judges showed

| Batch | Functions re-judged | What was rewritten | Rewritten rows that became natural |
|---|---|---|---|
| 4 (PR 1090) | 1,802 | contrived first, then minor | contrived 107 of 1,111 (10%); minor 211 of 645 (33%) |
| 5 (PR 1092) | 426 | minor rows only | 251 of 354 (71%) |
| 6 (PR 1094) | 357 | minor rows, thorough pass | 146 of 259 (56%) |
| 7 (PR 1096) | 317 | minor rows, thorough pass | 134 of 198 (68%) |
| 8 (PR 1098) | 293 | minor rows, thorough pass | 96 of 170 (56%) |

* Sonnet rewrites of **contrived** functions mostly stay contrived (822 of 1,111 in batch 4). They need
  a stronger model or a different method.
* Sonnet rewrites of **minor** functions work: 56% to 71% become natural when the brief says the quoted
  construct must be gone, no new helper, no parked constant, and a new constant is used at every site.
* Each pass also makes a few functions worse (2 to 21 per batch); the re-judge catches them.
* By category, natural share now: ui 71.9%, engine 71.5%, objects 69.4%, effects 67.8%, player 65.5%,
  script 64.2%, scene 62.6%, link 58.8%, minigames 58.5%, system 56.3%, bosses 54.7%, npc 54.1%,
  monsters 46.5% (these are the batch 7 figures; batch 8 moved link, system, script, npc and objects
  further, see the 11-29 re-judge note).

## Port bugs Autopilot found

* `Spider_SelectRouteEntryAwayFromTarget` reads a NULL tracking target; the GBA returns BIOS open-bus
  values. Guarded under `UBFIX`.
* `TetherRing_IsTetherNearby`: the `UBFIX` branch returned 0 where the ROM returns an inherited non-NULL
  pointer, which changed the Hresvelgr fight on the port. Fixed; the story-82 replay matches the ROM
  again.

## Open

* **Contrived queue (1,984):** not reduced by this method; needs Opus or another approach.
* **Minor rows (2,306):** about 1,300 have not had the thorough pass (most of monsters, bosses, effects,
  ui remainder).
* **Linter:** the third error is `PALETTE_EXTRACT_CHANNEL`, now single-use in
  `src/ui/status_screen/status_screen_fade.c` (it hid a `do {} while (0)` barrier);
  `StatusScreen_FadeAndExit` needs a matching pass without it. `literal-param` warnings rose by 129 in
  batches 1 to 3 (constants passed as helper arguments); the source was not traced.
  `struct SpriteComponent` grew from 0x5C to 0xB0 bytes in batch 1 and was not reviewed.
* **Autopilot blockers:** continuous run: the coffin drag in scene 3478 (story 82). Bank save 0029:
  scene 3955 (story 99), an ice boulder on a switch needs a fire-enchanted sword.
* **Not run on any batch:** the shift test (`make shifttest`) and the emulator tests.
* **decomp.dev:** was stale at the 2026-11-16 commit while CI was red; not rechecked since CI went green.

## Process changes made during the run

* Integrations run the incremental ROM build first (81 seconds for the last one) and per-unit checks
  only if it fails, on touched files only. The whole-tree `tools/check.py` sweep (ten minutes, load
  average over 130) is gone; `build/boktai3.gba: OK` already proves every unit.
* Any recurring step over five minutes gets an optimization pass before it is repeated.
* Heavy jobs run under `nice`.
