#include "link/wireless/scene_pool.h"
#include "global.h"
struct TerrainCoordinate {
    s32 x : 16;
    s32 y : 16;
    s32 z : 16;
};
s32 Terrain_GetCellClearance(struct TerrainCoordinate *);
s32 Terrain_GetHeightAtFixedPosition(struct ScenePoolVec32 *position)
{
    struct TerrainCoordinate point;
    point.x = position->x >> 12;
    point.z = position->z >> 12;
    return Terrain_GetCellClearance(&point);
}
