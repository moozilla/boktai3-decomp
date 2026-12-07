# Grouping loops (2026-12-06, branch `claude/wk-grouping`)

The linter's `grouping-loop` kind is a single-pass `do { ... } while (0)` used only for grouping. It
steers agbcc in three ways:

* flow counts the references inside it at loop depth + 1, which raises their global-alloc priority;
* its NOTE_INSN_LOOP_BEG/END notes stop regmove's forward tie scan;
* its labels end cse's extended basic block, so cse does not follow into the code after it.

This pass took the 51 sites listed in `notes/scope-gaps_2026-12-06.md` in the ROM order of their
functions. Every site was first tried by plain deletion, alone and together with the function's
other sites (scratch in `build/gl/`, not committed). Then each site was taken on its own.

## Counts

* Linter errors: 74 before, 62 after.
  * All 12 removed errors are grouping loops: 51 sites before, 39 after.
* Plain deletion: 1 site (ResourceRegistry_AllocateEntry, inner loop).
* Rewrite: 11 sites:
  * NidhoggrDuelBurst_OnContact
  * SceneActorTerrain_FindOpenNeighborDirection
  * ActorEffect_SelectFlashingValue
  * Otenko_StartProjectedMove
  * Collider_ScheduleUpdates
  * ScalarApproach_ApplyClampedProfileArray
  * ModeMenu_Update
  * PanelText_DrawDecimal
  * PanelText_DrawDigits
  * ActorSoundPhase_UpdateConditionalStop
  * LinkPlayer_EmitConvergingParticle
* No site landed with a new warning. Every landed unit checks MATCH with `tools/check.py`.

What worked, in order of yield:

1. **Copy the statement after an if/else into each arm** (shapes `branches`, `branches=`, `else!`).
   * Flow counts each copy's references, and jump2 cross-jumps the copies back into one tail.
   * This gives the same priority boost as the grouping loop, in ordinary C.
   * Used for Nidhoggr, Otenko, FindOpenNeighborDirection and ActorEffect.
2. **Fold the computation into each arm** when the loop guarded a shared tail that used a value set
   in each arm.
   * Collider: `Div(count + 2, 3) - 1` in each arm, instead of `count += 2; divisor = 3;` followed by
     one shared `Div` call.
3. **Use the matched sibling's form.** This had the best yield per try: 5 of the 7 siblings checked
   gave a match.
   * ScalarApproach_ApplyClampedProfileArray matches with ScalarApproach_ApplyProfileArray's walk
     copies, `current = values; target = targets;`.
   * PanelText_DrawDecimal and PanelText_DrawDigits match with Hud_DrawDecimalDigits'
     `remaining = value;`.
   * ActorSoundPhase_UpdateConditionalStop matches when rewritten on `vanargand_pair_attack.h` like
     ActorSoundPhase_UpdateStop, with EnterAction in each mode arm (form 1).
   * LinkPlayer_EmitConvergingParticle matches with ConvergingEffects_EmitNearParticle's
     `u16 radiusSample` and `% 64`.
   * Check `tools/relatives.py FUNC --c` first.
4. **Write a goto loop as a real loop.**
   * ModeMenu_Update's unlock-code scan was an unrolled first test, a `loop:` label and a `goto`.
   * As a `for` loop, flow weights the body by loop depth, so the grouping loop has nothing left to add.

## Tool changes

* `shapes` catalog:
  * `branches` copies the statement after an if/else into each arm that reaches it. jump2 cross-jumps
    the copies back into one tail, but flow counted every copy's references (fact 65).
  * `branches=` is the variant that assigns the arm's value straight to the tail's left side.
  * `else` and `else!` do the same for an if with no else: the tail goes into a new else arm (`else`),
    or into the then arm too (`else!`).
  * `postinc` folds `a[i]; ... i++;` into `a[i++]`, and splits it back out.
* `shapes` target `pre:N`. It holds when the variant makes fewer PRE replacements of the expression
  that the as-written compile's replacement N uses.
  * Checked on NavMesh_FindRoute's plain `i++` form: `postinc` flips `pre:9` and takes the diff from
    50/52 to 1/1.
* `pre_records` now reads only FUNC's section of the gcse dump. The unit's other functions have their
  own PRE counts, which restart for each function.
* `separate` fixes:
  * A store through x (`*x = ...`) is not x's next assignment.
  * It now refuses when the value flows past its block to a conditional reassignment.
* Tests are in `tests/test_scope_shapes.py`: branches, else/else!, postinc, and both separate fixes.

## Sites

Result key:

* **del**: plain deletion matches.
* **rw**: a natural rewrite matches.
* **open**: not landed. The decision column names what blocks it.

Priorities are flow's: floor_log2(refs) × refs / live, scaled. "A > B" means the ROM needs A
allocated before B. In the "closest" column, "N/M" means N ROM and M draft instructions differ.

| function | address | line(s) | result | decision | closest |
|---|---|---|---|---|---|
| BatFlockBat_Wander (4 sites) | 08010514 | 447-450 | open | table (4 refs, live 44, priority 1818) must outrank =1023 (3333) and =gRandomIndex (2941). It needs 8 refs or a live range under 24 | a union, direct gRandomTable and moved declarations gain nothing (13/13) |
| ClockEvents_Update | 080192FC | 26 | open | without the loop's labels, cse propagates `zero` as a constant. The ROM keeps 0 in r5 across 3 calls (like fact 65). `zero` is already a const-local warning | deletion: 5/7 |
| SceneMessages_RunScript | 08020A60 | 86 | open | out (3 refs, live 11) must beat &call (5/24, priority 4166). It needs 4 refs. Every respelling of the copy loop gives the same result | 12/12 |
| WirelessGameMenu_UpdateSelectionExchange | 08038838 | 32 | open | allocation order of i, peer and shift | shapes `down`: 13/13 (deletion 15/17) |
| WirelessGameMenu_UpdateActiveRound | 08038AD4 | 72 | open | allocation order of i, e and q | deletion: 58/54 |
| WirelessGameItems_StartOutgoingItems | 0803A6F8 | 888 | open | the ROM hoists 4 and 0 and strength-reduces &pending[i]. The loop is 28 insns, over loop.c's threshold of 26 (23 after one hoist) | natural loop: 9/9 |
| ContactActor_UpdateRetreat (3 sites) | 0804373C | 14, 58, 63 | open | heavily steered (a union of mask and cursor). It needs a whole-function rewrite | deletion: 60/60 |
| NidhoggrDuelBurst_OnContact | 08047F68 | 17 | **rw** | `branches=`: assign contactDirection in each arm | MATCH |
| TetherActor_BeginAuxiliaryState | 08049364 | 864 | open | cell (4 refs, live 24) loses to actor (priority 3529). It needs 5 refs, which would come from the result of the GetCellIndex inline | 20/20 |
| StageIconDisplay_TickReveal | 08055C04 | 7 | open | display needs 10 refs and has 9 | `if (!frame) { Sound; frame = 1; } else if (++frame > 60)`: 2/2, but jump2 cross-jumps the tail |
| PileDriverRig_TickRise | 08059AC4 | 26 | open | the loop's end note stops cse from following into the else arm (fact 193) | shapes `split`: 11/7 |
| SceneActorRegistry_UpdateActors | 08070FA8 | 31 | open | local-alloc of the =gGameState address: it needs 5 refs and has 3. The whole function is a goto loop, and `while (actor)` is worse (81/85) | 7/7 |
| SceneActorTerrain_FindOpenNeighborDirection | 080B713C | 996 | **rw** | `else!`: the direction step goes in both arms | MATCH |
| Sword_UpdateDamage (2 sites) | 080F645C | 62, 63 | open | flags (8/36, priority 6666) must rank below the unknown548 counter pointer (4/14, 5714). `u16 flags` flips the order but loads with ldrh. `why` names the rival as pseudo 197, used once in each bonus arm (`AGBCC_PRI=197:+953` matches). The siblings (AxeArmor_RecordDefeat and the other *_RecordDefeat functions) all use `u16 flags` on a u16 field, but Sword's field is read as a word. Respelling the 0x548 counter (cast, raw offset, inline) changes nothing | `u16 flags`: 1/1 |
| PanelText_DrawDecimal | 0810D60C | 18 | **rw** | subtract from a copy, `remaining = value`, as Hud_DrawDecimalDigits does (value had 7 refs and needed 9) | MATCH |
| MotionActor_DispatchRequestedState | 0811A030 | 54 | open | zero (4/58) must outrank state (6/85). Moving `zero = 0` after the store flips the order but reorders the movs | 1/1 |
| Collider_ScheduleUpdates | 0811B094 | 31 | **rw** | delay is computed in each quota arm (`Div(count + 2, 3) - 1`) | MATCH |
| PanelText_DrawDigits | 0811D270 | 627 | **rw** | as in DrawDecimal | MATCH |
| SceneActorTarget_UpdateWaitThenReturn | 08136F58 | 53 | open | bit (3 refs, live 48) needs 4. Using `bit` for the motionFlags mask is worse. MoveTo uses `bit` as both the mask and the group offset of `destination` (both are 0x200), which is a steer. A rewrite on SceneActorRoute_UpdateContactRecovery's TryRoute is 27/29 | 13/13 |
| Player_StartStatusTimer | 0813D834 | 586 | open | the loop's labels bound how far cse follows (fact 193) | deletion: 17/15 |
| Player_GetForceDirection (2 sites) | 08140F40 | 97, 98 | open | d (17 refs, live 267) needs 23 | 34/34 |
| ActorSoundPhase_UpdateConditionalStop | 081A8820 | 42 | **rw** | rewritten on `vanargand_pair_attack.h` like ActorSoundPhase_UpdateStop: `if (q->mode == 0) Vanargand_EnterAction(p, 16); else ... 13`. A sweep of the p/q alias at each use found the match | MATCH |
| DarkLoan_CreateHiddenDisplay | 081BD854 | 726 | open | rate and rateField both need more refs | 13/13 |
| Otenko_StartProjectedMove | 081D010C | 43 | **rw** | `branches=`: targetAngle in both arms of `m->dir <= 7` | MATCH |
| Otenko_EnterProjectedIdle | 081D07D8 | 32 | open | not yet analyzed beyond the first diff | 12/12 |
| TutorialOtenko_ConfigureInteractionChildFromScript | 081E9E44 | 2326 | open | orientation's priority. It is tied to the SET_CHILD_SCRIPT macro, which is itself a single-use-macro error | 9/9 |
| ModeMenu_Update | 081EB8E0 | 167 | **rw** | the goto loop becomes `for (i = 0; i <= 15 && key == unlock[i]; i++)`. magic had 2 refs and needed 3, and loop depth supplies the weight | MATCH |
| SpriteTrail_CreateFixedEffect | 081F28C4 | 38 | open | the `saved = position` copy across the loop. The unit also has `register` locals, so it needs a whole-function rewrite | 4/4 |
| SpriteTrail_CreateMotionEffect | 081F2A08 | 37 | open | as in CreateFixedEffect: saved and renderOrigin have 2 refs and need 3 to beat the pool | 4/4 |
| Sprite_RenderScaledList | 08214B44 | 495 | open | allocation order of p and the gSpriteListHeads constants | 25/25 |
| Sprite_RenderCameraRelativeList (2 sites) | 08214D20 | 575, 576 | open | as in RenderScaledList | 22/22 |
| Palette_ApplyObjectFade | 08217430 | 107 | open | src (13/32) needs 15 refs to beat dst (11/25). Palette_ApplyBackgroundFade's operand order does not change it | `*src++` / `*dst++` forms: 6/6 |
| ResourceRegistry_AllocateEntry (inner) | 0821A184 | 10 | **del** | | MATCH |
| ResourceRegistry_AllocateEntry (outer) | 0821A184 | 16 | open | entry (priority 5000) must outrank i (6315: 9 refs, live 54). `AGBCC_PRI=entry:+1316` matches. The pointer-walk, break, goto and while forms all give 8/8 or worse | 8/8 |
| Random_InitValueTable | 082210B8 | 12 | open | the strength-reduced &gRandomTable[i] pointer needs +335 priority over =1023 (5000, doubled as a constant) | 7/7 |
| ScalarApproach_ApplyClampedProfileArray | 08221D40 | 13 | **rw** | walk copies `current` and `target`, as ScalarApproach_ApplyProfileArray does | MATCH |
| RfuManager_StartChildConnect | 082237A0 | 49 | open | =gRfuLinkManager (15 refs, live 480) needs 17 refs to beat id (5/72, 1388). `branches` on `work = id` gives the same result, and the stack sweep found nothing | 13/13 |
| SunClock_GetPhase (4 sites) | 08228DB8 | 54, 64, 101, 111 | open | each site matches when deleted alone, but not all four together: day needs more refs than gSunClock's address | one site at a time: MATCH |
| LinkPlayer_EmitConvergingParticle | 082392E8 | 45 | **rw** | ConvergingEffects_EmitNearParticle's form: `radiusSample = ReadDirectSample(...); radius = radiusSample % 64 + 128;`, with `angle & 255` | MATCH |
| ActorEffect_SelectFlashingValue | 0823A028 | 18 | **rw** | `result` is set in each arm of an if/else, with no goto | MATCH |

## Second pass (branch `claude/wk-grouping2`)

### New warning kind `register-local`

`tools/concessions.py` now reports the plain `register` keyword (no asm register name; a named one
is still the scored `pin`) as the warning `register-local`. agbcc honors the keyword in local-alloc
and global-alloc, so a match that needs it is steered, but period C did use it, so it is a warning,
not an error. Macro bodies, comments and src/lib are not counted. Test:
`tests/test_concessions.py` `test_plain_register_keyword_is_a_warning_and_a_pin_is_not`.

The tree-wide warning count rises by exactly these 10 sites (5,048 to 5,058 at the time; errors
unchanged at 62):

* `src/bosses/vanargand/SpriteTrail_CreateFixedEffect.c:18` `position`, `:21` `saved`
* `src/bosses/vanargand/SpriteTrail_CreateMotionEffect.c:17` `renderOrigin`
* `src/bosses/vanargand/VanargandCombat_UpdatePlayerCapture.c:13` `seq`, `:52` `currentState`,
  `:58` `entered`, `:59` `address`, `:90` `next`
* `src/bosses/vanargand/vanargand_parts.c:256` `entering`, `:274` `flip`

## Hand-off

**Landed** on `claude/wk-grouping` (pushed, no PR):

* 12 sites in 11 commits. The two PanelText units share one commit.
* Every changed unit is MATCH by `tools/check.py`, and none has a new warning.
* Tool changes: shapes `branches`, `branches=`, `else`, `else!` and `postinc`; the target `pre:N`;
  and the `separate` fixes.
* `python3 -m unittest tests.test_scope_shapes` passes.
* No ROM build was run; a working branch does not need one.

**Open:** the 39 sites marked open above.

* Almost all are one allocation-order decision: the value the ROM allocates first is a ref or two
  short. A grouping loop supplies those refs by counting them at loop depth.
* Three sites need cse behavior that the loop's labels give, not priority: ClockEvents_Update,
  PileDriverRig_TickRise and Player_StartStatusTimer.

**Next step**, for each open site, before respelling the single statement any further:

1. Run `python3 tools/relatives.py FUNC --c` and compare with the closest matched sibling's spelling.
   * Siblings not yet tried: Trigger_UpdateFalling (53% of TetherActor_BeginAuxiliaryState),
     BatFlockBat_HomeToTarget (41% of BatFlockBat_Wander) and RfuManager_StartConnect (29% of
     RfuManager_StartChildConnect).
   * When the function reads the same object through an alias (`q = p`), sweep which name each use
     goes through, as was done for ActorSoundPhase.
2. Look for a hidden real loop: a goto loop, or an unrolled first iteration.
3. Look for a statement after an if/else that can go into both arms.

Some units need a whole-function rewrite from the ROM first: ContactActor_UpdateRetreat,
SpriteTrail_CreateFixedEffect, SpriteTrail_CreateMotionEffect, SceneActorRegistry_UpdateActors, and
any unit that still has `register` locals.
