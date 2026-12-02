/* Provisional family and semantic names; inferred from static accesses and callers. */
#include "global.h"
#include "minigames/coffin_bike/coffin_bike.h"
#include "link/wireless/scene_pool.h"
#include "engine/ram.h"
#include "scene/collision/contact_position.h"
struct TerrainColumn {
    u16 cells[80];
};
s32 Terrain_GetHeightAtPosition(struct ScenePoolVec32 *position)
{
    struct ContactPosition point;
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
    index = row * COFFIN_BIKE_TERRAIN_CELLS_PER_ROW + COFFIN_BIKE_TERRAIN_PLAYFIELD_OFFSET;
    index += cell;
    return (u8)cells[index];
}
