#include "scene/terrain/terrain_edge_marker.h"
#include "scene/terrain/terrain_sampling.h"
struct TerrainMarkerRegion *Terrain_FindBoxesById(u16, u16 *);
void TerrainEdgeMarker_AddRegionFromScript(void)
{
    u16 count;
    union TerrainMarkerPosition center;
    struct TerrainMarkerRegion *region;
    s32 tag;
    if (Script_SeekToKeyword('n'))
        tag = Script_GetValue();
    else
        tag = 0;
    region = Terrain_FindBoxesById((u16)tag, &count);
    if (region) {
        s32 direction;
        center.packed.x = (region->minX + region->maxX) >> 1;
        center.packed.z = (region->minZ + region->maxZ) >> 1;
        center.world.y = Terrain_SampleHeight((struct ContactPosition *)&center);
        direction = TerrainEdgeMarker_FindTerrainDirection(region);
        if (direction >= 0) {
            s32 kind;
            if (Script_SeekToKeyword('t'))
                kind = Script_GetValue();
            else
                kind = 0;
            TerrainEdgeMarker_Add(&center, direction, kind, 0);
        }
    }
}
