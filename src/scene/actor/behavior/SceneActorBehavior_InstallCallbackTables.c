#include "global.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/motion/scene_actor_route.h"
/* Route mode -> kind. Its .data lies between linear_motes.c's and the callback tables below,
   so a file between those two defines it; its one reader, far earlier, uses it as an extern. */
u8 gSceneActorRouteModeKinds[] = {0, 1, 2, 3, 4, 0, 0, 0};
void SceneActorState_InvokePrimaryPhaseCallback(struct ChaseActor *);
void SceneActorState_InvokeSecondaryPhaseCallback(struct ChaseActor *);
void SceneActor_DispatchActivePhase(struct ChaseActor *);
void SceneActorState_DispatchTable2A0State(struct ChaseActor *);
static void *sSceneActorCallbacks27C[] = {
    SceneActorState_InvokePrimaryPhaseCallback,
    SceneActorState_InvokeSecondaryPhaseCallback,
    SceneActor_DispatchActivePhase,
    SceneActorState_DispatchTable2A0State,
};
void SceneActorBehavior_DispatchPrimaryOrEnterState2(struct ChaseActor *);
void SceneActorBehavior_DispatchAlternateOrEnterState2(struct ChaseActor *);
void SceneActorBehavior_DispatchOrEnterState2(struct ChaseActor *);
static void *sSceneActorCallbacks280[] = {
    SceneActorBehavior_DispatchPrimaryOrEnterState2,
    SceneActorBehavior_DispatchAlternateOrEnterState2,
    SceneActorBehavior_DispatchOrEnterState2,
};
void SceneActorRoute_UpdateWaitPhase(struct ChaseActor *);
void SceneActorRoute_UpdateTriggeredWaitPhase(struct ChaseActor *);
void SceneActorRoute_UpdateAdvancePhase(struct ChaseActor *);
void SceneActorRoute_UpdateTimedPhase(struct ChaseActor *);
void SceneActorRoute_UpdateContactRecovery(struct ChaseActor *);
void SceneActorRoute_UpdateReturnEntry(struct ChaseActor *);
void SceneActorRoute_UpdateRouteCompletion(struct ChaseActor *);
void SceneActorControl_UpdateRouteApproach(struct ChaseActor *);
void SceneActorReaction_UpdateRouteRecovery(struct ChaseActor *);
void SceneActorRoute_UpdateDelayedEntry(struct ChaseActor *);
void SceneActorControl_UpdateContactWait(struct ChaseActor *);
void SceneActorReaction_UpdateContactRoute(struct ChaseActor *);
void SceneActorControl_UpdateEntryTransition(struct ChaseActor *);
void SceneActorReaction_UpdateRouteReturn(struct ChaseActor *);
static void *sSceneActorCallbacks284[] = {
    SceneActorRoute_UpdateWaitPhase,
    SceneActorRoute_UpdateTriggeredWaitPhase,
    SceneActorRoute_UpdateAdvancePhase,
    SceneActorRoute_UpdateTimedPhase,
    NULL,
    SceneActorRoute_UpdateContactRecovery,
    SceneActorRoute_UpdateReturnEntry,
    SceneActorRoute_UpdateRouteCompletion,
    SceneActorControl_UpdateRouteApproach,
    SceneActorReaction_UpdateRouteRecovery,
    SceneActorRoute_UpdateDelayedEntry,
    SceneActorControl_UpdateContactWait,
    SceneActorReaction_UpdateContactRoute,
    SceneActorControl_UpdateEntryTransition,
    SceneActorReaction_UpdateRouteReturn,
};
static void *sSceneActorCallbacks288[] = {
    NULL,
};
static void *sSceneActorCallbacks28C[] = {
    NULL,
};
void SceneActorState_InvokeBehaviorCallback(struct ChaseActor *);
static void *sSceneActorCallbacks290[] = {
    SceneActorState_InvokeBehaviorCallback,
};
void SceneActorControl_EnterTimedState(struct ChaseActor *);
void SceneActorControl_AdvancePhaseIfFlagged(struct ChaseActor *);
void SceneActorControl_HideOffscreen(struct ChaseActor *);
static void *sSceneActorCallbacks294[] = {
    SceneActorControl_EnterTimedState,
    SceneActorControl_AdvancePhaseIfFlagged,
    SceneActorControl_HideOffscreen,
};
void SceneActorState_DispatchTable29CState(struct ChaseActor *);
static void *sSceneActorCallbacks298[] = {
    SceneActorState_DispatchTable29CState,
};
void SceneActorControl_AdvancePhase(struct ChaseActor *);
void SceneActorControl_BeginIdleControl(struct ChaseActor *);
void SceneActorControl_UpdateSavedControlPhase(struct ChaseActor *);
void SceneActorControl_UpdateTriggerApproach(struct ChaseActor *);
void SceneActorControl_UpdateTriggerPhase(struct ChaseActor *);
void SceneActorControl_UpdateCallbackTrigger(struct ChaseActor *);
static void *sSceneActorCallbacks29C[] = {
    SceneActorControl_AdvancePhase,
    SceneActorControl_BeginIdleControl,
    SceneActorControl_UpdateSavedControlPhase,
    SceneActorControl_UpdateTriggerApproach,
    SceneActorControl_UpdateTriggerPhase,
    SceneActorControl_UpdateCallbackTrigger,
};
void SceneActorState_OnIdle(void);
void SceneActor_RunControlAndFallback(struct ChaseActor *);
static void *sSceneActorCallbacks2A0[] = {
    SceneActorState_OnIdle,
    SceneActor_RunControlAndFallback,
};
void SceneActorBehavior_InstallCallbackTables(struct ChaseActor *actor)
{
    actor->base.stateCallbacks = sSceneActorCallbacks27C;
    actor->base.activePhaseCallbacks = sSceneActorCallbacks280;
    actor->base.actionCallbacks = sSceneActorCallbacks284;
    actor->base.alternateBehaviorCallbacks = sSceneActorCallbacks288;
    actor->base.behaviorCallbacks = sSceneActorCallbacks28C;
    actor->base.hidingPhaseCallbacks = sSceneActorCallbacks290;
    actor->base.hidingCallbacks = sSceneActorCallbacks294;
    actor->base.scriptedPhaseCallbacks = sSceneActorCallbacks298;
    actor->base.scriptedCallbacks = sSceneActorCallbacks29C;
    actor->base.controlledPhaseCallbacks = sSceneActorCallbacks2A0;
}
