#include "bosses/vanargand/scene_departure_display.h"
#include "bosses/vanargand/vanargand_head_transition.h"

// confidence=low: starts a screen-selection transition from coordinate minus one hundred.
void VanargandHead_BeginOffscreenSelection(struct DepartureActor *actor)
{
    struct VanargandHeadTransition *motion = (struct VanargandHeadTransition *)actor;
    if (VanargandHead_TakeActionEntry(motion)) {
        actor->screen.x = -100;
        actor->targetX = -100;
        Trigger_ConsumePending(&((struct DepartureActor *)motion)->messages, 1);
    }
    motion->actionTimer++;
}
