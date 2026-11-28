#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

s32 Callback_InvokeActor(void *, void *);
void Hresvelgr_GetTravelTarget(struct HresvelgrTravelActor *, struct SceneVec *);
s32 ColliderActor_SetTargetPosition(struct HresvelgrTravelActor *, struct SceneVec *);
void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, void *, void *, u32, u32, u32);
void Sound_PlaySong(u32);
int Hresvelgr_UpdateTravel(struct HresvelgrTravelActor *);

void Hresvelgr_PlayTargetedTravel(struct HresvelgrTravelActor *actor)
{
    struct SceneVec target;
    if (actor->changed) {
        actor->changed = 0;
        Hresvelgr_GetTravelTarget(actor, &target);
        ColliderActor_SetTargetPosition(actor, &target);
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 0, 1, 0);
    }
    Hresvelgr_SetFlags(actor, 0x200040);
    if (!(u8)Callback_InvokeActor(actor, actor->callback)) {
        if (actor->pulse)
            Sound_PlaySong(0x3d9);
        if (Hresvelgr_UpdateTravel(actor) || actor->tick > 128)
            actor->finished = 1;
    }
}
