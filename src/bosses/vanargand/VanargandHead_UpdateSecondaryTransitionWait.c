#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_UpdateSecondaryTransitionWait(struct StateActor *actor)
{
    StateActor_ConsumeActionEntry(actor);
    actor->actionTimer++;
}
