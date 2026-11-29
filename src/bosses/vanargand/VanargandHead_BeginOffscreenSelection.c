#include "bosses/vanargand/scene_departure_display.h"

// confidence=low: starts a screen-selection transition from coordinate minus one hundred.
void VanargandHead_BeginOffscreenSelection(struct DepartureActor *actor)
{
    struct StateActor *base = (struct StateActor *)actor;
    if (StateActor_ConsumeActionEntry(base)) {
        actor->screen.x = -100;
        actor->targetX = -100;
        Trigger_ConsumePending(base->receiver2, 1);
    }
    base->actionTimer++;
}
