#include "bosses/hresvelgr/hresvelgr_motion.h"

void Hresvelgr_EmitRandomMotionBurst(struct HresvelgrTravelActor *actor)
{
    if (actor->base.actionChanged)
        Hresvelgr_StartMotionBurst(actor);

    if (!(u8)Callback_InvokeActor(actor, actor->base.actionTryUpdate) &&
        actor->base.animationCompletions > 9) {
        Hresvelgr_SetFlags(actor, 0x10000000);
        actor->base.actionFinished = 1;
    }
}
