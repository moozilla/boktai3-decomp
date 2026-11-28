#include "global.h"
#include "objects/sliding_doors/scene_object_controller.h"

void SlidingDoors_AddPrimaryId(struct SceneObjPool *pool, struct SceneObjSlot *slot)
{
    if (pool->selection != 0 && !SlidingDoors_HasPrimaryId(pool, pool->selection)) {
        pool->primary[pool->primaryCount] = pool->selection;
        pool->primaryCount++;
    }
}
