#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"

void SceneActors_UpdateStationaryReaction(struct StateActor *p)
{
    struct Count *count = (struct Count *)p;
    if (p->actionChanged)
        p->actionChanged = 0;
    Count_ClearPendingDamage(count);
    SceneActorState_SetFlags(p, 28);
    if (!p->actionReset(p)) {
        count->hoverMin = 0;
        count->hoverMax = 0;
        count->floating = 0;
    }
}
