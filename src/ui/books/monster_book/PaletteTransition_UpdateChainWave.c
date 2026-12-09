#include "global.h"
// Advances a six-part chain phase and places each part at table offsets with a sine sway on x; bestiary chain-and-wobble display
struct WavePosition {
    s16 x, y, z, pad;
};
struct WavePart {
    u8 pad0[0x8C];
    struct WavePosition *position;
    u8 pad90[4];
};
struct WaveChain {
    u8 pad0[0x18];
    s32 phase;
    u8 pad1C[0x28 - 0x1C];
    struct WavePart parts[6];
    u8 pad3A0[0x9EC - 0x3A0];
    s16 x, y, z;
};
extern s8 gPaletteTransitionChainOffsets[][2];
extern const s16 gSineTable[];
static inline s32 Shift5(s32 v)
{
    return v >= 0 ? v >> 5 : -((-v) >> 5);
}
static inline s32 Shift13(s32 v)
{
    return v >= 0 ? v >> 13 : -((-v) >> 13);
}
// confidence=low: places six parts at fixed offsets from the anchor and sways each one in x by
// a sine wave whose amplitude shrinks along the chain.
void PaletteTransition_UpdateChainWave(struct WaveChain *p)
{
    s32 i;
    struct WavePart *part;
    p->phase += 0x20;
    part = p->parts;
    for (i = 0; i < 6; i++) {
        s32 x = p->x;
#ifdef UBFIX
        /* Six parts, five offsets: on the GBA the sixth part reads the zero halfword that
         * follows the table (docs/BUGS.md N14). */
        s32 dx = i < 5 ? gPaletteTransitionChainOffsets[i][0] : 0;
        s32 y = p->y;
        s32 dy = i < 5 ? gPaletteTransitionChainOffsets[i][1] : 0;
#else
        s32 dx = gPaletteTransitionChainOffsets[i][0];
        s32 y = p->y;
        s32 dy = gPaletteTransitionChainOffsets[i][1];
#endif
        s32 z = p->z;
        struct WavePosition *position = part->position;
        s32 angle;
        x += dx;
        y += dy;
        position->x = x;
        position->y = y;
        position->z = z;
        angle = Shift5(p->phase) + i * 32;
        part->position->x += Shift13((8 - i) * gSineTable[angle & 255]);
        part++;
    }
}
