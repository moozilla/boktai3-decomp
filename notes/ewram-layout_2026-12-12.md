# From the heap to the random sample table

Tags: #matching #compiler #ram #random #concessions

## Where the extra literal comes from

The unexplained `0403B714` load at `0804373C` (see
[the earlier rewrite](rewrites_2026-12-06.md)) is the sum of two known
addresses. Three different parts of the game show the same relationship.

| Consumer | Literal | Subtract the address of gHeapHead | Area |
| --- | --- | --- | --- |
| AgbMain `0800145C` | `0401FB14` | `0201F400` | First word after the heap |
| Terrain_UnpackHPResource `08225C08` | `04020B14` | `02020400` | Start of work buffers |
| ContactActor_UpdateRetreat `0804373C` | `0403B714` | `0203B000` | Start of tables |

The subtraction in the last row describes the early compiler representation.
The load itself is dead in the final Contact code. Startup retains the
arithmetic. It loads `0401FB14` and `FDFE0C00`, adds to recover `02000714`
(the address of `gHeapHead`), then subtracts to get `0201F400` and `0201F404`.
It preserves those two words around the RAM reset.

Heap_Initialize `08219C20` independently calculates the initial block size
as `0201F400 - 02000714`, then sets the free bit. The heap has `0x1ECEC`
bytes, including its first block header. Advancing from its start by that
actual size puts us at the first system word. The address of the first block
cancels algebraically, but agbcc keeps the intermediate sum with each
successive area base. See [the layout](../include/engine/ewram_layout.h).
The exact spelling and grouping of the original declarations remain unknown.

## Observed boundaries

The ranges are half-open. The distance to the next object gives the space
available, including any gaps. The boundaries alone do not establish an
asset's maximum size or the queue's runtime limit.

| Start | End | Evidence |
| --- | --- | --- |
| `0201F400` | `02020400` | First two startup words. The first is the guard written at `08227FEC` and checked at `08228008`. |
| `02020400` | `02030400` | BgGfx_LoadMapCached `08216E54` decompresses here and returns the data after a four-byte header. |
| `02030400` | `02037000` | Terrain_UnpackHPResource `08225C08` does the same for compressed terrain. |
| `02037000` | `02039000` | Four background maps at `08215698`. The two clears at `082156A4` and `082156B8` give the whole array size and the row size. |
| `02039000` | `0203B000` | ObjGfx_LoadTiles `08215400` consumes eight-byte tile upload records beginning here. |
| `0203B000` | `0203B400` | ResourceRegistry_AllocateEntry `0821A184` scans eight-byte entries. The 32 entries occupy the first `0x100` bytes. |
| `0203B400` | `0203C400` | Random_InitValueTable `082210B8` fills 1024 halfwords, occupying the first `0x800` bytes. |
| `0203C400` | `02040000` | GameState_SelectRamBase `0821B084` offsets the active and backup states and script variable regions by up to 127 doublewords. |

## Competing layouts

I compared the same 16 functions with four definitions. The set comprises
the callers above plus BatFlockBats_StartConvergence `0801010C`,
BatFlockBats_StartActorChase `08010298`, BatFlockBat_Wander `08010514` and
ContactActor_UpdateRoaming `08042F44`, excluding the registry and table
initializers tested separately below.

* Starting at `EWRAM_END - 0x1000 - sizeof(work) - sizeof(tables)` and
  deriving the heap size from that address matched 6 of 16. AgbMain
  loaded `0201F400` and `0201F404` directly and differed by 16 ROM and
  12 draft instructions.
* Starting at the existing `gHeapEndGuard` symbol also matched 6 of 16.
  Binding all three areas separately via `gHeapEndGuard`,
  `gBgMapWorkBuffer` and `gResourceRegistryEntries` matched the same six.
* Starting after the initial heap block matched all 16. A further control
  putting all buffers into a single structure starting at the guard gave
  terrain the wrong base and displacement (`0401FB14` and `0x11004`
  instead of `04020B14` and `0x10004`). This is evidence for separate
  work and table areas, with the system words below both.

## Why direct table access can change a register

For a fixed address or linker symbol, agbcc's early `REG_EQUAL` can double
a register’s live length in `update_equiv_regs`. This
effect can persist even if a later increment disqualifies the equivalence.
With the layout expression, flow sees the base computation and member
offset. Combine can still produce the same literal, now without that
early equivalence. These controls compare the measured reference count
and live length in global allocation. The priority overrides are diagnostic
checks against the failing source.

| Function | Linked array | Member | Direct-array control |
| --- | --- | --- | --- |
| BatFlockBat_Wander | 4/44 | 4/22 | Removing the equivalence of pseudo 26 or raising its priority by 1516 fixes the 13 register changes. |
| ResourceRegistry_AllocateEntry | 9/54 | 9/27 | Raising the entry by 1316 puts it ahead of the index (8/38), fixing eight changes. |
| Random_InitValueTable | 7/30 | 7/15 | Raising the output pointer by 335 puts it ahead of the mask (6/24), fixing seven changes. |

[Random_NextSample](../include/engine/math/random.h) advances the cursor
before reading the writable bank. Its signed result agrees with normal
integer promotion of a halfword. An unsigned result changes five instructions
in chase and eleven in wander. The other sample bank, `086141BC`, has its
own cursor. Random_InitValueTable seeds both after filling only the
writable bank.

## Checks and host limits

Stock checks cover the translation units and their data, including the
independent 2048-byte fixed bank. Targeted port compilation passed for
host and wasm32. A clang IR probe with the port's data symbol binding
reproduced the boundaries and block size on wasm32, ARM and i386.
The layout uses unsigned integer address arithmetic on these targets and
avoids subtraction between unrelated C pointers.

An LP64 host probe under UBSan reproduced the fixed boundaries. Native
pointers widen the heap header to 24 bytes and the resource stride to 16.
The unbound native address of `gHeapHead` also has no console meaning.
The bound 32-bit ABI is required to interpret the original heap and records.

## Six loads for one table

Tags: #scope #compiler #random #matching Centipede_SpawnSparkBurst 080AB294 SpriteProjectile_Create

`Centipede_SpawnSparkBurst` draws a count of one to four, spawns the
spray, then draws a count of one to two for the next spray. Spawning
consumes samples too. Taking all six counts up front changes the sequence.
The three pairs use angles `20/40`, `5E/80` and `C4/F0` in hex.

To isolate the compiler decision, keep the pairs, the inline reader,
its signed result, the writable cursor and the spread identical.
Put the contents of `include/engine/math/random.h` in place of its
include in a scratch copy of the unit. Include `engine/ram.h` above it.
Change only the initializer of `const u16 *table` from
`EWRAM_TABLES->randomTable` to `gRandomTable`. Run
`tools/scope/scope.py build/pair.c Centipede_SpawnSparkBurst inverse`.

The linked version has the right size but differs at 33 instructions.
An early equivalence says the compiler can always reconstruct the
address. Flow measures seven references and 114 instructions of life.
Local allocation doubles that length to 228. The table gets priority
614, below the position at 1000. It has no permanent register. The
repeated loads into r1 are reload temporaries. At `080AB2C2` the ROM
instead loads `0203B400` into r7 once and keeps it across calls.

Scope retains failed global allocations separately. It follows each
reload to the next address addition, checks the pre-allocation operand,
and requires all the aligned uses to request the same register. Suppressing
only the table equivalence in a diagnostic replay restores priority 1228
and gives r7 to the table. All 372 bytes match. Raising the priority
alone by 614 leaves the equivalence intact and gives 45 differing
instructions. That control matters when deciding which C change to try.

With the member initializer the constant emerges later, during combine.
The table has seven references over 114 instructions, the position
seven over 143. The table takes r7 and position r6. Scope tries that
source substitution in a temporary file. Both the ordinary compiler and
the independent unit check match. This is a test of one initializer,
with no automatic rewrite of the calling sequence.

The same reader let `SpriteProjectile_Create` lose its manual address
construction. The compiler produces `0403B714` itself. See also
[the unused word in Ghost](ghost-random-pool_2026-12-12.md). The golem
charge and impact, player wavering movement, two fragment routines and
several other callers also lost saved or cancelling origins even where
the linter had nothing to report.
