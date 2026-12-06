#include "global.h"
#include "engine/ram.h"
// Returns the 0xF000 flag bits of the coffin bike terrain cell at base+offset (16-unit rows)
struct TerrainColumn {
    u16 cells[80];
};
struct TerrainProbePos {
    s16 x, y, z, pad;
};
// confidence=low: terrain cell high nibble at base+offset (x), offset z; the packed position is a by-value scratch argument.
s32 Terrain_GetOffsetCellFlags(s16 *base, s16 *offset, struct TerrainProbePos p)
{
    s32 x = offset[0] < 0 ? 0 : offset[0];
    s32 z = offset[2] < 0 ? 0 : offset[2];
    s32 baseX = base[0] < 0 ? 0 : base[0];
    s32 column;
    u16 *cells;
    s32 cell, row, index;
    p.x = baseX + x;
    column = p.x >> 5;
    cells = gTerrainColumns[gTerrainColumnIndices[column]].cells;
    cell = (x & 31) >> 3;
    row = z >> 4;
    index = row * 4;
    index += 0x30;
    index += cell;
    return cells[index] & 0xf000;
}
