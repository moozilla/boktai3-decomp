#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_UpdateLeftDeparture(void);

void VanargandHead_UpdateMainStateTransition(struct StateActor *actor)
{
    if (StateActor_ConsumeActionEntry(actor) == TRUE) {
        VanargandHead_TransitionTo(actor, VanargandHead_UpdateLeftDeparture);
    }
    actor->actionTimer++;
}
