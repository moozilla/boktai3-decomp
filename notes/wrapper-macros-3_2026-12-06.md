# One-statement wrapper macros, third pass (2026-12-06)

Tags: #matching #concessions #scope

Lane `claude/wk-macros3`, branched from `origin/claude/wk-macros2` with `origin/main` merged.
Follow-up of [the first pass](wrapper-macros_2026-12-06.md) and
[the second pass](wrapper-macros-2_2026-12-06.md). `tools/concessions.py`: **23 errors at the
start, 23 at the end** (2 `gSceneLinkList` volatiles, left alone, and 21 `single-use-macro`
sites in six functions). Nothing landed; this pass names the compiler decision behind each
macro more exactly than before and moves DUST_SAMPLE_ADDRESS much closer structurally.

Scratch files are in `build/w3/` of this worktree (`~/git/boktai3-decomp/.claude/worktrees/agent-a1af8ef4cec7847c6`,
not committed); the second pass's drafts are copied to `build/scope/drafts2/`. Helpers there:
`fv.py UNIT FUNC PREFIX VARIANTS.txt` (whole-function variants), `rv.py BASE PREFIX SPEC.py`
(replacement variants), `lsum.py FUNC X FILE...` (loop.c dump summary: real insn count per loop,
moves, givs), `dump.py FILE FUNC FLAG EXT` (any `-dX` pass dump for one function),
`ltrace.py` (AGBCC_LOOP_TRACE for one function).

## PALETTE_EXTRACT_CHANNEL (StatusScreen_FadeAndExit): open, mechanism proved

Two separate effects of the macro, both now named exactly:

1. **Loop.c (insn count).** The inner loop must have at least 27 real insns in loop pass 1,
   or loop.c hoists `bank * 16` (insn 53, `26 x 1 x 1 >= 26`), which makes `bank * 16 + i` a
   giv of `i`; strength reduction then reduces the address and reverses the loop (20/20). The
   macro's notes stop cse1 at each do-while, so the store address is computed twice: 28 insns.
   The two-step `b = blueMask; b &= color;` also gives 27 (the copy insn counts), which is why
   the second pass's `pf_io.c` keeps the ROM loop shape.
2. **Regmove (the remaining 3/1).** With the loop shape right, the last difference is regmove's
   forward tie at the blue AND (`pa2_blue.c`: `blue = blueMask; blue &= color;
   b = (blue * factor) & 0x1F0000;`): cse and combine fold the copy into
   `blue = blueMask & color`, `color` dies there, and `fixup_match_1` scans forward to blue's
   death in the multiply and ties blue to color. **`AGBCC_NOTIE=87` MATCHes `pa2_blue.c`.**
   The ROM's AND output is a fresh register (the reload of sl), copied into the product's
   register by `mulsi3`'s alternative 0 (`mov %0, %1; mul`): three pseudos (blue, product,
   color), no tie. The macro's tie blocker is the `NOTE_INSN_LOOP_END` right after the AND:
   `fixup_match_1` stops its forward scan at loop notes, labels and jumps
   (regmove.c ~3140).

   What stops that scan in C: a label, jump or loop note between the AND and blue's death; a set
   of `color` or `blue` there; a use of `blue` that is not its death; `color` not dying at the
   AND (then `stable_but_for_p` refuses). Tried without success: `color` reused for the product
   (`color = b * factor; color &= 0x1F0000;`, `pa6_V8.c`): shape 0, 20/20 register-only,
   because `color` then dies twice and becomes a global-alloc pseudo (r4 instead of r1);
   `b = blueMask; b &= color; b *= factor;` (7/5: no tie, but the product is the same pseudo,
   so `mulsi3` takes alternative 2 with no copy); u16/u32 `color`, `blue`, `blueMask`; operand
   order; an inline `ScaleChannel(color, mask, factor)` for all three channels (43/47);
   `CSE_KEEP=42` (combine folds the copy anyway).
   Also measured: all-literal `b = 0x7C00; b &= color;` (`pa1_lit2.c`, 18/14) gets the
   AND/copy/multiply sequence exactly right; only the 0x7C00 is not hoisted into sl (b is set
   twice in the loop, so it is not a movable).
   Side fact: the sibling `StatusScreen_FadeInPalette` still MATCHes with
   `PALETTE_EXTRACT_CHANNEL(b, color, 31744)` in place of its `b = 31744; b &= color;`;
   `StatusScreen_FadeOutPalette` does not (36/40). Not enough to call the macro shared.

## LUN_READ_CONTACT_FLAG (Lun_HandlePlayerContact): open

The site-1 apply's constant 2 is replaced by `phase` in cse2 because `phase` is set once to a
constant (any block knows `phase == 2`: the three "looks" in `why 590` all substitute, and
`CSE_NOFOLLOW=1..7` change nothing). The macro reassigns `phase`, so it stops being a
constant register. The plain reassignment `phase = Lun_ReadContextFlags(actor, phase);`
(36-41 differing) fails for another reason found here: `Lun_SetState`'s byte store expands to
`(ior (subreg:SI (reg:QI 158)) (subreg:SI (reg:QI 159)))` at line 50, which cse folds to a new
pseudo `= 2` (insn 364), set once, which cse2 then uses for both applies' 2 and global alloc
puts in r8. Same with a u32/s32 `phase` parameter, `Lun_SetState(actor, 0, phase, 0)`, a u32
`phase` (`build/w3/lu3_*.c`), and with no `phase` variable at all (literal 2 everywhere: 13/13).
`if`/`if-else` instead of the `while (...) { ...; return; }` (28/24): both applies substitute and
the final `*palette` is not reloaded (the while's loop notes are what make the ROM reload it).

## FLICKER_CAPTURE_LOOKUP (FlickerParticle_StartSecondaryBurst): open

Second pass's natural `f2_idxptr.c` (15/17) is one global-alloc decision: the hoisted `255`
(two equal sets combined by combine_movables) takes r8 and `gRandomTable` is rematerialized.
The ROM's in-loop `movs r0, #0xff` is consistent with 255 hoisted but left without a hard
register (reload rematerializes a REG_EQUIV constant), so raising the table is the lever,
but `AGBCC_PRI=66:+100` alone gives 14/14 with shape 26 (1023 then loses sl). New tries:
a polar-velocity inline (`SetPolarVelocity(particle, u8 angle, radius)`, as Skeleton's
`Polar`): 58/58 (the particle parameter adds a giv); a `u8 angle` local with `(u8)(angle + 64)`:
37/41.

## DUST_SAMPLE_ADDRESS (PuzzleBlock_SpawnDirectionalDust): open, structurally much closer

New finding: **why the ROM stores `gRandomIndex` once per case.** flow deletes the first index
store as dead (overwritten by the second with no aliasing read between) only when every read
in between is provably not `gRandomIndex`. In the second pass's `pd_new.c`, even with nothing
but the table read between the stores (diagnostic `pd2_diag_nomem.c`) the store stays: the
table read's address does not resolve to a known base against the hoisted `&gRandomIndex`.
The random helper written as the healing siblings write it, taking the table and an index
pointer (`static inline u32 PuzzleBlock_Random(const u16 *table, u32 *index) { *index =
(*index + 1) & 1023; return table[*index]; }`, called with `gRandomTable, &gRandomIndex`),
removes the first store in every case (`pd4_direct_args.c`).
Second: `position.x - 128 + (u8)sample` folds to `+ 0xFF80` (hoisted into sl). Keeping the
subtraction in its own value fixes it and gives the ROM's order (index, `ldrh x`, `subs #0x80`,
`ldrb`, `adds`): `{ u32 sample = PuzzleBlock_Random(...); s32 x = (u16)position.x - 128;
position.x = x + (u8)sample; }` (`pd5_locals_u16.c`, 81/77 but shape 66; case bodies now
match the ROM instruction for instruction up to registers).
What is left there: (a) the `& 15` constant (four equal sets) is hoisted in loop pass 2
(`13 x 4 x 4 >= 184`) and takes sl from `actor`; `AGBCC_NOMOVE=141` or `AGBCC_PRI=actor:+300`
each give 44-50 differing, shape 44; (b) then the global-alloc order: ROM gives the table r4,
`&gRandomIndex` sb, 1023 r8, actor sl; the draft gives 1023 r7, `&gRandomIndex` r8, table sb.
The current unit's `union DustJitterMask mask = {15}` in `backEdge` is the steering that keeps
15 out of loop.c. Matchsearch store: `build/matchsearch/PuzzleBlock_SpawnDirectionalDust`
(node `locals-u16`).

## SCALE_AXIS, SET_CHILD_SCRIPT, NavMesh_NextNodeSlot

Not worked on in this pass beyond reading (see the second pass). SET_CHILD_SCRIPT's unit also
has an empty-body `do { orientation += ...; slot++; } while (0);` in the loop step that the
linter does not count (a body, but no macro); worth a rule.

## Scope gaps found

* No command prints one function's RTL dump for a pass (`-dN` regmove, `-dL` loop, `-dl` lreg);
  `build/w3/dump.py` does it in 15 lines and was the fastest way to see regmove's ties and
  loop.c's insn counts. Worth a `scope.py FILE.c FUNC dump PASS`.
* `hoist` does not print the loop's real insn count when nothing moves; the threshold test
  needs it (`lsum.py` reads it from the loop dump).
* `why` on a regmove tie lists "a label, branch or call separates them" but not loop notes,
  which is the case every do-while wrapper relies on.

## Hand-off

* Errors: 23 before, 23 after. No source change in `src/`.
* Nearest: PALETTE (one regmove tie, `AGBCC_NOTIE=87` matches `build/w3/pa2_blue.c`; needs C that
  stops `fixup_match_1`'s forward scan between the blue AND and the multiply without loop notes).
* DUST: continue from `build/w3/pd5_locals_u16.c` / the matchsearch node `locals-u16`: find C
  that keeps the four `& 15` out of loop pass 2's hoist (or makes `actor` outrank it), then the
  table/1023 allocation order.
* LUN: the line-50 constant pseudo (insn 364) is the obstacle for every plain reassignment.
