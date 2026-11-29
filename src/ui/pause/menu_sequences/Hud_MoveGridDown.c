#include "global.h"
#include "ui/widgets/scene_input_navigation.h"

s8 Hud_GetGridSelection(struct SceneInputGridView *);
void Sound_PlaySong(u32);

u32 Hud_MoveGridDown(struct SceneInputGridView *grid)
{
    s32 base = grid->cells[grid->cursorY + grid->cursorX * 4];
    u32 candidate = (grid->cursorY + 1) & 3;

    while (candidate != grid->cursorY) {
        s32 value = grid->cells[candidate + grid->cursorX * 4];
        if (value >= 0 && value != base) {
            grid->cursorY = candidate;
            grid->selection = Hud_GetGridSelection(grid);
            Sound_PlaySong(0xDC);
            return 1;
        }
        candidate = (candidate + 1) & 3;
    }
    return 0;
}
