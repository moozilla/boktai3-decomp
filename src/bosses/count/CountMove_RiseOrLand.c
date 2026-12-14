#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"

/* Animation flag bit 0 selects the alternate sequences. */
static inline int Count_SelectSequence(u32 flags, int normal, int alternate)
{
    if (flags & COUNT_FORM_GUARDED)
        return alternate;
    return normal;
}

void CountMove_RiseOrLand(struct StateActor *p, int tick)
{
    struct Count *count = (struct Count *)p;
    if (p->actionChanged) {
        p->actionChanged = 0;
        if (!count->floating) {
            int sequence;
            count->floating = 1;
            count->hoverStep = 32;
            sequence = Count_SelectSequence(count->formFlags, 45, 7);
            SceneActors_StartDirectionalAnimation(
                p, &count->animation, (int)&count->animationResource, sequence, 2, 1, 4);
        } else {
            int sequence;
            count->floating = 0;
            count->hoverStep = -32;
            sequence = Count_SelectSequence(count->formFlags, 47, 9);
            SceneActors_StartDirectionalAnimation(
                p, &count->animation, (int)&count->animationResource, sequence, 2, 1, 4);
        }
    }
    if (p->actionTryUpdate(p))
        return;
    SceneActorState_SetFlags(p, 0x40);
    if (p->actionReset(p))
        return;
    if (!count->floating) {
        count->hoverMin = count->hoverMin * 48 >> 6;
        count->hoverMax = count->hoverMax * 58 >> 6;
    } else {
        count->hoverMin = (count->hoverMin * 58 + 960 * 6) >> 6;
        count->hoverMax = (count->hoverMax * 48 + 1440 * 16) >> 6;
    }
    if (count->floating == 1) {
        int sequence;
        if (tick > 9) {
            SceneActors_StartEightDirectionAnimation(
                p, &count->animation, (int)&count->animationResource,
                Count_SelectSequence(count->formFlags, 38, 0), 2, 1, 4);
        } else {
            if (count->hoverHeight > 319)
                sequence = Count_SelectSequence(count->formFlags, 47, 9);
            else
                sequence = Count_SelectSequence(count->formFlags, 45, 7);
            SceneActors_StartDirectionalAnimation(
                p, &count->animation, (int)&count->animationResource, sequence, 2, 1, 1);
        }
    } else if (count->hoverHeight > 319) {
        SceneActors_StartEightDirectionAnimation(
            p, &count->animation, (int)&count->animationResource,
            Count_SelectSequence(count->formFlags, 38, 0), 2, 1, 4);
    } else {
        int sequence;
        if (count->hoverHeight > 79)
            sequence = Count_SelectSequence(count->formFlags, 47, 9);
        else
            sequence = Count_SelectSequence(count->formFlags, 45, 7);
        SceneActors_StartDirectionalAnimation(p, &count->animation, (int)&count->animationResource,
                                              sequence, 2, 1, 1);
    }
    if (tick > 47) {
        if (!count->floating) {
            count->hoverMin = 0;
            count->hoverMax = 0;
        } else {
            count->hoverMin = 960;
            count->hoverMax = 1440;
        }
        p->actionFinished = 1;
    }
}
