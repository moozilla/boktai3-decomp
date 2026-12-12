#include "engine/video/render.h"

void Palette_RefreshObjectBanks(void)
{
    s32 i;
    s32 j;
    u16 *src;
    u16 *dst;

    gBgPaletteSource = Palette_GetBackgroundBuffer();
    for (i = 0; i < gPaletteBanksInUse; i++) {
        src = (u16 *)gPaletteBankData + gObjPaletteKeys[i] * 16;
        dst = gObjPaletteBuffer[i];
        for (j = 0; j < 16; j++)
            *dst++ = *src++;
    }
}
