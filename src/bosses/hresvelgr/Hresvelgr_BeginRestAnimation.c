#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, void *, void *, u32, u32, u32);

void Hresvelgr_BeginRestAnimation(struct HresvelgrTravelActor *actor)
{
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        Hresvelgr_SetHeading(actor, actor->base.savedFacing);
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 26, 2, 4);
    }
    Hresvelgr_ClearPendingHits(actor);
    Hresvelgr_SetFlags(actor, 12);
}
