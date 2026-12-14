#include "scene/terrain/terrain_edge_marker.h"
#include "global.h"
#include "engine/math/scene_vec.h"
#include "engine/engine.h"
#include "scene/terrain/terrain_sampling.h"

void SceneVec_OffsetPolar(struct ContactPosition *out, const struct ContactPosition *in, s32 angle,
                          s32 distance);
s32 Player_GetTerrainHeightAtPosition(const struct TerrainCell *, struct ContactPosition *);

s32 Terrain_ClassifyOffsetHeight(struct ContactPosition *origin, s32 angle, s32 distance)
{
    union TerrainMarkerPosition pos;
    s32 index;
    struct TerrainCell *cell;
    struct TerrainGrid *grid;
    struct TerrainCellOverride *override;

    SceneVec_OffsetPolar(&pos.world, origin, angle, distance);
    index = TerrainMarker_GetCellIndex(&pos);
    grid = (void *)gTerrainMap->cells;
    if (grid == NULL)
        cell = NULL;
    else
        cell = &grid->cells[index];
    if (Player_GetTerrainHeightAtPosition(cell, &pos.world) > pos.world.y)
        return 1;
    override = (void *)TerrainModifiers_FindCellOverride(index, 1);
    if (override != NULL && Player_GetTerrainHeightAtPosition(
                                &override->cell, &pos.world) > pos.world.y)
        return 2;
    return 0;
}
