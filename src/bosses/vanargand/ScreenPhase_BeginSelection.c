#include "bosses/vanargand/scene_departure_display.h"
#include "bosses/vanargand/vanargand_head_transition.h"

void ScreenPhase_BeginSelection(struct DepartureActor *actor)
{
    struct VanargandHeadTransition *motion = (struct VanargandHeadTransition *)actor;
    if (VanargandHead_TakeActionEntry(motion)) {
        actor->screen.x = actor->targetX;
        Trigger_ConsumePending(&((struct DepartureActor *)motion)->messages, 1);
    }
    actor->endingFinished = 1;
    motion->actionTimer++;
}
