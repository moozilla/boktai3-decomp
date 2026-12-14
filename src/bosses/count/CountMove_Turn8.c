#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"

/* SceneActors_SetFacing with one local per cue, as this handler compiled it. */
static inline void setFacing(struct StateActor *p, int angle)
{
    p->bodyDirection = angle;
    {
        int shifted = (p->bodyDirection + 0x60) >> 6;
        u32 value = 3;
        value &= shifted;
        p->animationFacing4 = value;
    }
    {
        int shifted = (p->bodyDirection + 0x70) >> 5;
        u32 value = 7;
        value &= shifted;
        p->animationFacing8 = value;
    }
}
void CountMove_Turn8(struct StateActor *p)
{
    struct Count *count = (struct Count *)p;
    struct SceneActorBody *body = &count->base.body;

    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        if (count->formFlags & COUNT_FORM_GUARDED)
            sequence = 0;
        else
            sequence = 38;
        SceneActors_StartEightDirectionAnimation(p, &count->animation,
                                                 (int)&count->animationResource, sequence, 1, 1, 4);
    } else {
        int sequence;
        if (count->formFlags & COUNT_FORM_GUARDED)
            sequence = 0;
        else
            sequence = 38;
        SceneActors_StartEightDirectionAnimation(p, &count->animation,
                                                 (int)&count->animationResource, sequence, 1, 1, 1);
    }
    Count_ClearPendingDamage(count);
    SceneActorState_SetFlags(p, 12);
    if (!p->actionReset(p)) {
        int delta = (s8)(body->direction - p->savedFacing);
        if (abs(delta) <= 7) {
            setFacing(p, p->savedFacing);
            p->actionFinished = 1;
        } else {
            int angle;
            if (delta < 0)
                angle = body->direction + 8;
            else
                angle = body->direction - 8;
            setFacing(p, angle);
        }
        count->hoverMin = 0;
        count->hoverMax = 0;
        count->floating = 0;
    }
}
