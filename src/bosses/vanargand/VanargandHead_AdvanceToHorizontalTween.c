#include "bosses/vanargand/scene_departure_display.h"
#include "bosses/vanargand/vanargand_head_transition.h"

void SceneMover_InterpolateScreenX(struct DepartureActor *, s32);
void VanargandHead_UpdateShakingDeparture(struct DepartureActor *, s32);

void VanargandHead_AdvanceToHorizontalTween(struct DepartureActor *actor)
{
    struct VanargandHeadTransition *motion = (struct VanargandHeadTransition *)actor;
    if (VanargandHead_TakeActionEntry(motion) == TRUE)
        VanargandHead_TransitionTo(motion, (void (*)(void))VanargandHead_UpdateShakingDeparture);
    if (motion->actionFlags[0]) {
        VanargandHead_TransitionTo(motion, (void (*)(void))SceneMover_InterpolateScreenX);
        Trigger_ConsumePending(&((struct DepartureActor *)motion)->messages, 1);
    }
    motion->actionTimer++;
}
