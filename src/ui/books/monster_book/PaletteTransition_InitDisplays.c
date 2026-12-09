#include "global.h"
#include "ui/books/bestiary_display.h"
struct PaletteTransition {
    u8 pad0[0x1c];
    u32 index;
    u8 pad20[6];
    u16 timer;
    u8 anim[0x94 * 2];
    u8 unknown150[0x9EC - 0x150];
    u16 origin[4];
    u8 unknown9F4[0xA];
    u8 dirX, dirY;
    u16 direction;
};
void DisplayAnimation_InitializeKeyframes(void *, int, int, void *);
void DisplayAnimation_SetPriority(void *, u32);
void Dir_Decompose(u8, u8 *, u8 *, u32);
void PaletteTransition_InitDisplays(struct PaletteTransition *p)
{
    u8 *anim = p->anim;
    struct BestiaryDisplayConfig *e = &gBestiaryDisplayConfigs[p->index];
    s32 i;
    if (p->timer == 0) {
        s32 x = e->x;
        s32 y = e->y;
        u16 *origin = p->origin;

        x += 0x40;
        y += 0x54;
        origin[0] = x;
        origin[1] = y;
        origin[2] = 0;
        origin[3] = 0;
    }
    for (i = 0; i < 2; i++) {
        u8 *a = anim + i * 0x94;
        DisplayAnimation_InitializeKeyframes(a, e->id, 0x10, p->origin);
        DisplayAnimation_SetPriority(a, 2);
    }
    p->direction = e->direction;
    Dir_Decompose(e->directionIndex, &p->dirX, &p->dirY, p->direction);
}
