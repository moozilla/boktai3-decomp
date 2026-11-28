#include "bosses/vanargand/scene_departure_display.h"
#include "bosses/vanargand/vanargand_head_transition.h"

void SceneMover_InterpolateScreenX(struct DepartureActor *, s32);

void VanargandHead_EnterHorizontalTweenState(struct DepartureActor *actor)
{
    struct VanargandHeadTransition *motion = (struct VanargandHeadTransition *)actor;
    if (VanargandHead_TakeActionEntry(motion) == TRUE)
        VanargandHead_TransitionTo(motion, (void (*)(void))SceneMover_InterpolateScreenX);
    if (motion->actionFlags[0]) {
        actor->endingFinished = 1;
        Trigger_ConsumePending(&((struct DepartureActor *)motion)->messages, 1);
    }
    motion->actionTimer++;
}
