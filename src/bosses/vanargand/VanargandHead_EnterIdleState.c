#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_UpdateIdleDisplay(void);

void VanargandHead_EnterIdleState(struct StateActor *actor)
{
    if (StateActor_ConsumeActionEntry(actor) == TRUE) {
        VanargandHead_TransitionTo(actor, VanargandHead_UpdateIdleDisplay);
    }
    actor->actionTimer++;
}
