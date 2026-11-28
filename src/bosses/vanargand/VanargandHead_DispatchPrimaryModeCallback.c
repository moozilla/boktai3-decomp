#include "bosses/vanargand/scene_departure_display.h"
#include "engine/engine.h"

extern const u32 gUnk_08613DF8[];

void VanargandHead_DispatchPrimaryModeCallback(struct DepartureActor *actor)
{
    Callback_InvokeActor(actor, (void *)gUnk_08613DF8[actor->substate]);
}
