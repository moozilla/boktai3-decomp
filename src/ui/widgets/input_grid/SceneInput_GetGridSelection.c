#include "ui/widgets/scene_input_grid.h"
s8 SceneInput_GetGridSelection(struct SceneInputGrid *grid)
{
    return grid->cells[grid->cursorX][grid->cursorY];
}
