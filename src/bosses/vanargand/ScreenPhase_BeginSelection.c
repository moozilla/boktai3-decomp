#include "bosses/vanargand/scene_departure_display.h"

void ScreenPhase_BeginSelection(struct DepartureActor *actor)
{
    struct StateActor *base = (struct StateActor *)actor;
    if (StateActor_ConsumeActionEntry(base)) {
        actor->screen.x = actor->targetX;
        Trigger_ConsumePending(base->receiver2, 1);
    }
    actor->endingFinished = 1;
    base->actionTimer++;
}
