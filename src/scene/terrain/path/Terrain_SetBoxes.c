#include "engine/runtime.h"
#include "scene/terrain/path.h"
#include "objects/warp_circle/engine_map.h"
#include "engine/engine_globals.h"
void Terrain_SetBoxes(void *boxes)
{
    gTerrainMap->boxes = boxes;
    gTrapDispatchStarted = 0;
}
