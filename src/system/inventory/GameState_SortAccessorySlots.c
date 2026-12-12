#include "global.h"
s32 Inventory_GetAccessoryId(s32);
void Inventory_SwapAccessorySlots(s32, s32);
void GameState_SortAccessorySlots(s32 first)
{
    s32 count = 0, gaps = 0, i, j;
    for (i = 0; i < 16; i++) {
        if (Inventory_GetAccessoryId(first + i) < 0)
            gaps++;
        else {
            count++;
            if (gaps > 0)
                Inventory_SwapAccessorySlots(first + i, first + i - gaps);
        }
    }
    if (count > 1) {
        for (i = 0; i < count - 1; i++)
            for (j = i; j < count; j++) {
                if (Inventory_GetAccessoryId(first + i) > Inventory_GetAccessoryId(first + j))
                    Inventory_SwapAccessorySlots(first + i, first + j);
            }
    }
}
