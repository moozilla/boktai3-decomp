#include "engine/runtime.h"
#include "scene/terrain/path.h"
#include "objects/warp_circle/engine_map.h"
#include "engine/engine_globals.h"
u32 Terrain_LoadPathsResource(u16 id)
{
    gTerrainMap->routes = ScriptProc_Start(0xD4FB, id);
    return 0;
}
