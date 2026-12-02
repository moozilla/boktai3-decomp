#include "link/wireless/scene_pool.h"
#include "global.h"
#include "scene/collision/contact_position.h"
s32 Terrain_GetCellClearance(s16 *);
s32 Terrain_GetHeightAtFixedPosition(struct ScenePoolVec32 *position)
{
    struct ContactPosition point;
    point.x = position->x >> 12;
    point.z = position->z >> 12;
    return Terrain_GetCellClearance(&point.x);
}
