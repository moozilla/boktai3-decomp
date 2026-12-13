#include "bosses/hresvelgr/hresvelgr_motion.h"

void Hresvelgr_EmitRandomMotionBurst(struct HresvelgrTravelActor *actor)
{
    if (actor->changed)
        Hresvelgr_StartMotionBurst(actor);

    if (!(u8)Callback_InvokeActor(actor, actor->callback) && actor->animationCompletions > 9) {
        Hresvelgr_SetFlags(actor, 0x10000000);
        actor->finished = 1;
    }
}
