#include "bosses/vanargand/scene_departure_display.h"
// State callback that only clears the entered flag

void VanargandHead_UpdateClearEntered(struct DepartureActor *actor)
{
    if (actor->base.actionChanged)
        actor->base.actionChanged = 0;
}
