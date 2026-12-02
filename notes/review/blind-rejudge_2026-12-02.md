# Blind re-judge of the Codex minor pass and the ceiling pass (2026-12-02)

On main at ce09ec843b (after PRs 1103-1106). The functions re-judged are the rows of
`notes/naturalize/codex-minor.tsv` marked `changed` (453 Codex rewrites of functions last judged
`minor`) and the rows of `notes/naturalize/ceiling.tsv` marked `changed` (9 Astra rewrites of
functions last judged `contrived`). Four codex-minor functions whose source was identical to what was
last judged were skipped. 24 codex-minor functions had been renamed since; they were judged under
their new names and the rows under their old names were removed from `notes/review/blind.tsv`.

Each function was judged by a fresh blind Sonnet reviewer exactly as before: it saw only the rubric
(`tools/review/RUBRIC.md` above "Process") and the C, never the worker's notes. 458 functions in 6
chunks, three reviewers, about 0.64M reviewer tokens. Only blind verdicts are reported.

## Codex minor set (449 re-judged)

After re-judging: **natural 296 (65.9%), minor 130 (29.0%), contrived 23 (5.1%)**.

| before \ after | natural | minor | contrived |
|---|---|---|---|
| minor | 296 | 130 | 23 |

## Ceiling set (11 re-judged)

Of the 30 functions sampled in `notes/naturalize/ceiling.tsv`, 11 are marked `changed`. The first 9
were judged on 2026-12-02; the second pass (PR 1109) added `Vanargand_UpdateLeapTrack` and
`Terrain_AdjustBlockedMovement`, judged afterwards by a fresh blind reviewer. The second pass changed
no other ceiling function.

After re-judging: **natural 3, minor 5, contrived 3**.

| before \ after | natural | minor | contrived |
|---|---|---|---|
| contrived | 3 | 5 | 3 |

## Whole tree after the re-judge

`python3 tools/review/blind.py report --against ce09ec843b`:

| category | judged | natural | minor | contrived | natural share |
|---|---|---|---|---|---|
| **tree** | 11512 | 7521 (+299) | 1992 (-314) | 1999 (+15) | 65.3% |
| bosses | 1353 | 752 (+12) | 326 (-12) | 275 | 55.6% |
| effects | 1481 | 1030 (+26) | 233 (-24) | 218 (-2) | 69.5% |
| engine | 397 | 284 | 80 | 33 | 71.5% |
| link | 843 | 587 (+33) | 93 (-31) | 163 (-2) | 69.6% |
| minigames | 164 | 106 (+10) | 28 (-10) | 30 | 64.6% |
| monsters | 1576 | 805 (+72) | 265 (-78) | 506 (+6) | 51.1% |
| npc | 431 | 244 (+11) | 61 (-11) | 126 | 56.6% |
| objects | 1061 | 771 (+35) | 180 (-36) | 110 (+1) | 72.7% |
| player | 774 | 538 (+30) | 141 (-39) | 95 (+9) | 69.5% |
| scene | 975 | 619 (+9) | 189 (-10) | 167 (+1) | 63.5% |
| script | 232 | 188 (+38) | 27 (-38) | 17 | 81.0% |
| system | 355 | 236 (+8) | 82 (-8) | 37 | 66.5% |
| ui | 1870 | 1361 (+15) | 287 (-17) | 222 (+2) | 72.8% |

**Tree: natural 7,521, minor 1,992, contrived 1,999; queue (not natural) 3,991.** The two later
ceiling functions were contrived before and after, so the totals are unchanged on main at 4be42654a4.

The deltas in brackets are against the table on main before this batch, whose row count was inflated
by the 24 renamed functions' old rows; the tree row itself counts each of the 11,512 functions once.

## Not in this batch

`blind.py report` also lists 180 functions whose source changed since they were last judged but
which are in neither list (other edits in PRs 1103-1106, and three armor functions renamed from
`sub_081885BC`, `sub_08188B7C` and `sub_0818911C`). They keep their previous verdict in the counts
above (the three armor functions under their old names) until a later re-judge. About 1% of evidence quotes did not match the source exactly. One
reviewer ran a row-count command against its brief; it read nothing outside its list.
