# One-statement wrapper macros, second pass (2026-12-06)

Tags: #matching #concessions #scope

Lane `claude/wk-macros2`, branched from `main` at dcdbb1da92. Follow-up of
[wrapper macros](wrapper-macros_2026-12-06.md): the ten single-use statement wrappers left
(28 `single-use-macro` errors; plus the 2 `gSceneLinkList` volatiles, left alone).
`tools/concessions.py` at the start: **30 errors**.

Drafts and variant specs are in `build/scope/drafts/` of this worktree (not committed; the
predecessor's are copied to `build/scope/pred/`). Variants are made with
`build/scope/drafts/mkvar.py BASE.c PREFIX SPEC.py` (SPEC: `V = {name: [(old, new), ...]}`).

## scope fix: a failed preprocessor printed the whole unit

Cause found: the variant the predecessor hit did not fail in agbcc but in cpp (a macro error).
`build.sh` printed a failed command's stdout, which for cpp is the whole preprocessed unit
(2,145 lines for FlickerParticle's small unit, ~1.6M for a big one), and `try` showed the cpp
command line instead of the error. Now `scope.run_cpp` runs the preprocessor with a timeout
(`SCOPE_CPP_TIMEOUT`, 60 s) and exits with at most 15 `FILE:LINE: error: text` lines; `try`
prints `compile fails: line 16: error: too few arguments ...`. agbcc compiles (one-shot and the
fork server) stop after `SCOPE_COMPILE_TIMEOUT` (300 s); a dead fork server is a failed variant
in `try`, not a traceback. `build.sh` prints a failed command's stdout only up to 40 lines.
Test: `tests/test_scope_cpp_failure.py`.

## Per macro

### FLICKER_CAPTURE_LOOKUP (FlickerParticle_StartSecondaryBurst)

Natural rewrite (`s->particles[i].field` throughout, no cursor/offset/union; loop strength
reduction recreates the ROM's two induction pointers exactly): 14/14 (`fl_n1.c`). With the
random helper taking an index pointer as the matched sibling HealthRestoreEffect does
(`NextRandom(gRandomTable, &gRandomIndex, 1023)`): **15 ROM / 17 draft, shape 14**
(`f2_idxptr.c`): mask in sl and sine in sb
come out right. What is left: the `& 255` constant is hoisted in loop pass 2
(`26 x 2 x 2 >= 94`) and takes r8 (priority 561) from `gRandomTable` (5 refs / 192, 520).
The ROM keeps 255 in the loop and gives r8 to the table, set after the two induction
registers (so the ROM hoists the table in pass 2, or sets it after them).
`AGBCC_NOMOVE=163` (255) alone: worse (the freed register goes to gRandomIndex's address and a
third induction pointer). `AGBCC_NOMOVE=91,163`: same.
Tried (all worse or same): local mask/sine/table in every order, `u8`/`u32`/`u16`/`s16`
angle, `(u8)` casts and `% 256` for the index masks, helper parameter order, expression macro,
helper reading the global table, `u16` return, a velocity temporary, a particle pointer, a
`do { } while (++i < 8)` loop.

### LUN_READ_CONTACT_FLAG (Lun_HandlePlayerContact)

Mechanism (confirmed): the ROM's `phase` (r7 = 2) is not known to cse2 as 2 when the first
site's `context->flags3D4 |= 2` is compiled, so the apply keeps its own `movs r2, #2`. The macro
reassigns `phase` with the dead read, which is what hides the equivalence. With
`if (Lun_ReadContextFlags(actor, phase)) DEBUG_PRINT();` at both sites (5/5), cse2 follows the
extended block from the abs() at insn 192 through the ternary (path `200A 538A`) and replaces the
constant by `phase` at site 1 only. Simplification found: `Lun_SetContextFlags(context, &mask)`
is not needed: `u16 mask = 2; context->flags3D4 |= mask;` gives the same 5/5; plain `|= 2` is
6/6 (the ROM sets the constant before the field address). Tried (same 5/5): read helper with
`u32` mask, `!= 0`, `u8`/`bool32` return; `phase` typed u32/s32/u16/s16/s8;
`Lun_SetState(actor, 0, phase, 0)`. if/else or if/return instead of the `while`: 28-29.
Plain `phase = Lun_ReadContextFlags(...)` (any type): 41/47 (an `=2` pseudo goes global and
takes r8).

### VORN_CENTER_COORDINATE (Vorn_SelectReachableEscapeCell): MATCH, commit 05960ad194

The fix was not at the z store. `Vorn_TryRoute` written with the route test nested
(`if (Nav_IsPositionInMesh(...)) { s32 result = Terrain_ApplyBlocked(...); if (result) {...
return 1; } } ClearBits; return 0;`) changes the block's local quantity count, and the cell
center goes through the shared `SceneActorChase_CellCenter` (scene_actor_chase_shared.h)
instead of the file's own `Vorn_CellCenter`/`Vorn_WriteHeight`/`Vorn_HeightFromAttributes`.
Lesson: the trick compensated for structure elsewhere in the same function.

### ARMOR_CAPTURE_COMPONENT_DELTA (TetherActor_BeginDirectedState): MATCH

Plain `gTetherActor->` everywhere (no `actor`/`savedActor` locals): 24/24, `dx` (3 refs, live
11, 2727) loses r3 to the actor reloaded after `TetherActor_SetState` (5 refs, live 33-34,
~3000). `AGBCC_PRI=dx:+400` MATCHes, so the ROM had the actor's live length at 37 or more
(`scope.py FILE.c life 35`: its live range runs through the random branch). The random branch
written in two steps lengthens it to 37:
`u16 sample = ParticleRandom_ReadDirectSample(...); u16 heading = sample & 7;
gTetherActor->directedHeading = heading;` MATCH. (`u8`/`s16 heading` and `sample &= 7` also
match; one `u16 sample` local alone is 35, `u32 sample` 35, `s16 sample` changes code.)
Tried before: savedActor locals, a player local, `!= 0` tests, angle temporaries, s16/u16/u32
dx, a `gRandomTable` parameter (3/3: table loaded early, which blocks r3), inline index forms.
The macro is removed from `armor_decision_ops.h`; tether_actor.c no longer includes it.

### SCALE_AXIS (Skeleton_BeginKnockedFlight): open

`why all` on the plain form (`product = sample * speed;`, 26/26, `build/scope/drafts/sk_plain.c`):
`speed` (Polar's parameter copy `random + 0x1C`, 3 refs / live 25, priority 1200) must take r4
before `actor` (16 refs / 169, 3786). With 3 refs that needs live < 8, with 4 refs live < 21,
so it needs 5 refs at about this length (the loop gave 5). `actor` cannot drop far enough
(even 15 refs is 2662). The ROM shape (`ands` into r1, then `adds r4, r1, #0; adds r4, #0x1c`
after the out and angle copies) is the plain form's single `speed = random + 28` split by
reload, so the parameter copy itself must carry the weight.
Tried: `speed += 0x1C` inside Polar with `random` passed (`sk1_inbody.c`, 8/6, shape 6):
speed takes r4, but combine folds `random & 0xF` into the parameter copy (the ROM keeps the
`ands` in r1) and the far branch at +0x2A becomes a short `beq` (2 bytes shorter);
`AGBCC_COMBKEEP=29` then folds the copy into the add and speed is back to 3 refs. Same with
random typed s32/u8/u16/u32/s16 x parameter s32/u32/u16/int (`sk2_*`; s16 parameter 41),
the mask moved into the argument or Polar's body (`sk3_*`), `speed = speed + 0x1C`. A caller
`s32 speed = random; speed += 0x1C;` (6/4) and `random += 0x1C` (predecessor) put the add
before the out/angle copies. The common Polar form of the siblings (s32/u32/int angle,
`angle & 0xFF`, Scale12 on the product): 30-32. Not found: natural C giving the parameter
copy 5 refs.

### SERIAL_QUEUE_TAIL (Serial_ServiceInterrupt): MATCH

A rewrite from the ROM (`build/scope/drafts/se_new.c`, 69/71 after fixes) showed the
dequeue-then-requeue site needs no `u16 savedDepth[1]` array: plain `--count; ... ++count;`
gives the ROM's stack save of the count by itself. Converging from the old unit
(`sp1_ns_amac.c` MATCHes with the array gone and the macro kept): plain
`writeSlot = (read + count) & 3;` at either site is 13 or 17 register-only insns, because
regmove ties the `&` output to the dying sum (`why 210`), `writeSlot` turns local and
local-alloc ties `writeSlot << 3` to it (ROM: `ands r1; lsls r3, r1, #3`). The loop notes
stopped regmove. Natural form: `writeSlot = gSerialPacketReadIndex + gSerialQueuedPacketCount;
writeSlot &= 3;` (already two-address, so nothing to tie; `writeSlot` stays one global pseudo
for both sites). MATCH, both sites, with the array removed. Tried before: s32/u32/int/u16/
s16/u8 `writeSlot`, an inline `QueueTail()` returning the slot (30/30), an entry pointer,
QueuePacket at the first site (26/28).

### NAV_MESH_GET_NODE (NavMesh_FindRoute): MATCH

Plain `node = &nodes[region->nodes[i]];` with a `node` local per loop: origin site 26/22,
destination 94/104. At the origin site the ROM's copied gather-loop entry test survives
jump2 only because its reload of the count lands in r7 (bottom copy r0), which needs the node
pointer in r5, not r7: the loop notes had doubled the node's refs. Natural form: one
function-scope `struct NavMeshNode *node;` used by both loops (one pseudo, refs of both sites):
MATCH with no macro. `NavMesh_NextNodeSlot` (a steering helper, not a scored kind) is still
there: replacing it with `i++` in this form is 50/52; not pursued further.

### SET_CHILD_SCRIPT (TutorialOtenko_ConfigureInteractionChildFromScript): open

Rewrite from the ROM with one `child = &children[i]` and plain field accesses
(`build/scope/drafts/to_new.c`, 200/199, same size): the ROM's loop has seven strength-reduced
induction pointers (byte offset, regions, world, orientation, slot, control, handler; Thumb
cannot reach those fields from one base), the draft gets one multiply per iteration instead,
and jump2 cross-jumps two switch-case tails into the third. The ending `remaining` countdown
is an empty loop in the ROM: `for (j = 0; j < child->handler.regionCount; j++) DEBUG_PRINT();`
compiles to it. Not converged; the old unit's per-field pointer walk is what matches today.

### PALETTE_EXTRACT_CHANNEL (StatusScreen_FadeAndExit): open, 3/1

Rewrite (`pf_b.c`, 18/14): with all masks literal, loop.c neither strength-reduces nor
reverses the inner loop (as in the ROM), but the ROM keeps 0x7C00 in sl from before the loops,
so `blueMask` is a variable. Best: `bank = 0; buffer = p->buffer; blueMask = 0x7C00;` then
`b = blueMask; b &= color; b = (b * factor) & 0x1F0000;` (`pf_io.c`, 3 ROM / 1 draft): the
ROM ands into the reload copy of sl (`mov r0, sl; ands r0, r1; adds r1, r0, #0; muls`), the
draft into color's register (`ands r1, r0`), one copy short. `AGBCC_NOTIE=87` does not change
it (local-alloc/reload choice). Any form with the and written directly
(`(color & blueMask) * factor`, `blueMask & color`, a `blue` temp set directly) makes loop.c
strength-reduce and reverse the inner loop (20/20). Tried: mask u32/u16, b u32, color
u16/u32, `b = color; b &= blueMask`, `factor * b`, `b *= factor; b &= ...` (7/5), a separate
`blue` variable (3/1).

### DUST_SAMPLE_ADDRESS (PuzzleBlock_SpawnDirectionalDust): open

ROM reading: `for (i = 2; i >= 0; i--)`, copy `actor->body.position` into a local
ContactPosition, then per direction one x and one z offset: `-128 + low byte of a sample`,
`+120 + (sample & 15)` or `-120 - (sample & 15)`; burst with `size = {32, 0, 32}`. The ROM
advances the index twice per case but stores `gRandomIndex` once, before the second table
read, and reads each sample before the coordinate (the coordinate's `- 128`/`- 120` is
applied, then the masked sample). Natural rewrite with a `PuzzleBlock_Random()` helper called
twice per case (`build/scope/drafts/pd_new.c`): 58 ROM / 59 draft, same layout (even the two
pointers to the local position come out), but both index stores stay, `x - 128 + (u8)r`
folds to `+ 0xFF80` (hoisted into sl, which pushes `actor` to the stack). Explicit index
forms (`index = (gRandomIndex + 1) & 1023; ... gRandomIndex = index;`, with a sample local or
a `Dust_Sample(index)` inline; `pd2_*`..`pd4_*`) read the coordinate first: 83-99. Not
converged.

## Hand-off

* Done and pushed: scope cpp/compile fix (+ test), VORN_CENTER_COORDINATE, ARMOR_CAPTURE_COMPONENT_DELTA.
* `tools/concessions.py`: 30 errors at start, 23 now.
* SCALE_AXIS: open, see above.
* SERIAL_QUEUE_TAIL, NAV_MESH_GET_NODE: MATCH.
* SET_CHILD_SCRIPT, PALETTE_EXTRACT_CHANNEL: open, see above (PALETTE is 3/1).
* DUST_SAMPLE_ADDRESS: open, see above.
* Next: back to Flicker and Lun. Lever from NavMesh: one variable shared by two sites adds
  the refs a do-while used to double. Idea from Tether: extend the losing value's rival's live range with an
  extra step in a later branch (check with `scope.py FILE.c life N`).
