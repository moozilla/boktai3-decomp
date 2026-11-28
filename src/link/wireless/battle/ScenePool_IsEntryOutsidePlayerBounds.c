#include "global.h"
#include "link/wireless/scene_pool.h"

int ScenePool_IsEntryOutsidePlayerBounds(struct ScenePoolManager *manager,
                                         struct ScenePoolActor *unused,
                                         struct ScenePoolEntry *entry)
{
    int outside = 0;
    int i;
    for (i = 0; i < manager->playerCount; i++) {
        u32 left = manager->leftBounds[i];
        if (left > 0x18ffff) {
            u32 clipMask = 1;
            if ((entry->boundsFlags & clipMask) && (u32)entry->position.x < entry->limit)
                continue;
            if ((u32)entry->position.x <= left - 0x190000 ||
                (u32)entry->position.x >= manager->rightBounds[i] + 0x190000)
                outside |= 1 << i;
        }
    }
    if (outside == manager->playerMask)
        return 1;
    return 0;
}
