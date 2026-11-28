#include "global.h"
#include "engine/runtime.h"
#include "engine/engine.h"
void Terrain_SetBoxes(void *v)
{
    gTerrainMap->boxes = v;
    gTrapDispatchStarted = 0;
}
