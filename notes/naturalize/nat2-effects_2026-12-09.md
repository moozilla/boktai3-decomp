# nat2-effects, 2026-12-09 (DONE.md section 2, group A, pass 2)

## Hand-off

* Slice: the 43 `src/effects/` rows of `done.py --list-target`. Branch `claude/wk-nat2-effects`.
* Done after the second pass (by class): **12 fixed, 2 excused, 29 residue**
  (`notes/review/residue/nat2-effects.tsv`). Every changed unit passes `tools/check.py`; the
  linter shows no new warnings in the touched units (magic_cannon_departure.c went from 26 to 1).
* Idioms found and disproved: `notes/naturalize/idioms_2026-12-09.md`.
  * Class 3: a three-component set operation, `ContactPosition_Set`, now in the ContactPosition header.
  * Class 2: index the array and let strength reduction build the pointers. The ROM's hoisted
    constant then comes first.
  * Class 1 is disproved for plain C. All 20 pooled-task flag-word sets in the ROM are
    mask-first. It needs an owner decision on a typed flag operation over the shared
    pooled-task header.
* The four functions pass 1 skipped (ImpactFragmentGroup_SpawnRadial, EnemyAttackParticle_UpdatePool,
  SparkParticle_Spawn, the TimedEffect_UpdateHoming local-union) were attempted. Each residue row
  records the blocking decision and the best draft's distance.
  * ImpactFragmentGroup_SpawnRadial's natural indexed rewrite is at shape 90 (from 130). It has
    a matchsearch store.
* Next step: for class 1, the owner decides on the typed flag operation (10 rows).
  * For HealthRestoreEffect_Init and SceneEffectRing_Update: find the original projection inline
    (it has a field store between the y and depth lines) that keeps its four other users matching.
  * Class 4 (random-table hoisting, 7 rows) is untouched in pass 2.

## Tally

| outcome | functions |
|---|---|
| fixed | BallisticSpriteEffect_DestroyManager, BallisticTrail_OnStop, FollowingSpriteEffect_OnStop, ActorGlyphTrail_HideParticles, StagedEffect_WaitForScript, BlinkingSprite_UpdateExpiry, SunDiscPool_SpawnDisc; pass 2: SceneTransition_BeginOffsetMove, SceneTransition_BeginVectorTween, SceneTransition_BeginFirstScroll (ContactPosition_Set), SpriteParticle_AllocateSlot, SceneEffect_InitializeEmitterOptions (indexed loops); also MagicCannonDeparture_StartFadeIn (outside the target list, same unit) |
| excused | EnemyAttackParticle_Emit (duplicate-branches: the ROM has a separate mode 4 arm), TimedEffect_UpdateManager (const-local: the ROM still compares the always-zero value, so the original tested a variable) |
| residue | 29, see the TSV |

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
   the ROM sets it before. 1-5 insns off. Pass 2: these were hand-walked pointers. In an indexed
   loop, strength reduction emits the pointer inits after loop.c's movables. That fixed two;
   SabataFrost_Initialize then keeps two givs for one particle (shape 8).
3. **Early zero for later stores** (SceneTransition_Begin* x3, SpriteNotice_Create,
   HealthRestoreEffect_Init, SceneEffectRing_Update): the ROM computes 0 earlier than the first
   literal use and cse reuses it. 1 insn off in four of them.
4. **Random-table allocation** (bat flock, radial/spiral/linked bursts, flicker): which of table,
   1023 and the sine base is hoisted or gets a register. Pass 1 and pass 2 both failed here.
