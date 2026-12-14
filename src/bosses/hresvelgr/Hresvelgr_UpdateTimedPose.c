#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "scene/actor/scene_actors.h"

void Hresvelgr_UpdateTimedPose(struct StateActor *state)
{
    struct HresvelgrTravelActor *actor = (struct HresvelgrTravelActor *)state;
    struct BossActionState *action = &actor->action;
    if (state->actionChanged) {
        state->actionChanged = 0;
        SceneActors_StartUnmirroredAnimation(state, &actor->animation, (int)&actor->animationData,
                                             20, 1, 0);
        ActionState_Reset(action);
        ActionState_SetState(action, 0);
        Sound_PlaySong(0x4CF);
    }
    switch (action->state) {
        case 0:
            if (!action->frame) {
                ContactPosition_Set(&actor->delta, 0, 64, 0);
                action->frame++;
            }
            SceneActors_Body(state)->motion = actor->delta;
            if (--actor->delta.y <= 0)
                ActionState_AdvanceState(action);
            break;
        case 1:
            state->actionFinished = 1;
            break;
    }
    Hresvelgr_ClearPendingHits(actor);
    SceneActorState_SetFlags(state, 12);
}
