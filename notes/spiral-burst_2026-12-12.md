# SpiralBurst — a real particle layout and the lifetime of a table address

Tags: #matching #compiler #scope #effects #random 082343B8 08234540 SpiralBurst_UpdateParticles SpiralBurst_InitParticles

Both routines now walk `burst->particles[i]`. Each 0x30-byte particle
begins with a `SpriteDrawable` (0x28 bytes) and ends with eight bytes
of orbit parameters. The update uses the array expression directly.
Initialization keeps the particle and its embedded sprite in local
pointers. Stock checks cover all eight units sharing the header,
including Update at 082343B8 (340 bytes) and Init at 08234540 (428).
The two source warnings were a proved-zero expression and a local
union in Init. Update's pointer outputs and null-based address
arithmetic had no warnings.

## Why the previous mask seemed necessary

The old initializer stored an 8-bit phase, then computed

```c
table = (const u16 *)((u32)gRandomTable & ~(phase >> 8));
```

The shift is always zero. The expression gave no variation in the
table address. UID 67 kept an AND through the loop pass. Combine
reduced it to a copy p23 = p28 with no constant-equivalence note.
The register allocator saw 11 references over 149 instructions.

The obvious edit `table = gRandomTable;` changes that copy at UID 63
to one with `REG_EQUAL` by CSE and `REG_EQUIV` in local allocation.
`update_equiv_regs` doubles p23's live length to 298, dropping its
global priority from 2214 to 1107. Now p61 (the loop's index mask
1023, priority 1137) gets r6. The table gets r9 and its uses become
high-register additions. Looking only at aligned operands makes the
mask appear to want three different low registers.

The ROM definition is an ordinary low copy in r6. The draft has a
high-register move from that same source. `inverse` now looks back to
this definition and tests its equivalence if the undoubled priority
would cross a unique global competitor. The replay must confirm the
reference count, live length, priority, destination and any required
local eviction. Here `AGBCC_NOEQUIV=23` alone restores 428 exact
bytes. p23 also displaces local p34 by density, 11/149 beating 3/42.
The denominator 42 comes from each register's post-equivalence life.
Its local quantity's birth/death interval is 34 and predicts the
wrong winner.

### Reproduce the single-change failure

```sh
mkdir -p build/spiral-pre
git show 3b1f5b12fc:include/effects/bursts/spiral_burst.h > build/spiral-pre/old.h
git show 3b1f5b12fc:include/engine/math/monster_particle_random.h > build/spiral-pre/random.h
git show 3b1f5b12fc:src/effects/bursts/spiral_burst/SpiralBurst_InitParticles.c |
  sed -e 's!"effects/bursts/spiral_burst.h"!"build/spiral-pre/old.h"!' \
      -e 's!"engine/math/monster_particle_random.h"!"build/spiral-pre/random.h"!' \
      -e 's/table = .*phase >> 8.*/table = gRandomTable;/' > build/spiral-pre/direct.c
build/venv/bin/python tools/scope/scope.py build/spiral-pre/direct.c SpiralBurst_InitParticles inverse
```

This took 0.33 s on a prepared checkout, one diagnostic replay. The
former report found no single reversal.

## Recovering the C

The shared `Random_NextSample()` advances the index modulo 1024 and
uses `EWRAM_TABLES->randomTable`. The table address is a real field
of the EWRAM layout. In the final initializer, loop UID 729 sets p69
to p68 + 1024, the offset of the field. Combine turns it into a copy
of p30 without a constant-equivalence note. The resulting 11/142
global displaces the 3/42 local and gets r6. The first draw supplies
the phase. Each iteration draws for angle, radius, rise delay, frame
and lifetime in that order.

| Control | ROM / draft instruction differences |
|---|---:|
| Old traversal, plain table | 21 / 15 |
| Old traversal, direct sine sample instead of union | 29 / 29 |
| Old traversal, shared RNG | 31 / 29 |
| Indexed traversal, shared RNG, direct sine sample | 0 / 0 |
| New layout, initializer expands every particle pointer into an array access | 46 / 50 |
| New layout, update introduces particle and sprite locals | 49 / 59 |

The update and initialization cleanups matched separately on the
previous header. The subsequent mechanical migration embeds the
shared renderer type and removes both provisional nested structs.

## Additional controls

Eight other base-tree table constructions were reduced to direct
`table = gRandomTable;` in private copies, removing the union and
halfword assembly. Three more met the register evidence above.
Each equivalence replay and a separate stock check of
`table = EWRAM_TABLES->randomTable;` matched.

| Unit | Table pseudo | Priority change | Competitor | Stock bytes |
|---|---:|---:|---:|---:|
| PileDriverRig_RandomizeMovement | 25 | 862 → 1724 | 1320 | 260 |
| Sabata_SpawnImpactDebris | 24 | 660 → 1320 | 1298 | 288 |
| Otenko_SpawnTransitionParticle | 37 | 2678 → 5357 | 5056 | 280 |

The new diagnostic abstained on ChargedBurst_EmitSpark,
HealthRestoreEffect_StartParticleBurst, ImpactParticleGroup_UpdateBouncing,
SceneActorControl_TickJitter and ParticlePool_SpawnJitteredParticle.
Spills, rematerialization and local quantities require different
evidence. This exercise used the old source shapes, with no source
edits landed for those eight controls. In SpiralBurst, changing just
the table assignment to the layout expression also fails (41/42)
because the first draw still uses the original symbol separately.
