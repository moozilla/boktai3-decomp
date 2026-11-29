#include "link/wireless/scene_pool.h"

u32 ScenePool_StateBrake(void *manager, struct ScenePoolActor *actor, struct ScenePoolEntry *entry)
{
    if (entry->stateEntered)
        entry->stateEntered = 0;
    actor->controlFlags |= SCENE_POOL_CONTROL_SLOWER;
    ScenePoolActor_SetStateFlags(actor, 0x10);
    entry->stateFrame++;
    return 0;
}
