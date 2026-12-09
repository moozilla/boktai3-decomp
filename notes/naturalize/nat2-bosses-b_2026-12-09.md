# nat2-bosses-b, 2026-12-09

## Hand-off

Branch `claude/wk-nat2-bosses-b`. The slice is the second half of the `include/bosses/` and
`src/bosses/` rows of `done.py --list-target`: 43 rows, from SetVelocity (sabata/attacks.c) to
VanargandProjectile_OnContact.

- Fixed: 20. Excused: 2. Residue: 21 rows in `notes/review/residue/nat2-bosses-b.tsv`. Two of
  those rows are partial fixes: VanargandCombat_UpdatePlayerCapture and
  Vanargand_UpdatePartEmergence.
- Reviewer (natreview-a) called one dodge: SetCaptureAnimation's `zero` parameter renamed to
  `sequenceFlags` while both callers pass 0. The rename is reverted, and the row is back in the
  residue TSV with that reason. The branch has origin/main merged in (PR 1175 table renames, no
  conflicts). All sabata (54) and vanargand (306) units match. No changed file has a warning
  kind above origin/main.
- Over the files this branch touched:
  - const-local: 32 to 4.
  - register-local: 10 to 0.
  - duplicate-branches: 1 to 0 (excused).
  - grouping-loop errors: 2 to 0.
  - Group B: literal-local went down from 78 to 59 (Sabata_SetState replaced the state locals);
    literal-param stayed at 39.
  - Every touched unit passes `tools/check.py`, and all 54 sabata units match.
- Held back by the coordinator: the "constant before a field load" class (a). Whether existing mask
  helpers may be used there is an open owner decision. For OnContact, a mask accessor inline does
  match (scratch variant oc4).
- Next step: decide on class (a). Then look at the shared "1 before the player status test" shape
  in Vanargand_UpdatePlayerDrain and VanargandCombat_UpdatePlayerCapture, which may be the same
  missing helper.

## New helpers and their callers

| Helper | Where | Callers | Values |
|---|---|---|---|
| `Sabata_SetState(actor, state)` | `include/bosses/sabata/sabata_actor_state.h` | 24 (combat_states 18, combat_commands 3, position_effects 3) | 1, 4, 6, 7, 9, 0xa, 0xb, 0xc, 0xd, ... |
| `Sabata_TriggerVariant(actor, active, phase, variant)` | same header | 5 (BeginReaction x3, WaitForVariantTrigger, BeginDepletedState) | active 0 and 1; variant 0, 1, 3, 3, 0xe |
| `Sabata_SetControl(actor, callback, phase)` | same header | 2 (FinishLunge with callback ActorAnimation_UpdateDirectional and phase 1; BeginReaction with Sabata_UpdateHitJitter and 0xb) | |
| `SpriteTrail_Project(out, position)` | file-local in each SpriteTrail_Create* unit | 4 (2 per unit) | each sprite's position |
| `Vanargand_SetOscillation(p, frequency, shift)` | earlier this lane | 5 | (8,3), (1,2), (0,0), (1,5), (1,2) |

`SpriteTrail_Project` is file-local because the units disagree on `struct Camera` (several local
definitions), so a header copy cannot see `gSceneCamera->x`.

## Classes and idioms

- **(b) entered-store zero: solved.** Clearing the flag through the field
  (`p->actionEntered = 0;`) instead of `*enter = 0` lets literal zeros match. Applied to 9 rows.
- **(c) inline-entry constants: partly solved.** The constants the ROM loads before a store group
  are a setter's arguments. Sabata_TriggerVariant, Sabata_SetControl and Sabata_SetState
  together fix SabataPosition_BeginReaction and its StartReaction helper, and they replace the
  open-coded copies elsewhere in sabata.
  - Sabata_UpdateLungeApproach is left open: its 0 is set before even the `actor` copy.
  - VanargandHead_InitFromScript is left open: a 0 register is live from entry.
  - Vanargand_UpdatePlayerDrain and Vanargand_UpdateCaptureSetup are left open (see the TSV).
    A shared palette-switch inline matches PlayerDrain but not CaptureSetup, so it is not landed.
- **(d) loop-weighted pointers: solved.** SpriteTrail_CreateFixedEffect and
  SpriteTrail_CreateMotionEffect were rewritten as counted loops over `head`/`tail`, with
  `&p->history[i]` and a projection inline. gcse then makes the saved position copy that the
  grouping loop and `register` used to force. No warnings are left in either unit.
- **(a) mask-first: held back.** See the hand-off.
- **(e) gRandomTable union in EmitRandomBursts: not attempted again.**

## Tally

Fixed (20):
- FinishLunge
- ActorSoundPhase_StartAnimation15
- SetAnimation (VanargandCombat_UpdatePlayerCapture unit)
- Vanargand_RunDefeatSequence
- Vanargand_UpdateTimedAnimationAttack
- Vanargand_UpdatePartGroundStrike
- Vanargand_UpdatePartSidestep
- Vanargand_UpdatePartOffsetStrike
- Vanargand_UpdatePartPairedStrike
- Vanargand_UpdatePartImpact
- Vanargand_UpdatePartVerticalOscillation
- VanargandCombat_UpdateFlankingStrike
- VanargandCombat_UpdateGuardedApproach
- VanargandCombat_UpdatePlayerApproach
- VanargandCombat_UpdateRisingStrike
- PairedSceneActor_UpdatePlayerCapture
- SabataPosition_BeginReaction
- SabataPosition_StartReaction (removed; replaced by Sabata_TriggerVariant)
- SpriteTrail_CreateFixedEffect
- SpriteTrail_CreateMotionEffect

Excused (2):
- VanargandHead_DispatchPendingCommands (duplicate-branches)
- Vanargand_Init (dead-code)

Residue: see the TSV.

## Tool note

The "false MATCH" from `scope.py try` on OnContact was a reading error, not a scoring error.
`try` sorts rows best first, and the variant path sat at the end of a long line. The output was
cut to 60 columns, so the MATCH row (the fourth variant, the mask accessor) read as the first
variant passed. `try` now prints the variant's file name at the front of each row; the
regression test is `tools/scope/test_try_rows.py`.
