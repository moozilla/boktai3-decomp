#include "global.h"
#include "ui/widgets/scene_input_navigation.h"

void Hud_RestoreGridSelection(struct SceneInputGrid *grid)
{
    grid->cursorX = grid->savedX;
    grid->cursorY = grid->savedY;
    grid->selection = grid->savedSelection;
}
