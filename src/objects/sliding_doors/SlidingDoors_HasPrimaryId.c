#include "global.h"
#include "objects/sliding_doors/scene_object_controller.h"

int SlidingDoors_HasPrimaryId(struct SceneObjPool *pool, u16 id)
{
    int i;
    for (i = 0; i < pool->primaryCount; i++) {
        if (pool->primary[i] == id)
            return 1;
    }
    return 0;
}
