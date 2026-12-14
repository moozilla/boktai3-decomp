#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"

void SceneActorAnimation_ResetActionState(struct StateActor *p)
{
    if (p->actionChanged)
        p->actionChanged = 0;
    Count_ClearPendingDamage((struct Count *)p);
    SceneActorState_SetFlags(p, 12);
    SceneActorState_SetFlags(p, 0x10010);
    p->actionReset(p);
}
