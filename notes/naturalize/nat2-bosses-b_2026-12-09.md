# nat2-bosses-b, 2026-12-09

## Hand-off

Branch `claude/wk-nat2-bosses-b`. The slice is the second half of the `include/bosses/` and
`src/bosses/` rows of `done.py --list-target`: 43 rows, from SetVelocity (sabata/attacks.c) to
VanargandProjectile_OnContact.

- Fixed: 17. Excused: 2. Residue: 24 rows in `notes/review/residue/nat2-bosses-b.tsv`. Three of
  those rows are partial fixes: SpriteTrail_CreateFixedEffect, VanargandCombat_UpdatePlayerCapture
  and Vanargand_UpdatePartEmergence.
- Over the files this branch touched, group-A warnings went from 38 to 5 (const-local 28 -> 4,
  register-local 9 -> 1, duplicate-branches 1 -> 0, now excused). Group B did not change:
  literal-local stayed at 56 and literal-param at 39. Every touched unit passes `tools/check.py`.
- Next step: work the residue by class (below). The class (a) mask-first rows and the class (c)
  inline-entry constants are the largest groups left.

## Classes and idioms

- **(b) entered-store zero: solved.** `u32 zero = 0; *enter = 0; ... f(..., zero)` becomes
  `p->actionEntered = 0; ... f(..., 0)`. The fix is to clear the flag through the field rather
  than the `enter` pointer; `enter` stays for the later `*enter = 1`. Found on
  Vanargand_UpdatePartOffsetStrike, then applied to PairedStrike, Impact, VerticalOscillation,
  the four VanargandCombat_Update* approach and strike functions, and
  PairedSceneActor_UpdatePlayerCapture. All 9 matched on the first try.
- **(a) mask or constant set before a field load: open.** Rows: OnContact, HitRecoil,
  CopyContact, SpriteGroup_UpdateExpiringSlot, SpriteTrail_BeginImpact,
  OnEffectMotionComplete, RequestPairReaction. `why` says only the order differs: with any
  literal spelling the load's pseudo is created before the constant's. Tried `1 & x`, `!= 0`,
  `== 1`, `% 2`, a state-setter inline, chained stores and a mask accessor; all were 1-2
  instructions off. An accessor with a mask parameter matches some rows but adds a
  literal-param warning.
- **(c) inline-entry constants: open.** Rows: StartReaction, LungeApproach, InitFromScript,
  UpdatePlayerDrain, UpdateCaptureSetup. The model fix is the one used for
  Vanargand_SetOscillation and FinishLunge: a real setter with u32 parameters whose argument
  pseudos are created at inline entry.
- **(d) and (e): open.** (d) is the loop-weighted pointers in SpriteTrail_CreateFixedEffect and
  SpriteTrail_CreateMotionEffect; each still has its grouping loop. (e) is the gRandomTable hoist
  in EmitRandomBursts; the union local defeats the hoist.

## Tally

Fixed:
- FinishLunge
- ActorSoundPhase_StartAnimation15 (new Vanargand_SetOscillation helper)
- SetCaptureAnimation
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

Excused:
- VanargandHead_DispatchPendingCommands (duplicate-branches)
- Vanargand_Init (dead-code)

Residue: see the TSV.

## Tool note

`scope.py FILE FUNC try V.c` reported the OnContact variant with the literal mask (oc1) as
MATCH. A direct `scope.py V.c FUNC` run and `check.py` both showed it 1 instruction off. The
variant was committed on the strength of that result and then reverted. Confirm a try MATCH with
a direct run before landing.
