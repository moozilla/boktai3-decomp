#include "engine/runtime.h"
#include "scene/terrain/path.h"
#include "objects/warp_circle/engine_map.h"
#include "engine/engine_globals.h"
struct TerrainTrap *Trap_FindBySerial(u32 serial)
{
    s32 i = 0;
    struct EngineMap *map = gTerrainMap;
    for (; i < ((struct TerrainBoxList *)map->boxes)->count; i++) {
        if (map->traps[i].serial == serial)
            return &map->traps[i];
    }
    return 0;
}
