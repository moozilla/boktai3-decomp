#include "bosses/vanargand/scene_departure_display.h"
#include "engine/engine.h"

extern const u32 gUnk_08613E00[];

void VanargandHead_DispatchUpdateCallback(struct DepartureActor *actor)
{
    actor->unknownA0[1] = 0;
    Callback_InvokeActor(actor, (void *)gUnk_08613E00[actor->state]);
}
