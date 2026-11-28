#include "scene/motion/scene_actor_chase.h"
int abs(int);
#include "scene/motion/scene_steering_actor.h"
void SceneSteeringActor_TurnTowardTarget(struct SceneSteeringActor *p)
{
    if (p->steeringDelay) {
        p->steeringDelay--;
        return;
    }
    if (p->steeringTimer) {
        struct ContactPosition delta;
        s32 difference;
        Chase_Delta(&delta, &p->position, &p->target);
        difference = Math_Atan2(delta.x, delta.z) - p->direction;
        if (difference > 128)
            difference -= 256;
        else if (difference < -128)
            difference += 256;
        if (abs(difference) > 18) {
            if (difference > 0)
                p->direction += p->turnStep;
            else
                p->direction -= p->turnStep;
            p->steeringTimer--;
        } else
            p->steeringTimer = 0;
    }
}
