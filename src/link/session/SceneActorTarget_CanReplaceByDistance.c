#include "scene/motion/scene_actor_terrain.h"
#include "global.h"
#include "scene/actor/scene_actor_registry.h"
#include "scene/motion/scene_actor_position_search.h"
s32 SceneActorTarget_CanReplaceByDistance(struct ChaseActor *actor,
                                          const struct ContactPosition *position, u32 targetId)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct ContactPosition delta;
    s32 distance;
    if (group->common.control.targetId == targetId)
        return 1;
    if (group->common.control.field14)
        return 0;
    SceneActorTerrain_Subtract(&delta, position, &actor->base.body.position);
    distance = delta.x * delta.x + delta.z * delta.z;
    if (!actor->base.tracking.target)
        return 1;
    SceneActorTerrain_Subtract(&delta, &actor->base.tracking.target->position,
                               &actor->base.body.position);
    if (delta.x * delta.x + delta.z * delta.z < distance)
        return 0;
    return 1;
}
