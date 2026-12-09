#include "scene/actor/scene_actor_control_helpers.h"
#include "scene/motion/scene_actor_terrain.h"
/* SceneActorControl_ReflectTerrainProbe: Reverses secondary horizontal motion and stops primary horizontal motion when projected terrain exceeds current ground height. */

void SceneActorControl_ReflectTerrainProbe(struct ChaseActor *actor)
{
    struct ContactPosition target;
    struct ContactPosition *p = &target;
    struct ContactPosition *position = &actor->base.body.position;
    struct ContactPosition *offset = &actor->base.secondaryMotion;
    s32 cell, height;
    p->x = offset->x + position->x;
    p->y = offset->y + position->y;
    p->z = offset->z + position->z;
    cell = SceneActorTerrain_GetCellIndex(&target);
    height = SceneActorTerrain_GetHeight(cell, &target);
    if (actor->base.groundHeight < height) {
        s32 value = -actor->base.secondaryMotion.x;
        actor->base.secondaryMotion.x = value;
        value = -actor->base.secondaryMotion.z;
        actor->base.secondaryMotion.z = value;
        actor->base.body.motion.x = 0;
        actor->base.body.motion.z = 0;
    }
}
