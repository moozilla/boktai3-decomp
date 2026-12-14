#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"

void SceneActorAnimation_UpdateImpactRelease(struct StateActor *p)
{
    struct Count *count = (struct Count *)p;
    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        if (count->formFlags & 1)
            sequence = 24;
        else
            sequence = 62;
        SceneActors_StartDirectionalAnimation(p, &count->animation, (int)&count->animationResource,
                                              sequence, 1, 1, 6);
        count->hoverMin = 0;
        count->hoverMax = 0;
        count->floating = 0;
        Count_StartPaletteBlend(count, 2, 827, 6);
    }
    Count_ClearPendingDamage(count);
    SceneActorState_SetFlags(p, 12);
    if (!p->actionReset(p) && (count->animation.status & 2))
        p->actionFinished = 1;
}
