#include "ui/widgets/scene_input_navigation.h"
u32 SceneInput_MoveRight(struct SceneInputGrid *grid)
{
    u32 original = grid->cursorX;
    s32 base = grid->cells[original][grid->cursorY];
    u32 candidate = original + 1;
    if (original == 8)
        candidate = 0;
    while (candidate != original) {
        s32 value = grid->cells[candidate][grid->cursorY];
        if (value >= 0 && value != base) {
            grid->cursorX = candidate;
            grid->selection = SceneInput_GetGridSelection(grid);
            Sound_PlaySong(0xDC);
            return 1;
        }
        if (candidate == 8)
            candidate = 0;
        else
            candidate++;
    }
    return 0;
}
