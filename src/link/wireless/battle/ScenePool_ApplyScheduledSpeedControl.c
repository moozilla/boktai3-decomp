#include "link/wireless/scene_pool.h"
void ScenePool_ApplyScheduledSpeedControl(struct ScenePoolActor *actor,
                                          struct ScenePoolEntry *entry)
{
    switch (entry->settingA) {
        case 1:
            actor->controlFlags |= SCENE_POOL_CONTROL_SLOWER;
            break;
        case 2:
            actor->controlFlags |= SCENE_POOL_CONTROL_FASTER;
            break;
        case 3:
            actor->controlFlags |= SCENE_POOL_CONTROL_FASTER | SCENE_POOL_CONTROL_STEP;
            break;
        case 4:
            actor->controlFlags |= SCENE_POOL_CONTROL_STEP | SCENE_POOL_CONTROL_BOOST;
            break;
    }
}
