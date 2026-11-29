#include "global.h"

u16 *Hud_GetTilemapCell(s32, s32, s32);

void SelectionPanel_ClearTileColumns(void)
{
    s32 row, i;
    for (row = 0; row < 4; row++) {
        u16 *a = Hud_GetTilemapCell(0, 0, row + 16);
        u16 *b = Hud_GetTilemapCell(0, 22, row + 16);
        u16 *c = Hud_GetTilemapCell(0, 26, row + 16);
        for (i = 0; i < 4; i++) {
            *a++ = 0xD000;
            *b++ = 0xD000;
            *c++ = 0xD000;
        }
    }
}
