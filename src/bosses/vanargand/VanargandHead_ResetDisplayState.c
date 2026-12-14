#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_DispatchPendingCommands(struct DepartureActor *);

void VanargandHead_ResetDisplayState(struct DepartureActor *actor)
{
    actor->base.actionAnimation = 0;
    VanargandHead_DispatchPendingCommands(actor);
}
