#include "global.h"
#include "link/wireless/scene_pool.h"
int ScenePool_IsEntryOutsidePlayerBounds(struct ScenePoolManager *p, void *unused,
                                         struct ScenePoolEntry *entry)
{
    int outside = 0;
    int i;
    for (i = 0; i < p->playerCount; i++) {
        if (p->leftBounds[i] > 0x18FFFF) {
            u32 bit = 1;
            if ((bit & entry->boundsFlags) && entry->position.x < entry->limit)
                continue;
            if (entry->position.x <= p->leftBounds[i] - 0x190000 ||
                entry->position.x >= p->rightBounds[i] + 0x190000)
                outside |= bit << i;
        }
    }
    if (outside == p->playerMask)
        return 1;
    return 0;
}
