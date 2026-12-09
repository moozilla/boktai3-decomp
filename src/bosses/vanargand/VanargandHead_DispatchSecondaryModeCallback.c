#include "bosses/vanargand/scene_departure_display.h"
#include "engine/engine.h"

extern const u32 gVanargandHeadSecondaryModeHandlers[];

void VanargandHead_DispatchSecondaryModeCallback(struct DepartureActor *actor)
{
    Callback_InvokeActor(actor, (void *)gVanargandHeadSecondaryModeHandlers[actor->substate]);
}
