# Applying the proven idioms to the nat2 residue (lane idiom-apply, 2026-12-09)

Tags: #phase3 #naturalize #compiler

## Hand-off

* **Tally: 3 fixed, 0 excused, 11 rows given new "tried" entries**, all other rows triaged as
  not fitting a proven form (below). Branch `claude/wk-idiom-apply`.
  * Fixed (rows removed from `notes/review/residue/`): **Sabata_InitFromScript** (counted
    loops), **Armor_UpdateAlignedStrikeDecision** (field store instead of a parked pointer),
    **Sabata_ApplyPendingDamage** (field access instead of parked pointers, plus the existing
    `SceneActorState_EnterAction`). Each unit passes `tools/check.py`; lint per file: no new
    warning, group B unchanged (Sabata_ApplyPendingDamage 5 -> 3 warnings, literal-param 3 -> 3;
    Sabata_InitFromScript 1 -> 0, Armor_UpdateAlignedStrikeDecision 6 const-local -> 0).
  * Skipped as instructed: the mask-first class (constant loaded before a flags/field load) and
    the gRandomTable union class.
* **Next step.** One new idiom (below: the zero a reversed loop leaves behind). The rest of the
  residue is allocation order or the two classes awaiting the owner decision; more idiom
  search over these rows is unlikely to pay. SceneActorRegistry_DefeatActorsFromScript is the
  closest open case (15/11 with ContactPosition_Set, see its row).

## Fixed

| function | form | compiler evidence |
|---|---|---|
| Sabata_InitFromScript | the three palette-tile copies as `for (i = 0; i < 16; i++) CpuSet(src, boss->tilesN[i], ...)` over `u8 tilesN[16][0x20]` rows; `zero` local gone | see the new idiom below |
| Armor_UpdateAlignedStrikeDecision | `actor->decision = 0; actor->secondaryCooldown = 0; actor->sequenceTimer = 0;` and every other `*decisionPtr` written as `actor->decision` | through the field, cse keeps one SImode zero for the byte and both halfword stores (ROM `strb r0` then `strh r0` twice); through the parked `u8 *` it made a QImode zero and fresh HImode zeros |
| Sabata_ApplyPendingDamage | `p->slowDown`, `p->hitstun`, `base->health` read and written as fields; `base->health = 0;` then `SceneActorState_EnterAction(base, Sabata_UpdateRemovalSequence, 0xd)` | with `health` parked in a pointer the death branch needed an `s16 clearedHealth[1]` and a `zero` local to reproduce two zero registers; with plain fields the literal gives them |

## New idiom: the zero a reversed counted loop leaves behind

**Shape.** The ROM sets `movs rK, #0` right after a run of counted loops (here three `CpuSet`
loops whose counters run 15..0) and every later zero store in the function reuses `rK`. The
matched C had a `zero` local assigned at that spot.

**C.** Write the loops as ordinary `for (i = 0; i < 16; i++)` loops over an indexed array. loop.c
reverses the counter (the ROM's `movs r4, #0xf ... subs r4, #1; bge`) and emits a zero after the
third loop (insn 2028, pass `loop`, C line of that loop in `build/scope/Sabata_InitFromScript/`),
which cse then hands to the later literal zeros. The hand-walked `dst += 0x20, i--` loops of the
old C had no such insn, so the zero needed a variable.

**Where to look for it.** A const-local zero set right after one or more countdown loops whose
counter is otherwise unused.

## Limits found while applying idiom (b), "index the array"

* **Element size must be a giv multiplier.** A 44-byte (`DisplaySequenceSprite`) or 60-byte
  (`PoolParticle`) element index expands as `movs rK, #44; muls`, a multiply by a register, and
  loop.c's `general_induction_var` takes only constant multipliers (u.i.loop for
  PlayerAttackEffect_UpdateParticles lists just the 16-byte slot giv). So for those structs the
  ROM's walked pointer is the original form, and the idiom does not apply.
* **A downward byte loop compared against its base** (ScriptPanel_Retry: `cmp r0, r1` with
  `r1 = &buttons[0]`) needs the biv eliminated against a pointer; `maybe_eliminate_biv_1`
  (loop.c ~7810) does that only when the giv's add_val is a pointer REG, and an indexed
  `p->buttons[i]` has a `(plus p 0x64)` add_val. With a `buttons` base pointer the giv is not
  worth reducing (8 insns off).
* **ContactPosition_Set needs the vector in memory.** In DarkGenerator_InitializeValueWidgets the
  ROM builds the local `position` in registers as word field insertions; the inline takes its
  address and sends it to the stack (44/36). In SceneActorRegistry_DefeatActorsFromScript the
  set hoists the zero the way the ROM does, but the ROM stores the position through actor
  offsets, not a vector pointer.

## Parked-pointer sweep

`build/scope/drafts/depark.py` rewrites a parked field pointer (`T *v = &x->f; ... *v = 0`)
as plain field access; `batch_depark.py` ran it over every residue function with such a
pointer (79 functions), each pointer alone and all together, with and without the const-locals
the linter names. Only Sabata_ApplyPendingDamage matched with its constant gone (then cleaned up
by hand); several others match with the pointer removed but the constant kept, which removes no
warning, so none of those was landed. Neither script is committed (they live under `build/`).

## Triage of the rows (not fitting a proven form)

Rows whose blocker is an allocation-priority tie (grouping loops, local-union priority), a
jump2 cross-jump, a dead-code or proved-zero side effect, or a constant materialized before a
call or field address with no position fill, loop or parked pointer involved, were read and not
attempted: no proven form changes those decisions. Those whose lane note already lists the
proven form (SetVelocity `Vec_Set`, MotionActor_ParsePosition inline setter, the Vanargand
SetPosition rows, the SceneActorRegistry loop-wide locals) were not repeated.
