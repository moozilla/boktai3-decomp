#include "engine/runtime.h"
#include "scene/terrain/path.h"
#include "objects/warp_circle/engine_map.h"
#include "engine/engine_globals.h"
void Trap_Init(struct TerrainTrap *trap)
{
    Memory_Clear(trap, sizeof(*trap));
}
