#include "bosses/vanargand/scene_departure_display.h"
#include "engine/engine.h"

static u32 sVanargandHeadPrimaryModeHandlers[] = {0x81EF441};

void VanargandHead_DispatchPrimaryModeCallback(struct DepartureActor *actor)
{
    Callback_InvokeActor(actor, (void *)sVanargandHeadPrimaryModeHandlers[actor->substate]);
}
