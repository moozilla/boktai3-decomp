#ifndef GUARD_TERRAIN_EDGE_MARKER_H
#define GUARD_TERRAIN_EDGE_MARKER_H
#include "objects/scene_object.h"
#include "engine/task.h"
union TerrainMarkerPosition {
    struct ContactPosition world;
    u32 words[2];
    struct {
        u32 x : 16;
        u32 y : 16;
        u32 z : 16;
        u32 pad : 16;
    } packed;
};
struct TerrainMarkerSprite {
    u32 flags;
    u8 unknown4[0xB], renderMode, unknown10[8];
    union TerrainMarkerPosition position;
    u8 unknown20[8];
};
struct TerrainMarkerManager {
    struct Task task;
    u16 mode, unknown1A, count, blinkFrame;
    struct TerrainMarkerSprite markers[17];
};
struct TerrainMarkerRegion {
    s16 minX, minZ, maxX, maxZ;
    u16 unknown8, tag;
};
static inline u32 TerrainMarker_GetCellIndex(union TerrainMarkerPosition *position)
{
    s32 x = position->world.x >> 8;
    s32 z = position->world.z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}
static inline struct SceneCell *TerrainMarker_GetCell(u32 index)
{
    u8 *cells = gTerrainMap->cells;
    if (!cells)
        return 0;
    return (struct SceneCell *)(cells + (index * 4 + 12));
}

struct TerrainMarkerManager *ResourceRegistry_GetResource(u16);
void TerrainEdgeMarker_Add(union TerrainMarkerPosition *, s32, s32, s32);
s32 TerrainEdgeMarker_FindTerrainDirection(struct TerrainMarkerRegion *);
s32 TerrainEdgeMarker_UpdateVisibility(struct TerrainMarkerManager *);
s32 TerrainEdgeMarker_DestroyManager(struct TerrainMarkerManager *);
s32 TerrainEdgeMarker_InitManager(struct TerrainMarkerManager *);
#endif
