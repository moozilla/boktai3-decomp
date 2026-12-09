#include "global.h"

struct DisplayAnimation {
    u8 unk_00[0x94];
};
struct PaletteDisplayEntry {
    u16 id;
    u16 frames;
    u8 unk_04[8];
    u16 palette;
    u8 directionIndex;
    u8 flags;
};
struct PaletteTransition {
    u8 unk_00[0x18];
    s32 timer;
    u8 unk_1C[0xc];
    struct DisplayAnimation animations[5];
    u8 unk_30C[0x9ec - 0x30c];
    s16 x, y, z;
    u8 unk_9F2[0xc];
    u8 dirX, dirY;
    u16 direction;
    u8 unk_A02[6];
    const struct PaletteDisplayEntry *entry;
};
struct Position {
    s16 x, y, z;
};
s8 gPaletteTransitionChainOffsets[5][2] = {{0, -12}, {6, -10}, {12, -2}, {8, 6}, {0, 15}};
static u16 sPaletteTransitionChainEntries[] = {0, 2, 2, 2, 1};
s32 DisplayAnimation_InitializeSequence(void *, u32, u32, u32, void *);
void DisplayAnimation_ClearFlags(void *, u32);
void DisplayAnimation_SelectPaletteBank(void *, u32);
void DisplayAnimation_SetPriority(void *, u32);
void Dir_Decompose(u8, u8 *, u8 *, u32);
void DisplayAnimation_SetEntry(void *, u32, u32, u32, u32, u32, u32);
void DisplayAnimation_UpdatePlayback(void *);

static inline void Position_Set(struct Position *p, s32 x, s32 y, s32 z)
{
    p->x = x;
    p->y = y;
    p->z = z;
}

void PaletteTransition_InitializeChainDisplays(struct PaletteTransition *p)
{
    const struct PaletteDisplayEntry *entry;
    struct DisplayAnimation *animation;
    s32 i;
    struct Position position;
    p->timer = 0;
    entry = p->entry;
    animation = p->animations;
    for (i = 0; i < 5; i++) {
        Position_Set(&position, p->x + gPaletteTransitionChainOffsets[i][0],
                     p->y + gPaletteTransitionChainOffsets[i][1], p->z);
        if (DisplayAnimation_InitializeSequence(animation, entry->id, entry->frames, 16,
                                                &position) < 0)
            return;
        DisplayAnimation_ClearFlags(animation, 1);
        if (!(entry->flags & 1))
            DisplayAnimation_SelectPaletteBank(animation, entry->palette);
        DisplayAnimation_SetPriority(animation, 2);
        Dir_Decompose(entry->directionIndex, &p->dirX, &p->dirY, p->direction);
        if (i == 0)
            DisplayAnimation_SetEntry(animation, sPaletteTransitionChainEntries[i], p->dirX,
                                      p->dirY, 2, 0, 5);
        else
            DisplayAnimation_SetEntry(animation, sPaletteTransitionChainEntries[i], 1, 0, 2, 0, 5);
        DisplayAnimation_UpdatePlayback(animation);
        animation++;
    }
}
