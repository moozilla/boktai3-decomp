#include "link/wireless/scene_pool.h"

void ActorStats_ConfigureScaledParameters(struct ScenePoolActor *, s32, s32, s32, s32, s32, s32);

u32 ScenePool_StateBrakeThenAccelerate(void *manager, struct ScenePoolActor *actor,
                                       struct ScenePoolEntry *entry)
{
    if (entry->stateEntered) {
        entry->stateEntered = 0;
        entry->turnStep = 0x200;
        ActorStats_ConfigureScaledParameters(actor, 0x3000, 0x2000, -0x2000, 0x5000, 0, 0x6000);
    }
    if (entry->stateFrame <= 7) {
        actor->controlFlags |= SCENE_POOL_CONTROL_SLOWER;
    } else if (entry->stateFrame - 0x18 <= 0xf) {
        actor->controlFlags |= SCENE_POOL_CONTROL_FASTER | SCENE_POOL_CONTROL_STEP;
    } else if (entry->stateFrame > 0x27) {
        actor->controlFlags |= SCENE_POOL_CONTROL_STEP | SCENE_POOL_CONTROL_BOOST;
    }
    entry->stateFrame++;
    return 0;
}
