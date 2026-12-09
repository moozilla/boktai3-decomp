# nat2-effects, 2026-12-09 (DONE.md section 2, group A, pass 2)

## Hand-off

* Slice: the 43 `src/effects/` rows of `done.py --list-target`. Branch `claude/wk-nat2-effects`.
* Done: **7 fixed, 2 excused, 34 residue** (`notes/review/residue/nat2-effects.tsv`). Every
  changed unit passes `tools/check.py`; the linter shows no new warnings in the touched functions.
* Not attempted beyond reading (pass 1 spent 40-190 compiles on each): ImpactFragmentGroup_SpawnRadial,
  EnemyAttackParticle_UpdatePool, SparkParticle_Spawn, and the local-union in TimedEffect_UpdateHoming.
  They are in the residue file marked as such; a successor with time should start there.
* Next step: the residue falls into a few compiler decisions shared by many functions (below). A
  tool or idiom that solves one class clears several rows at once; the flag-order class alone is
  10 functions.

## Tally

| outcome | functions |
|---|---|
| fixed | BallisticSpriteEffect_DestroyManager, BallisticTrail_OnStop, FollowingSpriteEffect_OnStop, ActorGlyphTrail_HideParticles, StagedEffect_WaitForScript, BlinkingSprite_UpdateExpiry, SunDiscPool_SpawnDisc |
| excused | EnemyAttackParticle_Emit (duplicate-branches: the ROM has a separate mode 4 arm), TimedEffect_UpdateManager (const-local: the ROM still compares the always-zero value, so the original tested a variable) |
| residue | 34, see the TSV |

## What worked

* The fixes were all small functions where pass 1 had kept a `zero`/`one` local by habit: the plain
  literal (or the file's own `StagedEffect_SetState` inline) matches at once. Several needed no
  more than deleting the local.
* Removing only the flagged local, and leaving the rest of a pass-1 function alone, matched where a
  full rewrite did not (SunDiscPool_SpawnDisc: `if (pool->suspended) return;` and the compiler
  reuses the tested register for the later zeros).

## Residue classes (the blocking decisions)

1. **Flag order** (10 functions in `projectiles/`): plain `p->flags |= K` emits the field load
   before `movs rK`; the ROM sets the constant first. A bitfield store gives the constant-first
   order but narrows to a byte; an inline flag helper would, but that moves the constant into a
   helper argument, which the brief rules out.
2. **Hoisted constant placement** (SabataFrost_Initialize, SceneEffect_InitializeEmitterOptions,
   SpriteParticle_AllocateSlot): loop.c puts a hoisted 0 or 1 after the preheader's pointer setup;
   the ROM sets it before. 1-5 insns off.
3. **Early zero for later stores** (SceneTransition_Begin* x3, SpriteNotice_Create,
   HealthRestoreEffect_Init, SceneEffectRing_Update): the ROM computes 0 earlier than the first
   literal use and cse reuses it. 1 insn off in four of them.
4. **Random-table allocation** (bat flock, radial/spiral/linked bursts, flicker): which of table,
   1023 and the sine base is hoisted or gets a register. Pass 1 and pass 2 both failed here.
