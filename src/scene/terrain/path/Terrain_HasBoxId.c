#include "engine/runtime.h"
#include "scene/terrain/path.h"
#include "objects/warp_circle/engine_map.h"
#include "engine/engine_globals.h"
// Returns 1 when the terrain box list in gTerrainMap contains a box with the given id; joins the Terrain_FindBoxesById family
u32 Terrain_HasBoxId(u16 id)
{
    s32 i = 0;
    struct TerrainBoxList *list = gTerrainMap->boxes;
    for (; i < list->count; i++) {
        if (list->boxes[i].id == id)
            return 1;
    }
    return 0;
}
