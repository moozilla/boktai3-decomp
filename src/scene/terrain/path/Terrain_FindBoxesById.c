#include "global.h"
#include "scene/terrain/terrain_box.h"
#include "engine/engine.h"
struct TerrainBox *Terrain_FindBoxesById(u16 id, u16 *count)
{
    struct TerrainBox *first;
    s32 i;
    *count = 0;
    first = 0;
    for (i = 0; i < ((struct TerrainBoxList *)gTerrainMap->boxes)->count; i++) {
        struct TerrainBox *box = &((struct TerrainBoxList *)gTerrainMap->boxes)->boxes[i];
        if (box->id == id) {
            if (first == 0)
                first = box;
            (*count)++;
        }
    }
    return first;
}
