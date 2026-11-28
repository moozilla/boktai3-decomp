#include "global.h"
#include "engine/runtime.h"
#include "engine/engine.h"
u32 Terrain_LoadBoxesResource(u16 v)
{
    gTerrainMap->boxes = ScriptProc_Start(0xDCFB, v);
    return gTrapDispatchStarted = 0;
}
