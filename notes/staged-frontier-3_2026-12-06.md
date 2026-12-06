# Staged-on-both recipes for the coverage frontier, third pass, 2026-12-06

Tags: #port #coverage #scripts

Continues [the first pass](staged-frontier_2026-12-06.md) and [the second
pass](staged-frontier-2_2026-12-06.md) on branch `claude/wk-stage4`. Same method
(`tools/portcov/stage_recipe.py`, `stage_specs.py`, `runblock` on both engines), verified with
`nice -n 10 build/venv/bin/python tools/portcov/rebuild.py -j3 --entry-only --only
'^auto/staged-registry-'`, new credit counted with `stage_gain.py` against the committed
`coverage/ledger.tsv` (which does not yet hold the stage 1-3 credits).

## Why staged monsters stood idle in 0063

The second pass created Mummy, Ghoul and Skeleton with their first catalog `chara` options. Those
options carry neither `-A` (the first value is the actor's HP) nor `-r route,point` (its start
position on a terrain route; 0063 has no routes for them), and no `-N` (body id). The staged
monsters had **HP 0 at (0, 0, 0)** and body id 0, so they never acted, and messages addressed to
them by id never arrived (`LinkActor` also rejects a second id 0). Shipped monsters come from
spawner procedures (for example procedure 1500/1501: `command マミー -N arg1 -r arg2,arg3,arg4 -A
local2,...`). This pass therefore stages on **live monsters of ordinary play** instead of
creating them.

## Method: scene actor registry messages on live monsters

* **Prefix mode** (`stage_recipe.py`): a spec with `prefix: {recipe, poll}` replays an existing
  ordinary-play recipe of the same checkpoint and cuts its key runs at `poll`, where the monsters
  are on screen; the staged blocks start there. Bank saves whose room has monsters (0047 Slimes,
  0039 Luns, 0044 Octopuses, 0019 Bat) use the ordinary bank Continue instead.
* **Messages** (`actor_message` in `stage_specs.py`): engine command 22FF
  (`Script_SendMessage`) to the registry manager (message id 0x3C77) with [3 = one actor,
  category, body id, handler, args...]; `SceneActorRegistry_SendToActorId` calls the actor's
  `SceneActorScript_OnCommand`, which runs `commandTable.handlers[handler]`. Default table
  gUnk_086108B0: 0 RestoreInactiveDefaults, 1 Hide, 2 Show, 3 ResumeResetControl, 4 route start
  (not used), 5 target reset (mode 0/1). Class tables add 6 and up (Skeleton 086060FC: 6
  RestartBehavior57, 7 BeginStationaryPursuit, 8 HandleVisibilityRequest; Ghost 08605E14: 6
  BeginLinkedIdleReaction, 7 RequestVisibility; Lun 08605E78: 6; Bat 08605C74: 6, 7, 9; Crow
  08605EC4: 6; Spider 08605F34: 6; Ivy 08606400: 6; Bee 08605DB8: 6).
* **Registry commands** (none used by shipped scripts): 7659 ResetCategoryControl, 286B
  ResetEligibleCategoryState, E019 TestScriptActorLiving, 6790 TestScriptActorPresent, 60FB
  SetScriptActorMovementMode, 4E22 SetMovementModesFromScript, C1F2 RestoreScriptActorFieldAA,
  C12A DefeatActorsFromScript (`-k category`; needs the actor hidden; health to 0).
* `registry_steps` / `registry_spec` build the sequence (hide, resume, reset 1, reset 0, show,
  restore, class handlers, 7659, 286B, queries and setters, hide, defeat); options `extra`
  (class handlers), `restore=False`, `movement=False`.
* **Observer `staged-room-actors-v1`** (`scene_observers.mjs`): the first three nodes of
  gSceneActorRegistryNode (020004AC; harness chains follow at most four offsets): body id, category,
  health, controlKind, behaviorFlags, statusFlags, x, z; the terrain route count; script locals
  0..3 (query results). The outcome is health falling to 0 and the query words.

## Recipes (measured)

One combined run of all thirteen (`--only '^auto/staged-registry-'`): every recipe port pass,
strict ROM match through the close, controls pass, credited `staged-on-both`;
**50 functions newly credited** (all in C progress), 47 of them unentered before (the other
three: `SceneActorControl_ResetDirectionalAnimation`, `SceneActorAttachment_SelectCategory10Offsets`,
`Mimic_UpdateDefeatBlink`). Per recipe, as attributed in the combined run:

| Recipe | Room (checkpoint, prefix@poll) | Monsters (category: ids) | New |
|---|---|---|---:|
| `staged-registry-octopuses` | 0044 saved room | 14: 56492, 56482, 56472 | 16 |
| `staged-registry-mummies` | 0015, reachability-coffin-trap-bounce@1760 | 1: 13220, 13219 | 5 |
| `staged-registry-ghoul` | 0015, same @5960 | 4: 1387 | 4 |
| `staged-registry-skeletons` | 0013, skeleton-3232-revival@2960 | 5: 4685, 4684 | 4 |
| `staged-registry-skeleton-variants` | 0042, pirate-island-guarded-skeleton-outcome@4195 | 7: 38642; 6: 43762 | 4 |
| `staged-registry-bat` | 0019 saved room (movement=False) | 18: 64990 | 3 |
| `staged-registry-mimic` | 0042, reachability-screamer-defeat@2560 | 10: 26411 | 3 |
| `staged-registry-tentacle` | 0024, pilot-ancient-tree-coffin@2020 | 9: 7761 | 3 |
| `staged-registry-ghosts` | 0015, same @6440 (restore=False) | 0x17: 40675, 40674 | 2 |
| `staged-registry-luns` | 0039 saved room | 17: 40676, 40666, 40656 | 2 |
| `staged-registry-vorn` | 0032, reachability-vorn-hidden-recovery@4105 | 25: 57418; 1: 33086, 33085 | 2 |
| `staged-registry-slimes` | 0047 saved room | 22: 29334, 29333, 29332 | 1 |
| `staged-registry-crows` | 0042, pirate-island-guarded-skeleton-outcome@3875 (handler 6, hide, defeat only) | 19: 15497, 15495, 15494 | 1 |

The shared registry and placement functions (16) land on whichever recipe the ledger attributes
first (octopuses here); the class-specific ones include Mummy_UpdateHiddenRecovery/Revival/Dying
and ResetRevivalMotion (vorn), Ghoul_UpdateDyingState/HiddenRecovery/ResetRouteState,
Skeleton_UpdateAttackWindup, TickDecayingLunge, SceneActorReaction_TickForwardBurst and
SceneActorApproach_RunTimedAction (the Pirate Island Skeletons attack after
BeginStationaryPursuit), Lun, Slime, Octopus, Mimic and centipede reset functions.
All monsters end at HP 0 except the 0013 Skeletons (199/190 to 1/1).

## Findings

* **Ghost restore reads a NULL path (port differs from ROM, poll 7012)**: handler 0 on Ghost
  40675 runs RestoreActorDefaults -> ResetRouteAndColliders -> Path_GetPointPositionById with the
  Ghost's routeId 248 (and 104), past the room's 5 routes; Path_GetDefinition returns NULL and
  Path_GetPointData reads NULL->pointOffset (ROM: BIOS bytes; port: 0). First difference: Ghost x
  5 cells on the port vs 0 on the ROM. NULL-read class, left to `claude/wk-ledger3`; the recipe
  omits handler 0 (`restore=False`).
* **Crows (Pirate Island 4683) stop the port at the first target reset** (handler 5 mode 1, poll
  4067): SceneActorTarget_ApplyResetCommand -> SceneActorRegistry_ResetRoute ->
  ProximityVolume_TranslateBounds, wasm memory access out of bounds (a NULL route as for the
  Ghosts). ROM side not checked. `staged-registry-crows` sends only handler 6
  (Crow_BeginScriptedAction), hide and C12A.
* **Bat with the movement setters (60FB, 4E22) stops the port** at poll 2450:
  SceneActorState_InvokePrimaryPhaseCallback -> SceneActorBehavior_DispatchPrimaryOrEnterState2
  -> Callback_InvokeActor on a NULL callback (`unreachable`). NULL-call class; the recipe drops
  the setters (`movement=False`). ROM side not checked.
* **Mummy death not reached**: 7659 puts Mummies in their dying route phase with status 0x1000;
  `Mummy_UpdateDying` moves to `Mummy_UpdateDeath` only when `group.field5C6` (counted down by
  SceneActorRoute_UpdateTimedPhase) is <= 0 and status 0x1000 is clear. No function under
  `src/scene/actor/registry` clears 0x1000 (RestoreActorDefaults copies the saved status but
  also installs OnIdle, leaving the dying control); the clearer was not found. C12A sets health
  0 without a death sequence.
* **Roaming Object damage**: `RoamingObject_OnDamage` is reached only through
  `Player_UpdateGrabMotion` -> `PlayerGrab_Hit` (Dark Trance "Dark Fang", actionMode 1,
  tetherMode 12). A 0063 attempt (Select+L, L, then direction+B taps; observer
  `staged-roaming-v1`, not committed) left actionMode at 0: the trance did not start.

## Open (next group)

1. Mummy death: find who clears status 0x1000 (likely the hit/stagger path) or kill a Mummy with
   the sword in 0015 after the prefix (ordinary play reaches it, the registry path does not).
2. Roaming Object Dark Fang: needs Black Django with dark energy (the trance requirements); find
   a bank save with Django's dark form available.
3. Destroy callbacks with arguments (TextSequence 4DDF, Dark Generator panel B3D1) and the menus
   (2C8A, A67B, F86E, 1C82, 0F87) from a scene that opens a menu: untouched this pass.
4. Otenko release branch (partner flag 16) and the selector's script-local flags: untouched.
