#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_DispatchPendingCommands(struct DepartureActor *);

void VanargandHead_ResetDisplayState(struct DepartureActor *actor)
{
    actor->unknownA8[2] = 0;
    VanargandHead_DispatchPendingCommands(actor);
}
