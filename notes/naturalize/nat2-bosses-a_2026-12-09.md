# nat2-bosses-a, 2026-12-09

## Hand-off

Branch `claude/wk-nat2-bosses-a` (pushed, no PR). The slice is the first 42 bosses rows of
`done.py --list-target`, from Vanargand_ChangeAction to SetProjectileOrigin. Every row was
attempted.

- **Fixed (13):** the rows' group-A warnings are gone, every touched unit passes `check.py`, and
  group B did not rise.
- **Excused (2):** each is a duplicate-branches case where the ROM keeps the test.
- **Residue (27 rows, 25 TSV lines):** `notes/review/residue/nat2-bosses-a.tsv`. The emitBurst row covers 3 files.

Row 43 (SetVelocity in attacks.c) was left to the second-half worker.

Next step: attack the residue as classes (below). The best lead is a natural construct that
makes a per-pass set of the random table non-movable (loop.c may_not_optimize) without the
single-member union.

## Tally

| # | function | outcome |
|---|---|---|
| 1 | Vanargand_ChangeAction | residue (reviewer dodge, reverted) |
| 2 | Vanargand_FinishImpact | residue |
| 3 | Vanargand_RequestAction | residue (reviewer dodge, reverted) |
| 4 | ContactActorPool_Initialize | fixed |
| 5 | ContactActor_UpdateRetreat | residue (draft in notes/naturalize/drafts) |
| 6 | nextRandomFrom | residue |
| 7 | CountBats_SpawnPairedAdvance | fixed |
| 8 | CountBats_SpawnPairedAdvanceCount | fixed |
| 9 | Count_UpdatePresentation | residue |
| 10 | Count_UpdateSwayReaction | residue |
| 11 | ActorReaction_UpdateCallbackGate | residue |
| 12 | HresvelgrEffectPool_UpdateEntry | residue |
| 13 | HresvelgrState_Restart | fixed: Hresvelgr_SetAction / Hresvelgr_SetReaction |
| 14, 18, 20 | emitBurst (x3) | residue |
| 15 | Hresvelgr_PlayDefeatSequence | residue |
| 16 | Hresvelgr_UpdateAlternatingVolley | residue |
| 17 | Hresvelgr_UpdateBoundaryBarrage | residue |
| 19 | Hresvelgr_UpdateMotionPhase | residue |
| 21 | Nidhoggr_CreateDistanceLimitedEffect | residue |
| 22 | NidhoggrDuel_StartActionMode | residue (reviewer dodge, reverted) |
| 23 | NidhoggrDuel_UpdateCollidersAndPalette | residue |
| 24 | NidhoggrDuelOrb_BeginExpansion | fixed: NidhoggrDuelOrb_EnterState |
| 25-27 | Nidhoggr_ApplyPartDamage, Nidhoggr_InitParts, Nidhoggr_ReceivePartContact | fixed: renamed the computed stage thresholds and the table pointer |
| 28 | palette (ActorMotion_UpdateTimedPaletteAnimation) | fixed: one Ratatosk_SetPaletteEffect in ratatosk.h for 3 units |
| 29 | ActorResource_GetFixedId | excused |
| 30 | Ratatosk_SpawnAnimatedParticle | residue |
| 31 | Ratatosk_UpdateCollidersAndPalette | residue |
| 32 | Ratatosk_UpdateParticleFallAndWander | residue |
| 33 | SceneParticles_SpawnAtPosition | fixed |
| 34 | action (SabataPosition_FindTrackedPointInBounds.c) | fixed: unused helper removed |
| 35 | Sabata_ApplyPendingDamage | residue |
| 36 | Sabata_DispatchCommands | fixed: Sabata_QueueAction(actor, action, choice) in sabata_attack_state.h; action and choice vary per command |
| 37 | Sabata_InitFromScript | residue |
| 38 | Sabata_SelectCombatAction | residue (the end-of-function zero) |
| 39 | SelectAction | residue (always-0 parameters reverted, same shape as the reviewer's dodges) |
| 40 | Sabata_SpawnImpactDebris | residue |
| 41 | Sabata_UpdatePresentation | excused |
| 42 | SetProjectileOrigin | fixed |

## Lever that worked

The lever was inline parameters. Arguments are evaluated into pseudos at the inline's entry,
so a constant the ROM materializes early is often an inline parameter:

- HresvelgrState_Restart
- the duel orb
- Sabata_DispatchCommands

It is natural when the helper is a real field setter shared by several sites (action / subaction /
choice / timer / queued), not a constant moved into a one-off argument. The reviewer rejected the
Vanargand phase parameter and the NidhoggrDuel index rename: those carried a constant that
never varies, so they were reverted.

## Residue classes

1. **Random table kept inside a loop.** Covers emitBurst x3, Hresvelgr_UpdateAlternatingVolley,
   ContactActor_UpdateRetreat and nextRandomFrom, plus Sabata_SpawnImpactDebris for the sine table.
   - The ROM sets the table at the top of each pass and reads it several times.
   - A plain pointer, a direct `gRandomTable[...]`, and an inline parameter per draw all
     pass loop.c's test and are hoisted (AlternatingVolley: 45 ROM/45 draft).
   - The union init is non-movable because it emits a clobber plus a set: two sets make it
     may_not_optimize (scope `hoist` prints "stays ... set 2 times").
   - A plain C form needs either a second set in another block, or a set that follows a
     branch in the body while its uses span blocks. None was found yet.
   - SpawnImpactDebris: scope's lever is a second `sine = table` before the second Scale
     (37/37). In the ROM the store zero (r5) is hoisted in pass 1 ahead of the sine pointer.
2. **Early reused zero.** Covers Count_UpdatePresentation, NidhoggrDuel_UpdateCollidersAndPalette,
   Ratatosk_UpdateCollidersAndPalette, Sabata_InitFromScript, Sabata_SelectCombatAction's last
   two stores, Sabata_ApplyPendingDamage, Count_UpdateSwayReaction and
   Nidhoggr_CreateDistanceLimitedEffect.
   - A zero pseudo is set before a call and stored much later.
   - In the three palette-blend blocks, modes 3 and 4 cross-jump into one tail that stores r6
     (zero set before GetDefaultPaletteIndex) to both blendStep and blendReturning.
   - No natural variable that holds that zero has been found yet. A bound local (`low = 0`)
     would only move the warning to group B.
3. **Constant before field load.** Covers Ratatosk_UpdateParticleFallAndWander,
   ActorReaction_UpdateCallbackGate and Vanargand_FinishImpact.
   - The ROM loads 1 before the field.
   - `|=` forms, operand order, TRUE/1u and a 1-bit bitfield store were tried; none matched.
   - A flag helper would move the constant to group B.
