#include "bosses/vanargand/scene_departure_display.h"
#include "engine/engine.h"

void VanargandHead_DispatchPhaseCallback(struct DepartureActor *actor);
static void *sVanargandHeadSecondaryModeHandlers[] = {
    VanargandHead_DispatchPhaseCallback,
};

void VanargandHead_DispatchSecondaryModeCallback(struct DepartureActor *actor)
{
    Callback_InvokeActor(actor, (void *)sVanargandHeadSecondaryModeHandlers[actor->base.actionIndex]);
}
