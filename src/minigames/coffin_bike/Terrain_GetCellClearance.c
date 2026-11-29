#include "global.h"
#include "engine/ram.h"
struct TerrainColumn {
    u16 cells[80];
};
s32 Terrain_GetCellClearance(s16 *position)
{
    s32 x = position[0] < 0 ? 0 : position[0];
    s32 z = position[2] < 0 ? 0 : position[2];
    s32 column = x >> 5;
    u16 *cells = gTerrainColumns[gTerrainColumnIndices[column]].cells;
    s32 cell = (x & 31) >> 3;
    s32 row = z >> 3;
    s32 height, y, index;
    if (row > 7)
        row = 7;
    index = row * 4;
    index += 0x30;
    index += cell;
    height = (u8)cells[index];
    y = position[2];
    y += 0x60;
    return y - height;
}
