# Recovering single-layer display operations

Tags: #compiler #matching #phase3 #tooling 080015AC 081BC2F0 081BD300 082160B8 082161B4 08227D1C 08227D40

The background pulse and the two script visibility commands determine a
useful source operation. The input is a **layer number**. Derive a
halfword mask with `DISPCNT_BG0_ON << layer`, then update the display
shadow. For a script argument keep the low 16 bits of the layer too.
The resulting `Bg_ShowLayer` and `Bg_HideLayer` accept the same four BG
numbers used by the layer records. The older display operations still
take masks and handle multi-layer updates and mode bits.

## Which parts the machine code constrains

The pulse in `Background_Update` originally used
`(0x01000000u << p->layer) >> 16` twice. This is how agbcc implements
the halfword mask. In the two script handlers, removing the input
halfword conversion also removes two required instructions. Switching
the derived mask from `u16` to `u32` changes three ROM instructions
against one draft instruction in each handler.

For a fixed layer, a direct constant is often inadequate. In
`DarkLoan_StartDisplayScript`, writing
`gDispCntShadow &= ~DISPCNT_BG0_ON;` puts 0xFEFF after the load. The
target builds 0xFFFFFEFF before it. Swapping the operands and casting
the mask to unsigned both miss. The index helper reproduces the full
mask and load order. This match in isolation is weak evidence. A
different helper taking the mask directly also matches the same bytes.

Using the three variable-layer functions and all unambiguous single-layer
calls produced these whole-function results in Scope, with reuse off.

| Source control | Exact functions | Constant calls in those functions |
| --- | ---: | ---: |
| Original | 23 of 23 | 49 |
| Index API with enum and halfword mask | 23 of 23 | 49 |
| Same API with signed word parameter | 23 of 23 | 49 |
| Same API with unsigned initial shift | 23 of 23 | 49 |
| Shift directly in the update without halfword mask | 8 of 23 | 9 |

For the final row, replace the two bodies in
`include/engine/video/bg_visibility.h` with
`gDispCntShadow |= DISPCNT_BG0_ON << layer;` and
`gDispCntShadow &= ~(DISPCNT_BG0_ON << layer);` in a private copy.
All three runtime cases miss. The table counts related controls within
this family. The two script handlers, pulse, OrbitBackground and DarkLoan
informed the choice of helper. Stock `tools/check.py --match-only FILE`
then confirmed each of the 19 migrated translation units independently.
The register-sized enum is a source decision. The ROM also accepts a
scalar argument.

## Why the constant arguments still count

The checker charges a constant passed to a scalar parameter whose uses
are all bitwise operands. A shift count meets that definition. It
charges each call separately, even when another caller supplies a real
runtime index. Replacing a mask constant with a layer constant therefore
leaves all 49 charges. The evidence for the index API is the reduction
of hand-written shifts and the shared behavior of the runtime callers.
There is no new exception for this operation.

Before a73ac47bc7, changing just `u32 mask` to `enum Access mask` in
the `WordFlags_Test` fixture erased its warnings. Named enums and casts
now follow the scalar path. Comparing `literal_argument_sites` over
the archived src and include trees gave 2874 unexcused uses on
3b1f5b12fc under either checker. On 3a6a3977b6, the old count of 2837
became 2860 with enum recognition. The difference is 16
`MotionTarget_SetFlag` and 7 `MotionTarget_ClearFlag` calls. That
snapshot's change on a like-for-like basis is 14 fewer uses. These
counts say which constants warrant inspection. They cannot establish
that an operation was originally a standalone literal.

## A separate loop issue in DarkLoan

At 081BC2F0 use a forward index from zero to `DARK_LOAN_WIDGET_COUNT`.
The straightforward `panel->widgets[i].flags |= 0x80;` leaves the first
address at panel + 96. The loop has to add 96 before it begins and
then load and store at offset zero. In the loop dump the two memory
operations combine with each other. With
`(panel->widgets + i)->flags |= 0x80;`, the induction analysis also
has panel + 96 × i, without the field offset. Both memory operations
combine with this earlier value. They now carry the field offset 96
directly. All 48 bytes match, replacing a literal local and a pointer
that advanced through the array as whole panels.
