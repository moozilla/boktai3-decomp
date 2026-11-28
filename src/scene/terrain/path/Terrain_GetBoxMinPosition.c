#include "global.h"
#include "scene/terrain/terrain_box.h"
#include "scene/terrain/terrain_cell_probe.h"
void Terrain_GetBoxMinPosition(u16 id, struct Pos16 *position)
{
    u16 count;
    struct TerrainBox *box = Terrain_FindBoxesById(id, &count);
    if (box) {
        position->x = box->minX;
        position->y = box->minY << 4;
        position->z = box->minZ;
    }
}
