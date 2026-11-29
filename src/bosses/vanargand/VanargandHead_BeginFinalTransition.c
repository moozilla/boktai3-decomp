#include "bosses/vanargand/scene_departure_display.h"

void sub_081EEEBC(void);

// confidence=low: installs the terminal callback and marks the display transition complete.
void VanargandHead_BeginFinalTransition(struct DepartureActor *actor)
{
    struct StateActor *base = (struct StateActor *)actor;
    if (StateActor_ConsumeActionEntry(base) == TRUE) {
        VanargandHead_TransitionTo(base, sub_081EEEBC);
        Trigger_ConsumePending(base->receiver2, 1);
    }
    actor->endingFinished = 1;
    base->actionTimer++;
}
