#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, void *, void *, u32, u32, u32);
void Anim_SetFrameDurationScale(void *, u32);
void Hresvelgr_SetCosineScaledVelocity(struct HresvelgrTravelActor *, s32, s32);

static inline bool32 ContinueMotionAnimation(struct HresvelgrTravelActor *actor)
{
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 17, 2, 6);
        Anim_SetFrameDurationScale(&actor->animation, 48);
    }

    if (!actor->base.animationFinished)
        return TRUE;
    Anim_SetFrameDurationScale(&actor->animation, 64);
    return FALSE;
}

void Hresvelgr_UpdateMotionPhase(void *context, int frame)
{
    struct HresvelgrTravelActor *actor = context;

    if (!ContinueMotionAnimation(actor))
        actor->base.actionFinished = 1;
    else
        Hresvelgr_SetCosineScaledVelocity(actor, 12, frame << 2);
}
