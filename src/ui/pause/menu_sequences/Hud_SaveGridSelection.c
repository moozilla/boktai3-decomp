#include "global.h"
#include "ui/widgets/scene_input_navigation.h"

void Hud_SaveGridSelection(struct SceneInputGrid *grid)
{
    grid->savedX = grid->cursorX;
    grid->savedY = grid->cursorY;
    grid->savedSelection = grid->selection;
}
