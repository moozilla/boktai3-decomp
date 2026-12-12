#include "global.h"
#include "engine/ewram_layout.h"

void LZ77UnCompWram(const void *src, void *dst);

/* Raw HP resources begin at the tag. A decompressed resource has a four-byte header. */
u8 *Terrain_UnpackHPResource(u8 *src)
{
    if (src[0] == 'H' && src[1] == 'P')
        return src;
    LZ77UnCompWram(src, EWRAM_WORK->terrain);
    return EWRAM_WORK->terrain + 4;
}
