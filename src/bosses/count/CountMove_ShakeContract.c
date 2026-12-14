#include "scene/actor/scene_actors.h"
#include "scene/motion/scene_actor_charge_offset.h"
#include "bosses/count/count.h"

void CountMove_ShakeContract(struct StateActor *p, int time)
{
    struct Count *count = (struct Count *)p;
    struct SceneActorBody *body = &count->base.body;

    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        if (count->formFlags & COUNT_FORM_GUARDED)
            sequence = 5;
        else
            sequence = 43;
        SceneActors_StartDirectionalAnimation(p, &count->animation, (int)&count->animationResource,
                                              sequence, 1, 1, 4);
        SceneActorState_SetFlags(p, 16);
        p->targetPosition = body->position;
    }
    Count_ClearPendingDamage(count);
    SceneActorState_SetFlags(p, 0x1000c);
    if (!p->actionReset(p)) {
        body->position = p->targetPosition;
        if (time > 31)
            p->actionFinished = 1;
        else
            SceneActor_SetChargeOffset((~time & 3) << 6, &body->motion, (32 - time) << 3);
    }
}
