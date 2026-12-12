#include "global.h"
#include "engine/ewram_layout.h"
#include "engine/video/render.h"

void *ScriptProc_Start(u16 key, u16 context);
void LZ77UnCompWram(const void *src, void *dest);

/* Keep the last compressed map in the cache. Raw resources can be read in place. */
void *BgGfx_LoadMapCached(u16 id)
{
    u32 key = id;
    u8 *res = ScriptProc_Start(0xC091, key);
    if (res == NULL)
        return NULL;
    if ((res[0] == 'M' && res[1] == 'P') || *(u32 *)res == 0x005E8CC5)
        return res;
    if (gBgMapCacheKey == key)
        return EWRAM_WORK->bgMapCache + 4;
    gBgMapCacheKey = key;
    /* The first four bytes of a decompressed map are its header. */
    LZ77UnCompWram(res, EWRAM_WORK->bgMapCache);
    return EWRAM_WORK->bgMapCache + 4;
}
