# The pile driver rig's three hover outcomes

Tags: #objects #matching #compiler #concessions 08059AC4 PileDriverRig_TickRise 08059C48 PileDriverRig_TickHoverSelection

The [rise handler](../src/objects/pile_driver/PileDriverRig_TickRise.c)
advances a halfword counter, resets the position to its origin and checks
whether the rig can start hovering. On the sixteenth tick it sets the
height to 128 above the origin. There are three possible outcomes.

| Condition after advancing the counter | Result | Action |
| --- | --- | --- |
| Frame below 16 | Pending | Apply the rise profile |
| Frame 16 or later, mode set and at least one active subject | Started | Hover in state 2 |
| Frame 16 or later, either condition absent | Unavailable | Begin wandering in state 3 |

A failure and a pending result therefore need separate handling. The
[hover handler](../src/objects/pile_driver/PileDriverRig_TickHoverSelection.c)
can also begin wandering. Both callers randomize movement, set speed to
448, set the vertical timer to 96 and enter state 3.

## How the profile keeps both counter reads

At `08059AC4` the old match wrapped the last four calls and assignments
of the wandering path in a one-trip loop. A note left in the compiler's
intermediate code by the loop blocked an optimization. Without it, the
compiler follows the frame test directly to the rise profile. It sees it
already has the counter and its narrowed value, so it skips the second
narrowing and reuses the original load in both height formulas. This
shortens the function to 212 bytes. The ROM is 224 bytes.

The signed hover result solves two independent problems. First, all three
outcomes are known constants. The compiler sees that the failure test
`result < 0` and the pending test `result == HOVER_PENDING` both compare
against zero. It routes each terminal path straight to its destination.
Second, the early-frame branch still goes to the pending result when the
optimizer looks for repeated calculations. Only later does that last
dispatch disappear. At that point both profile arms already have their
own reads of the counter. The shipped code has the two tests and no
additional branch in the ROM.

Some controls make the distinction visible.

| Change | Stock bytes | Observed effect |
| --- | ---: | --- |
| Compare directly to the enum value −1 | 240 | The compiler cannot thread the comparison against −1 |
| Ordinary field expressions throughout the two height formulas | 240 | The address at offset `0x67E` is calculated again in both arms |
| `frame = ++rig->stateFrame` and read the field in both arms | 236 | Same extra calculations, also loses the second narrowing |
| Use that incremented frame throughout, as either u16 or u32 | 212 | Drops both field loads |
| Keep the counter pointer and the widened increment | 224 | Full byte match |

With the [scope compiler](../tools/scope/README.md) at source revision
`89cccda14d`, `CSE_PATH=1` shows jump 74 targeting label 122 on both
passes. The intermediate jump 133 from the pending result keeps the
following frame comparison separate until the second pass. The earlier
[first attempts](review/residue/cx-a63-objects.tsv) explain the problem
with a direct exit from the wandering action.

## Reachability checks

`PileDriver_WaitTetherDirectedState` starts state 1 independently of mode
and active subject count. `PileDriverRig_SetState` resets its counter.
`PileDriverRig_CheckContactTransition` leaves state 1 alone.
`PileDriver_CountActiveSubjects` counts subjects in state 4.

A native test used these last three functions and the rise handler with
stubs for sprite changes, presentation and randomized movement. Starting
in state 1 with zero elapsed frames, it advanced 16 ticks for all four
combinations of a zero or nonzero mode and an active or inactive subject.
The first 15 ticks stayed pending. Only the combination with both gates
open entered state 2. The others entered state 3. A separate pass over
all 65,536 starting counter values with the same four combinations checked
height, state, counter, movement parameters and call counts, including the
wrap to zero. Both tests passed with undefined-behavior checks enabled.

The production compiler matched 224 bytes for rise and 432 for hover.
All 55 translation units that include the rig header directly or indirectly
also passed the stock check and the host and wasm32 compile checks.
