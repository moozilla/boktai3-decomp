#include "global.h"
#include "engine/engine.h"
u32 Terrain_LoadPathsResource(u16 v)
{
    gTerrainMap->routes = ScriptProc_Start(0xD4FB, v);
    return 0;
}
