#include "bosses/vanargand/scene_departure_display.h"
#include "engine/engine.h"

void VanargandHead_DispatchPrimaryModeCallback(struct DepartureActor *actor);
void VanargandHead_DispatchSecondaryModeCallback(struct DepartureActor *actor);
static void *sVanargandHeadUpdateHandlers[] = {
    VanargandHead_DispatchPrimaryModeCallback,
    VanargandHead_DispatchSecondaryModeCallback,
};

void VanargandHead_DispatchUpdateCallback(struct DepartureActor *actor)
{
    actor->base.stepFlags = 0;
    Callback_InvokeActor(actor, (void *)sVanargandHeadUpdateHandlers[actor->base.actionMode]);
}
