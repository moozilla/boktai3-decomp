#include "global.h"
#include "ui/widgets/scene_input_navigation.h"

s8 Hud_GetGridSelection(struct SceneInputGrid *grid)
{
    return grid->cells[grid->cursorX][grid->cursorY];
}
