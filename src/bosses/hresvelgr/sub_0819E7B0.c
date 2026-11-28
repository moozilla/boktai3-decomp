#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, void *, void *, s32, s32, s32);
s32 Callback_InvokeActor(void *, void *);

void sub_0819E7B0(struct HresvelgrTravelActor *actor)
{
    if (actor->changed != 0) {
        actor->changed = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 0, 1, 0);
    }
    Callback_InvokeActor(actor, actor->callback);
}
