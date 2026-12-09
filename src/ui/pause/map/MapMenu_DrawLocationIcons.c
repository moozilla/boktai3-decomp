#include "global.h"
struct MapIconEntry {
    u8 x, y, big, flag;
};
extern const struct MapIconEntry gMapMenuLocationIcons[];
u32 GameState_GetWorldMapFlag(u32);
u16 *Hud_GetTilemapCell(u32, s32, s32);
void MapMenu_DrawLocationIcons(void *menu, s32 left, s32 top)
{
    s32 i = 0, j;
    u16 *d;
    s32 base;
    s32 right = left + 32;
    s32 bottom = top + 32;
    for (; i <= 9; i++) {
        if (GameState_GetWorldMapFlag(gMapMenuLocationIcons[i].flag)) {
            s32 x = gMapMenuLocationIcons[i].x;
            s32 y = gMapMenuLocationIcons[i].y;
            s32 x1;
            base = gMapMenuLocationIcons[i].big ? 12 : 8;
            if (x >= left && x < right && y >= top && y < bottom) {
                d = Hud_GetTilemapCell(1, x, y);
                *d = base | 0xE000;
            }
            x1 = x + 1;
            if (x1 >= left && x1 < right && y >= top && y < bottom) {
                d = Hud_GetTilemapCell(1, x1, y);
                *d = (base + 1) | 0xE000;
            }
            if (x >= left && x < right && y + 1 >= top && y + 1 < bottom) {
                d = Hud_GetTilemapCell(1, x, y + 1);
                *d = (base + 16) | 0xE000;
            }
            if (x1 >= left && x1 < right && y + 1 >= top && y + 1 < bottom) {
                d = Hud_GetTilemapCell(1, x1, y + 1);
                *d = (base + 17) | 0xE000;
            }
        }
    }

    if (!GameState_GetWorldMapFlag(14)) {
        s32 k = 0;
        for (i = 0; i <= 5; i++) {
            for (j = 0; j <= 5; j++) {
                s32 tile;
                if (i + j <= 1)
                    continue;
                if (i + j > 8)
                    continue;
                if (i - j > 3)
                    continue;
                tile = k + 17;
                if (k <= 1)
                    tile = k + 3;
                *Hud_GetTilemapCell(1, j + 43, i + 15) = tile | 0xE000;
                k++;
                if (k > 3)
                    k = 0;
            }
        }
    }
}