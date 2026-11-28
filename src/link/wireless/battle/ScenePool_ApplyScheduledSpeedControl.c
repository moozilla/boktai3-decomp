#include "global.h"
#include "link/wireless/scene_pool.h"

void ScenePool_ApplyScheduledSpeedControl(struct ScenePoolActor *actor,
                                          struct ScenePoolEntry *entry)
{
    switch (entry->settingA) {
        case 1:
            actor->controlFlags |= 0x20;
            break;
        case 2:
            actor->controlFlags |= 0x10;
            break;
        case 3:
            actor->controlFlags |= 0x110;
            break;
        case 4:
            actor->controlFlags |= 0x300;
            break;
    }
}
