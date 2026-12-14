#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, void *, void *, u32, u32, u32);
void Anim_SetFrameDurationScale(void *, u32);
void Hresvelgr_StepTowardTarget(struct HresvelgrTravelActor *);
void Sound_PlaySong(u32);
/* Returns TRUE once the actor has reached the landing height. */
static inline s32 Hresvelgr_Descend(struct HresvelgrTravelActor *actor)
{
    Hresvelgr_SetFlags(actor, 0x200000);
    actor->base.actionFlags |= 12;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        Hresvelgr_RefreshTarget(actor);
        actor->base.body.position = actor->target;
        actor->base.body.position.y = 0x2000;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 0, 1, 0);
        Anim_SetFrameDurationScale(&actor->animation, 128);
    }
    if (actor->base.animationFinished)
        Sound_PlaySong(0x3d9);
    Hresvelgr_StepTowardTarget(actor);
    if (actor->base.body.position.y > 0x340)
        return 0;
    actor->base.body.position.y = 0x340;
    actor->base.actionFinished = 1;
    return 1;
}
void Hresvelgr_PlayDescent(void *p, int tick)
{
    struct HresvelgrTravelActor *actor = p;
    if (!Hresvelgr_Descend(p) && !(tick & 31))
        Hresvelgr_RefreshTarget(actor);
}
