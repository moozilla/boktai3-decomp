#include "global.h"
extern const s32 gCollectionBookEntryIds[];
s32 Lookup_FindValueIndex(s32 unused, s32 value)
{
    s32 result = -1;
    s32 i;
    if (value <= 9) {
        for (i = 0; i <= 9; i++) {
            if (value == gCollectionBookEntryIds[i]) {
                result = i;
                break;
            }
        }
    }
    return result;
}
