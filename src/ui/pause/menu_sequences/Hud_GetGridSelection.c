#include "global.h"
#include "ui/widgets/scene_input_navigation.h"

s8 Hud_GetGridSelection(struct SceneInputGridView *grid)
{
    return grid->cells[grid->cursorX * 4 + grid->cursorY];
}
