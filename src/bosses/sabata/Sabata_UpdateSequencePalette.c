#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"
#include "engine/video/render.h"
// confidence=low: controls the actor palette fade and repeating pulse sequence
void Palette_InterpolateBanks(u16 *, u16 *, u16 *, s32, s32);
void Sabata_ResetAttackSequence(struct Sabata *);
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

void Sabata_UpdateSequencePalette(struct Sabata *p)
{
    switch (p->paletteMode) {
        case 1: {
            u16 *from;
            u16 *to;

            if (p->paletteTimer < 24) {
                p->paletteTimer++;
                GetFadeBanks(&from, &to, 0x2E80, 0x680);
                Palette_InterpolateBanks(p->blendPalette, from, to,
                                         Fraction(p->paletteTimer, 1 << p->paletteShift),
                                         p->paletteShift);
            } else {
                Sabata_ResetAttackSequence(p);
            }
            break;
        }
        case 2: {
            u16 *from;
            u16 *to;

            if (p->paletteTimer < (1 << p->paletteShift)) {
                p->paletteTimer++;
                GetFadeBanks(&from, &to, 0x680, 0x2DE0);
                Palette_InterpolateBanks(p->blendPalette, from, to,
                                         Fraction(p->paletteTimer, 1 << p->paletteShift),
                                         p->paletteShift);
            } else {
                Sabata_ResetAttackSequence(p);
            }
            break;
        }
        case 3: {
            u16 *from;
            u16 *to;

            if (p->paletteTimer < (1 << p->paletteShift)) {
                p->paletteTimer++;
                GetFadeBanks(&from, &to, 0x2DE0, 0x680);
                Palette_InterpolateBanks(p->blendPalette, from, to,
                                         Fraction(p->paletteTimer, 1 << p->paletteShift),
                                         p->paletteShift);
            } else {
                Sabata_ResetAttackSequence(p);
            }
            break;
        }
        case 4: {
            s32 half, time, shift;
            p->paletteTimer = (p->paletteTimer + 1) & ((1 << p->paletteShift) - 1);
            time = p->paletteTimer;
            shift = p->paletteShift - 1;
            half = 1 << shift;
            if (time < half) {
                u16 *from, *to;
                GetFadeBanks(&from, &to, 0x680, 0x2DE0);
                Palette_InterpolateBanks(p->blendPalette, from, to, time, shift);
            } else {
                u16 *from, *to;
                GetFadeBanks(&from, &to, 0x2DE0, 0x680);
                Palette_InterpolateBanks(p->blendPalette, from, to, time - half, shift);
            }
            break;
        }
    }
}
