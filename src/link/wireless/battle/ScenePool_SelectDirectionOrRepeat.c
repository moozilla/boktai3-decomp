#include "link/wireless/scene_pool.h"
s32 ScenePool_SelectDirectionOrRepeat(void *owner, struct ScenePoolEntry *entry)
{
    u32 *history = entry->history;
    if (history[0] > 4) {
        s32 random;
        gRandomIndex = (gRandomIndex + 1) & 0x3ff;
        random = *(const u8 *)((gRandomIndex << 1) + (u32)gRandomTable);
        if (random <= 127) {
            ScenePool_EnterStateAndClearHistory(entry, 1);
        } else {
            ScenePool_EnterStateAndClearHistory(entry, 4);
        }
        return 1;
    }
    if (history[1] > 179) {
        if (entry->direction > 0) {
            ScenePool_EnterStateAndClearHistory(entry, 1);
            return 1;
        }
        ScenePool_EnterStateAndClearHistory(entry, 2);
        return 1;
    }
    return 0;
}
