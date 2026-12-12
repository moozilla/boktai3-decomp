#include "bosses/hresvelgr/hresvelgr_motion.h"
#include "scene/actor/scene_actors.h"

void Hresvelgr_UpdateFlaggedMotionBurst(struct StateActor *state, s32 tick)
{
    struct HresvelgrTravelActor *actor = (struct HresvelgrTravelActor *)state;

    SceneActorState_SetFlags(state, 12);
    if (state->actionChanged)
        Hresvelgr_StartMotionBurst(actor);
    Hresvelgr_SetCosineScaledVelocity(actor, 24, tick << 2);
    if (state->animationCompletions > 3)
        state->actionFinished = 1;
}
