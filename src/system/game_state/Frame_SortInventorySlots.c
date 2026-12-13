#include "global.h"
// Compacts and sorts 12 frame entries from an index using Frame_SwapInventorySlots; twin of Lens_SortInventorySlots
s32 Frame_GetAction(s32);
void Frame_SwapInventorySlots(s32, s32);
void Frame_SortInventorySlots(s32 first)
{
    s32 count = 0, gaps = 0, i, j;

    for (i = 0; i < 12; i++) {
        if (Frame_GetAction(first + i) == 0)
            gaps++;
        else {
            count++;
            if (gaps > 0)
                Frame_SwapInventorySlots(first + i, first + i - gaps);
        }
    }
    if (count > 1) {
        for (i = 0; i < count - 1; i++)
            for (j = i; j < count; j++) {
                if (Frame_GetAction(first + i) > Frame_GetAction(first + j))
                    Frame_SwapInventorySlots(first + i, first + j);
            }
    }
}
