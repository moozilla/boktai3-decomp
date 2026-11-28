#include "bosses/vanargand/scene_departure_display.h"
#include "bosses/vanargand/vanargand_head_transition.h"

void sub_081EEEBC(void);

// confidence=low: installs the terminal callback and marks the display transition complete.
void VanargandHead_BeginFinalTransition(struct DepartureActor *actor)
{
    struct VanargandHeadTransition *motion = (struct VanargandHeadTransition *)actor;
    if (VanargandHead_TakeActionEntry(motion) == TRUE) {
        VanargandHead_TransitionTo(motion, sub_081EEEBC);
        Trigger_ConsumePending(&((struct DepartureActor *)motion)->messages, 1);
    }
    actor->endingFinished = 1;
    motion->actionTimer++;
}
