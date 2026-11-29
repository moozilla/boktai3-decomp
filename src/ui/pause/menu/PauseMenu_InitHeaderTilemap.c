#include "global.h"
#include "ui/pause/scene_hud_display.h"

u16 *Hud_GetTilemapCell(s32, s32, s32);

void PauseMenu_InitHeaderTilemap(struct SceneHudState *p)
{
    if (!p->pageTransitions[0]) {
        u16 *cell = Hud_GetTilemapCell(0, 0, 0);
        s32 i;
        for (i = 0; i < 9; i++)
            *cell++ = 0xd000 | (0x90 + i);
        p->pageTransitions[0] = 1;
    }
}
