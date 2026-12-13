# Readability lane read-actorbase: the scene actor base members, 2026-12-13

Tags: #readability #scene-actors #monsters #bosses #structs

## Hand-off

* **Done.** Shared fix 1 of `notes/readability-census_2026-12-13.md`. 25 offset-named members
  of `struct RoomActor` (`include/link/session/room_actor.h`) and of the two structs it embeds
  (`SceneActorBody.field24`, `SceneActorChaseTracking.fieldEA`) have names from the framework's
  readers and writers; `enum SceneActorState` documents the four states. The rename is a
  token rename over `src/`, `include/` and the five JS/Python tools that read the port's
  member names (`tools/pilot`, `tools/autopilot`, `tools/portcov`, `demake/pack.py`); no
  function body was otherwise rewritten. Two lines were rewrapped by clang-format (over 100
  columns after the rename).
* **Docs.** `docs/OBJECT_MODEL.md` has two new sections under "Family 2: registry actors":
  "The state machine" (how `state`/`phase`/`behavior`, the ten tables and the two clocks fit
  together, with a worked example) and "Base members named from the framework" (the table
  other lanes should use).
* **Checked.** `tools/check.py --match-only` on all 1,147 units that include a changed header or were
  edited: 1,145 MATCH; two (`Hresvelgr_PlayDefeatSequence.c`, untouched, and
  `SceneActorRoute_AdvanceActorPoint.c`) stop at the check harness's link step (unresolved
  `__umodsi3` / `gSceneActorRouteModeKinds`), not at a byte difference. `nice -n 10 make -j4`
  ends `build/boktai3.gba: OK`, which covers both. `tools/test_all.py`: all test directories passed.
* **Census and linter.** Whole tree, before -> after (`tools/readability.py`): clean
  6,295 -> 6,404, minor 3,349 -> 3,364, hard 2,166 -> 2,042 (124 hard functions left hard, 105
  minor became clean). Linter totals unchanged (3 errors, 4,991 warnings).
* **Next step.** The function names that still describe the old reading: see "Needs a change
  outside my slice". Then the boss and monster lanes can use the names directly.

## The model

The three bytes at 0x2A8 are the levels of one state machine, not three unrelated counters.
`SceneActorBehavior_InstallCallbackTables` (src/scene/actor/behavior/) installs ten tables:
`stateCallbacks[state]` holds four dispatchers, each of which calls a phase table at `phase`,
whose entries call a behavior table at `behavior`:

| state | phase table (old name) | leaf tables (old names) |
|---|---|---|
| 0 active | 0x280 `callbacks280` -> `activePhaseCallbacks` | phase 0: 0x284 `callbacks284` -> `actionCallbacks`; phase 1: 0x288 `alternateBehaviorCallbacks`; phase 2: 0x28C `behaviorCallbacks` |
| 1 hiding | 0x290 `callbacks290` -> `hidingPhaseCallbacks` | phase 0: 0x294 `callbacks294` -> `hidingCallbacks` |
| 2 scripted | 0x298 `phaseCallbacks` -> `scriptedPhaseCallbacks` | phase 0: 0x29C `callbacks29C` -> `scriptedCallbacks` |
| 3 controlled | 0x2A0 `callbacks2A0` -> `controlledPhaseCallbacks` | (the phase entries are leaves) |

Evidence for each state's meaning:

* **0 active.** Phase 0's default table is the route steps (`SceneActorRoute_UpdateWaitPhase`,
  `_UpdateAdvancePhase`, ...); 16 classes replace it with their `sXActionHandlers`. Phase 2's
  table is the class's own (`sGhoulBehaviorHandlers = { Ghoul_UpdateAimedDiscControl }`;
  `Ghoul_EnterIdleControl` sets state 0 phase 2). 134 SetState calls use (0, 0), 54 use (0, 2).
* **1 hiding (low).** `SceneActorReaction_BeginHiddenDefeat` and
  `SceneActorControl_CompleteScriptedResponse` end in (1, 0, 2), and leaf 2 of the default and
  Spider tables is `SceneActorControl_HideOffscreen` (moves the body to y 30000, hides the
  drawable, then state 3). Octopus and Ivy replace the leaves with wait/hide/return-to-idle
  steps, so "hiding" covers both "gone after a defeat" and "hiding to come back"; the name is
  the weakest of the four.
* **2 scripted.** The pause dispatch (`SceneActorBehavior_DispatchOrEnterState2` and its two
  siblings) parks an active actor in (2, 0, 1) when `Engine_PauseBits(0x400)` or the player
  override is set; `SceneActorRegistry_HaltPlacementFlaggedActors` uses (2, 0, 0). Its leaves
  (`SceneActorControl_UpdateTriggerApproach`, `_UpdateTriggerPhase`, Ghoul's
  `Ghoul_UpdateSpecialActionControl` etc.) run one command, call
  `Trigger_ConsumePending(actor->base.receiver, 1)` and return to (2, 0, 2) to wait for the
  next. The classes call this table their "ReactionHandlers"; I named it for what the
  framework does with it.
* **3 controlled.** Hit reactions, staggers and defeats set (3, 0) or (3, 1) (171 calls). The
  phase table's leaves are `SceneActorState_OnIdle` (empty) and
  `SceneActor_RunControlAndFallback` (a contact query, then `BeginContactResponse`), so only
  the control in `target` moves the actor.

## Evidence per member

| Member (old) | New | Evidence |
|---|---|---|
| `state2A8`, `phase2A9`, `behavior2AA` | `state`, `phase`, `behavior` | The dispatchers above index the tables with exactly these bytes; `MonsterInit_SetState(actor, state, phase, behavior)` and `SceneActorDefaultControl.state/phase/behavior` (restored by `SceneActorRegistry_RestoreActorDefaults`) already used the words. |
| `counter2AC` | `stateTimer` | Zeroed by every SetState helper together with the three bytes; counted up by the behavior steps on every frame that is not the first (`SceneActorControl_AdvancePhase`, `..._HideOffscreen`, Ghoul's three commands, 300+ sites); compared against frame counts (`> 30`, `> 60`, `> 180`, `> 300`) and used as `Mod(stateTimer, 4)` pulses. |
| `field2B1` | `stateEntered` | Set to 1 by every SetState helper; taken (test and clear) by `SceneActorControl_TakeStateEntry` / `TakeFlag(&...field2B1)` at the top of every behavior step to run its one-time setup (usually installing a control). |
| `field2B2` | `controlEntered` | Set to 1 by every control install (`MonsterInit_SetControl`, `SceneActorBehavior_ActivatePendingControl`, `SceneActorRegistry_RestoreActorDefaults`) next to `stepDone = 0` and `field2C8 = 0`; taken on the first frame by the controls (`SceneActorControl_OnIdle`, `_UpdateFacingAnimation`, `_UpdateDirectionalAnimation`, `_UpdateTimedFacing`, ...), which pick their animation then. |
| `field2C8` | `controlFrame` | Zeroed by every control install; `SceneActorControl_DispatchControl` does `frame = controlFrame++; target(actor, frame)`. The controls' `s32 frame` parameter is this value. |
| `field2C2` | `animationDurationScale` | Every reader passes it to `Anim_SetDurationScale` / `Anim_SetFrameDurationScale` (`SceneActorTurn_ApplyDuration`, `SceneActorChase_PrepareAnimationScale`), defaulting 0 to 0x40. Writers store 0x40 (normal), 0x20, `Div(0x40, 3)`, `Div(0x40, 6)`, 0x15, and Slime a random `& 63`. The old comment's "step size ... speed, height or scale" was three guesses for one thing. |
| `field2E6` | `hitCostFlags` (medium) | `SceneActorReaction_HandleColliderContact` and `SceneActorBehavior_ApplyContactReaction` copy `destination->costFlags` (`ContactCollider` +0x43) into it after the damage response, and store 1 where they zero the hit's cost (a guarded hit within 0x20 of facing, the `0x800` game-state flag, a scripted 0x40 reaction flag); the status updates clear it. `SceneActorReaction_ResolveDamage` tests nonzero and bit 2 (mode 4), the hit-sound code skips the sound on bit 2, Vorn tests bit 3. "cost flags" is the collider's own name; what each bit means is open. |
| `field2E8` | `bounceTenths` | `SceneActorMovement_UpdateAirborne`, on landing: 0 zeroes the motion and stops; otherwise `secondaryMotion.y = Div(bounceTenths * abs(y), 10)` (and x, z keep 5/10). Classes store 8 at init and 2 or 0 in their hit/defeat paths (Bee, Crow, Lun, Bat, Ghost, Vorn 3, Slime a variable). |
| `counter304` | `contactObjectId` | Zeroed at the top of each frame (`SceneActorBehavior_UpdateTimersAndContacts`, `SceneActorMovement_RequestAvailableAction`); the classes' contact callbacks store `collider->collisionId` of the touching object (Ghoul, Spider, Crow, Slime, Mimic, Dog, Vorn, Skeleton, Tentacle, Mummy; Golem stores its pending event); `SceneActorTarget_ResolvePendingObject`, Spider, Mimic, Skeleton and Mummy pass it to `SceneActorContacts_FindObjectById` to set `tracking.target`. It was never a counter. |
| `field240` | `onLanding` | The only call is in `SceneActorMovement_UpdateAirborne`, inside the landing branch; installed as `Slime_PlayPendingSound` and `Centipede_ScatterSegmentOffsets`, 0 elsewhere. |
| `script1F0` | `actionScript` (medium) | Keyword `F` (`SceneActorScript_SetPropertiesFromScript`, class inits); run by `SceneActorBehavior_CallActionScript`, which Skeleton's rise, `Vorn_UpdateScriptedAction` and `Slime_UpdateActionScript` call when they reach a scripted point. |
| `script1F4` | `dropScript` (low) | Keyword `I`; run by `SceneActorBehavior_CallTerrainScript` on defeat only when the actor is over plain ground (terrain flags without 0x43, within 256 of the ground, no cell override), with the position, `scriptArguments[0..2]`, the category and palette offset. Dog and Vorn call it directly. The scripts settle it: 56 of the monster spawns in `tools/assets/gcx.py dis` pass `-I 0x46d`, and proc 1133 (0x46D) rolls `Random` against the category and flags and calls proc 1138, which issues `Trigger_CreateDropFromScript -I item`. So `SceneActorBehavior_CallTerrainScript` is the item-drop call. |
| `script1F8` | `defeatScript` | Keyword `D`; called by `SceneActorReaction_BeginDefeatBurst`, `_BeginHiddenDefeat`, `SceneActorControl_CompleteScriptedResponse` and ten classes at the end of their defeat sequence, with the position, `scriptArguments[0..2]`, `hitOwners` and the body id. |
| `parameters1FC[5]` | `scriptArguments[5]` | Keyword `G` (five values); read only as arguments 3..5 of the two calls above. Also renamed in `SceneActorScriptPropertiesView`, which views the same bytes. |
| `callbacks280` ... `callbacks2A0`, `phaseCallbacks` | see "The model" | `SceneActorBehavior_InstallCallbackTables` and the dispatchers that read them. `phaseCallbacks` was true (it is indexed by phase) but there are four phase tables; it is state 2's. |
| `body.field24` | `body.positionTarget` (medium) | Written only by `SceneBody_SetPositionTarget(body, target)` and `SceneBody_Init` (0); the struct comment already said body flag bit 2 makes the body follow its position target. No C reader yet. |
| `tracking.fieldEA` | `tracking.sightAngle` | `SceneActorContacts_EvaluateCandidate` rejects a candidate when `AngleSeparation(atan2(delta) - facing) > sightAngle`; Dog tests `Absolute(difference) < sightAngle`; set from a script value, default 0x40 (90 degrees each side, in 256ths of a turn). |

All of these readings come from source; I did not run the emulator. The rename changes no
bytes (every dependent unit matches), so a wrong name costs a reader, not the build.

## Could not name

* `field9E`, `fieldA2`, `fieldA4`: keyword `A`'s first, fourth and fifth values; written by
  every class init, no reader found in C.
* `fieldA1`: keyword `X` (with the experience); passed with `hitAttributes` to
  `Player_RefreshLifeState` by Ivy and Skeleton. One more reader would settle it.
* `field3CC`: only ever cleared (Vorn, Bat, Skeleton, `RestoreActorDefaults`).
* `unknown*` gaps (`unknown9`, `unknown99`, `unknown100`, `unknown210`, `unknown244`,
  `unknown254`, `unknown2A4`, `unknown2AB`, `unknown2BA`, `unknown30E`, `unknown3CE`, and in
  the embedded structs `unknown5A`, `unknownC`): no C access, so no evidence to name them.

## Needs a change outside my slice

* Function names that encode the old reading: `SceneActorBehavior_Dispatch*OrEnterState2`
  (they enter the *scripted* state), `SceneActor_DispatchActivePhase` (dispatches state 2's
  phase table), `SceneActorState_DispatchTable29CState` / `_DispatchTable2A0State` /
  `_InvokePrimaryPhaseCallback` / `_InvokeSecondaryPhaseCallback` (the state 2, 3, 0 and 1
  dispatchers), `SceneActorControl_AdvancePhase` / `_AdvancePhaseIfFlagged` (they count
  `stateTimer`, they do not advance a phase). Names in `symbols/functions.csv`; I left them
  to the scene/actor lane so this branch stays a pure member rename.
* The other views of the same bytes still use older names: `SceneActorMotionView`
  (`include/scene/motion/scene_actor_motion.h`) calls 0x2B1 `resetRequested`, 0x2B2
  `prepared`, 0x2AC `counter`, 0x2E6 `mode2E6`; `SceneActorScriptPropertiesView` calls the
  scripts `property1EC..1F8`. They should become the base (the census's fix 2) rather than
  be renamed in place.
* `SceneActorBehavior_CallTerrainScript` runs `dropScript`; `SceneActorBehavior_CallDropScript`
  would say so.
* `SceneActorBehavior_TestDefeated` "records defeat" when `contactObjectId` is positive; with
  the member read as "an object touched the actor this frame" the function's name and its
  callee `SceneActorBehavior_RecordDefeat` deserve a second look.
* The SetState call sites pass bare numbers; `enum SceneActorState` now exists for them.

## For the Fable list

* State 1 "hiding" and state 2 "scripted" are names for what the framework does in those
  states; the classes' own table names ("ReactionHandlers" for the state 2 leaves) suggest
  the original authors thought of state 2 differently. I kept one framework name per table
  rather than a union of per-class names, since every class indexes the same slot the same
  way.

## Census and linter

Baseline is this branch's start (origin/main cfc30d0ea0), measured with the linter live; it
differs from the census note's 6,372 clean because main moved since.

| | clean | minor | hard |
|---|---:|---:|---:|
| before | 6,295 | 3,349 | 2,166 |
| after | 6,404 | 3,364 | 2,042 |

Moves: hard -> clean 4, hard -> minor 120, minor -> clean 105. By directory: monsters
hard -> clean 4, hard -> minor 106, minor -> clean 82; scene hard -> minor 14, minor -> clean 22;
link minor -> clean 1. Bosses did not move: their structs still pad over the base (fix 2).

`tools/concessions.py --summary`: 3 errors, 4,991 warnings before and after (byte-identical
summary). The fall in the census comes only from members that now have names.
