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

# Blind re-judge after naturalize batch 6 (2026-11-29)

Integration PR 1094 landed after the table above. `blind.py chunks 80` found 357 functions whose text
hash had changed; none were added or removed. Each was re-judged by a fresh blind Sonnet reviewer as
before (rubric and C only; 5 chunks over two reviewers, one at a time). About 0.45M reviewer tokens.

## Old verdict -> new verdict (the 357 re-judged functions)

| old \ new | natural | minor | contrived |
|---|---|---|---|
| natural | 55 | 3 | 0 |
| minor | 146 | 92 | 21 |
| contrived | 1 | 6 | 33 |

**Minor -> natural rate for this batch: 146 of 259 previously-minor functions (56.4%)**; 92 (35.5%)
stayed minor and 21 (8.1%) became contrived. Of the other 98 changed functions, 3 natural became
minor and 7 contrived improved.

## Tree after the re-judge

`python3 tools/review/blind.py report --against 66909f941e`:

| category | judged | natural | minor | contrived | natural share |
|---|---|---|---|---|---|
| **tree** | 11512 | 7003 (+144) | 2502 (-158) | 2007 (+14) | 60.8% |
| bosses | 1353 | 724 (+27) | 351 (-37) | 278 (+10) | 53.5% |
| effects | 1481 | 983 (+4) | 278 (-4) | 220 | 66.4% |
| engine | 397 | 284 | 80 (-2) | 33 (+2) | 71.5% |
| link | 843 | 495 | 176 | 172 | 58.7% |
| minigames | 164 | 96 | 37 | 31 | 58.5% |
| monsters | 1576 | 724 | 352 (-1) | 500 (+1) | 45.9% |
| npc | 431 | 232 | 72 | 127 | 53.8% |
| objects | 1061 | 736 | 216 | 109 | 69.4% |
| player | 774 | 472 | 212 | 90 | 61.0% |
| scene | 975 | 563 (-1) | 246 (+1) | 166 | 57.7% |
| script | 232 | 149 | 66 | 17 | 64.2% |
| system | 355 | 200 (+1) | 115 | 40 (-1) | 56.3% |
| ui | 1870 | 1345 (+113) | 301 (-115) | 224 (+2) | 71.9% |

Queue (not natural): 4,509 functions (was 4,653). About 2% of evidence quotes did not match the source
exactly.

# Blind re-judge after naturalize batch 7 (2026-11-29)

Integration PR 1096 landed after the table above. `blind.py chunks 80` found 317 functions whose text
hash had changed; none were added or removed. Each was re-judged by a fresh blind Sonnet reviewer as
before (rubric and C only; 4 chunks over two reviewers, one at a time). About 0.46M reviewer tokens.

## Old verdict -> new verdict (the 317 re-judged functions)

| old \ new | natural | minor | contrived |
|---|---|---|---|
| natural | 68 | 9 | 0 |
| minor | 134 | 58 | 6 |
| contrived | 4 | 12 | 26 |

**Minor -> natural rate for this batch: 134 of 198 previously-minor functions (67.7%)**; 58 (29.3%)
stayed minor and 6 (3.0%) became contrived. Of the other 119 changed functions, 9 natural became
minor and 16 contrived improved.

## Tree after the re-judge

`python3 tools/review/blind.py report --against 386e081d44`:

| category | judged | natural | minor | contrived | natural share |
|---|---|---|---|---|---|
| **tree** | 11512 | 7132 (+129) | 2383 (-119) | 1997 (-10) | 62.0% |
| bosses | 1353 | 740 (+16) | 338 (-13) | 275 (-3) | 54.7% |
| effects | 1481 | 1004 (+21) | 257 (-21) | 220 | 67.8% |
| engine | 397 | 284 | 80 | 33 | 71.5% |
| link | 843 | 496 (+1) | 175 (-1) | 172 | 58.8% |
| minigames | 164 | 96 | 38 (+1) | 30 (-1) | 58.5% |
| monsters | 1576 | 733 (+9) | 345 (-7) | 498 (-2) | 46.5% |
| npc | 431 | 233 (+1) | 72 | 126 (-1) | 54.1% |
| objects | 1061 | 736 | 216 | 109 | 69.4% |
| player | 774 | 507 (+35) | 180 (-32) | 87 (-3) | 65.5% |
| scene | 975 | 610 (+47) | 199 (-47) | 166 | 62.6% |
| script | 232 | 149 | 66 | 17 | 64.2% |
| system | 355 | 200 | 115 | 40 | 56.3% |
| ui | 1870 | 1344 (-1) | 302 (+1) | 224 | 71.9% |

Queue (not natural): 4,380 functions (was 4,509). About 5% of evidence quotes did not match the source
exactly. One reviewer ran two shell commands against its brief (a row count and a fix-up adding the
empty evidence field to natural rows); it read nothing outside its list.

# Blind re-judge after naturalize batch 8 (2026-11-29)

Integration PR 1098 landed after the table above. `blind.py chunks 80` found 293 functions whose text
hash had changed; none were added or removed. Each was re-judged by a fresh blind Sonnet reviewer as
before (rubric and C only; 4 chunks over two reviewers, one at a time). About 0.46M reviewer tokens.

## Old verdict -> new verdict (the 293 re-judged functions)

| old \ new | natural | minor | contrived |
|---|---|---|---|
| natural | 39 | 7 | 0 |
| minor | 96 | 72 | 2 |
| contrived | 1 | 14 | 62 |

**Minor -> natural rate for this batch: 96 of 170 previously-minor functions (56.5%)**; 72 (42.4%)
stayed minor and 2 (1.2%) became contrived. Of the other 123 changed functions, 7 natural became
minor and 15 contrived improved.

## Tree after the re-judge

`python3 tools/review/blind.py report --against b261cbfeaf`:

| category | judged | natural | minor | contrived | natural share |
|---|---|---|---|---|---|
| **tree** | 11512 | 7222 (+90) | 2306 (-77) | 1984 (-13) | 62.7% |
| bosses | 1353 | 740 | 338 | 275 | 54.7% |
| effects | 1481 | 1004 | 257 | 220 | 67.8% |
| engine | 397 | 284 | 80 | 33 | 71.5% |
| link | 843 | 554 (+58) | 124 (-51) | 165 (-7) | 65.7% |
| minigames | 164 | 96 | 38 | 30 | 58.5% |
| monsters | 1576 | 733 | 343 (-2) | 500 (+2) | 46.5% |
| npc | 431 | 233 | 72 | 126 | 54.1% |
| objects | 1061 | 736 | 216 | 109 | 69.4% |
| player | 774 | 508 (+1) | 180 | 86 (-1) | 65.6% |
| scene | 975 | 610 | 199 | 166 | 62.6% |
| script | 232 | 150 (+1) | 65 (-1) | 17 | 64.7% |
| system | 355 | 228 (+28) | 90 (-25) | 37 (-3) | 64.2% |
| ui | 1870 | 1346 (+2) | 304 (+2) | 220 (-4) | 72.0% |

Queue (not natural): 4,290 functions (was 4,380). About 9% of evidence quotes did not match the source
exactly. One reviewer ran a row-count command against its brief; it read nothing outside its list.
