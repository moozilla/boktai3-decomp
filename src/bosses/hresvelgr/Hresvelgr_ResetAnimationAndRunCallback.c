#include "bosses/hresvelgr/hresvelgr_travel.h"
// when the changed flag is set restarts animation 0 then invokes the actor callback

void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, void *, void *, s32, s32, s32);
s32 Callback_InvokeActor(void *, void *);

void Hresvelgr_ResetAnimationAndRunCallback(struct HresvelgrTravelActor *actor)
{
    if (actor->base.actionChanged != 0) {
        actor->base.actionChanged = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 0, 1, 0);
    }
    Callback_InvokeActor(actor, actor->base.actionTryUpdate);
}
