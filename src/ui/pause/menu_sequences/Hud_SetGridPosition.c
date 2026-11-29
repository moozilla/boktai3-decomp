#include "global.h"
#include "ui/widgets/scene_input_navigation.h"

s8 Hud_GetGridSelection(struct SceneInputGridView *);

void Hud_SetGridPosition(struct SceneInputGridView *grid, u8 x, u8 y)
{
    grid->cursorX = x;
    grid->cursorY = y;
    grid->selection = Hud_GetGridSelection(grid);
    grid->repeatTimer = 0;
}
