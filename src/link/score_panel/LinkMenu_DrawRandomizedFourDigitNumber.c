#include "ui/save/save_menu.h"
#include "global.h"
#include "engine/ram.h"
extern const u16 gEffectRandomSamples[];
void LinkScorePanel_SetNumber(struct SaveMenu *, s32, s32);
static inline u32 nextRandom(void)
{
    u32 value;
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 0x3FF;
    value = gEffectRandomSamples[gEffectRandomTableIndex];
    return value;
}
void LinkMenu_DrawRandomizedFourDigitNumber(struct SaveMenu *menu, s32 row)
{
    s32 number = (menu->timer * menu->timer) >> 2;
    {
        u32 value = nextRandom();
        value &= 7;
        number += value * 10;
    }
    {
        u32 value = nextRandom();
        value &= 7;
        number += value * 100;
    }
    {
        u32 value = nextRandom();
        value &= 7;
        number += value * 1000;
    }
    if (number > 9999)
        number = 9999;
    LinkScorePanel_SetNumber(menu, row, number);
}
