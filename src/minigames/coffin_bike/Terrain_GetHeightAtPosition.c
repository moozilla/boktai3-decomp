/* Provisional family and semantic names; inferred from static accesses and callers. */
#include "global.h"
#include "link/wireless/scene_pool.h"
#include "engine/ram.h"
struct TerrainColumn {
    u16 cells[80];
};
struct TerrainCoordinate {
    s32 x : 16;
    s32 y : 16;
    s32 z : 16;
};
s32 Terrain_GetHeightAtPosition(struct ScenePoolVec32 *position)
{
    struct TerrainCoordinate point;
    s32 x, z, column, cell, row, index;
    u16 *cells;
    point.x = position->x >> 12;
    point.z = position->z >> 12;
    x = point.x < 0 ? 0 : point.x;
    z = point.z < 0 ? 0 : point.z;
    column = x >> 5;
    cells = gTerrainColumns[gTerrainColumnIndices[column]].cells;
    cell = (x & 31) >> 3;
    row = z >> 3;
    if (row > 7)
        row = 7;
    index = row * 4;
    index += 0x30;
    index += cell;
    return (u8)cells[index];
}
