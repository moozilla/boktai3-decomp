#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_UpdateMovingDisplay(void);

void VanargandHead_EnterAlternateMovementState(struct StateActor *actor)
{
    if (StateActor_ConsumeActionEntry(actor) == TRUE) {
        VanargandHead_TransitionTo(actor, VanargandHead_UpdateMovingDisplay);
    }
    actor->actionTimer++;
}
