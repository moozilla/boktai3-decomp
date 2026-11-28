#include "global.h"
#include "link/wireless/scene_pool.h"

struct ScenePoolEntry *ScenePool_FindFreeEntry(struct ScenePoolManager *manager, u32 *index)
{
    struct ScenePoolEntry *entry = manager->entries;
    u32 i;
    for (i = 0; i < manager->capacity; i++, entry++) {
        if (!entry->active) {
            *index = i;
            return entry;
        }
    }
    return 0;
}
