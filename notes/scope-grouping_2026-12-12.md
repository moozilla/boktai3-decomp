# A frozen test of register and CSE diagnostics

Tags: #compiler #matching #scope #tooling 08010514 0804373C 08059AC4 08070FA8 081BD854 081D07D8 081E9E44 0821A184 082210B8

In a prepared checkout with the ROM, git history including `3b1f5b12fc` and the
diagnostic compiler from `tools/scope/build_agbcc.sh`, run

```sh
build/venv/bin/python tools/scope/grouping_benchmark.py --compare
```

The driver reads that revision's C and project headers from git. It keeps the
current symbols, generated files and tools. It checks all nine originals against
the ROM first. Look under `build/scope/grouping-dec12` for inputs, logs and
reports. Each timing starts a new CLI process. The totals exclude fixture
generation and checking the unchanged originals. Omit `--compare` for one run
without product reuse.

## What it tests

Freeze every unexcused grouping-loop site outside player code at that revision.
Remove the `do` and `while (0);` while preserving the braces, text and line
numbers of the contents. There are 14 individual sites and two additional
controls removing every grouping loop in a function. Four loops nest on the
same expression in BatFlock. Treat the 16 controls as nine related functions,
not 16 independent samples. Some informed the development of these tools.

| Function | Controls | Exact diagnostic after removing all loops |
|---|---:|---|
| BatFlockBat_Wander | 5 | One priority change rotates multiple global values |
| ContactActor_UpdateRetreat | 4 | Two disjoint swaps |
| PileDriverRig_TickRise | 1 | One branch across both CSE passes |
| SceneActorRegistry_UpdateActors | 1 | The local three-quantity hand sort |
| DarkLoan_CreateHiddenDisplay | 1 | Priority |
| Otenko_EnterProjectedIdle | 1 | Priority, earlier add copy, or late argument folding |
| TutorialOtenko_ConfigureInteractionChildFromScript | 1 | Priority |
| ResourceRegistry_AllocateEntry | 1 | Priority |
| Random_InitValueTable | 1 | Priority |

At `0a97801b94` the first pass found exact diagnostic bytes in 14/16 controls,
including 7/9 with all loops removed. ContactActor and PileDriver both failed.
The two analyses below extend that to 16/16. None of these reports proposes a
verified replacement C edit. In particular, a changed priority can be sufficient
for identical bytes even if no ordinary C can directly change that priority.
Use the report to isolate the next source question. Recheck the whole unit with
the stock compiler before accepting a change.

## Two failures and how to reproduce the new evidence

```sh
D=build/scope/grouping-dec12
F=ContactActor_UpdateRetreat
build/venv/bin/python tools/scope/scope.py "$D/$F-14-58-63.c" "$F" inverse
F=PileDriverRig_TickRise
build/venv/bin/python tools/scope/scope.py "$D/$F-26.c" "$F" inverse
```

ContactActor had 60 differing bytes. Promoting p41 (random) by 3244 beats
p23 (slot) 5971 to 5970 and corrects 56 bytes. Promoting p150 (127) by 1
breaks the block 15 tie with p149 and corrects the other four. Check every
changed byte against the ROM and reject any collateral change. Require
distinct owners, disjoint byte sets, and complete coverage before trying one
combined replay. Verify priorities, hard registers and global sort order in
that replay. Here both swaps occur and all 788 bytes match.

In PileDriver the two comparisons are `if ((u16)frame > 15)` and
`if ((u16)frame > 7)`. After jump optimization, UID 197 computes p100 for
the second comparison. CSE1 deletes it and substitutes p50 from UID 67
in comparison 199. The ROM repeats the earlier shift immediately before
that comparison. Match the surviving instruction, its changed operand,
the vanished and retained definitions, and the repeated instruction shape.
Only one traversed forward jump separates these definitions. Suppressing
jump 70 to label 192 in either CSE pass alone leaves 78 differing bytes.
Suppressing it in both gives all 224 bytes. The replay uses `-g` because
jump UIDs depend on line notes. Inverse rejects a baseline where debug
and ordinary compilation disagree. The script does not apply these controls
to any game build.

## Measurements

On one run the three sets of 16 inverse reports were byte-identical.
Numbers include subprocess startup and I/O. Reuse includes on-disk products.
A prefix server may already be available in any run.

| Products | Total s | Median s | Full compiles | Byte-only compiles | Assemblies |
|---|---:|---:|---:|---:|---:|
| Off | 7.292 | 0.438 | 16 | 51 | 67 |
| Enabled | 6.773 | 0.388 | 16 | 51 | 52 |
| Warm | 5.681 | 0.335 | 0 | 32 | 20 |

On the four controls below I also measured `probe` and `inverse` separately
with `SCOPE_REUSE=0 SCOPE_STATS=1`. Each column shows wall seconds and
full + byte-only compiles. Probe additionally ran one trace in each case.
It examines different decisions and already found the right PileDriver
branch. Use it when the more specific evidence needed by inverse is absent.

| Control | probe | inverse |
|---|---|---|
| PileDriver 26 | 0.480, 2 + 7 | 0.384, 1 + 4 |
| ContactActor 14/58/63 | 1.178, 2 + 25 | 0.580, 1 + 7 |
| DarkLoan 726 | 0.640, 2 + 4 | 0.418, 1 + 2 |
| Otenko 32 | 0.495, 2 + 4 | 0.366, 1 + 5 |
