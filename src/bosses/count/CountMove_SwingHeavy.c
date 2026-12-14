#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"

void CountMove_SwingHeavy(struct StateActor *p)
{
    struct Count *count = (struct Count *)p;
    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        if (count->formFlags & COUNT_FORM_GUARDED)
            sequence = 23;
        else
            sequence = 61;
        SceneActors_StartAnimation(p, &count->animation, (int)&count->animationResource, sequence,
                                   2, 4);
    }
    if (!p->actionTryUpdate(p) && !p->actionReset(p)) {
        if (count->animation.status & 2)
            p->actionFinished = 1;
    }
}
