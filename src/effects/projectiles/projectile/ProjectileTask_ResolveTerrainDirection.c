#include "global.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/terrain/terrain_sampling.h"

/* Adjacent map dimensions at the terrain-width global. */
struct TerrainDimensions {
    u32 width;
    u32 height;
};

static inline u32 AboveCell(struct ContactPosition *position, s32 cell)
{
    u32 height = SceneActorTerrain_GetCell(cell)->shapeAndHeight & 15;
    u32 above = 0;
    if (position->y > (height << 8))
        above = 1;
    return above;
}
// confidence=low: selects a cardinal direction from adjacent terrain heights for diagonal travel.
s32 ProjectileTask_ResolveTerrainDirection(struct ContactPosition *position, s32 direction)
{
    u32 first;
    s32 cell;
    struct TerrainDimensions dimensions;
    s32 width;
    s32 x, z;
    u32 *widthPtr;
    TerrainModifiers_FindCellOverride(Terrain_GetCellIndex(position), 1);
    x = position->x >> 8;
    z = position->z >> 8;
    widthPtr = &gTerrainWidth;
    if (x < 0 || z < 0 || (u32)x >= *widthPtr || (u32)z >= gTerrainHeight)
        cell = 0;
    else
        cell = gTerrainMap->rows[z] + x;
    dimensions = *(struct TerrainDimensions *)widthPtr;
    width = dimensions.width;
    if (direction == 0) {
        u32 second;
        direction = cell + 1;
        {
            u32 height = SceneActorTerrain_GetCell(direction)->shapeAndHeight & 15;
            first = 0;
            if (position->y > (height << 8))
                first = 1;
        }
        direction = cell + width;
        second = AboveCell(position, direction);
        if (first != second) {
            direction = second ? 6 : 2;
        } else {
            direction = 4;
        }
    } else if (direction == 2) {
        u32 second;
        direction = cell - 1;
        {
            u32 height = SceneActorTerrain_GetCell(direction)->shapeAndHeight & 15;
            first = 0;
            if (position->y > (height << 8))
                first = 1;
        }
        direction = cell + width;
        second = AboveCell(position, direction);
        if (first != second) {
            direction = second ? 4 : 0;
        } else {
            direction = 6;
        }
    } else if (direction == 4) {
        u32 second;
        direction = cell - 1;
        {
            u32 height = SceneActorTerrain_GetCell(direction)->shapeAndHeight & 15;
            first = 0;
            if (position->y > (height << 8))
                first = 1;
        }
        direction = cell - width;
        second = AboveCell(position, direction);
        if (first != second) {
            direction = second ? 2 : 6;
        } else {
            direction = 0;
        }
    } else if (direction == 6) {
        u32 second;
        direction = cell + 1;
        {
            u32 height = SceneActorTerrain_GetCell(direction)->shapeAndHeight & 15;
            first = 0;
            if (position->y > (height << 8))
                first = 1;
        }
        direction = cell - width;
        second = AboveCell(position, direction);
        if (first != second) {
            direction = 4;
            if (second) {
                direction = 0;
            }
        } else {
            direction = 2;
        }
    }
    return direction;
}
