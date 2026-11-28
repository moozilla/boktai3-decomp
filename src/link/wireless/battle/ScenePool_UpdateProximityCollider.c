#include "global.h"
#include "link/wireless/scene_pool.h"
void Character_GetHeightAdjustedPosition(void *, struct ContactPosition *);
void SpatialIndex_SetPosition(void *, int, int, int);
void ScenePool_UpdateProximityCollider(struct ScenePoolActor *actor)
{
    struct ContactPosition position;
    Character_GetHeightAdjustedPosition(actor, &position);
    SpatialIndex_SetPosition(&actor->proximityCollider, position.x, position.y, position.z);
}
