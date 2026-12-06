#include "global.h"
#include "engine/video/render.h"
// returns a background map entry pointer with x and y wrapped to 32; local copy of Background_GetWrappedTileEntry in the storage unit
u16 *Storage_GetWrappedMapEntry(u32 bg, u32 x, u32 y)
{
    struct BackgroundLayer *b = &gBgRecords[bg];
    u16 *m = b->map;
    return m + (x & 31) + (y & 31) * 32;
}