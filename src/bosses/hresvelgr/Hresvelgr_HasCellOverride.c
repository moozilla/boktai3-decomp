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
s32 Hresvelgr_HasCellOverride(struct HresvelgrTravelActor *actor)
{
    s32 cell = cellIndex(&actor->base.body.position);
    if (!TerrainModifiers_FindCellOverride(cell, 0)) {
        s32 offset;
        if (actor->side == 0)
            offset = gTerrainMap->neighborOffsets[1];
        else
            offset = gTerrainMap->neighborOffsets[2];
        cell += offset;
        if (!TerrainModifiers_FindCellOverride(cell, 0))
            return 0;
    }
    return 1;
}
