#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, void *, void *, u32, u32, u32);
void Anim_SetFrameDurationScale(void *, u32);
s32 Callback_InvokeActor(void *, void *);
void Hresvelgr_UpdateRecoveryPhase(struct HresvelgrTravelActor *actor)
{
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 16, 1, 0);
        Anim_SetFrameDurationScale(&actor->animation, 160);
        actor->base.reactionPhase = 0;
        actor->base.reactionTimer = 0;
    }
    Hresvelgr_SetFlags(actor, 0x200040);
    if ((u8)Callback_InvokeActor(actor, actor->base.actionTryUpdate) == 0) {
        switch (actor->base.reactionPhase) {
            case 0:
                if (actor->base.animationCompletions > 3) {
                    actor->base.reactionPhase = 1;
                    actor->base.reactionTimer = 0;
                    Anim_SetFrameDurationScale(&actor->animation, 64);
                }
                break;
            case 1:
                actor->base.actionFinished = 1;
                break;
        }
    }
}
