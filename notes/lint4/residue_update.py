#!/usr/bin/env python3
"""lint4: append [lint4 ...] blocks to notes/review/residue/lint-errors.tsv (run once from the repo root)."""
from pathlib import Path

P = Path("notes/review/residue/lint-errors.tsv")
ADD = {
    "PileDriverRig_TickRise": "LANDED FOR REVIEW on claude/wk-lint4 as PILE_DRIVER_RIG_START_WANDER(rig) in pile_driver_rig.h (do-while(0) ending in return), used at both sites of the four statements (TickRise, TickHoverSelection), both MATCH. Return-free forms all fail: static inline + return at the call 18/12, plain 18/12, if/else-if 18/12, switch 18/16, low arm first 45/39 (with or without else), ternary rise 29/23. Wander pair (Randomize + SetState(3)) with a trailing return matches at its other four sites (CheckContactTransition, TickSubjectAction x2, TickContactPause). A general set-state-and-return macro at every rig SetState that ends its path breaks TickWandering (1/1) and HoverSelection's state-4 site (11/15). notes/lint4/pdr_*.py",
    "Lun_HandlePlayerContact": "mechanism refined: in the macro form `phase = Lun_ReadContextFlags(actor, phase)` sets phase inside the `? 1 : 0` arm, a block cse2 skips (cse_end_of_basic_block skip_blocks -> invalidate_skipped_block), so phase stops being known as 2 and the later 2 in Lun_ApplyContactFlag stays its own `movs r2, #2`. Every non-loop assignment of phase (both sites, first site only, `if ((phase = ...))`, `if (...) phase = 0`) is 41/47 or 42/52 (the Lun_SetState constant goes global). Other forms: DEBUG_PRINT 5/5, Lun_SetState(actor, 0, phase, 0) 5/5, mask read back from actor->base.phase2A9 25/30, plain if/else with literal 2 (no while) 28/24. notes/lint4/lun_variants.py",
    "SceneActorRegistry_UpdateActors": "local-alloc numbers: =gGameState pseudo 99 has 3 refs over a life of 10 (priority 3000); the address/value pseudos 102/103 of flags868 outrank it; the do-while in RegistryCurrentGame raises 99 to 5 refs. Sibling SceneActorControl_IsEnabledForScene's MatchesScene(scene, gGameState) inline at the region test 7/7; a game local for flags+region 7/7; one ActorInScene(actor, gGameState) inline for both tests 53/51; the registry walk as for(;;)/while(1) instead of goto 104/103 (the loop moves invariants: the original walk is not a C loop). notes/lint4/sar_variants.py",
    "BatFlockBat_Wander": "the file's own sibling idiom `union RandomTableView table` (BatFlockBats_StartLaunch, StartActorChase) 13/13, unchanged; speed read through table 17/14; table read before Math_Atan2 15/15; turn as ternary 20/22. why: table 4 refs, life 22 doubled by REG_EQUIV (1818) vs =1023 (3333); needs 8 refs, or not REG_EQUIV (AGBCC_NOEQUIV=26). notes/lint4/spec_batflock.py",
    "DarkLoan_CreateHiddenDisplay": "plain form re-scored 13/13 shape 0. ROM: rate address r4 (set, strh, strh after the GetDefaultRate call), panel r5. The rate pseudo crosses the call and the branch, so it cannot be local or short; it needs 5 refs. No sibling sets rate from a parameter (InitializeFromScript clamps a script value instead).",
    "ClockEvents_Update": "plain form re-scored 5/7. ROM: one 0 in r5 set before the frame store, used for the frame reset and armed[0] only; armed[1], armed[2], the RunScript argument and the return use fresh movs #0. Not attempted further this pass.",
    "Random_InitValueTable": "plain form re-scored 7/7 shape 0. Not attempted further this pass.",
    "Player_GetForceDirection": "plain form re-scored 34/34 shape 0. Not attempted further this pass.",
    "ContactActor_UpdateRetreat": "plain form (every do-while(0) unwrapped) scored 60/60 shape 0.",
    "ResourceRegistry_AllocateEntry": "plain form scored 8/8 shape 0.",
    "Palette_ApplyObjectFade": "plain form (src++ unwrapped) scored 7/7 shape 0.",
    "SceneActorTarget_UpdateWaitThenReturn": "plain form scored 9/9 shape 18.",
    "MotionActor_DispatchRequestedState": "plain form scored 10/10 shape 0.",
    "Otenko_EnterProjectedIdle": "plain form scored 12/12 shape 0.",
    "StageIconDisplay_TickReveal": "plain form scored 13/13 shape 0.",
    "TutorialOtenko_ConfigureInteractionChildFromScript": "grouping loop unwrapped (SET_CHILD_SCRIPT kept) scored 9/9 shape 18.",
}
lines = P.read_text().split("\n")
out = []
for line in lines:
    f = line.split("\t")
    if f and f[0] in ADD and len(f) >= 4:
        f[-1] = f[-1] + f" [lint4 2026-12-09: {ADD.pop(f[0])}]"
        line = "\t".join(f)
    out.append(line)
P.write_text("\n".join(out))
print("not found:", list(ADD))
