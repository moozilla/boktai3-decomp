#include "bosses/vanargand/scene_departure_display.h"
#include "engine/engine.h"

extern const u32 gVanargandHeadUpdateHandlers[];

void VanargandHead_DispatchUpdateCallback(struct DepartureActor *actor)
{
    actor->unknownA0[1] = 0;
    Callback_InvokeActor(actor, (void *)gVanargandHeadUpdateHandlers[actor->state]);
}
