#include "global.h"
#include "render.h"
// MATCHING_CONCESSION: register-pinning
u16 *Palette_GetBackgroundBuffer(void);
void Palette_ApplyBackgroundFade(void)
{
    u16 *buffer = Palette_GetBackgroundBuffer();
    register s32 product asm("r2") = gBgFadeLevel * gFadeMultiplier;
    s32 value = product >> 6;
    s32 i;
    s32 j;
    u16 *src;
    u16 *dst;
    s32 level;
    s32 other;
    u32 rb;
    u32 g;
    if (value == 64) {
        gBgPaletteSource = gBgPaletteBuffer;
        return;
    }
    if (value == 0) {
        dst = buffer;
        for (i = 0; i < 16; i++) {
            if ((gBgFadeBankMask >> i) & 1) {
                for (j = 0; j < 16; j++) {
                    *(dst++) = gBgFadeColor;
                }

            } else {
                src = gBgPaletteBuffer + (i * 16);
                for (j = 0; j < 16; j++) {
                    *(dst++) = *(src++);
                }
            }
        }

        gBgPaletteSource = buffer;
        return;
    }
    level = product >> 7;
    other = 32 - level;
    gBgPaletteSource = buffer;
    if (!gBgFadeColor) {
        src = gBgPaletteBuffer;
        dst = buffer;
        for (i = 0; i < 16; i++) {
            if ((gBgFadeBankMask >> i) & 1) {
                for (j = 0; j < 16; j++) {
                    u32 c = *src;
                    *dst = (((level * (c & 0x7c1f)) & 0xf83e0) |
                            ((level * ((u16)(c & 0x3e0))) & 0x7c00)) >>
                           5;
                    src++;
                    dst++;
                }

            } else {
                for (j = 0; j < 16; j++) {
                    *(dst++) = *(src++);
                }
            }
        }

    } else {
        rb = gBgFadeColor & 0x7c1f;
        g = gBgFadeColor & 0x3e0;
        src = gBgPaletteBuffer;
        dst = buffer;
        for (i = 0; i < 16; i++) {
            if ((gBgFadeBankMask >> i) & 1) {
                for (j = 0; j < 16; j++) {
                    u32 c = *src;
                    *dst = ((((((u16)c & 0x7c1f) * level) + rb * other) & 0xf83e0) |
                            ((((c & 0x3e0) * level) + g * other) & 0x7c00)) >>
                           5;
                    src++;
                    dst++;
                }

            } else {
                for (j = 0; j < 16; j++) {
                    *(dst++) = *(src++);
                }
            }
        }
    }
    if (gBackdropOverride) {
        u32 rb = gBgFadeColor & 0x7c1f;
        u32 g = gBgFadeColor & 0x3e0;
        s32 old = (*(s16 *)&gBackdropColor);
        (*(s16 *)&gBackdropColor) = ((((level * (old & 0x7c1f)) + (rb * other)) & 0xf83e0) |
                                     (((level * (old & 0x3e0)) + (g * other)) & 0x7c00)) >>
                                    5;
    }
    gBgFadeApplied = value;
}
