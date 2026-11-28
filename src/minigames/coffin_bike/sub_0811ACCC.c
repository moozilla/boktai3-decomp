#include "global.h"
#include "engine/ram.h"
struct TerrainColumn {
    u16 cells[80];
};
s32 sub_0811ACCC(s16 *position)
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
    index = row * 4;
    index += 0x30;
    index += cell;
    return cells[index] & 0x0f00;
}

s32 sub_0811AD2C(s16 *position)
{
    s32 clampedX = position[0] < 0 ? 0 : position[0];
    s32 clampedZ = position[2] < 0 ? 0 : position[2];
    struct TerrainColumn **columns;
    struct TerrainColumn *column;
    s32 tileX, tileZ;
    s32 x = clampedX >> 5;
    columns = &gTerrainColumns;
    column = *columns + gTerrainColumnIndices[x];
    tileX = (clampedX &= 31) >> 3;
    tileZ = clampedZ >> 3;
    if (tileZ > 7)
        tileZ = 7;
    tileZ *= 4;
    tileZ += 0x30;
    tileZ += tileX;
    return *(u16 *)((tileZ << 1) + (u32)column) & 0xf000;
}
