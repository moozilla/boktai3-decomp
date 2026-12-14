#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"

void SceneActors_UpdateRestPose(struct StateActor *p)
{
    struct Count *count = (struct Count *)p;
    if (p->actionChanged) {
        p->actionChanged = 0;
        SceneActors_SetFacing(p, p->savedFacing);
        SceneActors_StartAnimation(p, &count->animation, (int)&count->animationResource, 37, 1, 4);
    }
    Count_ClearPendingDamage(count);
    SceneActorState_SetFlags(p, 12);
    p->actionReset(p);
}
