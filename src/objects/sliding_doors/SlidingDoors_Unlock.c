#include "global.h"
#include "objects/sliding_doors/scene_object_controller.h"

void SlidingDoors_Unlock(struct SceneObjPool *pool, u16 id)
{
    int i;
    for (i = 0; i < pool->count; i++) {
        struct SceneObjSlot *slot = &pool->slots[i];
        if (slot->id == id)
            slot->activationFlags &= ~1;
    }
}
