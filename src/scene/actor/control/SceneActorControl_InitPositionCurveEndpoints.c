#include "scene/actor/scene_actor_control_motion.h"
#include "monsters/bat.h"

void SceneActorControl_InitPositionCurveEndpoints(struct ChaseActor *actor,
                                                  const struct ContactPosition *target)
{
    struct Bat *bat = actor->base.context;
    bat->curveStart = actor->base.body.position;
    bat->curveEnd = *target;
    bat->curveProgress = 0;
}
