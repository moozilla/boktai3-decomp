#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"
#include "engine/video/render.h"
// confidence=low: controls the actor palette fade and repeating pulse sequence
void Palette_InterpolateBanks(u16 *, u16 *, u16 *, s32, s32);
void Sabata_ResetPalette(struct Sabata *);
static inline s32 Fraction(s32 time, s32 end)
{
    s32 value;
    if (time <= 0)
        return 0;
    if (time >= end)
        return 24;
    {
        s32 scale = 6144;
        value = (scale * time) / end;
    }
    if (value >= 0)
        return value >> 8;
    return -(-value >> 8);
}

static inline void GetFadeBanks(u16 **from, u16 **to, u32 fromOffset, u32 toOffset)
{
    u8 *banks = gPaletteBankData;

    *from = (u16 *)(banks + fromOffset);
    *to = (u16 *)(banks + toOffset);
}

void Sabata_UpdatePalette(struct Sabata *sabata)
{
    switch (sabata->paletteMode) {
        case 1: {
            u16 *from;
            u16 *to;

            if (sabata->paletteTimer < 24) {
                sabata->paletteTimer++;
                GetFadeBanks(&from, &to, 0x2E80, 0x680);
                Palette_InterpolateBanks(sabata->blendPalette, from, to,
                                         Fraction(sabata->paletteTimer, 1 << sabata->paletteShift),
                                         sabata->paletteShift);
            } else {
                Sabata_ResetPalette(sabata);
            }
            break;
        }
        case 2: {
            u16 *from;
            u16 *to;

            if (sabata->paletteTimer < (1 << sabata->paletteShift)) {
                sabata->paletteTimer++;
                GetFadeBanks(&from, &to, 0x680, 0x2DE0);
                Palette_InterpolateBanks(sabata->blendPalette, from, to,
                                         Fraction(sabata->paletteTimer, 1 << sabata->paletteShift),
                                         sabata->paletteShift);
            } else {
                Sabata_ResetPalette(sabata);
            }
            break;
        }
        case 3: {
            u16 *from;
            u16 *to;

            if (sabata->paletteTimer < (1 << sabata->paletteShift)) {
                sabata->paletteTimer++;
                GetFadeBanks(&from, &to, 0x2DE0, 0x680);
                Palette_InterpolateBanks(sabata->blendPalette, from, to,
                                         Fraction(sabata->paletteTimer, 1 << sabata->paletteShift),
                                         sabata->paletteShift);
            } else {
                Sabata_ResetPalette(sabata);
            }
            break;
        }
        case 4: {
            s32 half, time, shift;
            sabata->paletteTimer = (sabata->paletteTimer + 1) & ((1 << sabata->paletteShift) - 1);
            time = sabata->paletteTimer;
            shift = sabata->paletteShift - 1;
            half = 1 << shift;
            if (time < half) {
                u16 *from, *to;
                GetFadeBanks(&from, &to, 0x680, 0x2DE0);
                Palette_InterpolateBanks(sabata->blendPalette, from, to, time, shift);
            } else {
                u16 *from, *to;
                GetFadeBanks(&from, &to, 0x2DE0, 0x680);
                Palette_InterpolateBanks(sabata->blendPalette, from, to, time - half, shift);
            }
            break;
        }
    }
}
