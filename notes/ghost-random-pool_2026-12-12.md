# How Ghost leaves four bytes of read-only data behind

Tags: #matching #compiler #rodata #random #monsters 0824E1A4 08096D38 08098CA0 08099130 Ghost_AdvanceApproachRoute Ghost_FollowPlayerLoop Ghost_PursuePlayerLoop

At `0824E1A4`, between filename strings, the ROM contains `14 B7 03 04`.
The same word appears in the code for both player-following loops in
[ghost.c](../src/monsters/ghost.c). A search for code reading the four
bytes at `0824E1A4` misses their source. They come from a third function,
`Ghost_AdvanceApproachRoute`. Its last use of that value disappears
before the compiler prints the instructions. The compiler still includes
the value in its list of constants.

## The two paths to a random heading

When setting up a route, Ghost either picks a retreat point or heads
toward the first player. Retreat picks a random offset from the reverse
heading. Both routes then pick a random offset from the current heading.
The first sample is conditional and the second is unconditional. Both use
[Random_NextSample](../include/engine/math/random.h), which advances the
same table index and returns one halfword.

The [EWRAM layout](ewram-layout_2026-12-12.md) puts the resource table at
`0203B000` and the sample table at `0203B400`. When expanding the heap
capacity and the sizes of the work areas, agbcc forms an intermediate
sum of the heap base and the table region address. This accounts for
`02000714 + 0203B000 = 0403B714`. The program never dereferences that
intermediate sum.

The following trace is from `tools/scope/scope.py src/monsters/ghost.c
Ghost_AdvanceApproachRoute` at `f089c45e1b`. Numbers of internal temporaries
and labels can change with unrelated declarations.

1. The compiler looks for a repeated computation along some paths to
   the second draw. This optimization is called partial redundancy
   elimination. In the `gcse` dump it arranges for temporary 995 to hold
   the intermediate sum on both paths, in blocks 8 and 15. The common
   second draw follows in block 19.
2. The `combine` dump shows the sample accesses using the real table
   address `0203B400`. There is no remaining arithmetic use for 995.
   However, agbcc needs to record where that temporary stops being
   live. When it reaches the branch label while looking for an
   instruction to annotate, `distribute_notes` in `combine.c` inserts
   a `USE` there. This allows the compiler to track which registers it
   must save across calls. Instruction 1915 after label 511 is now
   `(use (reg:SI 995))` with a `REG_DEAD` note.
3. The compiler can recover 995 from a constant. It leaves 995 without
   a physical register. The `greg` and `mach` dumps show instruction 1915
   as `USE` of memory at the constant pool label `.LC142`.
   A `USE` itself emits no machine instruction.
4. In `varasm.c`, `mark_constant_pool` searches instruction patterns,
   including that `USE`. The label therefore survives. In stock assembly
   the label is `.LC168`, immediately before `Ghost_AdvanceApproachRoute`.
   Its entire read-only section is one aligned word, `gHeapHead+0x203b000`.

## Why the plain projection matches

Using the shared sampler with the old retreat construction produces
the word but grows the approach routine from 1396 to 1404 bytes. The
old component macros wrapped each write in a one-trip loop. The Y write
had two wrappers. In the local allocation dump each wrapper leaves a
pair of loop markers. The allocator gives more weight to uses inside
loops, even here. It counts the projection output pointer eight times
instead of four, across the same 38 instructions of lifetime.

That changes which values get first choice of registers. In this
control, pointer 141 scores 6315, actor 22 scores 5702 and angle 142
scores 3571. Lowering the pointer's priority by 613 in a diagnostic
compile moves the actor from r7 to r6 and leaves 17 differing instructions.
Lowering by 2744 still leaves 17. Lowering by 2745 puts the pointer
behind the angle and matches. Replacing the retreat construction with
the same ordinary X, Y and Z projection used for other route motion
gives the pointer a priority of 2105. Raising it by 4210 experimentally
reproduces the 1404-byte failure. The checked-in C has one polar motion
function and uses the stock compiler throughout.

## Checks with stock objects

* The old source and a control changing only the two player loops
  each reproduce all 22,680 code bytes and 96 data bytes. Neither emits
  the read-only word.
* Within the final approach function, changing only the first sample
  to read `gRandomTable` directly removes the word. So does changing only
  the second. The sample index expression and the rest of the translation
  unit stay the same. Restoring each old address-based draw in isolation
  gives the same result.
* In the final object, `arm-none-eabi-objdump -r -s -j .rodata` shows
  addend bytes `00 B0 03 02` and an `R_ARM_ABS32` relocation for
  `gHeapHead`. Linking the same object with only that symbol moved by
  `0x40` changes exactly three words, all from `0403B714` to `0403B754`.
  They are the two loop constants at `08098D74` and `08099204`, and
  `0824E1A4`. Relocating only the read-only section by `0x40` leaves the
  contents of all three sections unchanged.
* `tools/check.py src/monsters/ghost.c --keep` verifies the stock
  translation unit at the ROM addresses. Its 63 functions, the four
  bytes of `.rodata` and the 96 bytes of `.data` all match. Section
  placement is recorded in [c_rodata.csv](../symbols/c_rodata.csv).
  No explicit data object is needed to supply the word.
