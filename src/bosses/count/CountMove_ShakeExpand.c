#include "scene/actor/scene_actors.h"
#include "scene/motion/scene_actor_charge_offset.h"
#include "bosses/count/count.h"

void CountMove_ShakeExpand(struct StateActor *p, int time)
{
    struct Count *count = (struct Count *)p;
    struct SceneActorBody *body = &count->base.body;
    int direction;
    struct ContactPosition *velocity;
    int angle;
    int speed;

    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        if (count->formFlags & COUNT_FORM_GUARDED)
            sequence = 5;
        else
            sequence = 43;
        SceneActors_StartDirectionalAnimation(p, &count->animation, (int)&count->animationResource,
                                              sequence, 1, 1, 4);
        p->targetPosition = body->position;
    }
    Count_ClearPendingDamage(count);
    SceneActorState_SetFlags(p, 0x1000c);
    if (!p->actionReset(p)) {
        body->position = p->targetPosition;
        direction = time & 3;
        velocity = &body->motion;
        angle = direction << 6;
        speed = time << 3;
        velocity->x = SceneActor_ChargeComponent(gSineTable[(angle + 64) & 255] * speed);
        velocity->y = 0;
        velocity->z = SceneActor_ChargeComponent(gSineTable[angle] * speed);
        if (time > 31)
            p->actionFinished = 1;
    }
}
