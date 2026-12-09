#include "bosses/vanargand/scene_departure_display.h"
#include "engine/engine.h"

static u32 sVanargandHeadUpdateHandlers[] = {0x81F01D1, 0x81F01ED};

void VanargandHead_DispatchUpdateCallback(struct DepartureActor *actor)
{
    actor->unknownA0[1] = 0;
    Callback_InvokeActor(actor, (void *)sVanargandHeadUpdateHandlers[actor->state]);
}
