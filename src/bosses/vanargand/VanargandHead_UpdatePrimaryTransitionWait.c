#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_UpdatePrimaryTransitionWait(struct StateActor *actor)
{
    StateActor_ConsumeActionEntry(actor);
    actor->actionTimer++;
}
