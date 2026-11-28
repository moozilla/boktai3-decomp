#include "global.h"
#include "objects/sliding_doors/scene_object_controller.h"

void *ResourceRegistry_GetResource(int);

int SlidingDoors_HasTypeTwoResource(int id)
{
    struct SceneObjPool *pool = ResourceRegistry_GetResource(0x85e6);
    int i;
    if (!pool)
        return 0;
    for (i = 0; i < pool->count; i++) {
        struct SceneObjSlot *slot = &pool->slots[i];
        if (slot->type == 2 && slot->cellA == id)
            return 1;
    }
    return 0;
}
