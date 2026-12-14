#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"

void SceneActors_UpdateReleasePose(struct StateActor *p)
{
    struct Count *count = (struct Count *)p;
    if (p->actionChanged) {
        p->actionChanged = 0;
        SceneActors_SetFacing(p, p->savedFacing);
        SceneActors_StartDirectionalAnimation(p, &count->animation, (int)&count->animationResource,
                                              72, 2, 1, 4);
    }
    Count_ClearPendingDamage(count);
    SceneActorState_SetFlags(p, 12);
    if (p->animationFinished) {
        SceneActors_StartDirectionalAnimation(p, &count->animation, (int)&count->animationResource,
                                              5, 2, 1, 0);
        p->actionFinished = 1;
    }
    p->actionReset(p);
}
