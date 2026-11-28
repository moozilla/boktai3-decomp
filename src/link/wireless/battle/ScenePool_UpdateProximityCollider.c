#include "global.h"
#include "link/wireless/scene_pool.h"
#include "scene/collision/spatial_index.h"
void Character_GetHeightAdjustedPosition(void *, struct ContactPosition *);
void ScenePool_UpdateProximityCollider(struct ScenePoolActor *actor)
{
    struct ContactPosition pos;
    Character_GetHeightAdjustedPosition(actor, &pos);
    SpatialIndex_SetPosition(&actor->proximityCollider, pos.x, pos.y, pos.z);
}
