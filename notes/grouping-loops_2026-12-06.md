# Grouping loops (2026-12-06, branches `claude/wk-grouping`, `claude/wk-grouping2`, `claude/wk-grouping3`)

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
| BatFlockBat_Wander (4 sites) | 08010514 | 447-450 | open | `AGBCC_NOEQUIV=table` alone matches the plain deletion: table loses only because its constant REG_EQUIV doubles its life (22 to 44). Second pass: reading the first sample with `roll = ParticleRandom_ReadSample(table) & 255` (as ContactActor_UpdateRoaming does) raises table enough, but that macro's loop notes end cse's block, so gcse then PRE-reuses the gRandomIndex address for the third draw (`AGBCC_NOPRE=1 AGBCC_PRI=table:+2000` matches). Arms/third-draw spellings (24 combinations of randomWith, ReadSample, ReadDirectSample, BatFlock_Random) all stop at 10/9 Third pass: without `table` (gRandomTable at each draw), `table = gRandomTable` plain, and randomValue() in the arms are all 13/13 shape 0 (allocation only). | deletion 13/13; `roll` form 10/9 |
| ClockEvents_Update | 080192FC | 26 | open | the ROM keeps 0 in r5 for the frame reset (HImode) and armed[0] (QImode). Second pass: `s16 result = 0;` declared after frame and returned gets the frame reset and the return right (1/3); cse still folds armed[0]'s `(subreg:QI result)` to the constant, since it follows the frame test's taken branch from insn 1 knowing result = 0 Third pass: the `int`/`u16`/`u32`/`u8` `result` forms are 2/4, `s16`/`s8` 1/3 (armed[0] folds); plain `= 0` stores are 5/7. scope names fact 65 (the store in every branch, cse following jumps), but no natural branch split of armed[0] was found. | `s16 result = 0`: 1/3 |
| SceneMessages_RunScript | 08020A60 | 86 | **rw** | an indexed loop, `s16 *values = &message->value; for (i = 1; i < count; i++) args[i - 1] = values[i];`: loop.c reverses and strength-reduces it into the ROM's pointer walk | MATCH |
| WirelessGameMenu_UpdateSelectionExchange | 08038838 | 32 | **rw** | third pass: the shared inline `WirelessGameExchange_PackCounts(p)` in wireless_trade_menu.h, with every count read as `peer->counts[i]` (no walking copy): the reads give peer the 8 refs that put it above i. The loop is a plain do-while from `i = 0` (as a `for` it is 5/5) | MATCH |
| WirelessGameMenu_UpdateActiveRound | 08038AD4 | 72 | **rw** | third pass: the same inline, `data |= WirelessGameExchange_PackCounts(p) << 16` | MATCH |
| WirelessGameItems_StartOutgoingItems | 0803A6F8 | 888 | **rw** | third pass: `static inline void WirelessGameItem_SetCount(item, amount, pendingFlag)` shared with QueueIncomingItem, clamping its `amount` parameter in place (no `value` copy): the pendingFlag 0 then comes after the pending load, as in the ROM. StartOutgoingItems is a plain `for` loop with `WirelessGameItem_EnterState(q, 4)`, `SetCount(q, p->pending[i], 0)` and `p->pending[i] = 0` | MATCH |
| ContactActor_UpdateRetreat (3 sites) | 0804373C | 14, 58, 63 | open | heavily steered (a union of mask and cursor). It needs a whole-function rewrite | deletion: 60/60 |
| NidhoggrDuelBurst_OnContact | 08047F68 | 17 | **rw** | `branches=`: assign contactDirection in each arm | MATCH |
| TetherActor_BeginAuxiliaryState | 08049364 | 864 | open | second pass: written out (`if (out of range) cell = 0; else cell = rows[z] + x;`) `AGBCC_NOEQUIV=cell` alone matches: the first set, `cell = 0`, gets a REG_EQUIV that doubles cell's life, and the later non-constant set drops the note but not the doubling. Putting the non-constant set first changes the layout (10/10). QuestBarrier_InitializeFromScript's nested-call form gives 20/20 | 20/20 |
| StageIconDisplay_TickReveal | 08055C04 | 7 | open | second pass: `struct ProjectedDisplayEntry *indicator = &display->indicators[*revealed]` gives the ROM's address shape (the old `(*revealed + display->indicators)` is not needed); what is left is display (9 refs) against the revealedCount address (5 refs: needs 4, or display 10) Third pass: written plainly with an `indicator` local for `&display->indicators[display->revealedCount]` the shape is right (13/13, shape 2); cse's revealedCount address (priority 5000) beats display (`AGBCC_PRI=display:+346` leaves 1/1). | 13/13, shape 2 |
| PileDriverRig_TickRise | 08059AC4 | 26 | open | the loop's end note stops cse from following into the else arm (fact 193). cse follows a jump only when the target label has one use and a BARRIER before it (cse_end_of_basic_block); no natural spelling with a second use was found | shapes `split`: 11/7 |
| SceneActorRegistry_UpdateActors | 08070FA8 | 31 | open | local-alloc of the =gGameState address: it needs 5 refs and has 3. The whole function is a goto loop, and `while (actor)` is worse (81/85) | 7/7 |
| SceneActorTerrain_FindOpenNeighborDirection | 080B713C | 996 | **rw** | first pass: `else!` (the step in both arms, with `for (i = 0, mask = 3; ...)` and a `u8 mask`). Second pass: `if (direction == opposite) { direction = (direction + 1) & 3; continue; }`, no mask local | MATCH |
| Sword_UpdateDamage (2 sites) | 080F645C | 62, 63 | **rw** | the rival (pseudo 197) is the unknown548 counter pointer inside the file's `IncrementCounter` inline. Written as an if/else that stores in each arm (`if ((s16)*value < 9999) *value = *value + 1; else *value = 9999;`) instead of one ternary store, flow counts both stores and jump2 merges them; the two loops and their brace blocks go, `u32 flags` stays (the ROM loads it with `ldr`) | MATCH |
| PanelText_DrawDecimal | 0810D60C | 18 | **rw** | subtract from a copy, `remaining = value`, as Hud_DrawDecimalDigits does (value had 7 refs and needed 9) | MATCH |
| MotionActor_DispatchRequestedState | 0811A030 | 54 | open | zero (4/58) must outrank state (6/85). The unit leans on steering (a `zero` parameter in SetCallback, `TestStateFlags` returning a pointer): a flat natural rewrite is 70/47 because the ROM keeps the u8 inline results (`movs r0, #1; b; movs r0, #0; cmp r0, #0`), so the boolean inlines are real; a rewrite should keep them | 1/1 |
| Collider_ScheduleUpdates | 0811B094 | 31 | **rw** | delay is computed in each quota arm (`Div(count + 2, 3) - 1`) | MATCH |
| PanelText_DrawDigits | 0811D270 | 627 | **rw** | as in DrawDecimal | MATCH |
| SceneActorTarget_UpdateWaitThenReturn | 08136F58 | 53 | open | bit (3 refs, live 48) needs 4. Using `bit` for the motionFlags mask is worse. MoveTo uses `bit` as both the mask and the group offset of `destination` (both are 0x200), which is a steer. A rewrite on SceneActorRoute_UpdateContactRecovery's TryRoute is 27/29 | 13/13 |
| Player_StartStatusTimer | 0813D834 | 586 | open | the loop's labels bound how far cse follows (fact 193) | deletion: 17/15 |
| Player_GetForceDirection (2 sites) | 08140F40 | 97, 98 | open | second pass: written like its sibling TetherActor_AdjustSlopeMovement (early `return -1` for each blocked test, `d = (d + 1) << 5; return d;` at the end of each arm) d has 20 refs, priority 2973 against 3000: `AGBCC_PRI=d:+40` matches. `d++; d <<= 5; return d;` in each arm gives enough refs (2/2) but regmove then ties the add in place (`adds r4, #1` against the ROM's `adds r0, r4, #1`). A `switch` for the diagonal offsets fixes allocation but lays out a compare tree Third pass: with the shared `SceneActorTerrain_Width`/`SceneActorTerrain_GetCell` inlines from scene_actor_terrain.h (the sibling's), `(u16)p->position.x & 255` and `octant = (octant + 1) << 5; return octant;` in each arm the diff is allocation only (34/34, shape 0): octant (20 refs, live 269, 2973) must beat the GetCell inline's `override` pseudos (3 refs, live 10, 3000); `AGBCC_PRI=octant:+28` matches. `neighbor = 0` before octant gives live 268 and needs +16. `octant++; octant <<= 5` has the refs but ties the add in place (2/2); `return octant = ...`, a goto to one `return -1`, a `cell` local and `shapes` types do not help (build/gl3/gfd/ on claude/wk-grouping3 is scratch). | sibling form: 34/34 shape 0 (+28 priority) |
| ActorSoundPhase_UpdateConditionalStop | 081A8820 | 42 | **rw** | rewritten on `vanargand_pair_attack.h` like ActorSoundPhase_UpdateStop: `if (q->mode == 0) Vanargand_EnterAction(p, 16); else ... 13`. A sweep of the p/q alias at each use found the match | MATCH |
| DarkLoan_CreateHiddenDisplay | 081BD854 | 726 | open | second pass: the rate field address (3 refs, live 9) must outrank panel (12 refs). Flat `panel->rate = rate; if (rate < 2 \|\| rate > 9) ...`, a rateField local, `rate - 2 > 7`, a SetRate inline and a switch all stay at 13/13 or worse; `why` offers only the store written again in both arms of `if (panel)`, which nobody would write | 13/13 |
| Otenko_StartProjectedMove | 081D010C | 43 | **rw** | `branches=`: targetAngle in both arms of `m->dir <= 7` | MATCH |
| Otenko_EnterProjectedIdle | 081D07D8 | 32 | open | the whole body is one block, so it is local-alloc: the 0 constant (7 refs) must come before projection to take r4. A shared state-entry macro was tested and rejected: wrapping the same five statements in do/while (0) breaks Otenko_SetBehaviorTwoFromScript, Otenko_CreateFromScript and Otenko_StartProjectedMove | 12/12 |
| TutorialOtenko_ConfigureInteractionChildFromScript | 081E9E44 | 2326 | open | orientation's priority. It is tied to the SET_CHILD_SCRIPT macro, which is itself a single-use-macro error | 9/9 |
| ModeMenu_Update | 081EB8E0 | 167 | **rw** | the goto loop becomes `for (i = 0; i <= 15 && key == unlock[i]; i++)`. magic had 2 refs and needed 3, and loop depth supplies the weight | MATCH |
| SpriteTrail_CreateFixedEffect | 081F28C4 | 38 | open | second pass: the `register` keywords change nothing (dropping them alone still matches). A block-local `struct TrailVector *position = &p->position;` at the top of each loop, with no `saved`, gives the ROM's allocation: gcse makes the loop 2 copy itself, and its pseudo gets 3 refs because the first copy sits in loop 1 (draft `build/gl2/st_k2.c`, 2/2). Left: the ROM places that copy right after `tail = p->tail`, before `sprite = head; history = p->history; i = 3`, so in the original those three are not in the preheader block; the ROM's order fits loop.c making them (a reversed counter, a reduced `&p->history[i]` and a reduced sprite giv), but a 0x2c stride multiplies with `muls` and is never reduced. Indexed loops, a single walking pointer, a sprite copy in the loop, a do-while and a shared inline are all worse Third pass: the ROM's loop setup is loop.c's: written `for (i = 0; i < 4; i++, sprite++, head++)` with `Vector3_CopyComponents(&p->history[i], position)`, loop.c reverses the counter and reduces history (r8 = p + 0x14, then i = 3) after gcse's copy, as in the ROM; with a block-local `position` in loop 1 and `position = &p->position` before loop 2 (draft r2both: 2/2), the only difference left is C's `sprite = head` (and `sprite = tail`), which sits before the copy and the ROM has after it. A 0x2c-stride `&head[i]` is never a giv (the multiplier is a register), so sprite must stay a C walk; `struct DisplaySequenceSprite *sprite = head` in the loop is coalesced. The plain `saved = position` copy is 4/4 (saved needs 3 refs to beat pool). | r2both 2/2 (order of `sprite = head` only) |
| SpriteTrail_CreateMotionEffect | 081F2A08 | 37 | open | the same tail as CreateFixedEffect, instruction for instruction from 0x7A: whatever fixes one fixes the other | 4/4 |
| Sprite_RenderScaledList | 08214B44 | 495 | open | allocation order of p and the gSpriteListHeads constants Third pass: `for (p = gSpriteListHeads[gRenderListIndex]; p; p = p->next)`, the early-return form and a do-while are all 25/25 shape 0: p (30 refs, live 155) needs 32 refs (or resource 20) to beat resource (22 refs, live 105); `AGBCC_PRI=p:+640` matches. `shapes` on the resource and arm lines finds no flip. | 25/25 |
| Sprite_RenderCameraRelativeList (2 sites) | 08214D20 | 575, 576 | open | as in RenderScaledList | 22/22 |
| Palette_ApplyObjectFade | 08217430 | 107 | open | src (13/32) needs 15 refs to beat dst (11/25). Palette_ApplyBackgroundFade's operand order does not change it | `*src++` / `*dst++` forms: 6/6 |
| ResourceRegistry_AllocateEntry (inner) | 0821A184 | 10 | **del** | | MATCH |
| ResourceRegistry_AllocateEntry (outer) | 0821A184 | 16 | open | entry (priority 5000) must outrank i (6315: 9 refs, live 54). `AGBCC_PRI=entry:+1316` matches. Second pass: declaration order, `++count > 31`, `>= 32`, `return NULL`, a while loop, `entry = 0` and returning from inside an endless `for` stay at 8/8 or worse; indexed `&gResourceRegistryEntries[i]` is 13/19 | 8/8 |
| Random_InitValueTable | 082210B8 | 12 | open | second pass: plain body, `<= 1023`, a `shift` local, `value >>=`, u32/int/u16 i, and a pointer walk all stay at 7/7 or worse; the strength-reduced table pointer must outrank =1023 (5000) Third pass: all of the plain body, a `table` local, `*table++`, a `shift` temporary and `value >>=` are 7/7 shape 0: the reduced table pointer (pseudo 51) needs `AGBCC_PRI=51:+335` over the 1023 constant, whose REG_EQUIV doubles its priority to 5000. The grouping loop gave the store loop depth 3. | 7/7 |
| ScalarApproach_ApplyClampedProfileArray | 08221D40 | 13 | **rw** | walk copies `current` and `target`, as ScalarApproach_ApplyProfileArray does | MATCH |
| RfuManager_StartChildConnect | 082237A0 | 49 | **rw** | it is librfu's rfu_LMAN_CHILD_connectParent: written as the SDK source (`for (i = 0; i < gRfuLinkStatus->findParentCount; i++) if (gRfuLinkStatus->partner[i].id == id) break;`, the real `struct RfuLinkStatus` from rfu_compat.h, LMAN constants) it matches | MATCH |
| SunClock_GetPhase (4 sites) | 08228DB8 | 54, 64, 101, 111 | **rw** | the shared cause was the missing inline: the window test as `static inline int SunClock_IsLit(void)` with a `return` at each leaf, and `if (!SunClock_IsLit())`. The returns give the inline's value the refs the four loops gave day; the WRAP/PLAIN macros and the operand temporaries are gone too | MATCH |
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

None of them is gone yet. The SpriteTrail ones change nothing on their own: dropping the keyword
still matches, but the same unit still needs its grouping loop (see the table), so the keyword goes
with that rewrite.

### Counts (second pass)

* Linter errors: 62 before, 54 after. All 8 are grouping loops: 39 sites before, 31 after.
* Warnings: 5,048 before, 5,058 after the new kind, 5,057 now. No landed site added one.
* Sites, by technique:
  * **The original source's form** (the library or the real loop): 2 sites.
    * RfuManager_StartChildConnect: rewritten on librfu's `rfu_LMAN_CHILD_connectParent` (the
      `for` loop over `gRfuLinkStatus->partner[]` with a `break`, the LMAN state names).
    * SceneMessages_RunScript: the argument copy as an indexed `for` loop; loop.c's strength
      reduction gives the ROM's pointer walk.
  * **An inline that returns from each leaf**: 4 sites (SunClock_GetPhase). Each `return` is a
    reference to the inline's value pseudo, so the value the four loops used to steer gets its refs
    from ordinary C. This was the shared cause the brief asked for.
  * **Store in each arm of an if/else inside a shared inline**: 2 sites (Sword_UpdateDamage's
    `IncrementCounter`). It is technique 1 above, applied inside the inline.
* Units checked by `tools/check.py`: all MATCH.

### The four earlier rewrites, reviewed

* NidhoggrDuelBurst_OnContact: natural. The store after the if/else in each arm reads as a
  plain two-case update. Kept.
* SceneActorTerrain_FindOpenNeighborDirection: the `u8 mask` local and the arm copies read as
  contrived. Rewritten as a `for` loop that skips the opposite direction with `continue`; still
  MATCH, no local.
* ActorEffect_SelectFlashingValue: natural (`result` set in each arm, no goto). Kept.
* Otenko_StartProjectedMove: natural. Kept.

### What was ruled out this pass

* Siblings: Trigger_UpdateFalling's form for TetherActor_BeginAuxiliaryState and
  BatFlockBat_HomeToTarget's for BatFlockBat_Wander gave no match (table). RfuManager_StartConnect
  was not needed: the library source fixed StartChildConnect.
* Otenko_EnterProjectedIdle: a macro shared with its siblings, written as the hypothesis, breaks the
  siblings, so it is not the original.
* Cse-scan sites: ClockEvents_Update best is 1/3 (`s16 result = 0` returned). PileDriverRig_TickRise
  and Player_StartStatusTimer: no natural block boundary found.

## Third pass (branch `claude/wk-grouping3`)

### Counts (third pass)

* Linter errors: 54 before, 51 after. All 3 are grouping loops: 31 sites before, 28 after.
* Warnings: 5,057 before, 5,053 after: the unit of StartOutgoingItems loses two const-local and
  two literal-local warnings (its `zero`, `state` and `clear` locals).
* Sites, by technique:
  * **A shared inline that clamps its parameter in place** (the inline a person writes for a
    repeated clamp-and-store): 1 site, WirelessGameItems_StartOutgoingItems.
    `WirelessGameItem_SetCount(item, amount, pendingFlag)` is shared with QueueIncomingItem. The
    second pass's version copied `amount` into `value`, which put the pendingFlag 0 before the
    pending load (6/6); clamping `amount` itself puts it after, as the ROM has it.
  * **A shared inline for a repeated loop, reading the array the plain way**: 2 sites,
    WirelessGameMenu_UpdateSelectionExchange and UpdateActiveRound.
    `WirelessGameExchange_PackCounts(p)` (wireless_trade_menu.h) reads `peer->counts[i]` where the
    drafts walked a copy (`q`): those reads give peer 8 refs, which puts it above i (the second
    pass needed `AGBCC_FORCE=peer:7`). The loop is a do-while from `i = 0`, as in the ROM's draft.
* Tool: `scope.py land` formats only the lines it changed (`clang-format --lines`), so a unit's
  hand-formatted neighbors keep their layout; a new file is still formatted whole
  (`tests/test_land_format.py`). `tests/test_land_pins.py`
  `test_an_empty_do_while_counts_as_a_barrier` fails on this branch before and after the change
  (a non-empty do/while(0) is counted as a barrier); not touched.
* Every changed unit checks MATCH with `tools/check.py`; every includer of
  `wireless_trade_menu.h` checks MATCH. No ROM build was run.

### New closest drafts (scratch under `build/gl3/` in the worktree, not committed)

* SpriteTrail_CreateFixedEffect: 2/2 with the ROM's loop.c setup (indexed `p->history[i]`,
  `for (i = 0; i < 4; i++, sprite++, head++)`, reversed and reduced by loop.c). Only the C
  `sprite = head` / `sprite = tail` placement relative to gcse's copy is left (table row).
* Player_GetForceDirection: sibling form on the shared terrain inlines, allocation only (34/34,
  shape 0, +28 priority for octant against the GetCell inline's `override`).
* StageIconDisplay_TickReveal: the plain form with an `indicator` local, 13/13 shape 2, one
  allocation decision (`AGBCC_PRI=display:+346`).
* TetherActor_BeginAuxiliaryState: `position->y = SceneActorTerrain_GetHeight(
  SceneActorTerrain_GetCellIndex(position), position)` gets the allocation right (the cell value
  outranks actor when actor has 11 refs) but stores through position (`strh r1, [r6, #2]`); the
  ROM stores through actor (+0x3BA), and that store's extra actor ref flips the allocation (20/20).
  Writing the sprite copy through `*position` changes the copy (24/22, 27/25).
* Sprite_RenderScaledList: `for (p = head; p; p = p->next)` is 25/25 shape 0: p needs 32 refs.
* Random_InitValueTable, BatFlockBat_Wander: every plain spelling is allocation only (table row).

### Not attempted this pass (whole-function rewrites, see the table)

ContactActor_UpdateRetreat, SceneActorRegistry_UpdateActors (a goto loop over ~20 single-use
inlines), MotionActor_DispatchRequestedState, TutorialOtenko, DarkLoan, Palette_ApplyObjectFade
(the unit also carries a dead `Video_SetRenderCallbacks` arm), and the single-use wrapper macros.
PuzzleBlock_SpawnDirectionalDust's 8 DUST_SAMPLE_ADDRESS sites are a whole-function rewrite: the
ROM stores s16 coordinates with word read-modify-writes (`point.words.xy & 0xFFFF0000 | low`), so
the original's point type has to be recovered first.

## Hand-off (third pass)

**Landed** on `claude/wk-grouping3` (pushed, no PR), one commit each: the `land` formatting fix
with its test, WirelessGameItems_StartOutgoingItems, the two wireless menus (one commit: they
share the new header inline), and these notes.

**Next step**, closest first:

1. SpriteTrail (both units): find the C that puts `sprite = head` after gcse's copy, on the
   `r2both` draft (`build/gl3/v5.py` generates it). Both the copy and loop.c's inits are right.
2. TetherActor_BeginAuxiliaryState: an actor mention fewer elsewhere, so the actor-based y store
   keeps the allocation.
3. Player_GetForceDirection, StageIconDisplay_TickReveal, Sprite_Render*: one allocation decision
   each, with the knob in the table.

## Hand-off (second pass)

**Landed** on `claude/wk-grouping2` (pushed, no PR): the `register-local` linter kind with its
test, and 5 units in one commit each (SceneMessages_RunScript, FindOpenNeighborDirection,
RfuManager_StartChildConnect, SunClock_GetPhase, Sword_UpdateDamage). No ROM build was run.

**Best leads** (closest first):

1. SpriteTrail_CreateFixedEffect / CreateMotionEffect: 2/2 with a block-local `position` in each
   loop (`build/gl2/st_k2.c` is scratch; the recipe is in the table). Only the placement of the
   copy is left. Both units have the same tail, so one fix covers both and their 3 `register-local`
   warnings.
2. WirelessGameMenu_UpdateSelectionExchange / UpdateActiveRound: a shared counts-packing inline gives
   shape 0 with one forced allocation; what is left is reload rotation.
3. WirelessGameItems_StartOutgoingItems: a `WirelessGameItem_SetCount` inline shared with
   QueueIncomingItem gives 6/6, shape 2.
4. Player_GetForceDirection: the sibling form plus `d++; d <<= 5` gives 2/2, a regmove tie.

**Paper cut:** `scope.py land` runs clang-format over the whole unit, which rewrapped all of
`src/script/demo_manager.c`. For a unit with other hand-formatted functions, copy the function in
and run `tools/check.py` instead.

## Hand-off (first pass)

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
