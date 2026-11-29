#include "link/wireless/scene_pool.h"

void ScenePool_UpdateLateralControlPulse(struct ScenePoolActor *actor, struct ScenePoolEntry *entry)
{
    if (entry->delayB > 0) {
        entry->delayB--;
        if (entry->settingB < 0)
            actor->controlFlags |= SCENE_POOL_CONTROL_LATERAL_NEGATIVE;
        else
            actor->controlFlags |= SCENE_POOL_CONTROL_LATERAL_POSITIVE;
    }
}
