# Lint errors lane (2026-12-09): single-use-macro and grouping-loop

Tags: #phase3 #concessions #matching

## Hand-off

* Branch `claude/wk-lint-errors` (pushed, no PR). Errors: 42 at the start of this lane (18
  `single-use-macro`, 22 `grouping-loop`, 2 `volatile`), 41 at the end (18, 21, 2). The two
  `volatile` errors were left alone as the brief asked.
* **Landed (1):** TetherActor_BeginAuxiliaryState (`src/objects/coffin/tether_actor.c`). The
  y sample now uses the shared `Terrain_SampleHeight` inline from
  `scene/terrain/terrain_sampling.h` (the same inline ContactActor_UpdateRetreat's ROM has
  instruction for instruction), assigned through an `s16 height` local. `tools/check.py` MATCH
  for the whole unit; the linter diff for the file is the one removed error, no new warning, no
  change in `literal-local` / `literal-param`.
* **Residue (19 functions, every remaining site):** one row each in
  `notes/review/residue/lint-errors.tsv` with the blocking compiler decision, the closest plain
  form and what was tried. ContactActor_UpdateRetreat's plain draft is in
  `notes/review/residue/ContactActor_UpdateRetreat.draft.c`.
* Nothing was landed that a reviewer would call a dodge: no new helper parameter carries a
  constant, no single-use macro, no respelled constant.
* **Next step, closest first** (each is one allocation decision in the plain form; the row gives
  the knob):
  1. Otenko_EnterProjectedIdle with the header inlines `OtenkoActor_SetCommandState` /
     `OtenkoActor_EnterUpdate` (12/12 shape 0, local-alloc 2413 vs 2500).
  2. MotionActor_DispatchRequestedState with two-caller `TestMotionFlags` / `ClearMotionFlags`
     inlines and a `SetUpdate` that stores `timer = 0` (10/10 shape 0, `AGBCC_PRI=56:+33`).
  3. StageIconDisplay_TickReveal `(display->revealedCount + display->indicators)->flags &= ~1`
     (13/13 shape 0, `AGBCC_PRI=display:+346`).
  4. Palette_ApplyObjectFade with `dst++; src++;` (5/5 shape 0).
  5. SceneActorRegistry_UpdateActors with gGameState written directly (7/7 shape 0).
* The commit trailer names the model that actually ran this lane (Claude Opus 5.5), not the
  one in the run brief.

## Mechanism that landed TetherActor_BeginAuxiliaryState

The plain deletion left one global-alloc tie: actor (12 refs, live 108) and the cell index
(4 refs, live 12 doubled to 24 by its REG_EQUIV) both at priority 3333, with actor allocated
first. `AGBCC_PRI=actor:-1` matches. Every rewrite that kept the code the same also kept the
live length, except a narrow typed temporary for the stored value:

```c
s16 height;
...
height = Terrain_SampleHeight(&actor->auxiliarySprite.position);
actor->auxiliarySprite.position.y = height;
```

The s16 conversion adds RTL insns while actor is live (actor's flow live length goes from 108
to 110, priority 3272) and they cost nothing in the final code, since the store into the s16
field truncates anyway. A `s32 height` temporary changes nothing (108). So a typed temporary
whose truncation the store makes free is a lever on a rival's live length when a tie or near tie
is the only difference. It did not help where the margin is larger or where the value is not
stored into a narrow field (StageIconDisplay, MotionActor, Otenko, Player_GetForceDirection:
see their rows).

## Per function (ROM order)

| function | kind | result | closest plain form |
|---|---|---|---|
| PuzzleBlock_SpawnDirectionalDust | macro | residue | 65/62 (`struct ContactPosition point`, pointer-index random inline) |
| BatFlockBat_Wander | loop | residue | 13/13 shape 0 |
| ClockEvents_Update | loop | residue | 5/7 |
| ContactActor_UpdateRetreat | loop | residue | 125/120 whole-function draft |
| TetherActor_BeginAuxiliaryState | loop | **landed** | MATCH |
| StageIconDisplay_TickReveal | loop | residue | 13/13 shape 0 |
| PileDriverRig_TickRise | loop | residue | 18/12 (cse follows the jump) |
| SceneActorRegistry_UpdateActors | loop | residue | 7/7 shape 0 |
| MotionActor_DispatchRequestedState | loop | residue | 10/10 shape 0 |
| SceneActorTarget_UpdateWaitThenReturn | loop | residue | 9/9 shape 18 (`bit` kept, loop gone) |
| Player_GetForceDirection | loop | residue | 34/34 shape 0 |
| DarkLoan_CreateHiddenDisplay | loop | residue | 13/13 shape 0 (gap 3333 vs 9000) |
| Otenko_EnterProjectedIdle | loop | residue | 12/12 shape 0 |
| TutorialOtenko_ConfigureInteractionChildFromScript | macro + loop | residue | 9/9 shape 18 |
| Palette_ApplyObjectFade | loop | residue | 5/5 shape 0 |
| ResourceRegistry_AllocateEntry | loop | residue | 8/8 shape 0 |
| Random_InitValueTable | loop | residue | 7/7 shape 0 |
| FlickerParticle_StartSecondaryBurst | macro | residue | 14/14 shape 26 |
| Skeleton_BeginKnockedFlight | macro | residue | 26/26 shape 0 (gap 1200 vs 3742) |
| Lun_HandlePlayerContact | macro | residue | 5/5 shape 2 |

## Smaller findings

* PuzzleBlock_SpawnDirectionalDust: the ROM's word read-modify-write stores into `point` and
  `size` come from plain field stores into a `struct ContactPosition` local (its
  `aligned(4)` makes it DImode), so the `DustPoint` union is not needed for that part.
* ContactActor_UpdateRetreat: the delta fills are the shared `SceneActor_SetChargeOffset`; the
  ROM's dead `ldr r3, =0x0403B714; mov r8, r3` sits where the plain draft has a gcse copy of the
  table into r8.
* SceneActorTarget_UpdateWaitThenReturn: the one 0x200 register serves the group+0x200
  destination address and the motionFlags `bics`, and it is live before
  `group->destination->pad = 1`, so the original had a 0x200 value bound before that statement.
  Every MoveTo copy in `src/link/session` passes 0x200, so a mask parameter alone would be a
  constant carrier under the review rule.
* Lun_HandlePlayerContact: the ROM's dead `ldr; ands r0, r7` at both sites shows the original
  called Lun_ReadContextFlags and dropped its result.
