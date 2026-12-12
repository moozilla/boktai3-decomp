# When two pointers to the same table compile differently

Tags: #scope #compiler #matching #ram ResourceRegistry_AllocateEntry 0821A184 Centipede_SpawnSparkBurst 080AB294 SceneActors_EmitRandomBursts 0817A71C

## The allocator can remember a note that has disappeared

The resource allocator walks the registry looking for the first free entry.
The linked array and the first member of the table area both start at
`0203B000`. Each entry occupies eight bytes on the target. A direct
reference to the array changes eight instructions in this loop.

To reproduce it, start in a built tree with the scope compiler installed.
Change only the first initializer and make the linked declaration visible.

```sh
build/venv/bin/python - <<'PY'
from pathlib import Path
src = Path("src/engine/resource_registry.c").read_text()
draft = src.replace("EWRAM_TABLES->resources", "gResourceRegistryEntries", 1)
Path("build/registry.c").write_text('#include "engine/ram.h"\n' + draft)
PY
build/venv/bin/python tools/scope/scope.py build/registry.c ResourceRegistry_AllocateEntry inverse
```

In `regmove`, instruction 8 assigns the symbol to pseudo 22, the entry
pointer. It has a `REG_EQUAL` note. Flow measured 27 instructions of life.
Local allocation doubles the measure to 54 because a known address is
cheap to reconstruct. The pointer advances inside the loop, so by the end
of local allocation the equivalence is gone. The charge of 54 survives.

| Value | Weighted references | Charged length | Priority | Assigned register |
| --- | ---: | ---: | ---: | --- |
| Entry, linked array | 9 | 54 | 5000 | r3 |
| Index | 8 | 38 | 6315 | r2 |
| Entry, layout member | 9 | 27 | 10000 | r2 |

A diagnostic increase of 1316 puts the pointer just ahead of the index
and recovers the 68-byte function. The numeric address still produces
different code. In source, `EWRAM_TABLES->resources` computes the address
from the [layout](../include/engine/ewram_layout.h). The early decision
changes and the final address is the same. No priority override is needed.

## What the command checks

`inverse` measures the doubling on the register carrying a known symbol.
The four supported array views are in [layout_probe.py](../tools/scope/layout_probe.py).
The command requires one direct assignment. Multiple occurrences of the
symbol require an unambiguous main-file source line from the defining
instruction. It leaves field writes, arithmetic and casts alone.

In temporary files, the target compiler builds two accessors. Their
element sizes must agree at compile time. Both must emit identical code
with one literal pool word equal to the symbol's linked EWRAM address.
Adding the header alone must preserve the failing code. The member
substitution must reproduce the entire target function, including its
extent. A separate trial reports what a numeric pointer would do. This
check does not establish that any other address expression will work.
A single function can pass while a neighbor using the same inline reader
fails, so check the whole translation unit before landing.

## What generalized

I took the 51 named function definitions in `src/` that call
`Random_NextSample(` directly in files explicitly including
`engine/math/random.h`. For each, I put the reader in the scratch file,
added `engine/ram.h`, and changed its one table initializer to `gRandomTable`.
This excludes the [centipede example](ewram-layout_2026-12-12.md#six-loads-for-one-table)
that prompted the investigation. Several functions share a file.

* The scratch comparison was unavailable for `PileDriverRig_InitPrimarySprites`.
  Ten other functions kept the same code. Forty changed.
* The earlier register checks supplied verified source fixes for two of
  those forty. Checking the measured table lifetime independently of
  a specific register swap or spill raised this to 39. Of those 39, a
  numeric pointer matched four. The median command took 0.68 seconds
  over the forty failures on the development machine.
* In `SceneActors_EmitRandomBursts` the symbol has several uses and the
  defining instruction points at the loop header. No proposal was made.
* In a separate group of seven direct accesses, three kept the same
  code. The tool verified all four that changed, including the resource
  allocator. The other three use the random table in particle and enemy code.

The 43 proposed edits cover 32 distinct translation units. I recompiled
the complete files with the stock compiler, placed each unit's own data
using `symbols/c_rodata.csv`, and checked the linked code and owned data
against the ROM. All 43 broken controls differed and all 43 corrected
versions passed. Six units own tables. Omitting their placement produced
17 misleading failures across these same checks.

This measures recovery of a deliberately removed initializer. The trials
share code and informed development. They give no estimate of the rate
of success on unknown functions or on a game without a recovered layout.

## The file path is part of a scratch comparison

Tags: #scope #plainprobe #port #data BatFlockBat_Launch 08010454 BatFlockBat_Wander 08010514 BatFlock_Update 08010FD4 08604B48

A scratch copy of `src/effects/bat_flock.c` used to lose the placement of
its 36-byte table at `08604B48`. The linker placed the table elsewhere,
so even an unchanged copy failed the instruction comparison. The same
issue affected large fragments, the wireless display, ghosts, the golem
and skeletons. These six files account for 17 of the 43 trials above.

Keep the original as the first argument. Compile a complete scratch copy
with the stock compiler. The checker looks up data by the original path
and uses the function inventory for the comparison extent.

```sh
cp src/effects/bat_flock.c build/bats.c
build/venv/bin/python tools/check.py src/effects/bat_flock.c --draft build/bats.c --match-only
```

For a negative control change the first callback in
`sBatFlockPieceStateCallbacks` from `BatFlockBat_Launch` to
`BatFlockBat_Wander` in the copy. Repeat the command. All 6,184 bytes of
code match. The first word in the table changes from `08010455` to
`08010515` and the data check fails. The command exits nonzero. The
JSON report distinguishes unchanged code from differing owned data.

All 43 controls now fail before the initializer edit and pass after it
through the stock command. I repeated the six complete files through
the header checker, the plain literal probe and scope's stock check.
All passed. The literal probe also rejected the changed callback.

## Watching the table choose a flight

Using the [staged flock recipe](../tools/portcov/recipes/staged-bat-flock-commands.json),
I played the original and the same game with just the recompiled table
in mGBA. Both completed the common `portcov-v3` comparison through poll
2320. It does not select the individual bats. The separate
`staged-bat-flock-v1` observer does. The original also passed that check.

For a closer look, record the 16 pieces on list 11, destroy callback
`080110E8`, from poll 1759 through 1929. Piece `i` starts at
`0x24 + i * 0xC8` in the task. State is byte 1 and position comprises
three signed halfwords at `0x10`. Take a screenshot after each input.
Poll numbers start at zero and correspond to the samples at input entry.
The associated image is the completed frame following that read.

| Poll | Original | Edited |
| --- | --- | --- |
| 1759 | Launch requested | Same command |
| 1761 | First bat at X 1144, Z 3206 | X 1294, Z 3257 |
| 1778 | All 16 have left state 0 | All 16 remain in state 0 |
| 1789 | First bat in state 2 at X 1724 | State 0 at X 1384 |
| 1822 | First differing picture | 61 polls after position changed |
| 1837 | 14 wandering, two approaching | All 16 still in state 0 |
| 1857 | One approaching, 15 wandering | All 16 enter state 1 together |

The first slot normally calls Launch. Each bat hands off to state 1
on a schedule based on its index. The replacement calls Wander even
while the state byte is zero, so the timer has to reach 96 before any
of them switch. This is why the timer and callback matter in addition to
the state byte. Of the 171 paired frames, 108 pictures differed. This
staged change is a test of the checkers. The game's table is unmodified.
