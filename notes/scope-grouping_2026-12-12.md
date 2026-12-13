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

## A saved field need not beat the owner's priority

In the frozen DarkLoan 726 control, run inverse again after rebuilding the
diagnostic compiler. It now tests an alternative to adding weighted references.
The constructor stores the requested rate, then overwrites the same field on
invalid input with the result of a call. A reciprocal r4/r5 mismatch covers
13 instructions. Can the field address win without *any* additional weighted
references to it?

`AGBCC_TRYFIELD=P:FUNC` inserts one normal copy just before the fallback call
and addresses the last store via the new pseudo. The compiler still runs flow,
combine, local and global allocation and reload. In the equivalent direct form

```c
panel->rate = rate;
if (rate < 2 || rate > 9)
    panel->rate = DarkLoan_GetDefaultRate();
```

the baseline address is p32, the owner p26. With the split at call UID 71
the address changes from 3/9, one call, r5 to 3/7, no calls, r4. Its new
local copy p76 crosses the call, slots 2..8 of block 3. Local allocation
gives p76 r4. The owner changes from 12/40 to 12/41 and still wins the
global sort 8780 to 4285. But r4 is now occupied in its lifetime, so it
gets r5. Both ends of the copy got r4 and the ROM matches for all 148 B.
Wrong function and owner-pseudo controls both leave the initial 13/13.
With an explicit pointer to the field the address is p27, the call UID
58 and the new local p58. The same mechanism gives all 148 B.

A C local declared in the fallback before the call does **not** achieve
that effect. For `u16 *dest = field;` followed by the store through dest,
CSE1 records the new pseudo's last use at position 36 inside the current
range 0..37. In `cse.c:make_regs_eqv`, living longer than the old pseudo
(position 32) alone does not win. CSE retains the old representative and
eliminates the copy. Recomputing the field address in a separate inline
setter can force a local, but the two expressions use a register and a
constant offset respectively in CSE1. The extra add remains. These are
diagnostic controls, not solutions for the source.

The extra replay changed the benchmark count by one plain compile, all
on DarkLoan. In a second run, off, enabled and warm still reported 16/16
exact diagnostics, respectively 6.777, 6.606 and 5.386 s. Warm required
33 plain compiles, zero dump compiles.

## Locating the missing copy in CSE

After the split above, try this in the historical DarkLoan input. In
`DarkLoan_CreateHiddenDisplay`, keep the function-scope declaration
`u16 *rateField;`. Replace the complete grouping loop as follows.

```c
panel->rate = rate;
if (rate < 2 || rate > 9) {
    rateField = &panel->rate;
    *rateField = DarkLoan_GetDefaultRate();
}
```

With the historical fixture from the benchmark, copy
`build/scope/grouping-dec12/DarkLoan_CreateHiddenDisplay-original.c` to
`build/loan.c`, make that edit in the copy and run

```sh
SCOPE_STATS=1 SCOPE_REUSE=0 build/venv/bin/python tools/scope/scope.py \
    build/loan.c DarkLoan_CreateHiddenDisplay inverse
```

The direct second assignment through `panel->rate` formed the address at
UID 78 **after** the call at 71. Here it forms at 73 before the call at 76.
Both drafts still have 13 differing instructions. Look past the exact
priority and split replays to the first pass that removed this address.

| Attempt | CSE1 last / path end | CSE2 last / path end | Outcome |
|---|---|---|---|
| Stock | 44 / 44 | Copy gone | p33 spans the call |
| Extend only CSE1 | 44 / 44 | 35 / 35 | 13 bytes differ |
| Extend only CSE2 | 44 / 44 | Copy gone | No decision to change |
| Extend both | 44 / 44 | 35 / 35 | p27 local across call, 148 B exact |

`AGBCC_CSE_EXTEND=73:27:33:3:DarkLoan_CreateHiddenDisplay` changes only
the path-boundary check for that comparison between p27 and p33.
`make_regs_eqv` already sees the new pseudo used later than the current
representative. It additionally requires the first or last mention to
fall **strictly outside** the current CSE path. These numbers are insn
positions within each pass, not UIDs. Inspect the original `.jump` store
and the CSE trace for the same function. Do not carry pseudo numbers
from one compilation into the next. A fresh CLI run took 0.47 s with
one dump compile and six byte-only compiles. Wrong UID, pseudo, pass
mask or function left the original 13 differences.

Two falsification tests explain how to read this result.

* Adding `else rateField = 0;` to this test makes both decisions pass.
  CSE1 sees 48 > 46. CSE2 sees 38 > 36. Flow then deletes that other
  definition at UID 88. The surviving address copy at UID 73 reserves
  r4 across the call, as predicted, and reload coalesces it. The result
  matches, but the null assignment is dead and cannot land.
* Reusing the variable for a real later `rateField = &panel->displayMode;`
  and `*rateField = displayMode;` also clears both CSE boundaries. The
  later use survives flow, making p27 global again with 4 references in
  6 insns. There are now 18 ROM and 16 draft differences.

CSE queries the full pseudo's first and last mentions across multiple
definitions. Flow subsequently asks which of those definitions matter.
For another project, check for a genuinely shared destination, a caller
which uses the return value, or an address folded into a later operation.
Reject a source theory if the copy disappears before flow, if the second
use makes the destination global, or if it requires an unused assignment.
Treat the causal controls separately from clean source matches.
