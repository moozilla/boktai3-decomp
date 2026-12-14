#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"

void CountMove_Anchored(struct StateActor *p)
{
    struct Count *count = (struct Count *)p;
    struct SceneActorBody *body = &count->base.body;

    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        if (count->formFlags & COUNT_FORM_GUARDED)
            sequence = 11;
        else
            sequence = 49;
        SceneActors_StartDirectionalAnimation(p, &count->animation, (int)&count->animationResource,
                                              sequence, 2, 1, 4);
        p->targetPosition = body->position;
    }
    Count_ClearPendingDamage(count);
    SceneActorState_SetFlags(p, 12);
    if (!p->actionReset(p))
        count->reactionDelay = 6;
}
