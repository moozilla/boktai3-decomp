#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/actor/scene_actor_control_helpers.h"
void SceneActorControl_StartPositionCurve(struct ChaseActor *actor,
                                          const struct ContactPosition *target)
{
    struct SceneActorControlMotionState *state = SceneActorControl_GetMotionState(actor);
    struct ContactPosition delta;
    SceneActorControl_InitPositionCurveEndpoints(actor, target);
    SceneActorControl_AdvancePositionCurve(actor);
    SceneActorTerrain_EnterState(actor, 0, 0, 1);
    SceneActorTerrain_Subtract(&delta, target, &actor->base.body.position);
    actor->base.nextDirection = Math_Atan2(delta.x, delta.z);
    ZeroFill8(&state->vectors[2]);
}
