#include "global.h"
#include "engine/engine.h"
#include "scene/terrain/terrain_box.h"
/* Terrain_GetBoxMaxPosition: Copies a named box's upper corner into an output vector with vertical scaling */

void Terrain_GetBoxMaxPosition(u16 id, u16 *out)
{
    u16 count;
    struct TerrainBox *box = Terrain_FindBoxesById(id, &count);
    if (box) {
        out[0] = box->maxX;
        out[1] = box->maxY << 4;
        out[2] = box->maxZ;
    }
}
