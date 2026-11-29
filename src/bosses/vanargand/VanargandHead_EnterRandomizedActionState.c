#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_UpdatePeriodicEffectAction(void);

void VanargandHead_EnterRandomizedActionState(struct StateActor *actor)
{
    if (StateActor_ConsumeActionEntry(actor) == TRUE) {
        VanargandHead_TransitionTo(actor, VanargandHead_UpdatePeriodicEffectAction);
    }
    actor->actionTimer++;
}
