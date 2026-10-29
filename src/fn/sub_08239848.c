// MATCHING_CONCESSION: register-pinning
#include "global.h"
struct LinkPalTarget {
    u8 pad0[0xC];
    u16 *palette;
};
struct LinkPlayerPalette {
    u8 pad0[0xD4];
    u16 *palette;
    u8 padD8[0xA0];
    struct LinkPalTarget *target;
    u8 pad17C[0x1E4];
    u16 base[16], work[16];
    u8 pad3A0[0x79];
    u8 alternate;
    u8 pad41A[0x6AC];
    u8 brightness;
};
#define LinkPlayer_BlendPalette sub_08239848
static inline u16 BlendColor(const u16 *source, const u16 *base, const u8 *brightnessPtr,
                             s32 sourceWeight, s32 baseWeight, s32 shift)
{
    s32 r, g, b, brightness;
    s32 br, bg, bb;
    r = (*source & 31) + (brightness = *brightnessPtr);
    if (r > 31)
        r = 31;
    g = ((*source >> 5) & 31) + brightness;
    if (g > 31)
        g = 31;
    b = ((*source >> 10) & 31) + brightness;
    if (b > 31)
        b = 31;
    br = *base & 31;
    bg = (*base >> 5) & 31;
    bb = (*base >> 10) & 31;
    r = (sourceWeight * r + baseWeight * br) >> shift;
    g = (g * sourceWeight + baseWeight * bg) >> shift;
    b = (sourceWeight * b + baseWeight * bb) >> shift;
    return (b << 10) | (g << 5) | r;
}

void LinkPlayer_BlendPalette(struct LinkPlayerPalette *p, const u16 *input, s32 sourceWeight,
                             s32 baseWeight, s32 shift)
{
    const u16 *source;
    s32 i;
    const u8 *primaryBrightness;
    const u8 *alternateBrightness;
    u16 **output;
    if (sourceWeight == 0) {
        if (!p->alternate)
            p->palette = p->base;
        else
            p->target->palette = p->base;
        return;
    }
    source = input;
    if (!p->alternate) {
        u16 *base;
        i = 0;
        output = &p->palette;
        base = p->base;
        primaryBrightness = &p->brightness;
        for (; i <= 15; i++) {
            if ((((u32)(i - 5)) <= 1) || (i == 13))
                base[16] = *base;
            else
                base[16] =
                    BlendColor(source, base, primaryBrightness, sourceWeight, baseWeight, shift);
            source++;
            base++;
        }

        *output = p->work;
    } else {
        u16 *base;
        register s32 endIndex asm("r7");
        i = 0;
        alternateBrightness = &p->brightness;
        base = p->base;
        for (;;) {
            base[16] =
                BlendColor(source, base, alternateBrightness, sourceWeight, baseWeight, shift);
            source++;
            base++;
            ++i;
            asm("" : "=r"(endIndex) : "0"(i));
            if (endIndex > 15)
                break;
        }

        p->target->palette = p->work;
    }
}
