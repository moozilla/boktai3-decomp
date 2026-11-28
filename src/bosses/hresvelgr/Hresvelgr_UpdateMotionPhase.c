#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, void *, void *, u32, u32, u32);
void Anim_SetFrameDurationScale(void *, u32);
void Hresvelgr_SetCosineScaledVelocity(struct HresvelgrTravelActor *, u32, u32);

static inline s32 UpdateMotionAnimation(struct HresvelgrTravelActor *actor)
{
    if (actor->changed) {
        actor->changed = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 17, 2, 6);
        Anim_SetFrameDurationScale(&actor->animation, 48);
    }
    if (actor->pulse) {
        Anim_SetFrameDurationScale(&actor->animation, 64);
        actor->finished = 1;
        return 1;
    }
    return 0;
}

void Hresvelgr_UpdateMotionPhase(struct HresvelgrTravelActor *actor, u32 frame)
{
    struct HresvelgrTravelActor *a2;
    struct HresvelgrTravelActor *q;
    q = actor;
    a2 = *(&actor);
    if (!UpdateMotionAnimation(q))
        Hresvelgr_SetCosineScaledVelocity(a2, 12, frame << 2);
}
