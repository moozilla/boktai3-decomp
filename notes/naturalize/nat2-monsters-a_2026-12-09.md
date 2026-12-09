# nat2-monsters-a, 2026-12-09

## Hand-off

- Branch: `claude/wk-nat2-monsters-a` (pushed, no PR). origin/main is merged in, including
  PR 1175's table renames.
- Slice: the first 35 `src/monsters/` rows of the target list (armor, axe, bat_restore, centipede).
  The queue is done.
- Outcomes after the reviewer's verdict: 9 fixed, 2 excused, 24 residue. Residue rows are in
  `notes/review/residue/nat2-monsters-a.tsv`.
- The 14 functions the reviewer called dodges are reverted to their parked `one` locals:
  - every `ActorControllerMotion_SetFlags(&motion, 1)` site (the helper is gone);
  - the seven `reset()` copies that had gone through `ArmorLaunchPart_TakeFlags(part, 1)`;
  - `ActorController_SelectPairedAttackColliders`.

  The real-field rewrites from the same commits are kept.
- Two more files no longer add a literal-param:
  - ActorController_UpdateAnimation keeps its parked `four`.
  - The break-apart reaction mask keeps its local.
- Checks:
  - All 22 changed files and the 48 units that compile them, or a changed header, check exact.
  - The linter shows 0 errors.
  - No file has more warnings of any kind than on origin/main.
- Warning counts on the 22 changed files, origin/main to HEAD:

  | Warning | origin/main | HEAD |
  |---|---|---|
  | const-local | 27 | 11 |
  | duplicate-branches | 2 | 0 |
  | literal-local | 39 | 37 |
  | literal-param | 75 | 60 |
- Next step: attack the "constant first" residue class as a whole (see "Classes" below). It now
  covers most rows, including the motion bit 0 and `reset()`'s mask. Look for C in which agbcc
  itself keeps a constant in a register ahead of the field load. A setter or local that carries a
  constant does not count.

## Tally

| # | Function | Kind | Outcome |
|---|---|---|---|
| 1 | ActorController_UpdateAnimation | const-local | residue (the pause test uses Engine_PauseBits; `four` is still parked) |
| 2 | ActorController_UpdateBounceParticle | const-local | fixed |
| 3 | ActorController_UpdateBreakApartTransition | const-local | residue (the real-field rewrite is kept; reviewer dodge reverted) |
| 4 | SetLayers | const-local | fixed (inline removed) |
| 5 | ActorController_UpdateLayeredMidWithRestoreDelay | const-local | fixed |
| 6 | finish (Armor_AcceleratePartReturnTurn) | const-local | fixed |
| 7 | Armor_InitFromScript | const-local | residue (the motion field typing is kept; dodge reverted) |
| 8, 9, 12-15, 20 | reset (7 copies) | const-local | residue (dodge reverted) |
| 10 | Armor_InitParts | const-local | residue |
| 11 | Armor_RetractPartStretch | const-local | fixed |
| 16 | Armor_UpdateAlignedStrikeDecision | const-local | residue |
| 17 | Armor_UpdateBehaviorAfterContact | duplicate-branches | excused (the ROM keeps both arms) |
| 18 | Armor_UpdateDefeatSequence | const-local | residue (the real-field rewrite is kept; dodge reverted) |
| 19 | Armor_UpdatePartFlash | const-local | residue |
| 21 | Armor_UpdatePartRebound | const-local | residue |
| 22 | Armor_UpdatePartWaveXReturn | const-local | fixed |
| 23 | Armor_UpdatePartWaveZReturn | const-local | fixed |
| 24 | ActorController_UpdateTimedMotion | const-local | residue (dodge reverted) |
| 25-27 | three actor_controller_transitions functions | const-local | residue (dodge reverted) |
| 28 | Axe_ClearForcedMovement | const-local | residue (1 insn) |
| 29 | Axe_FireAttack | duplicate-branches | excused (the ROM tests 0x1000 and keeps both copies) |
| 30 | Axe_InitAttackCooldowns | const-local | residue (1 insn) |
| 31 | Axe_InitEffectPalettes | const-local | residue |
| 32 | SpriteGroup_InitAnimatedSprites | const-local | fixed (plain loop over `trail[i]`) |
| 33 | Bat_UpdateDefeat | local-union | residue (class of 5 functions) |
| 34 | Centipede_ApplyPendingRadialVelocity | const-local | fixed (`struct ContactPosition *offset`) |
| 35 | Centipede_EnterHitReaction | const-local | residue (2 insns) |

## Classes and lessons

- **Constant first.** InitParts, UpdatePartFlash, UpdatePartRebound, ClearForcedMovement,
  EnterHitReaction and Bat_UpdateDefeat all fall in this class. In each, the ROM has a constant in
  a register that was born before the address or load it pairs with, or that is shared with a
  later use. A literal gets rematerialized at its use, and an inline parameter becomes a
  block-local pseudo.
  - EnterHitReaction comes to 2 insns with the existing `Chase_SetBehavior(actor, 4)` plus
    `SceneActorChase_HalfwordFlagsSet` (which has no callers).
  - Bat_UpdateDefeat's byte-assembled `union HitSparkTable` is shared with Vorn_UpdateDefeat,
    ivy.c, SceneActorReaction_ApplyHitResponse and SceneActorReaction_BeginDefeatBurst. Fix it
    once for all five.
- **Copy kept by a block boundary (Axe_InitAttackCooldowns).** regmove coalesces
  `health = quarter` unless a label or jump separates it from quarter's last use.
- **What worked.**
  - Plain loops and stores on real struct fields (`group->trail[i].x`, `offset->y = 0` through a
    `struct ContactPosition *`) often match outright. Try the most natural rewrite first.
  - Storing through a pointer local keeps the base+offset form, so plain `|=` matches with no
    helper.
  - Shared operations recovered from repeated sequences remove several warnings at once:
    SelectFirstCollider, SelectAttackCollider and Motion0818_SetAction. A shared operation whose only
    job is to carry a constant that never varies (SetFlags(&motion, 1), TakeFlags(part, 1)) was
    judged a dodge and reverted.
