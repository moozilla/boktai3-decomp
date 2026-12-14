#include "ui/widgets/scene_input_navigation.h"
u32 SceneInput_MoveDown(struct SceneInputGrid *grid)
{
    s32 base = grid->cells[grid->cursorX][grid->cursorY];
    u32 i = (grid->cursorY + 1) & 3;
    while (i != grid->cursorY) {
        s32 v = grid->cells[grid->cursorX][i];
        if (v >= 0 && v != base) {
            grid->cursorY = i;
            grid->selection = SceneInput_GetGridSelection(grid);
            Sound_PlaySong(0xdc);
            return 1;
        }
        i = (i + 1) & 3;
    }
    return 0;
}
