# natreview-a, 2026-12-09: independent review of the nat2 rewrite branches

## Hand-off

This review covers five branches, each compared with its merge base `64d39c1725`:
`claude/wk-nat2-bosses-a`, `-bosses-b`, `-monsters-a`, `-monsters-b` and `-ui`. I made no
change to those branches.

- **Matching.** Every changed unit, and every unit that includes a changed header, passes
  `tools/check.py`. The counts are bosses-a 235, bosses-b 127, monsters-a 60, monsters-b 10 and
  ui 13, with no failures.
- **Linter.** `tools/concessions.py` on the changed files shows no new error on any branch. No
  group B count (`literal-local`, `literal-param`) went up. Per-function counts are a different
  story: in monsters-a, 14 of the "fixed" functions removed a group-A `const-local` by adding a
  `literal-param` row. The net literal-param count still fell (76 -> 70) only because unrelated
  `ContactCollider_*Flags(.., 4)` rows were removed at the same time.
- **Verdicts.** 112 claims were reviewed: 75 natural, 24 dodge, 13 excuse valid and 0 excuse
  invalid. Per-row data is in `notes/review/natreview-a.tsv`.
- **Next step.** Revert the dodge commits listed below before integration. Most of them belong
  in the "constant first" residue classes the lanes already describe. Most of the reverted
  monsters-a commits also contain field-typing work worth keeping, which can be re-landed with
  the `one` local left in place as residue.

## Rule used for helpers

A new helper, or a new helper parameter, is a dodge when the argument is the same literal at
every call site and the parameter is not part of the operation's natural signature. Examples
are a renamed `zero` parameter, a single-caller mask parameter, or a one-call wrapper. In that
case the helper's only job is to make the constant an inline-entry pseudo.

A helper counts as a real operation in these cases:

- it has several call sites with varying arguments;
- it mirrors an existing operation whose arguments vary;
- it is a generic vector setter.

## Totals

| branch | claims | natural | dodge | excuse valid | excuse invalid |
|---|---|---|---|---|---|
| nat2-bosses-a | 19 | 14 | 3 | 2 | 0 |
| nat2-bosses-b | 37 | 34 | 1 | 2 | 0 |
| nat2-monsters-a | 26 | 10 | 14 | 2 | 0 |
| nat2-monsters-b | 17 | 7 | 5 | 5 | 0 |
| nat2-ui | 13 | 10 | 1 | 2 | 0 |

The bosses-b count includes three partial rows and 15 Sabata functions from commits made after
its lane note: `12553830c8` (SabataPosition_BeginReaction) and `7af85d5b83` (14 combat state
and command functions). Those 14 changed group B rows only.

The bosses-b commit `28c289dd9d` changes `tools/scope/scope.py` (try row naming). It is tooling
and was not reviewed here.

## Dodges and the commits to revert

### bosses-a

| function | revert | why |
|---|---|---|
| Vanargand_ChangeAction, Vanargand_RequestAction | `6bb53ab086`, then `7fd6ac7a94` | The new `phase` parameter is 0 at both call sites (`vanargand_parts.c:1025`, `:1476`). It replaces `u32 zero`. |
| NidhoggrDuel_StartActionMode | `c91ed3f24a` | The `zero` parameter was renamed `index`. All 25 call sites pass 0. |

### bosses-b

| function | revert | why |
|---|---|---|
| SetCaptureAnimation | `caabd9e583` | The `zero` parameter was renamed `sequenceFlags`. Both call sites pass 0. |

### monsters-a

All four direct `ActorControllerMotion_SetFlags(&motion, 1)` call sites are dodges, and so is
the call inside `SelectPairedAttackColliders`. The setter receives 1 at all six sites, and each
use replaced a `u32 one` const-local with a new literal-param row; the linter's own diff shows
+5 such rows. The 7 `reset()` copies became `ArmorLaunchPart_TakeFlags(part, 1)`, a
single-caller inline that carries the mask, with the same `kept = ~mask; kept &= flags`
two-step as before.

`32471e9d97` introduces the setter that later commits call, so revert in reverse order:

1. `57fd2c7e4e`: HeavyAttackCollider, FixedAnimationTransition and LayeredAnimationTransition.
2. `dc0f91d75e`: UpdateTimedMotion. Its SelectFirstCollider change for the retreat motion is
   natural and can be re-landed.
3. `1ba4a9a781`: Armor_UpdateDefeatSequence. Re-land the field rewrite with the `one` local.
4. `045f3d5df6`: Armor_InitFromScript. Re-land the `struct ActorControllerMotion motion`
   typing.
5. `3e600e649c`: the seven reset() copies. Keep `ArmorLaunchPart_TakeQueued` only if its body
   uses no constant-carrying parameter.
6. `32471e9d97`: BreakApartTransition. Re-land the field rewrite with `one` kept in case 0.

The later commits `e84281edd7`, `19c325f424` and `bbafab625c` touch the same headers, so expect
conflicts. Rebuilding the branch without these commits may be simpler than six reverts.

### monsters-b

| function | revert | why |
|---|---|---|
| ActorTrail_RestoreSavedState | `561f4729ad` | `one = 1` was renamed to `health = 1; actor->base.health = health`. |
| SceneActor_ConfigureSecondaryProfileEntry | `8d6e14ee6e` | ProfileEntry_Set has two sites in one function. The index (1) and flags (0) never vary. |
| Ghost_BeginContactReaction | `57106a2991` | Ghost_SlowPlayer has one call site and exists to pass the constant 3. |
| SceneActorTarget_ResolvePendingObjectSkeleton | `7e99b3a76e` | `*(&mask)` became `mask \|= f; f = mask`, which still sets the constant first. |
| Vorn_UpdateDescriptorPursuit | the `flags6D4` hunk of `d775d94978` only | Same respelling. The rest of that commit is natural: QueueDelayedResponse, TrySoloAction and the Vorn_Init excuse. |

### ui

| function | revert | why |
|---|---|---|
| LevelAdvanceDisplay_StartParticle | `f87d9d0497` | `*(&index)` became `LevelAdvance_NextIndex(&index)`, which still takes the local's address. The address-of construct moved into an inline. |

## Borderline calls accepted as natural

- **Sabata_SetState** (bosses-b `7af85d5b83`) is a one-field state setter. It has about 20
  sites with 12 different states, and the codebase has the same shape in FallingObject_SetState
  and SolarRoot_SetState. Every site passes a literal, so a stricter rule would call it a
  carrier.
- **Nidhoggr renames** (bosses-a `2002737030`, `6278aa34d0`): the flagged locals were not
  constants. `quarter`, `half` and `threeQuarters` are computed HP thresholds, and `zeroVector`
  holds a global's address. The linter fired on the names. I tested `zeroVector` (now
  `noOffset`): inlining the global gives a 10-instruction mismatch, so the local matters to the
  match, but caching a pointer before a loop is ordinary C.
- **SetPosition(out, x, y, 0)** (ui `3d724920b9`): z is always 0, but an (x, y, z) setter is
  the natural signature for a ContactPosition.
- **SelectAction(p, 0, 0, choice)** (bosses-a `c93bf33446`): action and subaction are always 0
  in this unit. The signature matches `Sabata_QueueAction`, whose arguments vary. The two should
  be merged once the struct types agree.
- **Ratatosk_SetPaletteEffect** (`shift == 5 ? 32 : 64`): every caller passes 5, but the body
  is a copy of Count's existing `SceneActorGraphics_SetEffect`, the same engine routine.

## Excuses checked against the ROM

I checked each excuse against `scope.py rom` and found all 13 valid:

- ActorResource_GetFixedId: an `ldrb` that is dropped.
- Sabata_UpdatePresentation: `cmp`/`beq` at +0x1FC with two arms.
- VanargandHead_DispatchPendingCommands: three CpuSet copies.
- Vanargand_Init: a dead arm of the shared bank-loader switch.
- Armor_UpdateBehaviorAfterContact: a bit-0 test at 0818B780.
- Axe_FireAttack: a 0x1000 test at +0x16A, followed by two three-call copies.
- Centipede_Init, Skeleton_Init and Vorn_Init: one sp+0x10 fill word. In Centipede_Init it is
  stored twice and used as the source of both CpuSets.
- Slime_UpdateRandomWait: the profile-animation routine appears in about 10 other units.
- Vorn_SelectRetreatRoute: the function is 1684 bytes.
- MessageWindow_Initialize: an `ldrb` that is dropped, at 08031B44.
- PauseMenu_ApplyItemSlot: two ClearItemSlot calls after the item-10 test.

The Vanargand_Init excuse calls a private copy of the loader that also lives in
`vanargand_pair_attack.h`. The copy should be unified with the header version, but the
reasoning about the original source holds.

## Full table

The table lists the claimed fixes and excuses. Every bosses-b function not listed here is
natural; see the TSV.

| branch | function | claimed | verdict | reason |
|---|---|---|---|---|
| bosses-a | Vanargand_ChangeAction | fixed | dodge | phase param always 0 |
| bosses-a | Vanargand_RequestAction | fixed | dodge | forwards the always-0 phase |
| bosses-a | ContactActorPool_Initialize | fixed | natural | union gone, plain loops |
| bosses-a | CountBats_SpawnPairedAdvance | fixed | natural | plain field stores |
| bosses-a | CountBats_SpawnPairedAdvanceCount | fixed | natural | plain field stores |
| bosses-a | HresvelgrState_Restart | fixed | natural | select halves of shared Start* setters |
| bosses-a | NidhoggrDuel_StartActionMode | fixed | dodge | `zero` renamed `index`, 25 sites pass 0 |
| bosses-a | NidhoggrDuelOrb_BeginExpansion | fixed | natural | EnterState(0/1/2), 3 sites |
| bosses-a | Nidhoggr_ApplyPartDamage | fixed | natural | linter false positive; rename |
| bosses-a | Nidhoggr_ReceivePartContact | fixed | natural | linter false positive; rename |
| bosses-a | Nidhoggr_InitParts | fixed | natural | cached global pointer; rename |
| bosses-a | ActorMotion_UpdateTimedPaletteAnimation | fixed | natural | shared palette-effect setter, 6 sites |
| bosses-a | ActorResource_GetFixedId | excused | excuse valid | ROM drops a variant load |
| bosses-a | SceneParticles_SpawnAtPosition | fixed | natural | struct velocity, literal zeros |
| bosses-a | action (helper) | fixed | natural | unused helper deleted |
| bosses-a | Sabata_DispatchCommands | fixed | natural | QueueAction with varying args |
| bosses-a | SelectAction | fixed | natural | mirrors QueueAction |
| bosses-a | Sabata_UpdatePresentation | excused | excuse valid | ROM keeps test and both arms |
| bosses-a | SetProjectileOrigin | fixed | natural | ContactPosition fill |
| bosses-b | SetCaptureAnimation | fixed | dodge | `zero` renamed, both sites pass 0 |
| bosses-b | VanargandHead_DispatchPendingCommands | excused | excuse valid | three CpuSet copies in ROM |
| bosses-b | Vanargand_Init | excused | excuse valid | shared loader switch |
| monsters-a | ActorController_UpdateAnimation | fixed | natural | existing pause and slot helpers |
| monsters-a | ActorController_UpdateBounceParticle | fixed | natural | existing collider select |
| monsters-a | ActorController_UpdateBreakApartTransition | fixed | dodge | `one` -> SetFlags(…, 1) |
| monsters-a | SetLayers | fixed | natural | named bit, shared sequence |
| monsters-a | ActorController_UpdateLayeredMidWithRestoreDelay | fixed | natural | real fields |
| monsters-a | finish (AcceleratePartReturnTurn) | fixed | natural | twin of ArmorLaunchState_SetAction |
| monsters-a | Armor_InitFromScript | fixed | dodge | `one` -> SetFlags(…, 1) |
| monsters-a | reset x7 (InitPartDescent, InitPartStretch, StartPart{Approach,Orbit,Return,Spin}Motion, UpdatePartFlash) | fixed | dodge | TakeFlags(part, 1) constant carrier |
| monsters-a | Armor_RetractPartStretch | fixed | natural | typed struct |
| monsters-a | Armor_UpdateBehaviorAfterContact | excused | excuse valid | ROM keeps the bit-0 test |
| monsters-a | Armor_UpdateDefeatSequence | fixed | dodge | `one` -> SetFlags(…, 1) |
| monsters-a | Armor_UpdatePartWaveXReturn | fixed | natural | shared SetAction |
| monsters-a | Armor_UpdatePartWaveZReturn | fixed | natural | shared SetAction |
| monsters-a | ActorController_UpdateTimedMotion | fixed | dodge | `one` -> SetFlags(…, 1) |
| monsters-a | HeavyAttackCollider, FixedAnimationTransition, LayeredAnimationTransition | fixed | dodge | `one` -> SetFlags inside the new composite |
| monsters-a | Axe_FireAttack | excused | excuse valid | ROM keeps the 0x1000 copy |
| monsters-a | SpriteGroup_InitAnimatedSprites | fixed | natural | plain loop |
| monsters-a | Centipede_ApplyPendingRadialVelocity | fixed | natural | struct pointer stores |
| monsters-b | ActorTrail_RestoreSavedState | fixed | dodge | `one` renamed `health` |
| monsters-b | SceneActor_ConfigureSecondaryProfileEntry | fixed | dodge | constant index and flags in a new helper |
| monsters-b | Ghost_BeginContactReaction | fixed | dodge | one-call helper carries 3 |
| monsters-b | SceneActorControl_ResetTargetFlags | fixed | natural | existing helper |
| monsters-b | RouteActor_ReflectAtRaisedTerrain | fixed | natural | literal zeros |
| monsters-b | SceneActor_BeginReactionAnimation | fixed | natural | typed drawable |
| monsters-b | Octopus_ReleaseCapturedTarget | fixed | natural | existing damage flash |
| monsters-b | SceneActorTarget_ResolvePendingObjectSkeleton | fixed | dodge | constant-first respelling |
| monsters-b | Vorn_QueueDelayedResponse | fixed | natural | direct calls |
| monsters-b | Vorn_UpdateDescriptorPursuit | fixed | dodge | constant-first respelling |
| monsters-b | SceneActor_TrySoloAction | fixed | natural | plain test |
| monsters-b | Vorn_UpdateContactResponse | fixed | natural | flag test, NULL |
| monsters-b | Centipede_Init | excused | excuse valid | one fill word in ROM |
| monsters-b | Skeleton_Init | excused | excuse valid | one fill word in ROM |
| monsters-b | Vorn_Init | excused | excuse valid | one fill word in ROM |
| monsters-b | Slime_UpdateRandomWait | excused | excuse valid | shared routine, constant flags |
| monsters-b | Vorn_SelectRetreatRoute | excused | excuse valid | two copies in ROM |
| ui | MessageWindow_Initialize | excused | excuse valid | ROM drops a mode load |
| ui | MeterDisplay_InitializeWidgets | fixed | natural | plain loop |
| ui | LevelAdvanceDisplay_StartParticle | fixed | dodge | address-of moved into an inline |
| ui | PauseInventory_UpdateItemDiscardSelection | fixed | natural | literal 0 |
| ui | PauseInventory_ComputeConsumableStatDeltas | fixed | natural | real fields |
| ui | PauseInventory_GetConsumableCursorPosition | fixed | natural | vector setter (borderline) |
| ui | PauseInventory_GetItemCursorPosition | fixed | natural | vector setter (borderline) |
| ui | PauseInventory_InitItemPage | fixed | natural | real fields |
| ui | PauseInventory_UpdateConsumableOptionSelection | fixed | natural | plain pad tests |
| ui | SceneHud_OpenStatComparison | fixed | natural | plain loop |
| ui | SceneHud_UpdateStatComparison | fixed | natural | plain loop |
| ui | PauseMenu_ApplyItemSlot | excused | excuse valid | ROM keeps the test |
| ui | SoundTest_Initialize | fixed | natural | SDK CpuFill32 |
