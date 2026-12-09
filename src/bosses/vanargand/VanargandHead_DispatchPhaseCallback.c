#include "bosses/vanargand/scene_departure_display.h"
#include "engine/engine.h"

static u32 sVanargandHeadPhaseHandlers[] = {0x81EF4D9, 0x81EF6FD, 0x81EF751, 0x81EF7A9,
                                            0x81EF805, 0x81EF881, 0x81EF8F1, 0x81EF915,
                                            0x81EFE85, 0x81F00FD, 0x81F0191};

void VanargandHead_DispatchPhaseCallback(struct DepartureActor *actor)
{
    Callback_InvokeActor(actor, (void *)sVanargandHeadPhaseHandlers[actor->statePhase]);
}
