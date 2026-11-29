#include "link/wireless/scene_pool.h"

u32 ScenePool_StateBrake(void *manager, struct ScenePoolActor *actor, struct ScenePoolEntry *entry)
{
    if (entry->stateEntered)
        entry->stateEntered = 0;
    actor->controlFlags |= SCENE_POOL_CONTROL_SLOWER;
    ScenePoolActor_SetStateFlags(actor, SCENE_POOL_ACTOR_DRIVEN);
    entry->stateFrame++;
    return 0;
}
