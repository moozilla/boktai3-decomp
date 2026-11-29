# Blind re-judge after naturalize batch 5 (2026-11-29)

Integration PR 1092 (a pass over blind-`minor` rows) landed after `notes/review/blind.tsv` was last
updated. `blind.py chunks 80` found 426 functions whose text hash had changed; none were added or
removed. Each was re-judged by a fresh blind Sonnet reviewer exactly as before (rubric and C only;
6 chunks, two per reviewer, one reviewer at a time). About 0.64M reviewer tokens.

## Old verdict -> new verdict (the 426 re-judged functions)

| old \ new | natural | minor | contrived |
|---|---|---|---|
| natural | 35 | 3 | 1 |
| minor | 251 | 99 | 4 |
| contrived | 0 | 3 | 30 |

**Minor -> natural rate for this batch: 251 of 354 previously-minor functions (70.9%)**; 99 (28.0%)
stayed minor and 4 (1.1%) became contrived. The other 72 changed functions (previously natural or
contrived, touched incidentally) mostly kept their grade: 4 got worse and 3 improved.

## Tree after the re-judge

`python3 tools/review/blind.py report --against 05933d0cce`:

| category | judged | natural | minor | contrived | natural share |
|---|---|---|---|---|---|
| **tree** | 11512 | 6859 (+247) | 2660 (-249) | 1993 (+2) | 59.6% |
| bosses | 1353 | 697 (+3) | 388 (-3) | 268 | 51.5% |
| effects | 1481 | 979 (+58) | 282 (-59) | 220 (+1) | 66.1% |
| engine | 397 | 284 | 82 | 31 | 71.5% |
| link | 843 | 495 (+17) | 176 (-17) | 172 | 58.7% |
| minigames | 164 | 96 | 37 | 31 | 58.5% |
| monsters | 1576 | 724 (+64) | 353 (-65) | 499 (+1) | 45.9% |
| npc | 431 | 232 | 72 | 127 | 53.8% |
| objects | 1061 | 736 (+47) | 216 (-47) | 109 | 69.4% |
| player | 774 | 472 (+5) | 212 (-5) | 90 | 61.0% |
| scene | 975 | 564 (+7) | 245 (-7) | 166 | 57.8% |
| script | 232 | 149 | 66 | 17 | 64.2% |
| system | 355 | 199 (+9) | 115 (-9) | 41 | 56.1% |
| ui | 1870 | 1232 (+37) | 416 (-37) | 222 | 65.9% |

Queue (not natural): 4,653 functions (was 4,900).

Caveats as before: one Sonnet pass per function (about one verdict in ten moves on a re-read).
About 2% of evidence quotes did not match the source exactly.
