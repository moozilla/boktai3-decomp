#include "global.h"
#include "minigames/coffin_bike/coffin_bike.h"
#include "engine/ram.h"
// Returns the 0x0F00 bits of the terrain cell at a position; Terrain_ResolveActorMotion reads these bits as the cell shape
// Returns the 0xF000 flag bits of the terrain cell at a position
struct TerrainColumn {
    u16 cells[80];
};
s32 Terrain_GetCellShape(s16 *position)
{
    s32 x = position[0] < 0 ? 0 : position[0];
    s32 z = position[2] < 0 ? 0 : position[2];
    s32 column = x >> 5;
    u16 *cells = gTerrainColumns[gTerrainColumnIndices[column]].cells;
    s32 cell = (x & 31) >> 3;
    s32 row = z >> 3;
    s32 index;
    if (row > 7)
        row = 7;
    index = row * COFFIN_BIKE_TERRAIN_CELLS_PER_ROW + COFFIN_BIKE_TERRAIN_PLAYFIELD_OFFSET;
    index += cell;
    return cells[index] & 0x0f00;
}

s32 Terrain_GetCellFlags(s16 *position)
{
    s32 x = position[0] < 0 ? 0 : position[0];
    s32 z = position[2] < 0 ? 0 : position[2];
    s32 column = x >> 5;
    u16 *cells = gTerrainColumns[gTerrainColumnIndices[column]].cells;
    s32 cell = (x & 31) >> 3;
    s32 row = z >> 3;
    s32 index;
    if (row > 7)
        row = 7;
    index = row * COFFIN_BIKE_TERRAIN_CELLS_PER_ROW + COFFIN_BIKE_TERRAIN_PLAYFIELD_OFFSET;
    index += cell;
    return cells[index] & 0xf000;
}
