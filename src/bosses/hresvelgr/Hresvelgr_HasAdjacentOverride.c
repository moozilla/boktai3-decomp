#include "global.h"
#include "engine/engine.h"
#include "engine/math/scene_vec.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
u8 *TerrainModifiers_FindCellOverride(s32, s32);
static inline s32 cellIndex(const struct ContactPosition *pos)
{
    s32 x = pos->x >> 8, z = pos->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}
s32 Hresvelgr_HasAdjacentOverride(struct HresvelgrTravelActor *actor)
{
    s32 cell = cellIndex(&actor->base.body.position);
    s32 i;
    if (TerrainModifiers_FindCellOverride(cell, 0))
        return 1;
    for (i = 0; i <= 2; i++) {
        s32 direction = actor->side + i;
        s32 offset = gTerrainMap->neighborOffsets[direction & 3];
        if (TerrainModifiers_FindCellOverride(cell + offset, 0))
            return 1;
    }
    return 0;
}
