#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_UpdateHitSensitiveDeparture(void);

void VanargandHead_EnterSequenceTwoActionState(struct StateActor *actor)
{
    if (StateActor_ConsumeActionEntry(actor) == TRUE) {
        VanargandHead_TransitionTo(actor, VanargandHead_UpdateHitSensitiveDeparture);
    }
    actor->actionTimer++;
}
