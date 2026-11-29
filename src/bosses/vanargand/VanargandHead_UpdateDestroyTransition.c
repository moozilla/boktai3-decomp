#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_DestroyTask(void);

void VanargandHead_UpdateDestroyTransition(struct StateActor *actor)
{
    if (StateActor_ConsumeActionEntry(actor) == TRUE) {
        VanargandHead_TransitionTo(actor, VanargandHead_DestroyTask);
    }
    actor->actionTimer++;
}
