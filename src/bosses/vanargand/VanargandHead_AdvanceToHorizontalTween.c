#include "bosses/vanargand/scene_departure_display.h"

void SceneMover_InterpolateScreenX(struct DepartureActor *, s32);
void VanargandHead_UpdateShakingDeparture(struct DepartureActor *, s32);

void VanargandHead_AdvanceToHorizontalTween(struct DepartureActor *actor)
{
    struct StateActor *base = (struct StateActor *)actor;
    if (StateActor_ConsumeActionEntry(base) == TRUE)
        VanargandHead_TransitionTo(base, VanargandHead_UpdateShakingDeparture);
    if (base->actionFinished) {
        VanargandHead_TransitionTo(base, SceneMover_InterpolateScreenX);
        Trigger_ConsumePending(base->receiver2, 1);
    }
    base->actionTimer++;
}
