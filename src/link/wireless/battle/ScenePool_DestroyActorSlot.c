#include "global.h"
#include "link/wireless/scene_pool.h"

void CharacterModel_RemoveAnimations(void *);
void SpatialIndex_RemoveEntry(struct SpatialEntry *);
void ActorMarkerPool_RemoveMarker(s32);

void ScenePool_DestroyActorSlot(struct ScenePoolManager *p, struct ScenePoolActor *actor)
{
    CharacterModel_RemoveAnimations(actor->model);
    actor->entryIndex = -1;
    SpatialIndex_RemoveEntry(&actor->proximityCollider);
    ActorMarkerPool_RemoveMarker(actor->marker);
}
