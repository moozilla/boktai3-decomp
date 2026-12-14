#include "global.h"
#include "ui/widgets/scene_input_navigation.h"

s8 Hud_GetGridSelection(struct SceneInputGrid *);
void Sound_PlaySong(u32);

u32 Hud_MoveGridUp(struct SceneInputGrid *grid)
{
    s32 base = grid->cells[grid->cursorX][grid->cursorY];
    u32 candidate = (grid->cursorY + 3) & 3;

    while (candidate != grid->cursorY) {
        s32 value = grid->cells[grid->cursorX][candidate];
        if (value >= 0 && value != base) {
            grid->cursorY = candidate;
            grid->selection = Hud_GetGridSelection(grid);
            Sound_PlaySong(0xDC);
            return 1;
        }
        candidate = (candidate + 3) & 3;
    }
    return 0;
}
