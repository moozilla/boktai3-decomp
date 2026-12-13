# Review rv-actorbase: the scene actor base names, 2026-12-13

Tags: #review #readability #scene-actors #monsters #structs

Independent review of `claude/wk-read-actorbase` (notes/read-actorbase_2026-12-13.md). The
question was whether the 25 member names, the four `enum SceneActorState` states and the ten
callback-table names are true. Corrections are on `claude/wk-rv-actorbase`, made from that
branch with the same token rename.

## Rename-only check

`git diff origin/main...origin/claude/wk-read-actorbase -- src` was checked mechanically, not by
sampling: for every one of the 149 files, the removed lines with the 25 old names mapped to
the new ones equal the added lines (whitespace ignored). The only two files that differ are
comment rewraps (`SceneActorTarget_UpdateIdleCounter.c`, `SceneActorBehavior_TestDefeated.c`).
No code changed.

## The central claim

**Holds.** `stateCallbacks[state]` -> a phase table at `phase` -> a leaf table at
`behavior`, in the framework (`SceneActorBehavior_InstallCallbackTables` and its nine
dispatchers) and in every class: every monster update dispatches `stateCallbacks[state]`
(Crow, Slime, Bee, Ghost through a local, the rest directly), no class replaces `stateCallbacks` or a phase table (only the leaf tables), Dog
compares the three bytes as one word (`== 0xC0000`: state 0, phase 0, behavior 12), and the
saved/restored triples (`saved.state/phase/behavior`, Bat, Vorn, Mummy, Tentacle, Skeleton)
treat them together. The bosses that look similar (Sabata, the Vanargand pair) are not
`RoomActor`s and have their own layouts. No per-actor reuse of 0x2A8..0x2AC found.

## Verdicts

| Name on the branch | Verdict | Now | Evidence I used (not the worker's citations where possible) |
|---|---|---|---|
| `state` | TRUE | | the four `stateCallbacks` entries; Crow/Slime/Bee/Ghost updates; `SceneActorRegistry_DefeatActorsFromScript` writes 3 |
| `phase` | TRUE | | the four phase dispatchers index with it; `SceneActorChase_SetPhase` |
| `behavior` | TRUE | | the five leaf dispatchers; `SceneActorControl_UpdateEntryTransition` writes it; Ghoul/Dog/Vorn/Skeleton/Mummy test behavior 6, 16, 18, 20 |
| `stateTimer` | TRUE | | Octopus/Ivy `WaitLimitThenResetPhase` compare it with `gate.duration`; Centipede return step; `SceneActorControl_UpdateSavedControlPhase` consumes its trigger on frame 0 |
| `stateEntered` | TRUE | | Dog writes 1 through a `phase` local together with the triple; `SceneActorReaction_BeginDefeatBurst`; Octopus, Crow, Centipede take it |
| `controlEntered` | TRUE | | `SceneActorControl_OnIdle`, `_ResetDirectionalAnimation`, `_UpdatePersistentAnimation`, Bee's controls, Spider's inline install |
| `controlFrame` | TRUE | | `SceneActorControl_DispatchControl`; Golem's and Spider's inline installs zero it next to `target`; `SceneActorMotionView` got the same name (same offset) |
| `animationDurationScale` | TRUE | | `Anim_SetDurationScale`: `duration = frameWeight * scale >> 6`; Ghost, Lun, Crow pass it; status sets 0x40/3, 0x40/6, 0x15. Centipede also turns by `(64 - scale) >> 4` (a tempo, still consistent) |
| `hitCostFlags` | TRUE BUT RENAME | `hitResultFlags` | `Collision_CalculateDamageResponse` / `_CalculateElementalResponse` set `costFlags` = 1 normal, 2 resisted, 4 effective, then `\|= 8` when both colliders face the same way (struck from behind, +1/4 damage). The worker's "1 when the hit cost nothing" is wrong: `HandleColliderContact` stores 1 on both the zero-cost and the `attack`-cost paths, and every reader treats nonzero as "a hit is being resolved". Readers: 4 -> damage mode 4 and no plain hit sound, 8 -> Vorn/Golem stagger (`SceneActorChase_BeginContactAnimation`). The bits are a result, not a cost |
| `bounceTenths` | TRUE | | `SceneActorMovement_UpdateAirborne`: `y = bounceTenths * abs(y) / 10`, 0 stops. Comment corrected: the 2s in Bat, Bee, Crow, Lun, Ghost are in their init right after `InstallCallbackTables`, not hit paths; Centipede switches 2 (hit) / 8 (retract) |
| `contactObjectId` | TRUE BUT RENAME | `spottedObjectId` | Its two framework readers (`SceneActorBehavior_TestDefeated`, `SceneActorTarget_ResolvePendingObject`) turn it into `tracking.target` and increment `gGameState+0x530`; script proc 2288 prints `gs[0x530]` as VAR 6 of text 5093, "Spotted <VAR=6> times" (the record book). Writers are sensor/attack contacts with a player (`Dog_OnSensorContact`, `Crow_OnAttackContact`, `Mummy_OnAttackCollision`). "contact" said how it is set, "spotted" says what the game does with it |
| `onLanding` | TRUE | | the only call is inside the landing branch of `UpdateAirborne`, after the bounce |
| `actionScript` | TRUE BUT RENAME | `findScript` | Keyword `F`. Run by `SceneActorChase_StartScriptedAction` (Ghoul, Dog, Mummy, Golem), Vorn's `Vorn_UpdateScriptedAction` whose assert string names the original file `vonfind.c`, Skeleton rising and Slime, always right after turning to `tracking.heading` and showing response icon 0/0, and always as entry 0 of the phase 1 table, which the classes enter when tracking flag 8 (target already found) is not yet set. F = find, beside D = defeat and I = item |
| `dropScript` | TRUE | | proc 1133 -> proc 1138 -> command 0x955 `Trigger_CreateDropFromScript -I item` (`tools/assets/gcx.py dis 1133 1138`); skipped over hazard cells, which a drop would fall into |
| `defeatScript` | TRUE | | keyword `D`; Lun and Crow defeat paths, `BeginHiddenDefeat`, `CompleteScriptedResponse` |
| `scriptArguments[5]` | TRUE | | keyword `G` loop in `SceneActorScript_SetPropertiesFromScript`; only `[0..2]` read, as script arguments 3..5 |
| `stateCallbacks` | TRUE | | |
| `activePhaseCallbacks` | TRUE | | |
| `actionCallbacks` | TRUE | | phase 0 tables mix route steps and class actions (`Dog_ChasePlayer`), so "action" stays neutral |
| `alternateBehaviorCallbacks` | TRUE BUT RENAME | `alertCallbacks` | All nine class tables (Dog, Ghoul, Mummy, Golem, Vorn, Skeleton, Ghost, Lun, Axe; Mimic and Slime have entry 0 only): entry 0 reacts to a newly found target (find script, or a wait animation then a move to the player), entry 1 waits ~60 frames after losing it, shows response icon event 2 and returns home. Entered by `SetPhase(1, 0)` when tracking flag 8 is clear (Ghoul, Dog, Mimic, Mummy); `SceneActorRegistry_ResetEligibleCategoryState` puts every Ghoul, Mummy and Golem into (0, 1, 0) at once, a room alert |
| `behaviorCallbacks` | TRUE | | |
| `hidingPhaseCallbacks`, `hidingCallbacks` | TRUE BUT RENAME | `withdrawnPhaseCallbacks`, `withdrawnCallbacks` | follow the state name below |
| `scriptedPhaseCallbacks`, `scriptedCallbacks` | TRUE | | `SceneActorReaction_DispatchPendingCommands` reads the scene-event receiver and enters (2, 0, 2..9) per command |
| `controlledPhaseCallbacks` | TRUE BUT RENAME | `controlOnlyPhaseCallbacks` | follows the state name below |
| state 0 ACTIVE | TRUE | | |
| state 1 HIDING | TRUE BUT RENAME | `WITHDRAWN` | 18 of the 20 entries in C are (1, 0, 2), at the end of a defeat (Dog, Ghost, Spider, Lun, Mimic, Bee, Crow, Axe, Golem, Mummy, Skeleton, Centipede, Vorn, Bat, Slime, `BeginHiddenDefeat`) or of a scripted response: the actor is not hiding, it is leaving play. Octopus (1, 0, 3) then (1, 0, 0) and Ivy wait here to come back. Leaf 0 of the default table waits for motion flag 0x20 to clear and returns to (0, 0, 10). The common factor is "out of the AI and of the pause check" |
| state 2 SCRIPTED | TRUE | | |
| state 3 CONTROLLED | TRUE BUT RENAME | `CONTROL_ONLY` | the control runs in every state (`SceneActorControl_DispatchControl` after the state callback, every class update); state 3 is the one with no AI step. "controlled" read as "under external control", which is state 2 |
| `body.positionTarget` | NEUTRALIZE | `body.positionLink` | Its only setter is `Actor_InitMotion` in the NPC manager, which stores `&actor->positionLink` (a `SceneActorPositionLink {id, &position}` that the NPC passes to `Trap_UpdateProbeContacts`) and sets body flag 4. Nothing reads body+0x24 or that flag in the shipped game (`SceneBody_UpdateRegistryTask` is `return 0`), so "follows its target" is a guess; the new name says what it holds |
| `tracking.sightAngle` | TRUE | | `SceneActorContacts_EvaluateCandidate` rejects `AngleSeparation(atan2 - facing) > sightAngle`; Dog's `RequestHeadingTurn` skips turning inside it; default 0x40 from keyword `e` |

Totals over 39 items (25 members, 4 states, 10 tables): TRUE 29, TRUE BUT RENAME 9 (member
names `hitResultFlags`, `spottedObjectId`, `findScript`; tables `alertCallbacks`,
`withdrawnPhaseCallbacks`, `withdrawnCallbacks`, `controlOnlyPhaseCallbacks`; states
`WITHDRAWN`, `CONTROL_ONLY`), NEUTRALIZE 1 (`positionLink`), WRONG 0. No emulator run was
needed: the record-book script, the drop procs and the damage calculation settled the three
the worker marked medium/low.

## Function renames (symbols/functions.csv via `scope.py rename`)

| Old | New | Why |
|---|---|---|
| `SceneActorState_InvokePrimaryPhaseCallback` | `SceneActorState_DispatchActivePhase` | stateCallbacks[0] |
| `SceneActorState_InvokeSecondaryPhaseCallback` | `SceneActorState_DispatchWithdrawnPhase` | stateCallbacks[1] |
| `SceneActor_DispatchActivePhase` | `SceneActorState_DispatchScriptedPhase` | stateCallbacks[2]; the old name was wrong |
| `SceneActorState_DispatchTable2A0State` | `SceneActorState_DispatchControlOnlyPhase` | stateCallbacks[3] |
| `SceneActorBehavior_DispatchPrimaryOrEnterState2` | `SceneActorState_DispatchActionOrYield` | active phase 0; yields to state 2 under a pause |
| `SceneActorBehavior_DispatchAlternateOrEnterState2` | `SceneActorState_DispatchAlertOrYield` | active phase 1 |
| `SceneActorBehavior_DispatchOrEnterState2` | `SceneActorState_DispatchBehaviorOrYield` | active phase 2 |
| `SceneActorState_InvokeBehaviorCallback` | `SceneActorState_DispatchWithdrawnStep` | withdrawn phase 0 |
| `SceneActorState_DispatchTable29CState` | `SceneActorState_DispatchScriptedCommand` | scripted phase 0 |
| `SceneActorControl_AdvancePhase` | `SceneActorControl_WaitInState` | only counts `stateTimer` |
| `SceneActorControl_AdvancePhaseIfFlagged` | `SceneActorControl_CountFlaggedFrames` | counts while motion bit 2 is set |
| `SceneActorBehavior_CallTerrainScript` | `SceneActorBehavior_CallDropScript` | runs `dropScript` |
| `SceneActorBehavior_CallActionScript` | `SceneActorBehavior_CallFindScript` | runs `findScript` |
| `SceneActorBehavior_TestDefeated` | `SceneActorBehavior_TestSpotted` | see `spottedObjectId` |
| `SceneActorBehavior_RecordDefeat` | `SceneActorBehavior_RecordSpotted` | increments `timesSpotted`; actual defeats count in `gGameState->defeats` (0x538) |
| `SceneBody_SetPositionTarget` | `SceneBody_SetPositionLink` | see `body.positionLink` |
| `SceneActorChase_StartScriptedAction` (inline) | `SceneActorChase_StartFindReaction` | the alert reaction's entry |

Source files keep their old basenames; `scope.py rename` leaves filenames to the
`tools/reorg.py --rename` pass.

## Still doubtful / for another lane

* `gGameState->actorDefeatsByPlayer[4]` (0x884) is incremented next to `timesSpotted` by the
  same two functions, so it is almost certainly a per-player spotted count; game_state.h is
  outside this slice. `SceneActorTarget_ResetContactResponse` (enemy_ex.c) is
  `RecordSpotted` inlined plus an alert reset; its name undersells it.
* `ContactCollider.costFlags` itself (and its comment "bit three latches quarter-cost
  adjustment") deserves the same result reading as `hitResultFlags`.
* The classes' `X_UpdateScriptedAction` (Dog, Ghoul, Mummy, Golem, Vorn) are find reactions;
  `sXAltBehaviorHandlers` are alert tables. Renaming them is the monster lanes' call.
* What motion flag 0x20 means (the withdrawn leaf 0 waits for it to clear) and why
  `SceneActorControl_CountFlaggedFrames` counts only while bit 2 is set are open.
* `SceneActorChase_SetPhase` writes state 0 as well; its name hides that.
