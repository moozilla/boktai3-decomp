#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/actor/scene_actor_control_helpers.h"
#include "monsters/bat.h"
void Bat_StartCurve(struct ChaseActor *actor, const struct ContactPosition *target)
{
    struct Bat *bat = actor->base.context;
    struct ContactPosition delta;
    Bat_SetCurveEndpoints(actor, target);
    Bat_AdvanceCurve(actor);
    SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 1);
    SceneActorTerrain_Subtract(&delta, target, &actor->base.body.position);
    actor->base.nextDirection = Math_Atan2(delta.x, delta.z);
    ZeroFill8(&bat->clearedPosition);
}
