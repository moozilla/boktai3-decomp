#include "global.h"
#include "bosses/hresvelgr/hresvelgr_falling_actor.h"

void ScaledShadow_Destroy(struct ScaledShadow *);

void Hresvelgr_DestroyMovingProjectile(struct HresvelgrFallingActor *actor)
{
    Sprite_Remove(&actor->sprite);
    ScaledShadow_Destroy(&actor->shadow);
    Collider_Remove(&actor->collider);
}
