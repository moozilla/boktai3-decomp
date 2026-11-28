#include "engine/runtime.h"
#include "scene/terrain/path.h"
#include "objects/warp_circle/engine_map.h"
#include "engine/engine_globals.h"
void Terrain_GetBoxMinPosition(u16 id, struct Pos16 *out)
{
    u16 count;
    struct TerrainBox *box = Terrain_FindBoxesById(id, &count);
    if (box) {
        out->x = box->minX;
        out->y = box->minY << 4;
        out->z = box->minZ;
    }
}
