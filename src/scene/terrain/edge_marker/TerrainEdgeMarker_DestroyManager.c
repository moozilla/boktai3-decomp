#include "scene/terrain/terrain_edge_marker.h"
void Effect_Remove(void *);
s32 TerrainEdgeMarker_DestroyManager(struct TerrainMarkerManager *manager)
{
    s32 i;
    for (i = 0; i < manager->count; i++)
        Effect_Remove(&manager->markers[i]);
    return 0;
}
