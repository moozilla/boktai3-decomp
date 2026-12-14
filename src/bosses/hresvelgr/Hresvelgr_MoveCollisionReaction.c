#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, void *, void *, u32, u32, u32);

void Hresvelgr_MoveCollisionReaction(struct HresvelgrTravelActor *actor)
{
    Hresvelgr_SetFlags(actor, 0x20000C);
    actor->base.actionFlags |= 0x40;
    actor->base.stepFlags |= HRESVELGR_STEP_CENTER_CAMERA;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 15, 1, 0);
        actor->renderShake = 6;
    }
}
