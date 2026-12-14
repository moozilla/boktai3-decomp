#include "bosses/vanargand/scene_departure_display.h"
#include "engine/engine.h"

void VanargandHead_UpdateMotionPhase(struct DepartureActor *actor);
static void *sVanargandHeadPrimaryModeHandlers[] = {
    VanargandHead_UpdateMotionPhase,
};

void VanargandHead_DispatchPrimaryModeCallback(struct DepartureActor *actor)
{
    Callback_InvokeActor(actor, (void *)sVanargandHeadPrimaryModeHandlers[actor->base.actionIndex]);
}
