#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_UpdateDelayedMovement(void);

void VanargandHead_EnterDelayedMovementState(struct StateActor *actor)
{
    if (StateActor_ConsumeActionEntry(actor) == TRUE) {
        VanargandHead_TransitionTo(actor, VanargandHead_UpdateDelayedMovement);
    }
    actor->actionTimer++;
}
