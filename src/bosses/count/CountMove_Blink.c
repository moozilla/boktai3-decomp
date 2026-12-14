#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"

u8 Sprite_BlinkUntilExpired(int *, int, int, int);
void CountMove_Blink(struct StateActor *p, int tick)
{
    struct Count *count = (struct Count *)p;
    struct SceneActorBody *body = &count->base.body;
    int done;

    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        if (count->formFlags & COUNT_FORM_GUARDED)
            sequence = 32;
        else
            sequence = 70;
        SceneActors_StartUnmirroredAnimation(p, &count->animation, (int)&count->animationResource,
                                             sequence, 1, 4);
        p->targetPosition = body->position;
    }
    done = 0;
    if (Sprite_BlinkUntilExpired(&done, tick, 10, 30))
        SceneActorState_SetFlags(p, 16);
    else if (done)
        SceneActorState_SetFlags(p, 16);
    Count_ClearPendingDamage(count);
    SceneActorState_SetFlags(p, 12);
    if (!p->actionReset(p) && tick > 59)
        p->actionFinished = 1;
}
