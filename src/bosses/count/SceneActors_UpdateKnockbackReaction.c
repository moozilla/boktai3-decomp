#include "scene/actor/scene_actors.h"
#include "scene/motion/scene_actor_charge_offset.h"
#include "bosses/count/count.h"

void SceneActorGraphics_SelectResource(void *);

void SceneActors_UpdateKnockbackReaction(struct StateActor *p, int tick)
{
    struct Count *count = (struct Count *)p;
    struct SceneActorBody *body = &count->base.body;
    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        if (count->formFlags & 1)
            sequence = 11;
        else
            sequence = 49;
        SceneActors_StartDirectionalAnimation(p, &count->animation, (int)&count->animationResource,
                                              sequence, 2, 1, 4);
    }
    Count_ClearPendingDamage(count);
    SceneActorState_SetFlags(p, 12);
    if (count->hoverMin > 23)
        count->hoverMin -= 24;
    else
        count->hoverMin = 0;
    if (count->hoverMax > 23)
        count->hoverMax -= 24;
    else
        count->hoverMax = 0;
    if (!p->actionReset(p)) {
        if (tick <= 9)
            SceneActor_SetChargeOffset(count->hitAngle, &body->motion, 24);
        if (tick > 19) {
            p->actionFinished = 1;
            count->floating = 0;
        }
    }
}
