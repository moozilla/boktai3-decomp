#include "bosses/vanargand/scene_departure_display.h"

void SceneMover_InterpolateScreenX(struct DepartureActor *, s32);

void VanargandHead_EnterHorizontalTweenState(struct DepartureActor *actor)
{
    struct StateActor *base = (struct StateActor *)actor;
    if (StateActor_ConsumeActionEntry(base) == TRUE)
        VanargandHead_TransitionTo(base, SceneMover_InterpolateScreenX);
    if (base->actionFinished) {
        actor->endingFinished = 1;
        Trigger_ConsumePending(base->receiver2, 1);
    }
    base->actionTimer++;
}
