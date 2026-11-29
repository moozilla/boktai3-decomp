# Blind re-judge after naturalize batch 4 (2026-11-28)

PRs 1088 and 1090 landed after `notes/review/blind.tsv` was written. `blind.py chunks 80` found 1,802
functions whose text hash had changed; no function was added or removed. Each was re-judged by a
fresh blind Sonnet reviewer exactly as in the first pass (rubric and C only; 22 chunks, two per
reviewer, one reviewer at a time). About 2.8M reviewer tokens.

## Old verdict -> new verdict (the 1,802 re-judged functions)

| old \ new | natural | minor | contrived |
|---|---|---|---|
| natural | 40 | 5 | 1 |
| minor | 211 | 347 | 87 |
| contrived | 107 | 182 | 822 |

500 moved to a better grade, 93 to a worse one, 1,209 kept their grade.

## Tree after the re-judge

`python3 tools/review/blind.py report --against 6f936168a8`:

| category | judged | natural | minor | contrived | natural share |
|---|---|---|---|---|---|
| **tree** | 11512 | 6612 (+312) | 2909 (-111) | 1991 (-201) | 57.4% |
| bosses | 1353 | 694 (+20) | 391 (+6) | 268 (-26) | 51.3% |
| effects | 1481 | 921 (+60) | 341 (-19) | 219 (-41) | 62.2% |
| engine | 397 | 284 | 82 | 31 | 71.5% |
| link | 843 | 478 | 193 | 172 | 56.7% |
| minigames | 164 | 96 | 37 | 31 | 58.5% |
| monsters | 1576 | 660 (+77) | 418 (-57) | 498 (-20) | 41.9% |
| npc | 431 | 232 (+10) | 72 (-13) | 127 (+3) | 53.8% |
| objects | 1061 | 689 (+82) | 263 (-8) | 109 (-74) | 64.9% |
| player | 774 | 467 | 217 | 90 | 60.3% |
| scene | 975 | 557 (+63) | 252 (-20) | 166 (-43) | 57.1% |
| script | 232 | 149 | 66 | 17 | 64.2% |
| system | 355 | 190 | 124 | 41 | 53.5% |
| ui | 1870 | 1195 | 453 | 222 | 63.9% |

Queue (not natural): 4,900 functions (was 5,212).

Caveats as in the first pass: one Sonnet pass per function (about one verdict in ten moves on a
re-read), and roughly 5% of evidence quotes are paraphrased rather than exact. Two long functions in
chunk c0009 were judged from their first ~120 lines.
