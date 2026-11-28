#include "global.h"
#include "scene/terrain/terrain_box.h"
#include "engine/engine.h"
u32 sub_0821E0D0(u16 id)
{
    s32 i = 0;
    struct TerrainBoxList *list = gTerrainMap->boxes;
    for (; i < list->count; i++) {
        if (list->boxes[i].id == id)
            return 1;
    }
    return 0;
}
