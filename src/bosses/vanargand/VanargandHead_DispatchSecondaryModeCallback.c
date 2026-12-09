#include "bosses/vanargand/scene_departure_display.h"
#include "engine/engine.h"

static u32 sVanargandHeadSecondaryModeHandlers[] = {0x81F01B5};

void VanargandHead_DispatchSecondaryModeCallback(struct DepartureActor *actor)
{
    Callback_InvokeActor(actor, (void *)sVanargandHeadSecondaryModeHandlers[actor->substate]);
}
