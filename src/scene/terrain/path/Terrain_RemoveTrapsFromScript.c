#include "objects/warp_circle/engine_map.h"
#include "global.h"
#include "engine/engine_globals.h"
// Reads trap ids after script keyword n and compacts gTerrainMap traps and trapTops dropping each matching id; same FromScript family as Terrain_ExportB
s32 Script_SeekToKeyword(s32);
void *Script_GetPc(void);
s32 Script_GetValue(void);
u32 Terrain_RemoveTrapsFromScript(void)
{
    s32 count = gTerrainMap->trapCount;
    Script_SeekToKeyword('n');
    while (Script_GetPc()) {
        struct TerrainTrap *trap = gTerrainMap->traps;
        s32 kept;
        s32 id;
        s32 i;
        void **top;
        top = gTerrainMap->trapTops;
        kept = 0;
        id = Script_GetValue();
        for (i = 0; i < count; i++, trap++, top++) {
            if (id != trap->id) {
                gTerrainMap->traps[kept] = *trap;
                gTerrainMap->trapTops[kept] = *top;
                kept++;
            }
        }
        count = kept;
    }
    gTerrainMap->trapCount = count;
    return 0;
}
