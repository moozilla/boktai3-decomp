# Why a normal registry loop can emit the original bytes

Tags: #scene-actors #matching #compiler #concessions 08070FA8 SceneActorRegistry_UpdateActors 08081C98 SceneActorReaction_UpdateTimedBurst

The registry walks a linked list. It saves the next node before destroying
and freeing an actor, or runs the update callback and checks the actor for
deactivation. An actor can emit three contact parts on deactivation. The
palette check follows the update even when the actor fails the deactivation
test. That gives us two loops, one over actors and a smaller one over parts.

The [previous match](registry-callback-updater_2026-11-01.md) used a jump
back to a label, a one-trip loop around the game-state load and a pointer
shared between fields of different widths. Each reproduced an observable
compiler decision. Removing them independently disrupted different parts
of the function. The new [registry loop](../src/scene/actor/registry/SceneActorRegistry_UpdateActors.c)
uses the two loops above and the existing actor operations.

## Why the game-state load cares about the loop

The processor has only a few registers close at hand. When compiling the
test of `gGameState->flags868`, agbcc has to choose which of three temporary
values will get first choice. In order of appearance these are the address
of `gGameState`, the address of the flags field and the word being masked.
They generate the same instructions in both versions. The difference is
which register each instruction names.

| Source | Game slot | Field address | Word | First choice |
| --- | ---: | ---: | ---: | --- |
| Jump to a label, direct game-state read | 3000 | 10000 | 13333 | Word |
| `while (actor)`, direct game-state read | 12000 | 40000 | 40000 | Game slot |

These are allocation priorities. The compiler gives extra weight to uses in
loops it recognizes, and the scores round in steps. The steady-state actor
loop doubles each weighted use count. The last two scores tie. For exactly
three values the compiler tries to sort them by exchanging two pairs of
positions. It compares the *original* scores again even after moving the
values. With this tie the two exchanges of the first pair undo each other.
The game slot gets `r0`, just as in the ROM. See
[scope fact 38](../tools/scope/README.md) and the
[earlier tie experiment](review/residue/cx-a63-scene.tsv).

This predicts a sharp boundary. In the old direct-read version, lowering
the word's priority by 3333 fixes all seven register differences. Lowering
it by 3332 fails. In the new version increasing it by just one reproduces
all seven differences.

## Why changing the actor loop also changes the parts

The compiler tries to calculate a repeated expression once before a loop.
There are two possible places to do that here. The address of the temporary
space for parts belongs just before emitting the parts, after setting up the
counter. In an early rewrite using a real actor loop the compiler placed
the address before *all* actors. Keeping that address available across the
callbacks changed the registers and the stack slots in much of the routine.

We tested this by stopping the compiler from moving this one instruction
out of the outer loop only. It was still free to move it out of the inner
loop. That produced all 1,164 bytes. Blocking both movements could not
identify the decision. The diagnostic compiler can now distinguish the two
with `AGBCC_NOMOVE=instruction:loop`.

The source solution is to use the existing halfword motion test for the
contact bit and store the three random components directly into the packed
velocity. The [shared contact burst](../include/scene/actor/scene_actor_part_burst.h)
draws each sample through [the EWRAM table](ewram-layout_2026-12-12.md).
This gives the compiler two useful constants to lift before it considers
the address. Each successful move reduces its willingness to move another
value. Here are the decisions in order on the outer loop's first pass.

| Expression | Decision score | Loop size | Lifted |
| --- | ---: | ---: | --- |
| Contact bit `0x2000` | 13 × 4 × 15 = 780 | 494 | yes |
| Packed halfword mask `0xFFFF` | 10 × 1 × 59 = 590 | 494 | yes |
| Temporary space address | 7 × 1 × 60 = 420 | 494 | no |

The three factors are the current willingness to move, the estimated
saving and the length of time the value stays live. On the inner loop's
second pass the address scores 13 × 1 × 60 against 111. That puts it in
the ROM's position. The explicit horizontal mask, component temporaries,
byte casts and random table union can all go.

## Two addresses and a palette bank

Two exits from the deactivation checks still need the motion flags later.
The previous source saved their address twice. Passing a saved pointer
through the checks caused agbcc to track two different copies. Putting
the entire deactivation operation together and naming the actual actor in
each check lets the compiler calculate the same address on both paths. It
places the calculation at the two exits itself and keeps a single address
in `r10` across the particle loop. The hit-lock timer is now an ordinary
field assignment.

A second issue appeared when the old union stopped sharing the unrelated
motion and status addresses. A register that held a status address became
a preferred register for the actor and then for the palette bank loaded
through it. The allocator can pass a preference along a chain of loads
even when the values mean different things. It reserved `r2` for the
palette bank although the call eventually used `r1`. The earlier direction
test then lost `r2`.

The palette code needs a target bank in two cases. It applies the target
immediately when an auxiliary transition finishes, or starts a transition
to the target when changing direction. Giving both writes the same
`targetPalette` keeps the first one live alongside the actor. They have
to fit in separate registers, so the bank no longer inherits the actor's
preference. Both callers get the bank in `r1` and the direction test gets
`r2`. The two fields can use their own normal accessors.

## Verification

The stock compiler reproduced all 1,164 bytes at `08070FA8`. The shared
burst also matched both hit-reaction callers, including the 1,260 bytes
at `08081C98`. All 11 units including the burst header passed the stock
check and both host and wasm32 compile checks.

For a diagnostic replay at `873a792dc9`, `AGBCC_DUMPPRI` records the three
local values in block 20 as 104, 107 and 108. `AGBCC_PRI=108:+1` breaks the
tie. `AGBCC_LOOP_TRACE=1` records the three outer decisions as 620, 760
and 808 in loop 24. Forcing `AGBCC_MOVE=808:24` or suppressing
`AGBCC_NOMOVE=808:665` produces 1,172 bytes. The instruction numbers are
specific to this revision. None of these diagnostics is used in the build.
