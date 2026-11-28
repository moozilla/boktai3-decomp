#include "engine/runtime.h"
#include "scene/terrain/path.h"
#include "objects/warp_circle/engine_map.h"
#include "engine/engine_globals.h"
u32 Terrain_LoadBoxesResource(u16 id)
{
    gTerrainMap->boxes = ScriptProc_Start(0xDCFB, id);
    return gTrapDispatchStarted = 0;
}
