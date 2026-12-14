#include "scene/actor/scene_actors.h"
#include "scene/motion/scene_actor_charge_offset.h"
#include "bosses/count/count.h"

int Math_Atan2(int, int);
void CountMove_DrawBack(struct StateActor *p, int tick)
{
    struct Count *count = (struct Count *)p;
    struct SceneActorBody *body = &count->base.body;
    if (!p->locked)
        SceneActors_SetFacing(p, p->requestedAngle);
    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        if (p->locked) {
            struct ContactPosition *position = &p->target;
            struct ContactPosition *snap = &count->snapPosition;
            p->savedFacing = Math_Atan2(snap->x - body->position.x, snap->z - position->z);
            SceneActors_SetFacing(p, p->savedFacing);
        } else {
            if (count->previousPatternStep == 2)
                Sound_PlaySongChecked(889);
            else
                Sound_PlaySongChecked(888);
        }
        if (count->formFlags & COUNT_FORM_GUARDED)
            sequence = 13;
        else
            sequence = 51;
        SceneActors_StartDirectionalAnimation(p, &count->animation, (int)&count->animationResource,
                                              sequence, 2, 3, 4);
    } else {
        int sequence;
        if (count->formFlags & COUNT_FORM_GUARDED)
            sequence = 13;
        else
            sequence = 51;
        SceneActors_StartDirectionalAnimation(p, &count->animation, (int)&count->animationResource,
                                              sequence, 2, 3, 1);
    }
    if (count->hoverMin > 23)
        count->hoverMin -= 24;
    else
        count->hoverMin = 0;
    if (count->hoverMax > 23)
        count->hoverMax -= 24;
    else
        count->hoverMax = 0;
    if (!p->actionTryUpdate(p)) {
        SceneActorState_SetFlags(p, 0x40);
        if (!p->actionReset(p)) {
            if (tick <= 63)
                SceneActor_SetChargeOffset(body->direction, &body->motion, -((64 - tick) >> 3));
            if (tick > 63)
                p->actionFinished = 1;
        }
    }
}
