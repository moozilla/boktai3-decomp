#include "bosses/vanargand/scene_departure_display.h"
#include "engine/engine.h"

extern const u32 gUnk_08613DFC[];

void VanargandHead_DispatchSecondaryModeCallback(struct DepartureActor *actor)
{
    Callback_InvokeActor(actor, (void *)gUnk_08613DFC[actor->substate]);
}
