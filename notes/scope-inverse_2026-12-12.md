# Reading a field address or register rotation back into C

Tags: #matching #compiler #scope #tooling 08096D38 080BB61C 081E9E44 08233CAC

Use `build/venv/bin/python -m tools.scope.scope FILE.c FUNC inverse` from the
repository root. The diagnostic compiler is built with
`tools/scope/build_agbcc.sh`. It has no role in the stock ROM build. Supply
`--against EXACT.c` to compare allocation evidence with an already matching
form. An exact diagnostic experiment still needs the ordinary stock check.

## Tutorial Otenko at 081E9E44

A real failure with a short reproducer in the matching translation unit.
The two locals start with

```c
struct ScriptInteractionChild *slot = &controller->script.children[i];
struct InteractionChildHandler *handler = &slot->handler;
```

Make just one edit to the assignment of orientation, leaving both tests alone.

```sh
p=build/venv/bin/python
src=src/ui/title/tutorial_otenko.c
f=TutorialOtenko_ConfigureInteractionChildFromScript
sed 's/slot->handler.orientation = /handler->orientation = /' "$src" > build/tutorial-field.c
"$p" -m tools.scope.scope build/tutorial-field.c "$f" inverse
"$p" -m tools.scope.scope "$src" "$f" pre
"$p" -m tools.scope.scope "$src" "$f" AGBCC_NOPRE=1
```

| Use | Failing draft | Exact C |
|---|---|---|
| Store the result of `Script_GetKeywordValue('r', 0)` | `handler->orientation` | `slot->handler.orientation` |
| First test after the position branches | `if (slot->handler.orientation)` | `if (slot->handler.orientation)` |
| Heading selection | `if (!handler->orientation)` | `if (!handler->orientation)` |

The store appears identical in the final Thumb code. The useful difference is
at 081EA056, the **first read**. The draft loads `[r7, #6]`. The ROM loads
`[r1]` just after copying r8 to r1. Which occurrence needs changing is a
question for earlier passes.

1. Expansion identifies `handler` as p32 = p28 + 172. Six fits a Thumb byte
   load. The same field at slot + 178 needs an address addition. The draft
   store already has a `MEM(handler+6)` at CSE. Only the test adds 178.
2. In the exact source both UID 813 and UID 977 compute slot + 178 at CSE.
   GCSE's partial redundancy elimination (PRE) replaces 977. Expression 87
   gets p818, with UID 1647 inserted just after `Script_SeekToKeyword('R')`
   before the branch. The new short live range matters far beyond that test.
3. p818 at 4 weighted references in 27 instructions has priority 2962.
   It takes r8 ahead of the world pointer at 17/265, priority 2566.
   `AGBCC_PRI=818:-396` still matches at the tie. One further point loses.
   The long-lived orientation induction variable itself has only 7/213,
   priority 657.
4. The exact function is 892 bytes. Suppressing PRE 1 alone on this C
   reproduces **all 888 bytes** of the failed draft, including its register
   allocation. Both failures have 35 ROM and 33 draft rows differing, shape
   36. The SHA-256 prefixes are `88e034d56c18ea1` for the match and
   `a7198d376766865` for the two failed versions.

Changing **only** the first test to `if (handler->orientation)` in the
matching source gives the same failure bytes. The source-directed answer
from `inverse` changes accordingly. As a negative control, using the long
form in the heading test too gives 110/109 differences. Undoing only that
edit matches. Turning off PRE 2 alone in this third draft does **not**
recover the ROM. A changed PRE event by itself is weak evidence.

The original manual cursors became a typed child loop with standard state
and callback helpers. A final empty counting loop is visible as the ROM
countdown at 081EA178 through 081EA184. The full stock unit matched 30,356
text bytes plus 8 of rodata and 140 of data. Lint changed from 3 errors
and 34 warnings to 0 errors and 30 warnings.

### Why the last script writes use the array index again

The indexed completion and start script stores materialize controller +
192 and controller + 196 at PRE. They also matter for the earlier decision
in loop.c that recognizes an induction step of 220 bytes.

| One change to the exact C | ROM/draft differences | Observation |
|---|---|---|
| Both completion stores via slot | 188/197 | No 220-byte stride roots |
| Both start stores via slot | 188/201 | No 220-byte stride roots |
| Variant via slot | 17/16 | Six stride roots remain |
| Sprite flags via slot | 84/88 | Eight roots including +44 in place of world +100 |
| All four via slot | 204/188 | No 220-byte stride roots |
| Use a local children array base | 108/75 | The controller-relative formulas change |
| Region accesses via handler | 114/97 | Loses the slot + 184 PRE and two roots |

`scope.py FILE.c FUNC hoist` shows the first multiplier, UID 50 in loop
39. The indexed version combines six equal constants. Threshold × savings
× lifetime is 13 × 6 × 6 = 468, above 431 instructions. Either pair
through slot costs two uses. The test becomes 13 × 4 × 4 = 208, below
425. `AGBCC_MOVE=50:39` forces just that motion and leaves 30/22 and
12/8 differences respectively. The remaining PRE address calculations
still matter. In the exact version the seven induction roots in creation
order have controller offsets 0, 0xD8, 0x64, 0xCE, 0x1C, 0xCD, 0xC8.
The assignment of option can use either spelling. The source keeps the
same spelling as orientation directly above.

To reproduce a larger failure in a single command after preparing the
draft, change the four scalar script stores together. Keep the variant
and sprite accesses indexed.

```sh
src=src/ui/title/tutorial_otenko.c
f=TutorialOtenko_ConfigureInteractionChildFromScript
sed -E 's/controller->script\.children\[i\]\.(completionScript|startScript)/slot->\1/g' "$src" > build/tutorial-stride.c
build/venv/bin/python -m tools.scope.scope build/tutorial-stride.c "$f" inverse
```

This version loses 203/193 rows. The ROM has four more small immediate
adds of 220 and the draft multiplies the loop index by 220. The first
motion test merges two constants (13 × 2 × 2 < 419). It needs at least four more single-use
copies. The four scalar stores through `slot` supply exactly that many
when spelled with the original indexed expression. Scope confirms the
new merged UIDs at all four statements, the actual first-pass decision,
the PRE addresses, seven self-adds by 220 in the local allocation dump
and the 892 bytes in both compiles. Forcing the motion alone still leaves
129/110 differences. Changing every access to use `slot` instead leaves
no indexed sibling to support this inference, so scope declines it.

## An independent halfword case at 08233CAC

```sh
src=src/objects/solar_bomb/SolarBomb_UpdateCountdown.c
sed 's/bomb->source.y/source->y/g' "$src" > build/solar-field.c
build/venv/bin/python -m tools.scope.scope build/solar-field.c SolarBomb_UpdateCountdown inverse
```

This edit loses 13/11 rows. The ROM uses `ldrh r0, [r2]` where the draft
loads `[r5, #2]`. The outer offset 102 exceeds the immediate range of
a Thumb halfword load. Using `bomb->source.y` for the two comparisons,
decrement and clamp matches all 944 bytes. The instruction that read the
second comparison has already disappeared by CSE. Expansion preserves
the useful source evidence. Five additions become one at CSE, UID 504,
feeding accesses 506, 544, 563 and 589 through p226. This case needs no
PRE event. Changing the other three sites and missing that comparison
still leaves 5/7 differences.

The detector requires a uniquely defined member pointer, a close
unambiguous load pair and compatible memory operands in expanded RTL.
It checks that preprocessing the private edited file changes only the
intended expressions. It only presents an answer after the entire
function matches in both plain and debug code. Ambiguous or partial
results leave the normal register investigation in place.

## Skeleton at 080BB61C

The plain unwrapped version had 26/26 differences, shape zero. The actor,
offset destination, angle and speed got r4/r5/r6/r7. They needed
r5/r6/r7/r4. Raising speed's global priority by 2587 was enough to
match, but the source that matches actually **lowers** speed priority
from 1200 to 1153.

The draft had captured the random origin across two draws. The value at
0x0403B714 is the sum of the heap head and the table region at 0x0203B000.
In the RAM inventory this is the unique pair of EWRAM symbol starts with
that sum. The random table begins 0x400 into the region. Re-evaluating
the typed table base for each random sample makes the first temporary
local to a block.

```c
SceneActor_SetChargeOffset(actor->base.body.direction, &actor->base.secondaryMotion,
                           (Random_NextSample() & 0xF) + 0x1C);
actor->base.secondaryMotion.y = (Random_NextSample() & 0x1F) + 0x18;
```

On the exact source, `inverse` shows the unforced eviction. Local p101
takes r4, then global speed p125 can displace it. The actual density
comparison is 2/60 < 3/26. The allocator's global priority includes a
logarithmic factor and the eviction test uses plain density. The tool
checks both comparisons separately. A provisional local trial has to show
the requested occupant, the comparison, the actual eviction and the exact
bytes before it counts as successful. Holding a single shared table pointer
instead gave 36/32 differences. The stock unit matched 31,956 text bytes
and 64 data bytes with the private polar helper removed.


## Ghost at 08096D38

A single value can cross two competitors in one source edit. Use the older
Ghost and its macros to keep this control reproducible after cleanup. The
current tree must supply `engine/math/random.h`, the ROM and Scope's
diagnostic compiler. No matching source is passed to the analysis.

```sh
{
    echo '#include "engine/math/random.h"'
    git show 3b1f5b12fc:include/monsters/ghost.h
    git show 3b1f5b12fc:src/monsters/ghost.c |
        sed -e '1d' -e 's/Ghost_NextRandom()/Random_NextSample()/g' \
            -e 's/Ghost_NextMotionRandom()/Random_NextSample()/g'
} > build/priority-cycle.c
SCOPE_STATS=1 /usr/bin/time -p build/venv/bin/python tools/scope/scope.py \
    build/priority-cycle.c Ghost_AdvanceApproachRoute inverse
```

The draft has 152 ROM and 156 draft rows different. The operand demands
contain a cycle among three mutually conflicting global values. The order
of registers in this case comes from the allocator itself. The last value
evicts an earlier local in r5.

| Value | References / live | Priority | Draft | ROM |
| --- | ---: | ---: | --- | --- |
| p141, output position | 8 / 38 | 6315 | r6 | r5 |
| p22, actor | 56 / 491 | 5702 | r7 | r6 |
| p142, angle | 5 / 28 | 3571 | r5 | r7 |

Raising p22 above p141 leaves 17 bytes wrong. Raising p142 above p22
independently misses by 830 bytes. Reading the entire cycle instead gives
one change. The output position should sort after both other values.

| Diagnostic adjustment to p141 | Observed order | Byte differences |
| ---: | --- | ---: |
| −613, tie with actor | actor, output, angle | 17 |
| −614 | actor, output, angle | 17 |
| −2744, tie with angle | actor, output, angle | 17 |
| −2745 | actor, angle, output | 0 |

`flow.c` records one definition of the pointer and uses at 319, 349, 413
with weights 2, 3, 2. The wrappers are one-shot loops. C's plain stores
would give 4 / 38 and priority 2105, below both competitors. The tool
recognizes the stores in the preprocessed text, checks the nesting against
the weights and tries one edit across the three affected lines.

```c
out->x = x;
out->y = zero;
/* Retain the existing z computation here. */
out->z = z;
```

The second trace finds the unique global with the same source references
and confirms 4 / 38, priority 2105, r5. All 1396 function bytes match with
and without debug information. The timed command took 1.34 s with
`SCOPE_REUSE=0`, 1.32 s on the first enabled run and 0.86 s on repeat.
The first run used two full traces and seven byte compiles, including four
controlled replays. Header extraction is outside these times.

The stock `tools/check.py` whole-file check on this deliberately partial
migration also agrees on [08096D38, 080972AC). **The unit still fails.**
Its first difference is the relocation at 080972B8, with four more starting
at 0809958C, 080997F4, 08099A54 and 0809AA00. That is 15 bytes outside
the function. Follow the constant-pool and placement evidence before
landing any change. An allocator proof cannot certify neighboring data.
