#include "global.h"
s32 Lens_GetInventorySlot(s32);
void Lens_SwapInventorySlots(s32, s32);
void Lens_SortInventorySlots(s32 first)
{
    s32 count = 0, gaps = 0, i, j;

    for (i = 0; i < 8; i++) {
        if (Lens_GetInventorySlot(first + i) < 0)
            gaps++;
        else {
            count++;
            if (gaps > 0)
                Lens_SwapInventorySlots(first + i, first + i - gaps);
        }
    }
    if (count > 1) {
        for (i = 0; i < count - 1; i++)
            for (j = i; j < count; j++) {
                if (Lens_GetInventorySlot(first + i) > Lens_GetInventorySlot(first + j))
                    Lens_SwapInventorySlots(first + i, first + j);
            }
    }
}
