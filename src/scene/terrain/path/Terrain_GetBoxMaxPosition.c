#include "engine/runtime.h"
#include "scene/terrain/path.h"
#include "objects/warp_circle/engine_map.h"
#include "engine/engine_globals.h"
/* Terrain_GetBoxMaxPosition: Copies a named box's upper corner into an output vector with vertical scaling */

void Terrain_GetBoxMaxPosition(u16 id, struct Pos16 *out)
{
    u16 count;
    struct TerrainBox *box = Terrain_FindBoxesById(id, &count);
    if (box) {
        out->x = box->maxX;
        out->y = box->maxY << 4;
        out->z = box->maxZ;
    }
}
