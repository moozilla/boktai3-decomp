# Hresvelgr motion, burst order and the homing shot pool

Tags: #matching #compiler #scope #bosses #random #hresvelgr 0819B96C 0819BB18 0819C870 0819C8F8 0819CD60 0819E7F0 0819FE9C 081A0BC8 081A0EA4 081A0FF0 081A1244 081A14FC 081A1BE0 081A1D18 081A37BC 081A37E0 081A3828 081A388C 081A39E0 081A3D00 081A3D50 081A3D90 081A3DA8 081A3E48 081A3F04 081A3F84 081A3FDC 0824F760 08249498 Hresvelgr_PlayDefeatSequence Hresvelgr_UpdateBoundaryBarrage HresvelgrEffectPool_UpdateEntry

## A later Z calculation explains the wrong register for Y

The defeat animation at 081A14FC emits a moving particle every
`4 * (step + 1)` frames during the eight approach steps. It uses six
draws in order, two for velocity, three for position and one for type.
The old C kept a second impossible emission to get a fourth-argument r3
preference. The [reviewed replacement](review/a63review_2026-12-11.md)
needed a cursor alias, table local and grouping macro. The current source
uses the shared random stream, a velocity and a position.

To reproduce the sensitive change, copy the version at d7599bb699 into
`build/spray.c`. Change only the X and Z arguments of the position setter.
The first line is the match. The second has 22 changed instructions on
each side. Use the same change for Z.

```c
(Random_NextSample() >> 3) % 256 - 128 + actor->animation.position.x
(Random_NextSample() >> 3) % 256 + actor->animation.position.x - 128
```

```sh
p=build/venv/bin/python
f=Hresvelgr_PlayDefeatSequence
src=src/bosses/hresvelgr/$f.c
$p tools/scope/scope.py build/spray.c "$f" inverse --against "$src"
$p tools/scope/scope.py build/spray.c "$f" why 874
$p tools/check.py --match-only "$src"
```

* The load of the X center and the X remainder are different operands
  of UID 947. Moving the bias to the end commutes them. In isolation
  this reverses the two stack reloads at 081A185A, costing two instructions.
* The same change on Z alone costs twenty. In the match UID 950 has
  `p461 = p457 + p453`, center first in RTL. In the control p453 comes
  first and local allocation joins p453 and p461, giving one 10-reference
  quantity over 26 slots at priority 11538. Previously each had six refs
  over 18 slots at 6666. The local choice for the Y sum p460 changes
  from r3 to r2. Its **final** register can be different after reload.
* The earliest visible symptom is the Y shift at 081A181A, UID 874.
  `global.c:set_preference` looks at the first input to UID 949
  `p460 = p425 + p429`. That gives Y remainder p425 the local destination's
  preference. `expand_preferences` propagates it to the dying input p420
  of UID 885 `p425 = p420 - p424`. The shift has exactly four references
  over eight instructions at priority 10000 in both builds. Its preferred
  register and allocation change together. Look at the later ADD and its
  neighbors before trying to tune the lifetime of the shift.

Writing the center first in C changes evaluation order and costs 302/278.
In the older draft with the impossible path removed, lifting the competing
cursor from 6666 above 10000 still left four differences. Prefixing the
Y center with the offset was enough to recover the needed preference.
Putting the bias on the offset for X and Z also permits the ordinary
remainders. The signed remainder expansion can reuse an explicit
assignment target for the quotient and the final subtraction. As a
subexpression it can produce separate pseudos (`expmed.c:expand_divmod`).
Saving all the XYZ remainders into locals first costs 295/286.

The changes to velocity and landing make the paired draws explicit.
**C leaves argument order unspecified for the XYZ position call.**
Stock agbcc emits the three table loads at 081A17F0, 081A1818 and
081A1840. Each is followed by the corresponding signed sprite-coordinate
load at 081A1806, 081A182E or 081A1854. Clang's host and wasm32
`-std=gnu89 -O2 -Xclang -disable-llvm-passes -S -emit-llvm` outputs
for the port-prepared source both call Random_NextSample in the same
order, with remainders 256, 128, 256, and feed the resulting sums into
arguments X, Y, Z. Check the IR again on a different compiler. Explicit
raw locals and absolute-coordinate locals failed by 293/267 and 343/293.
Manual long division and nine intermediate locals also matched, at too
high a readability cost.

The landing block really writes the ground height twice on the final
bounce (081A1A96 and 081A1AA4). Keeping only the common write costs
64/60. Moving the second write past the state advance costs 7/10.
The event scripts and bestiary update use the StateActor prefix and
the specialized actor's sprite. Velocity and per-step delta are genuine
ContactPosition fields shared with the other affected phases. The stock
linker now recognizes `__umodsi3` as the existing Thumb libgcc entry
at 08249498. The unsigned frame remainder uses that symbol. No new code
is linked. Stock check covers all 1764 bytes.

## Two moves can identify the wrong value retried by reload

Reproduce a minimal failing source directly from the previous barrage.

```sh
p=build/venv/bin/python
f=Hresvelgr_UpdateBoundaryBarrage
git show 53593eeca2:src/bosses/hresvelgr/$f.c |
    sed -e '/u32 normalPaletteBank = 0x2f0;/d' \
        -e 's/direction = (actor->facing4 >> 1).*/direction = actor->facing4 >> 1;/' > build/barrage.c
$p tools/scope/scope.py build/barrage.c "$f" why 487
$p tools/scope/scope.py build/barrage.c "$f" inverse
sed -e 's/monster_particle_random.h/random.h/' \
    -e 's/ParticleRandom_ReadDirectSample(gRandomTable)/Random_NextSample()/g' \
    build/barrage.c > build/draws.c
$p tools/check.py --match-only build/draws.c
```

The masked high byte of facing was always zero. Deleting it alone leaves
two `mov` differences. The old `why` claimed another constant p25 had
to stay live longer. In both controls p25 has 3 refs, length 68 and no
recorded conflict with the index mask. The order is sufficient.

| Global | Table | Index mask | Retry |
| --- | --- | --- | --- |
| Direct-symbol draft | p233, 3/52, 576 | p238, 3/38, 789 | mask r5 to sl |
| Typed table | p237, 3/26, 1153 | p242, 3/38, 789 | table r5 to sb |

The symbol equivalent doubles the table lifetime. The mask wins the
last low register r5. At retry the allowed reusable registers are sl and
ip, in that order. Only ip had been in `regs_used_so_far` among those two
at the initial assignment. Making the table win r5 means the mask goes
to ip immediately. A single diagnostic `AGBCC_NOEQUIV=233` is exact.
`AGBCC_PRI=233:+212` fails, +213 ties and wins here, +214 strictly wins.
The actual C change uses Random_NextSample, which derives the table from
the EWRAM layout. It passes stock for all 732 bytes.

`inverse` now considers a displaced single-word global separately from
stable placements. It requires an unambiguous ROM demand, an actual
retry with changed reusable choices, one initial low slot and one
conflicting candidate crossing the ranking by losing a measured
doubling. It checks both global records, both resulting high registers
and which value retried before reporting success. The tests in
`tests/test_scope_retry.py` include contradictory demands, a stale home,
a multiword pseudo and wrong-pass replays.

The final barrage also shares a u16 heading setter. A u32 parameter
shortened a switch selector's life from 50 to 46, lifting 10 refs from
6000 to 6521 above the actor flag address at 9/44 (6136). Raising the
latter by 386 fixed all 26 register differences in that control. Three
shared flag calls remain. Bit 16 makes Hresvelgr_UpdateCollisionPresentation
hide the sprite, set 0x10000 and disable the scaled shadow.

## Other bursts

At 0819BB18 the same table removes a halfword-built skip, a complemented
resource address and three uses of a union. The ROM still computes a point
relative to the player before spawning all sixteen entries from the actor.
It writes three halfwords to a local at 0819BB98, 0819BBA0 and 0819BBA8.
Dropping the unused calculation costs 99/32. The stock match is 416 bytes.

The four-entry reactions share their animation, emitter, sound and
ordered draws. The oscillating callbacks take StateActor flags, changed
and completion state, then use HresvelgrTravelActor for animation and
side velocity. The ROM saves that actor at sp+0x14 across the loop.
Using only the specialized pointer loses that spill (7/5 and 6/6).
Reversing the two roles misses 5/5 on each. The sine and cosine routines
share the s16 projection and its speed-first Z multiply. Substituting the
general polar helper costs 8/8 and 7/9 respectively.

## Homing shots

The shared effect task occupies 0x4B8 bytes. Three 0x178-byte shots start
at 0x48. Eight trailing bytes remain unknown. Each has an ordinary sprite,
sequence, collider, velocity, shadow and four trail pointers. Their
addresses agree across creation, update, collision and destruction.
Ground slam passes a fifth argument of 0x20 to CreateEntry that is ignored.

At 081A39E0 a conditional expression produces the turn in a separate
result, so agbcc can add the original heading first. Plain `diff &= 255`
in place of `*(&diff) &= 255` alone had reversed the ADD at 081A3A3E.
The wrapped turn uses `% 256u` so a negative difference wraps into
0..255. A final `& 255` directly into the byte field lost a mask.
`entry->frame % 32 == 0` also avoids a single-read frame helper.
The two trail draws surround the four-element angular step initializer.
Stock checked all 800 bytes and the 16-byte table at 0824F760.
One local zero for collider direction remains. A direct zero moves the
immediate past the address calculation. A private setter would just
hide the same constraint.

A preexisting return-type mismatch remains at 081A3DA8.
Hresvelgr_InitHomingShotCollider has a void epilogue. Its final
`pop {r0}` and `bx r0` at 081A3E34/36 leave the saved Thumb return
address in r0. CreateEntries reads the final result through an s32
declaration and Initialize tests its sign. This is not a portable C
status result. Independent stock checks pass all fourteen changed shot
units. The port checks compiled individual host and wasm32 objects and
checked address binding. They do not establish runtime equivalence at
this ABI boundary.
