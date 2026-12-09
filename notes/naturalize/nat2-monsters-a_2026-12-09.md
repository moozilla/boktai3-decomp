# nat2-monsters-a, 2026-12-09

## Hand-off

- Branch: `claude/wk-nat2-monsters-a` (pushed, no PR).
- Slice: the first 35 `src/monsters/` rows of the target list (armor, axe, bat_restore, centipede).
  The queue is done.
- Outcomes: 24 fixed, 2 excused, 9 residue. Residue rows are in
  `notes/review/residue/nat2-monsters-a.tsv`.
- Every changed unit checks exact (26 units), and so do the 76 units that include a changed
  header. The linter shows 0 errors on the changed files.
- Warning counts on the 31 changed files, merge base to HEAD:

  | Warning | Merge base | HEAD | Change |
  |---|---|---|---|
  | const-local | 47 | 5 | -42 |
  | duplicate-branches | 2 | 0 | -2 |
  | literal-local | 42 | 39 | -3 |
  | literal-param | 76 | 70 | -6 |

  Group B went down; it did not rise.
- Next step: attack the "constant first" residue class as a whole (see "Classes" below). Do it
  either with one shared form or with a scope/matchsearch study of when agbcc keeps a constant in a
  register born ahead of the address.
- Review item: a reviewer should look at the direct single-constant calls of
  `ActorControllerMotion_SetFlags(&motion, 1)`. These are in Armor_InitFromScript,
  Armor_UpdateDefeatSequence and ActorController_UpdateTimedMotion, and the helper sits in
  `include/monsters/armor/scene_combat_colliders.h`. Under the "no constant-carrying inline" rule
  they are borderline. The helper is a real shared operation: it is also used inside
  SelectFirstCollider, SelectAttackCollider and SelectPairedAttackColliders. Each direct call
  still counts +1 literal-param, inside the -6 net above.

## Tally

| # | Function | Kind | Outcome |
|---|---|---|---|
| 1 | ActorController_UpdateAnimation | const-local | fixed |
| 2 | ActorController_UpdateBounceParticle | const-local | fixed |
| 3 | ActorController_UpdateBreakApartTransition | const-local | fixed (rewrite on real fields, `actor->anim`) |
| 4 | SetLayers | const-local | fixed (inline removed) |
| 5 | ActorController_UpdateLayeredMidWithRestoreDelay | const-local | fixed |
| 6 | finish (Armor_AcceleratePartReturnTurn) | const-local | fixed |
| 7 | Armor_InitFromScript | const-local | fixed |
| 8, 9, 12-15, 20 | reset (7 copies) | const-local | fixed (shared `ArmorLaunchPart_TakeQueued`) |
| 10 | Armor_InitParts | const-local | residue |
| 11 | Armor_RetractPartStretch | const-local | fixed |
| 16 | Armor_UpdateAlignedStrikeDecision | const-local | residue |
| 17 | Armor_UpdateBehaviorAfterContact | duplicate-branches | excused (the ROM keeps both arms) |
| 18 | Armor_UpdateDefeatSequence | const-local | fixed |
| 19 | Armor_UpdatePartFlash | const-local | residue |
| 21 | Armor_UpdatePartRebound | const-local | residue |
| 22 | Armor_UpdatePartWaveXReturn | const-local | fixed |
| 23 | Armor_UpdatePartWaveZReturn | const-local | fixed |
| 24 | ActorController_UpdateTimedMotion | const-local | fixed |
| 25-27 | three actor_controller_transitions functions | const-local | fixed (`ActorController_SelectPairedAttackColliders`) |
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
    SelectFirstCollider, SelectAttackCollider, SelectPairedAttackColliders, TakeQueued and
    Motion0818_SetAction.
