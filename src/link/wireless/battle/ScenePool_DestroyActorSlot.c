#include "global.h"
#include "link/wireless/scene_pool.h"
#include "scene/collision/spatial_index.h"

void CharacterModel_RemoveAnimations(u8 *);
void ActorMarkerPool_RemoveMarker(s32);

void ScenePool_DestroyActorSlot(struct ScenePoolManager *manager, struct ScenePoolActor *actor)
{
    CharacterModel_RemoveAnimations(actor->model);
    actor->entryIndex = -1;
    SpatialIndex_RemoveEntry(&actor->proximityCollider);
    ActorMarkerPool_RemoveMarker(actor->marker);
}
