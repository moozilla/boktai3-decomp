#ifndef GUARD_TERRAIN_BOX_H
#define GUARD_TERRAIN_BOX_H

#include "global.h"

/* The named boxes of the map (EngineMap.boxes). */
struct TerrainBox {
    s16 minX, minZ, maxX, maxZ;
    u8 minY, maxY;
    u16 id;
};
struct TerrainBoxList {
    u8 count;
    u8 unknown1[3];
    struct TerrainBox boxes[1];
};

struct TerrainBox *Terrain_FindBoxesById(u16 id, u16 *count);

#endif
