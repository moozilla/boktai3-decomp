#include "global.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/terrain/scene_grid.h"
/* SceneGrid_TryRandomNearbyPosition: Samples one nearby grid position and writes its cell center only if the board entry matches the source terrain height */
s8 gSceneGridCellKinds[10][8] = {
    {0, 0, 2, 2, 2, 2, 0, 0}, {0, 2, 2, 2, 2, 3, 2, 0}, {0, 2, 2, 2, 2, 2, 2, 0},
    {2, 2, 3, 2, 2, 2, 2, 3}, {2, 2, 2, 2, 2, 2, 2, 2}, {2, 2, 2, 2, 2, 2, 2, 2},
    {3, 2, 2, 2, 2, 3, 2, 2}, {0, 2, 2, 2, 2, 2, 2, 0}, {0, 2, 3, 2, 2, 2, 2, 0},
    {0, 0, 2, 2, 2, 2, 0, 0},
};

s32 SceneGrid_TryRandomNearbyPosition(struct ContactPosition *output, void *unused,
                                      const struct ContactPosition *origin, s32 radius)
{
    s32 cell = SceneActorTerrain_GetCellIndex(origin);
    s32 column = Mod(cell, SceneActorTerrain_Width());
    s32 row = Div(cell, SceneActorTerrain_Width());
    s32 height = SceneActorTerrain_GetCell(cell)->shapeAndHeight & 15;
    s32 left = column - radius;
    s32 top = row - radius;
    s32 span = radius * 2 + 1;
    const u16 *random = gRandomTable;
    s32 x, z;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    x = Mod(random[gRandomIndex], span) + left;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    z = Mod(random[gRandomIndex], span) + top;
    if (gSceneGridCellKinds[z - 8][x - 5] == height) {
        cell = x + z * SceneActorTerrain_Width();
        SceneActorTerrain_GetCenter(cell, output);
        return 1;
    }
    return 0;
}
