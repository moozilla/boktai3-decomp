#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"

void CountMove_Unmirrored(struct StateActor *p)
{
    struct Count *count = (struct Count *)p;

    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        if (count->formFlags & COUNT_FORM_GUARDED)
            sequence = 32;
        else
            sequence = 70;
        SceneActors_StartUnmirroredAnimation(p, &count->animation, (int)&count->animationResource,
                                             sequence, 1, 4);
    }
    Count_ClearPendingDamage(count);
    SceneActorState_SetFlags(p, 12);
    if (!p->actionReset(p))
        count->reactionDelay = 8;
}
