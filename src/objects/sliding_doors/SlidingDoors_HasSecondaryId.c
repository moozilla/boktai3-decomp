#include "global.h"
#include "objects/sliding_doors/scene_object_controller.h"

int SlidingDoors_HasSecondaryId(struct SceneObjPool *pool, u16 id)
{
    int i;
    for (i = 0; i < pool->secondaryCount; i++) {
        if (pool->secondary[i] == id)
            return 1;
    }
    return 0;
}
