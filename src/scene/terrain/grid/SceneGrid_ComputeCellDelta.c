#include "scene/terrain/scene_grid.h"
s32 Div(s32, s32);
void SceneGrid_ComputeCellDelta(s32 first, s32 second, s32 *columnDelta, s32 *rowDelta)
{
    s32 firstRow = Div(first, SceneGrid_Width());
    s32 secondRow = Div(second, SceneGrid_Width());
    s32 firstColumn = first - firstRow * SceneGrid_Width();
    s32 secondColumn = second - secondRow * SceneGrid_Width();
    *columnDelta = secondColumn - firstColumn;
    *rowDelta = secondRow - firstRow;
}
