#include "bosses/vanargand/scene_departure_display.h"
#include "engine/engine.h"

void VanargandHead_UpdateEndingTransition(struct DepartureActor *actor);
void VanargandHead_UpdateSecondaryDestroyTransition(struct StateActor *actor);
void VanargandHead_BeginOffscreenSelection(struct DepartureActor *actor);
void ScreenPhase_BeginSelection(struct DepartureActor *actor);
void VanargandHead_EnterHorizontalTweenState(struct DepartureActor *actor);
void VanargandHead_BeginFinalTransition(struct DepartureActor *actor);
void VanargandHead_UpdatePrimaryTransitionWait(struct StateActor *actor);
void VanargandHead_UpdateEndingScene(struct DepartureActor *input);
void VanargandHead_UpdateTransitionDisplay(struct DepartureActor *actor);
void VanargandHead_AdvanceToHorizontalTween(struct DepartureActor *actor);
void VanargandHead_UpdateSecondaryTransitionWait(struct StateActor *actor);
static void *sVanargandHeadPhaseHandlers[] = {
    VanargandHead_UpdateEndingTransition,        VanargandHead_UpdateSecondaryDestroyTransition,
    VanargandHead_BeginOffscreenSelection,       ScreenPhase_BeginSelection,
    VanargandHead_EnterHorizontalTweenState,     VanargandHead_BeginFinalTransition,
    VanargandHead_UpdatePrimaryTransitionWait,   VanargandHead_UpdateEndingScene,
    VanargandHead_UpdateTransitionDisplay,       VanargandHead_AdvanceToHorizontalTween,
    VanargandHead_UpdateSecondaryTransitionWait,
};

void VanargandHead_DispatchPhaseCallback(struct DepartureActor *actor)
{
    Callback_InvokeActor(actor, (void *)sVanargandHeadPhaseHandlers[actor->base.actionPhase]);
}
