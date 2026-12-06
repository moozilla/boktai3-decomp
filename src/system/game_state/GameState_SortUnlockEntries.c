#include "global.h"
// Compacts and sorts 12 unlock entries from an index using GameState_SwapUnlockEntries; twin of SolarFruit_SortInventorySlots
s32 GameState_GetUnlockEntry(s32);
void GameState_SwapUnlockEntries(s32, s32);
void GameState_SortUnlockEntries(s32 first)
{
    s32 count = 0, gaps = 0, i, j;

    for (i = 0; i < 12; i++) {
        if (GameState_GetUnlockEntry(first + i) == 0)
            gaps++;
        else {
            count++;
            if (gaps > 0)
                GameState_SwapUnlockEntries(first + i, first + i - gaps);
        }
    }
    if (count > 1) {
        for (i = 0; i < count - 1; i++)
            for (j = i; j < count; j++) {
                if (GameState_GetUnlockEntry(first + i) > GameState_GetUnlockEntry(first + j))
                    GameState_SwapUnlockEntries(first + i, first + j);
            }
    }
}
