# When an optional call changes register allocation

Tags: #compiler #matching #scope #tooling #otenko 081CFDA4 081D07D8

A call can need **one more non-emitting instruction** in local allocation
than it appears to need in the ROM. This closed Otenko's projected idle
entry and consolidated projection in the adjacent movement routine.

## Current source and a one-line control

Entry sets `DISPLAY_SPRITE_SCREEN_SPACE`. Both movement paths keep the
existing mode. The helper tests that bit in an unsigned halfword instead
of treating a positive number as a flag. The call takes a full word. The
test never interprets bit 15 as a sign, and passes only the bit it owns.

To test the effect of widening just the input to the guard, substitute
`header.replace("u16 displayFlags", "u32 displayFlags")` in the exercise
below on the current tree. In the wider version the bit test disappears
too early. The allocator gives p27 (the projection) 6/48 and p40 (zero)
7/58. The priority gap is 87. In the current source, jump 27 skips the
call at 32. CSE1 removes that jump, but use 187 stays. That adds one
instruction to the projection's live range and reduces its priority to
2,400. The zero wins at 2,413. The two interventions confirm the cause.
Adding one use to the wide version matches all 140 bytes. Removing it
from the current version produces the same 12 wrong bytes as the wide
one. A direct call with no guard also reproduces those 12 differences.

The two stores of the actor's height are present on the cartridge. The
second reloads the actor's y coordinate before the ground effect starts.
The reason for doing that twice is unknown.

## Original experiment at 418da2c36e

Use a prepared checkout with the ROM, the Scope compiler rebuilt from the
current patch, and the two projection changes in `281cd44b44` and
`418da2c36e`. This creates a private copy of the real entry. All executable
source is unchanged. Only the formal argument type of the shared inline
changes from signed to unsigned halfword.

```sh
P=build/venv/bin/python
S=tools/scope/scope.py
F=Otenko_EnterProjectedIdle
SRC=src/npc/otenko/$F.c
$P - <<'PY'
from pathlib import Path
entry = Path("src/npc/otenko/Otenko_EnterProjectedIdle.c").read_text()
header = Path("include/npc/otenko/otenko_projection.h").read_text()
bad = header.replace("s16 displayFlags", "u16 displayFlags")
assert bad != header
Path("build/otenko-unsigned.c").write_text(
    entry.replace('#include "npc/otenko/otenko_projection.h"', bad))
PY
$P "$S" build/otenko-unsigned.c "$F" inverse
$P "$S" build/otenko-unsigned.c "$F" inverse --against "$SRC"
$P tools/check.py --match-only "$SRC"
$P tools/check.py --match-only src/npc/otenko/Otenko_UpdateProjectedMove.c
```

The first command finds 12 register differences with shape zero. In
block 0, projection gets r4 at priority 2500 (6 references in 48 slots).
The zero gets r5 at 2413 (7 in 58). The ROM wants the reverse. Raising
the zero's priority by 88 recovers all 140 bytes. More useful is the
prediction that adding one instruction **after DisplayAnimation_SetFlags**
would lengthen only projection. That makes 6/50, priority 2400, which
loses to 2413 by 13. No reference counts have to change.

The independent reference run finds a specific guard and checks both
directions. In the signed version, jump 24 skips call 32, targeting label
33. Block identification inserts UID 187, `(use (const_int 0))`, between the
call and label. CSE1 removes the conditional and label. The use remains
through local allocation, reload and machine reorganization, taking two
local slots but emitting nothing. The unsigned version has no guard branch
even in the first RTL dump. The original `0x10` argument is already a
literal in CSE1 in the exact version. An experiment folding a constant
late can reproduce the same register order, but cannot explain this source.

`AGBCC_CALL_USE=+FUNCTION:CALLEE` inserts that USE after CSE2.
`AGBCC_CALL_USE=-FUNCTION:CALLEE` removes it. Each requires a unique
direct call in that function. The model demands an exclusive lifetime
interval, strict crossing, reciprocal ROM demands, a fresh compiler
marker, both resulting spans and both actual hard assignments. Inserting
in the unsigned control matches the ROM. Removing from the signed version
reproduces the unsigned draft byte for byte. The comparison maps owners by
ROM instruction address and operand index because pseudo IDs can change.
On this pair it skips speculative copy and argument trials after proof.

On one uncached run (`SCOPE_REUSE=0 SCOPE_STATS=1`, timing the full CLI),
the standalone command took 0.32 s, one dump compile and six plain compiles.
The paired proof took 0.42 s, two dump compiles and five plain. Both counts
include checking that debug information does not change the bytes. The
frozen grouping benchmark still finds exact diagnostic replays for all
16 controls. This adds one plain compile on Otenko, for 16 dump and 53
plain compiles total with reuse off (6.96 s), zero dump and 34 plain
warm (5.47 s).

## From the call to ordinary C

1. Start with the command without a reference. If the USE control works,
   inspect neighboring functions with the same operations. Here entry sets
   screen-space mode and converts a point. Both projected movement paths
   convert points without changing the display. Their two copies of the
   same x, z, y, height conversion identify the common operation.
2. Look for a real reason one path makes the call and another skips it.
   The shared preparation accepts display flags, returning the actor's
   projection. Entry passes `DISPLAY_SPRITE_SCREEN_SPACE`. The destination
   and interpolated movement paths pass zero. A separate typed operation
   converts either point. The display call must precede computing the
   address of the actor's body position. Passing that position into a
   combined helper moved the address before the call and lost 37/37.
3. Check earlier and later snapshots. If the guard already disappeared by
   expansion, inspect the formal's width and signedness. A narrow signed
   parameter can preserve the sign test into jump optimization. Here the
   signed halfword can represent the documented display masks. Signed byte
   also works for these calls, but would exclude the high phase masks.
   There is no unique source inference from machine code alone.
4. Falsify the explanation. Dropping the guard leaves 12/12 in entry and
   adds two calls in movement (82/98 differences). A nonzero test in place
   of a positive test also works for the actual arguments. Signed word or
   unsigned halfword or byte fails with the original sign test. Moving the projection address
   after the call leaves 28/28. Removing the second height write leaves
   12/6. Movement alone also works with direct projection pointers. The
   shared preparation keeps the mode choice explicit across all three
   paths. No fabricated guard or one-field argument holder belongs in a
   one-caller function merely because a diagnostic gets exact bytes.
5. Recheck stock and read both callers. Movement at 081CFDA4 matches
   520/520 bytes and entry at 081D07D8 matches 140/140. Full per-file
   concessions including the new header went from one grouping error
   and one literal-local warning to zero of each.

## Scope of the observation

The insertion comes from `find_basic_blocks` in `gcc/flow.c`, around
line 355 in this compiler. It prevents a normal call at a block boundary
from looking like a call with an abnormal edge. The mechanism is rare.
Across the 14 non-player translation units in this checkout mentioning
`DisplayAnimation_SetFlags` or `GroundEffect_Initialize`, the jump dumps
contained 738 calls and 120 uses of constant zero in 213 functions. Only
this entry had a single forward guard over a direct call, with that guard
and its target label removed by CSE1 and the call and adjacent USE still
present at local allocation. A USE by itself does not establish this
history. Treat the source suggestion as provisional without that trace.
