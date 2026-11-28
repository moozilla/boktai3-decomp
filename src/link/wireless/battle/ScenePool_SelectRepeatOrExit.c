#include "link/wireless/scene_pool.h"
s32 ScenePool_SelectRepeatOrExit(void *owner, struct ScenePoolEntry *entry)
{
    u32 *history = entry->history;

    if (history[0] > 4) {
        if (entry->mode == 0 && entry->repetitions > 3) {
            if (entry->direction < 0) {
                ScenePool_EnterStateAndClearHistory(entry, 8);
            } else {
                ScenePool_EnterStateAndClearHistory(entry, 9);
            }
            return 1;
        }
        ScenePool_EnterStateAndClearHistory(entry, 4);
        entry->repetitions++;
        return 1;
    }
    return 0;
}
