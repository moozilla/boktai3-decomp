#include "engine/runtime.h"
#include "scene/terrain/path.h"
#include "objects/warp_circle/engine_map.h"
#include "engine/engine_globals.h"
s32 Terrain_IsPositionInBox(u16 id, struct ContactPosition *position)
{
    u16 count, i;
    struct TerrainBox *box = Terrain_FindBoxesById(id, &count);
    if (!box)
        return 0;
    for (i = 0; i < count; box++, i++) {
        if (position->x >= box->minX && position->x < box->maxX && position->z >= box->minZ &&
            position->z < box->maxZ)
            return 1;
    }
    return 0;
}
