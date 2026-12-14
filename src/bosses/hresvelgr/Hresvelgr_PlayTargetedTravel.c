#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

s32 Callback_InvokeActor(void *, void *);
void Hresvelgr_GetTravelTarget(struct HresvelgrTravelActor *, struct ContactPosition *);
s32 Hresvelgr_SetTargetPosition(struct HresvelgrTravelActor *, struct ContactPosition *);
void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, void *, void *, u32, u32, u32);
void Sound_PlaySong(u32);
int Hresvelgr_UpdateTravel(struct HresvelgrTravelActor *);

void Hresvelgr_PlayTargetedTravel(struct HresvelgrTravelActor *actor)
{
    struct ContactPosition target;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        Hresvelgr_GetTravelTarget(actor, &target);
        Hresvelgr_SetTargetPosition(actor, &target);
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 0, 1, 0);
    }
    Hresvelgr_SetFlags(actor, 0x200040);
    if (!(u8)Callback_InvokeActor(actor, actor->base.actionTryUpdate)) {
        if (actor->base.animationFinished)
            Sound_PlaySong(0x3d9);
        if (Hresvelgr_UpdateTravel(actor) || actor->base.callbackFrame > 128)
            actor->base.actionFinished = 1;
    }
}
