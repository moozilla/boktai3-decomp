#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"

void SceneActors_StopBackgroundFlash(void *);

void SceneActorAnimation_UpdateFlashPulse(struct StateActor *p, int tick)
{
    struct Count *count = (struct Count *)p;
    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        if (count->formFlags & 1)
            sequence = 28;
        else
            sequence = 66;
        SceneActors_StartDirectionalAnimation(p, &count->animation, &count->animationResource,
                                              sequence, 2, 1, 0);
        count->animation.frameIndex = 2;
        SceneActors_UpdateAnimation(p, &count->animation, &count->animationResource);
        Count_StartPaletteBlend(count, 2, 826, 5);
        SceneActors_StopBackgroundFlash(count);
    }
    if (!p->actionTryUpdate(p)) {
        SceneActorState_SetFlags(p, 0x40);
        if (!p->actionReset(p) && tick > 30)
            p->actionFinished = 1;
    }
}
