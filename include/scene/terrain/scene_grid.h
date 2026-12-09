#ifndef GUARD_SCENE_GRID_H
#define GUARD_SCENE_GRID_H
#include "engine/engine.h"
/* The 10 x 8 board, placed at grid column 5, row 8. */
extern s8 gSceneGridCellKinds[10][8];
/* Width is consumed signed by this group of scene-grid helpers. */
static inline s32 SceneGrid_Width(void)
{
    return *(s16 *)(gTerrainMap->cells + 4);
}
#endif
