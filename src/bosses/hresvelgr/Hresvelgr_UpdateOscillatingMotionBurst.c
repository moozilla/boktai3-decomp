#include "bosses/hresvelgr/hresvelgr_motion.h"
#include "scene/actor/scene_actors.h"

void Hresvelgr_UpdateOscillatingMotionBurst(struct StateActor *state, s32 tick)
{
    struct HresvelgrTravelActor *actor = (struct HresvelgrTravelActor *)state;

    if (state->actionChanged)
        Hresvelgr_StartMotionBurst(actor);
    SceneActorState_SetFlags(state, 12);
    Hresvelgr_SetCosineScaledVelocity(actor, 24, tick << 2);
    if (state->animationCompletions > 3)
        state->actionFinished = 1;
}
