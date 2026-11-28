#include "scene/terrain/scene_grid.h"
s32 Div(s32, s32);
void SceneGrid_ComputeCellDelta(s32 first, s32 second, s32 *columnDelta, s32 *rowDelta)
{
    s32 firstRow = Div(first, SceneGrid_Width());
    s32 secondRow = Div(second, SceneGrid_Width());
    s32 width = SceneGrid_Width();
    first -= firstRow * width;
    second -= secondRow * width;
    *columnDelta = second - first;
    *rowDelta = secondRow - firstRow;
}
