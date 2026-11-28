#include "global.h"
#include "link/wireless/scene_pool.h"

void ScenePool_UpdateLateralControlPulse(struct ScenePoolActor *actor, struct ScenePoolEntry *entry)
{
    if (entry->delayB > 0) {
        entry->delayB--;
        if (entry->settingB < 0)
            actor->controlFlags |= 0x40;
        else
            actor->controlFlags |= 0x80;
    }
}
