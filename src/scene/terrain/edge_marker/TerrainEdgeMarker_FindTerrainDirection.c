#include "scene/terrain/terrain_edge_marker.h"
static inline u32 TerrainMarker_IsOccupied(struct SceneCell *cell)
{
    u32 flags = cell->flags;
    return flags & 1;
}
/* High nibble of SceneCell.height: flat ground or a ramp along one axis (provisional). */
enum {
    TERRAIN_SHAPE_FLAT,
    TERRAIN_SHAPE_RAMP_Z,
    TERRAIN_SHAPE_RAMP_X,
};

s32 TerrainEdgeMarker_FindTerrainDirection(struct TerrainMarkerRegion *region)
{
    union TerrainMarkerPosition inside, outside;
    u32 insideIndex, outsideIndex;
    struct SceneCell *insideCell, *outsideCell;

    /* Probe +X, then +Z, -X, and -Z, stopping at the first connection. */
    inside.packed.x = region->maxX - 16;
    inside.packed.z = (region->maxZ + region->minZ) >> 1;
    outside = inside;
    outside.packed.x += 32;
    insideIndex = TerrainMarker_GetCellIndex(&inside);
    outsideIndex = TerrainMarker_GetCellIndex(&outside);
    if (insideIndex == outsideIndex)
        return 0;
    insideCell = TerrainMarker_GetCell(insideIndex);
    outsideCell = TerrainMarker_GetCell(outsideIndex);
    switch ((u32)(insideCell->height >> 4) & 15) {
        case TERRAIN_SHAPE_FLAT: {
            u32 kind = (outsideCell->height >> 4) & 15;
            if (kind == TERRAIN_SHAPE_FLAT &&
                (insideCell->height & 15) == (outsideCell->height & 15) &&
                !TerrainMarker_IsOccupied(outsideCell))
                return 0;
            if ((outsideCell->height >> 4) == TERRAIN_SHAPE_RAMP_X &&
                (insideCell->height & 15) == (outsideCell->height & 15) &&
                !TerrainMarker_IsOccupied(outsideCell))
                return 0;
            break;
        }
        case TERRAIN_SHAPE_RAMP_X: {
            u32 kind = (outsideCell->height >> 4) & 15;
            if ((kind == TERRAIN_SHAPE_FLAT || kind == TERRAIN_SHAPE_RAMP_X) &&
                (insideCell->height & 15) == (outsideCell->height & 15) + 1 &&
                !TerrainMarker_IsOccupied(outsideCell))
                return 0;
            break;
        }
        case TERRAIN_SHAPE_RAMP_Z:
            break;
    }

    inside.world.x = (region->maxX + region->minX) >> 1;
    inside.world.z = region->maxZ - 16;
    outside = inside;
    outside.world.z += 32;
    insideIndex = TerrainMarker_GetCellIndex(&inside);
    outsideIndex = TerrainMarker_GetCellIndex(&outside);
    if (insideIndex == outsideIndex)
        return 1;
    insideCell = TerrainMarker_GetCell(insideIndex);
    outsideCell = TerrainMarker_GetCell(outsideIndex);
    switch ((u32)(insideCell->height >> 4) & 15) {
        case TERRAIN_SHAPE_FLAT: {
            u32 kind = (outsideCell->height >> 4) & 15;
            if (kind == TERRAIN_SHAPE_FLAT &&
                (insideCell->height & 15) == (outsideCell->height & 15) &&
                !TerrainMarker_IsOccupied(outsideCell))
                return 1;
            if ((outsideCell->height >> 4) == TERRAIN_SHAPE_RAMP_Z &&
                (insideCell->height & 15) == (outsideCell->height & 15) &&
                !TerrainMarker_IsOccupied(outsideCell))
                return 1;
            break;
        }
        case TERRAIN_SHAPE_RAMP_Z: {
            u32 kind = (outsideCell->height >> 4) & 15;
            if (kind != TERRAIN_SHAPE_FLAT) {
                if (kind != TERRAIN_SHAPE_RAMP_Z)
                    break;
            }
            if ((insideCell->height & 15) == (outsideCell->height & 15) + 1 &&
                !TerrainMarker_IsOccupied(outsideCell))
                return 1;
            break;
        }
        case TERRAIN_SHAPE_RAMP_X:
            break;
    }

    inside.world.x = region->minX + 16;
    inside.world.z = (region->maxZ + region->minZ) >> 1;
    outside = inside;
    outside.world.x -= 32;
    insideIndex = TerrainMarker_GetCellIndex(&inside);
    outsideIndex = TerrainMarker_GetCellIndex(&outside);
    if (insideIndex == outsideIndex)
        return 2;
    insideCell = TerrainMarker_GetCell(insideIndex);
    outsideCell = TerrainMarker_GetCell(outsideIndex);
    switch ((u32)(insideCell->height >> 4) & 15) {
        case TERRAIN_SHAPE_FLAT: {
            u32 kind = (outsideCell->height >> 4) & 15;
            if (kind == TERRAIN_SHAPE_FLAT &&
                (insideCell->height & 15) == (outsideCell->height & 15) &&
                !TerrainMarker_IsOccupied(outsideCell))
                return 2;
            if ((outsideCell->height >> 4) == TERRAIN_SHAPE_RAMP_X &&
                (insideCell->height & 15) + 1 == (outsideCell->height & 15) &&
                !TerrainMarker_IsOccupied(outsideCell))
                return 2;
            break;
        }
        case TERRAIN_SHAPE_RAMP_X: {
            u32 kind = (outsideCell->height >> 4) & 15;
            if ((kind == TERRAIN_SHAPE_FLAT &&
                 (insideCell->height & 15) == (outsideCell->height & 15)) ||
                (kind == TERRAIN_SHAPE_RAMP_X &&
                 (insideCell->height & 15) + 1 == (outsideCell->height & 15))) {
                if (!TerrainMarker_IsOccupied(outsideCell))
                    return 2;
            }
            break;
        }
        case TERRAIN_SHAPE_RAMP_Z:
            break;
    }

    inside.world.x = (region->maxX + region->minX) >> 1;
    inside.world.z = region->minZ + 16;
    outside = inside;
    outside.world.z -= 32;
    insideIndex = TerrainMarker_GetCellIndex(&inside);
    outsideIndex = TerrainMarker_GetCellIndex(&outside);
    if (insideIndex == outsideIndex)
        return 3;
    insideCell = TerrainMarker_GetCell(insideIndex);
    outsideCell = TerrainMarker_GetCell(outsideIndex);
    switch ((u32)(insideCell->height >> 4) & 15) {
        case TERRAIN_SHAPE_FLAT: {
            u32 kind = (outsideCell->height >> 4) & 15;
            if (kind == TERRAIN_SHAPE_FLAT &&
                (insideCell->height & 15) == (outsideCell->height & 15) &&
                !TerrainMarker_IsOccupied(outsideCell))
                return 3;
            if ((outsideCell->height >> 4) == TERRAIN_SHAPE_RAMP_Z &&
                (insideCell->height & 15) + 1 == (outsideCell->height & 15) &&
                !TerrainMarker_IsOccupied(outsideCell))
                return 3;
            break;
        }
        case TERRAIN_SHAPE_RAMP_Z: {
            u32 kind = (outsideCell->height >> 4) & 15;
            if ((kind == TERRAIN_SHAPE_FLAT &&
                 (insideCell->height & 15) == (outsideCell->height & 15)) ||
                (kind == TERRAIN_SHAPE_RAMP_Z &&
                 (insideCell->height & 15) + 1 == (outsideCell->height & 15))) {
                if (!TerrainMarker_IsOccupied(outsideCell))
                    return 3;
            }
            break;
        }
        case TERRAIN_SHAPE_RAMP_X:
            break;
    }
    return -1;
}
