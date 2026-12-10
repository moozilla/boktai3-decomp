# helperreview, 2026-12-09: independent review of helper8 (decision 8, mask-first flag helpers)

Tags: #phase3 #naturalize #decision-8 #review

## Hand-off

**Integrator's ruling (applied):** only the 13 naturals are merged. The 5 borderlines were also
reverted. Their residue rows are back to the origin/main text. The kept 17 calls are listed in
`notes/review/decision8_calls.tsv`. `tools/done.py` subtracts exactly those listed sites from the
frozen comparison and prints them on their own line. `tools/test_done_decision8.py` tests it. The
`literal-param` count is now 2,877. That is 2,860 once the 17 listed calls are subtracted, so
the check passes. The figures in the first-pass hand-off below describe the state before this
ruling.

### Borderline, reverted pending the owner

| function | commit reverted | reason |
|---|---|---|
| Spider_UpdateIdleWander | `daf78edf20` | spider.c `HasFlag` is only ever called with 4. Only its same-body copies vary the mask |
| SceneActorReaction_ReturnToRouteEntry | `80943215b9` | skeleton `OrFlags` always gets 4, and the linter does not count it, so the trade is invisible |
| VanargandProjectile_OnContact | `3bd5bac741` | generic `Flags_MaskedWord` on a ContactCollider field with no typed accessor; 1 of about 50 sites |
| Otenko_UpdateStopped | `bc4be87a44` | the only Otenko function that uses `HalfwordFlags_*` on commandFlags; its siblings keep mask locals |
| WirelessObj_ApplyKnockback | `d6a8cee4b3` | borrows `ActorStats_SetDamageFlags` for an untyped overlay struct; the fix is to type the struct |

### First-pass hand-off

* Branch `claude/wk-helperreview`, cut from `origin/claude/wk-helper8`. It reviews all 23
  functions that branch converted (commits `decision-8:`).
* **Verdicts: 13 natural, 5 borderline, 5 dodge.** The dodges were reverted with `git revert`:
  `ed4efb7fc6` (Otenko_UpdateScriptedAnimation4), `7b0692ca75` (VanargandPair_RequestPairReaction),
  `421b565be8` (Sabata_UpdateHitRecoil) and `41f150d81b` (SceneActorPlacement_ShowActor and
  SceneActorControl_RestoreInactiveDefaults). Their residue TSV rows are restored to the
  origin/main text.
* All 22 touched units pass `tools/check.py` (the four reverted units again after the revert).
  `nice make -j4` ends `build/boktai3.gba: OK`.
* **`tools/done.py` fails one frozen count.** `literal-param` is 2,882 against the ceiling of
  2,876 (6 over). origin/main has 2,860, so the 18 kept functions add +22. Unreviewed helper8
  would have been 2,888 (12 over). The helper8 note says "2,815, under the ceiling", which is
  wrong. Its per-function table also sums to +25, but the linter measures +28. The ceiling was
  not changed. Before integration the owner decides on one of these: revert 6 or more further
  rows (the borderlines plus a few group A rows), or treat the decision-8 rows as a separately
  reported line, as row 8 says ("reported on its own line"), and lower the main count elsewhere.
* Next step for the owner: rule on the 5 borderlines below and on the frozen-count conflict.

## Rule applied

The helper8 note (rules a, b, c) was taken as a claim and checked. Beyond that, a conversion is a
**dodge** when the converted function itself applies the same operation to the same field in
plain C next to the helper call. Examples are a helper test of bit 2 followed by plain tests of
bits 0x10000 and 1, or `flags |= 1` and `WordFlags_Set(1, &flags)` in one function. The helper
then sits only where the compiler needed it, and a programmer would not write two styles in a
row. A conversion is **borderline** when it reads acceptably, but the helper fails "callers pass
different masks" under its own name, or the helper is borrowed from another struct's header, or
the function is now the only one of its siblings that uses it.

## ROM check (rule b)

Each site was read with `scope.py rom` through a scratch address-to-function wrapper. A ✓ means
the `movs #imm` comes before the field load.

| group | sites checked | result |
|---|---|---|
| A pooled-task flags +4 | 080459E8 ✓, 081D7C4A ✓, 081FC74C ✓, 08202FAE ✓ | holds |
| D ChaseActor.behaviorFlags +0x2CC | 08070E18 ✓, 08074ED0 ✓, 08136D4E ✓ | holds |
| E Dog flags +0x678 | 080DDE10 ✓, 080DE292 ✓, 080E422E ✓ (all are tests or clears; the converted site is a set) | holds |
| F Spider.flags62C | 080A2680 ✓ (clear), 080A2B28 ✓ (clear), 080A318E ✓ (test 4) | holds |
| G skeleton gate.flags +0x40 | 080B58E0 ✓, 080B6EE8 ✓, 080BBCFE ✓ (all `|= 4`) | holds |
| H ContactCollider.reactionFlags +0x38 | 08004608 ✓, 08008ACA ✓, 0800C4AC ✓ | holds |
| I Sabata flags +0x9C | 0817A898 ✓, 0817B6B8 ✓, 0817DA08 ✓ | holds |
| J VanargandPairAttack.flags +0x9C | 081A6EA8 ✓, 081A7106 ✓, 081A8480 ✓ | holds |
| K ContactCollider.statRewardFlags +0x34 | 08004694 ✓, 0804ACFA ✓, 080515C8 ✓; **0801A7B0 ✗** (`1 << r7`, not a constant) | holds, 1 cited site wrong |
| L OtenkoActor.commandFlags +0xC | 081D05FA ✓, 081D0616 ✓, 081D09C8 ✓; 081CEE98/081CEF62/081CEF74 are the converted functions themselves (circular); **081D04FA ✗, 081D054A ✗** (or of a masked script value), **081CEF2C ✗** (`mvns r5`) | holds on 3 independent sites |
| M damageFlags +0x5EE | 0803C158 ✓, 08116D64 ✓, 0811D0D0 ✓ | holds |

## Per-function table

(a) the helper is typed and pre-existing, with two callers that pass different masks. (b) ROM, as
above. (c) the call reads as written by a programmer, and it is the helper siblings use for that
field. (d) steering was removed, none added. (e) check.py result and lint before -> after
(const-local / literal-param).

| # | function | helper | (a) callers with other masks | (b) | (c) | (d) | (e) | verdict |
|---|---|---|---|---|---|---|---|---|
| 1 | ProjectileTask_BeginImpactAnimation | WordFlags_Set(1) | pooled_motion.c 1/2 on MotionPoolSlot.flags; Sabata_UpdatePresentation 4, 0x20000 | ✓ | yes; same helper as pooled_motion.c on the same layout | `{u8 one}` block gone | MATCH, 1->0 / 0->1 | natural |
| 2 | ProjectileTask_OnDefaultTimedAnimation | WordFlags_Set(2) | as 1 | ✓ | yes | `two` gone | MATCH, 1->0 / 0->1 | natural |
| 3 | ProjectileTask_OnAlternateTimedAnimation | WordFlags_Set(2) | as 1 | ✓ | yes | `two` gone | MATCH, 1->0 / 0->1 | natural |
| 4 | ProjectileTask_UpdateTimedSprite | WordFlags_Set(2) | as 1 | ✓ | yes | block gone | MATCH, 1->0 / 0->1 | natural |
| 5 | Projectile_UpdateTimedRemoval | WordFlags_Set(2) | as 1 | ✓ | yes | `two` gone | MATCH, 1->0 / 0->1 | natural |
| 6 | TimedEffect_UpdateHoming | WordFlags_Set(1,2) x4 | as 1 | ✓ | yes, all four sites converted alike | 4 locals and a dead block gone | MATCH, 4->0 / 0->4 | natural |
| 7 | Projectile_UpdateSecondaryExpiry | WordFlags_Set(2) | as 1 | ✓ | yes | `two` gone | MATCH, 1->0 / 0->1 | natural |
| 8 | ProjectileTask_UpdateExpandingImpact | WordFlags_Set(1,2) | as 1 | ✓ | yes | 2 locals and braces gone | MATCH, 2->0 / 0->2 | natural |
| 9 | Projectile_UpdateResetDelay | WordFlags_Set(2) | as 1 | ✓ | yes | `two` gone | MATCH, 1->0 / 0->1 | natural |
| 10 | ProjectilePool_SteerTowardTarget | WordFlags_Set(1) | as 1 | ✓ | yes; same code as MotionPool_AdjustHeading (080459E8) | block gone | MATCH, 1->0 / 0->1 | natural |
| 11 | SceneActorRegistry_AdvanceInactiveActors | Flags_MaskedWord(1) | CountAvailable 3 and bee.c 0x400, both on behaviorFlags | ✓ | yes; the sibling SceneActorRegistry_CountAvailable uses it on this field | `one` gone | MATCH, 1->0 / 0->1 | natural |
| 12 | SceneActorPlacement_ShowActor | Flags_MaskedWord(1) | as 11 | ✓ | **no**: `!Flags_MaskedWord(1, &f) && (f & 2)` mixes styles in one condition, and the residue row says the helper is there to stop agbcc combining the two tests into `(f & 3) == 2`. The neighbors ResumeResetControl and HideActor in the same file keep `bit = 1` | removes `zero`, but the helper is the steering | MATCH, 1->0 / 0->1 | **dodge (reverted)** |
| 13 | SceneActorControl_RestoreInactiveDefaults | Flags_MaskedWord(1) | as 11 | ✓ | **no**, same as 12 | as 12 | MATCH, 1->0 / 0->1 | **dodge (reverted)** |
| 14 | SceneActorControl_TickActionCooldown (dog.c) | WordFlags_Set(1) | as 1 | ✓ | yes; dog.c already uses `WordFlags_Has(2, flags)` on this word | `one` gone | MATCH, file 2->1 / 83->84 | natural |
| 15 | Spider_UpdateIdleWander | spider.c HasFlag(4) | HasFlag itself is only ever called with 4 (line 700); its per-function copies take 1, 2, 4 | ✓ | yes; it is the same call as the neighboring function at line 700 | `four` gone | MATCH, 1->0 / 40->41 | **borderline**: fails "different masks" under its own name. The fix is to merge the HasFlag_* copies |
| 16 | SceneActorReaction_ReturnToRouteEntry | skeleton_main.c OrFlags(4) | **none**: all 3 existing calls pass 4, and so do Or16 and SetFlagComponent on gate.flags | ✓ | yes; it is the same as lines 180 and 930 | block gone | MATCH, file 2->1 / 79->79 | **borderline**: fails (a) and decision rule (c). The linter does not count OrFlags, so const-local falls with no visible literal-param. That hides steering, and the tool should count it |
| 17 | SabataImpact_CopyContact | ContactCollider_TestReactionFlags(1) | Armor 0x10, 0x20 ...; Count boss 1, 0x800000 | ✓ | yes; the typed header accessor, used with mask 1 (the light flag) in the Count boss too | `one` gone | MATCH, 1->0 / 2->3 | natural |
| 18 | Sabata_UpdateHitRecoil | WordFlags_Set(1) | as 1 | ✓ | **no**: the same function has `eventActor->flags \|= 1` in plain C ten lines earlier, so it sets the same bit on the same field in two styles | — | MATCH, 2->1 / 0->1 | **dodge (reverted)** |
| 19 | VanargandPair_RequestPairReaction | VanargandPairAttack_TestFlags(2) | Vanargand_UpdatePresentation 16, 4, 8, 0x40000 | ✓ | **no**: three parallel `if` tests on panel->flags, with 2 through the helper and 0x10000 and 1 plain. Per ROM 081A7EA0 the 2 is a CSE'd r8 constant reused later, so the helper is there for codegen | — | MATCH, 1->0 / 0->1 | **dodge (reverted)** |
| 20 | VanargandProjectile_OnContact | Flags_MaskedWord(1) on statRewardFlags | WoodenCrate 0x17 (same field); RepeatedEffect 4 | ✓ (1 of 4 cited sites wrong) | partly: ContactCollider has a typed accessor family (TestFlags, TestReactionFlags, TestContactFlags) but none for statRewardFlags; most siblings test the field plainly (26 field-first in ROM) | `one` gone | MATCH, 1->0 / 0->1 | **borderline**: a generic helper on a struct with typed accessors. One of 50 sites converted |
| 21 | Otenko_UpdateStopped | HalfwordFlags_Test/Clear(2) | Test: octopus 0x4000, SolarRoot 0x10; Clear: ivy 0x800, ApplyHitResponse 0x200/0x400 | ✓ (3 independent) | consistent within the function, but no other Otenko function uses HalfwordFlags_* on commandFlags (DispatchCommands keeps `mask = ~4`) | `two`, `m` gone | MATCH, 1->0 / 0->2 | **borderline**: one of about 13 commandFlags sites converted. Its siblings are now inconsistent with it |
| 22 | Otenko_UpdateScriptedAnimation4 | HalfwordFlags_Test/Clear(2) | as 21 | ✓ | **no**: the same function still tests and clears bit 0 of commandFlags with the `one` local (`commandFlags & one`, `~one & commandFlags`), so the test/clear pair appears in two styles | partial; `one` stays | MATCH, 4->2 / 0->2 | **dodge (reverted)** |
| 23 | WirelessObj_ApplyKnockback | ActorStats_SetDamageFlags(1) | coffin_bike 1, sabata_rider 1, character_model 2 | ✓ | partly: WirelessKnockbackActor.flags is the same byte (+0x5EE) as ActorStats.damageFlags in an untyped overlay, so the helper comes from another struct's header. The same file's isBusy keeps `mask = 1` | block gone | MATCH, 1->0 / 0->1 | **borderline**: the honest fix is to type WirelessKnockbackActor over ActorStats. One of 20 sites converted |

## Totals

| verdict | count | functions |
|---|---|---|
| natural | 13 | the 10 group A rows, AdvanceInactiveActors, TickActionCooldown, SabataImpact_CopyContact |
| borderline (kept, owner to rule) | 5 | Spider_UpdateIdleWander, SceneActorReaction_ReturnToRouteEntry, VanargandProjectile_OnContact, Otenko_UpdateStopped, WirelessObj_ApplyKnockback |
| dodge (reverted) | 5 | SceneActorPlacement_ShowActor, SceneActorControl_RestoreInactiveDefaults, Sabata_UpdateHitRecoil, VanargandPair_RequestPairReaction, Otenko_UpdateScriptedAnimation4 |

## Linter delta that remains (vs origin/main)

* const-local: helper8 -28, of which 6 come back with the reverts, so -22 remain.
* literal-param: helper8 +28 (not +25), of which 6 are removed, so **+22 remain**. The tree
  total is 2,882, over the frozen 2,876. The skeleton OrFlags conversion lowers const-local by
  1 with no counted literal-param.
* No other kind changed in any touched file.

## Remarks for the owner

* Group A leaves the projectile family split. scene_projectile.c (`mask = 2` x3),
  TimedSpriteEffect_UpdateDefault and ProjectilePool_Update still use mask locals on the same
  pooled-task word. Converting them would make the family consistent, but it adds more
  literal-param and the ceiling is already exceeded.
* The "different masks" test fails for the file-local helpers in groups F and G. They exist as
  several same-body copies (spider HasFlag_*) or as always-4 setters (skeleton
  OrFlags/Or16). That predates this branch and is worth one consolidation pass.
