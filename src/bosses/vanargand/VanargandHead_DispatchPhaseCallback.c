#include "bosses/vanargand/scene_departure_display.h"
#include "engine/engine.h"

extern const u32 gVanargandHeadPhaseHandlers[];

void VanargandHead_DispatchPhaseCallback(struct DepartureActor *actor)
{
    Callback_InvokeActor(actor, (void *)gVanargandHeadPhaseHandlers[actor->statePhase]);
}
