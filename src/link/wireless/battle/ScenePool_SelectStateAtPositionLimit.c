#include "link/wireless/scene_pool.h"
u32 ScenePool_SelectStateAtPositionLimit(struct ScenePoolEntry *entry)
{
    if (entry->position.x >= entry->limit) {
        if (entry->direction < 0) {
            ScenePool_EnterStateAndClearHistory(entry, 8);
        } else {
            ScenePool_EnterStateAndClearHistory(entry, 9);
        }
        return 1;
    }
    return 0;
}
