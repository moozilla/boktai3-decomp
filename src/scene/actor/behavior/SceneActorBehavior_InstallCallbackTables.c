#include "global.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/motion/scene_actor_route.h"
/* Route mode -> kind. Its .data lies between linear_motes.c's and the callback tables below,
   so a file between those two defines it; its one reader, far earlier, uses it as an extern. */
u8 gSceneActorRouteModeKinds[] = {0, 1, 2, 3, 4, 0, 0, 0};
void SceneActorState_DispatchActivePhase(struct ChaseActor *);
void SceneActorState_DispatchWithdrawnPhase(struct ChaseActor *);
void SceneActorState_DispatchScriptedPhase(struct ChaseActor *);
void SceneActorState_DispatchControlOnlyPhase(struct ChaseActor *);
static void *sDefaultStateCallbacks[] = {
    SceneActorState_DispatchActivePhase,
    SceneActorState_DispatchWithdrawnPhase,
    SceneActorState_DispatchScriptedPhase,
    SceneActorState_DispatchControlOnlyPhase,
};
void SceneActorState_DispatchActionOrYield(struct ChaseActor *);
void SceneActorState_DispatchAlertOrYield(struct ChaseActor *);
void SceneActorState_DispatchBehaviorOrYield(struct ChaseActor *);
static void *sDefaultActivePhaseCallbacks[] = {
    SceneActorState_DispatchActionOrYield,
    SceneActorState_DispatchAlertOrYield,
    SceneActorState_DispatchBehaviorOrYield,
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
static void *sDefaultActionCallbacks[] = {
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
static void *sDefaultAlertCallbacks[] = {
    NULL,
};
static void *sDefaultBehaviorCallbacks[] = {
    NULL,
};
void SceneActorState_DispatchWithdrawnStep(struct ChaseActor *);
static void *sDefaultWithdrawnPhaseCallbacks[] = {
    SceneActorState_DispatchWithdrawnStep,
};
void SceneActorControl_EnterTimedState(struct ChaseActor *);
void SceneActorControl_CountFlaggedFrames(struct ChaseActor *);
void SceneActorControl_HideOffscreen(struct ChaseActor *);
static void *sDefaultWithdrawnCallbacks[] = {
    SceneActorControl_EnterTimedState,
    SceneActorControl_CountFlaggedFrames,
    SceneActorControl_HideOffscreen,
};
void SceneActorState_DispatchScriptedCommand(struct ChaseActor *);
static void *sDefaultScriptedPhaseCallbacks[] = {
    SceneActorState_DispatchScriptedCommand,
};
void SceneActorControl_WaitInState(struct ChaseActor *);
void SceneActorControl_BeginIdleControl(struct ChaseActor *);
void SceneActorControl_UpdateSavedControlPhase(struct ChaseActor *);
void SceneActorControl_UpdateTriggerApproach(struct ChaseActor *);
void SceneActorControl_UpdateTriggerPhase(struct ChaseActor *);
void SceneActorControl_UpdateCallbackTrigger(struct ChaseActor *);
static void *sDefaultScriptedCallbacks[] = {
    SceneActorControl_WaitInState,
    SceneActorControl_BeginIdleControl,
    SceneActorControl_UpdateSavedControlPhase,
    SceneActorControl_UpdateTriggerApproach,
    SceneActorControl_UpdateTriggerPhase,
    SceneActorControl_UpdateCallbackTrigger,
};
void SceneActorState_OnIdle(void);
void SceneActor_RunControlAndFallback(struct ChaseActor *);
static void *sDefaultControlOnlyPhaseCallbacks[] = {
    SceneActorState_OnIdle,
    SceneActor_RunControlAndFallback,
};
void SceneActorBehavior_InstallCallbackTables(struct ChaseActor *actor)
{
    actor->base.stateCallbacks = sDefaultStateCallbacks;
    actor->base.activePhaseCallbacks = sDefaultActivePhaseCallbacks;
    actor->base.actionCallbacks = sDefaultActionCallbacks;
    actor->base.alertCallbacks = sDefaultAlertCallbacks;
    actor->base.behaviorCallbacks = sDefaultBehaviorCallbacks;
    actor->base.withdrawnPhaseCallbacks = sDefaultWithdrawnPhaseCallbacks;
    actor->base.withdrawnCallbacks = sDefaultWithdrawnCallbacks;
    actor->base.scriptedPhaseCallbacks = sDefaultScriptedPhaseCallbacks;
    actor->base.scriptedCallbacks = sDefaultScriptedCallbacks;
    actor->base.controlOnlyPhaseCallbacks = sDefaultControlOnlyPhaseCallbacks;
}
