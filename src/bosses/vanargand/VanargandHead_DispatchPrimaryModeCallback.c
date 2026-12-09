#include "bosses/vanargand/scene_departure_display.h"
#include "engine/engine.h"

extern const u32 gVanargandHeadPrimaryModeHandlers[];

void VanargandHead_DispatchPrimaryModeCallback(struct DepartureActor *actor)
{
    Callback_InvokeActor(actor, (void *)gVanargandHeadPrimaryModeHandlers[actor->substate]);
}
